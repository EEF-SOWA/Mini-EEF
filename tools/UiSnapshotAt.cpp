#include "../Source/PluginEditor.h"
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

// Renders the editor at a window size taken from the command line, so an
// arbitrary supported size can be checked without adding a target per size.
//
//   EonMiniEEF_UISnapshotAt <width> <height> [output.png] [--scale=<f>]
//
// The editor refuses sizes below its resize limits, so a small argument is
// reported rather than silently clamped: a clamped render would look like a
// pass while proving nothing about the size that was asked for.
int main (int argc, char** argv)
{
    const auto usage = []
    {
        std::cerr << "usage: EonMiniEEF_UISnapshotAt <width> <height> [output.png] [--scale=<f>]\n";
        return 3;
    };
    float scale = 1.0f;
    std::vector<std::string> positional;
    for (int i = 1; i < argc; ++i)
    {
        const std::string arg (argv[i]);
        if (arg.starts_with ("--scale="))
        {
            const std::string scaleText = arg.substr (8);
            char* end = nullptr;
            const float parsed = scaleText.empty() ? 0.0f : std::strtof (scaleText.c_str(), &end);
            if (scaleText.empty() || end == scaleText.c_str() || *end != '\0' || ! std::isfinite (parsed) || parsed <= 0.0f)
            {
                std::cerr << "invalid scale: " << scaleText << "\n";
                return usage();
            }
            scale = parsed;
        }
        else if (arg.starts_with ("--"))
        {
            std::cerr << "unknown option: " << arg << "\n";
            return usage();
        }
        else
        {
            positional.push_back (arg);
        }
    }
    if (positional.size() > 3)
        return usage();

    // The arguments are used as given: clamping them here would hide the very
    // mistake the tool exists to catch.
    const int width  = positional.size() > 0 ? (int) std::atol (positional[0].c_str()) : 1200;
    const int height = positional.size() > 1 ? (int) std::atol (positional[1].c_str()) : 800;
    if (width < 1 || height < 1)
        return usage();
    const float scaledWidth = scale * (float) width;
    const float scaledHeight = scale * (float) height;
    if (! std::isfinite (scaledWidth) || ! std::isfinite (scaledHeight)
        || scaledWidth < 0.5f || scaledHeight < 0.5f
        || scaledWidth > 16384.5f || scaledHeight > 16384.5f)
    {
        std::cerr << "invalid scale: resulting image must be 1..16384 px per side\n";
        return usage();
    }
    const int expectedWidth = juce::roundToInt (scaledWidth);
    const int expectedHeight = juce::roundToInt (scaledHeight);
    if (expectedWidth < 1 || expectedHeight < 1 || expectedWidth > 16384 || expectedHeight > 16384)
    {
        std::cerr << "invalid scale: resulting image must be 1..16384 px per side\n";
        return usage();
    }
    const auto requested = juce::String (width) + "x" + juce::String (height);

    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    EonMiniEEFProcessor processor;
    EonMiniEEFEditor editor (processor);
    editor.setSize (width, height);

    // setSize is clamped by the editor's resize limits, so compare against what
    // was asked for instead of assuming it took.
    if (editor.getWidth() != width || editor.getHeight() != height)
    {
        juce::Logger::writeToLog ("requested " + requested + " but the editor clamped to "
                                  + juce::String (editor.getWidth()) + "x"
                                  + juce::String (editor.getHeight()));
        std::cerr << "unsupported window size: requested " << requested.toStdString()
                  << ", editor allows " << editor.getWidth() << "x" << editor.getHeight()
                  << "\n";
        return 2;
    }

    const auto snapshot = editor.createComponentSnapshot (editor.getLocalBounds(), true, scale);
    if (snapshot.getWidth() != expectedWidth || snapshot.getHeight() != expectedHeight)
    {
        std::cerr << "unexpected snapshot size: got " << snapshot.getWidth() << "x" << snapshot.getHeight()
                  << ", expected " << expectedWidth << "x" << expectedHeight << "\n";
        return 1;
    }
    const auto name = positional.size() > 2 ? juce::String (positional[2])
                                            : juce::String ("eon-mini-eef-ui-") + requested + ".png";
    const auto output = juce::File::getCurrentWorkingDirectory().getChildFile (name);
    output.deleteFile();
    auto stream = output.createOutputStream();
    juce::PNGImageFormat png;
    const bool ok = stream != nullptr && png.writeImageToStream (snapshot, *stream);
    if (stream != nullptr)
        stream->flush();
    return ok ? 0 : 1;
}
