#include "../Source/UI/EonLookAndFeel.h"
#include "../Source/UI/PanelStyle.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace
{
using namespace eon::style;

juce::String dot()      { return juce::String::charToString (0x00B7); }
juce::String enDash()   { return juce::String::charToString (0x2013); }
juce::String times()    { return juce::String::charToString (0x00D7); }
juce::String degree()   { return juce::String::charToString (0x00B0); }

class StyleTileComponent final : public juce::Component
{
public:
    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        look.drawChassis (g, bounds);

        paintHeader (g);
        paintMaterialBand (g);
        paintDials (g);
        paintKeysAndFields (g);
        paintSpecimen (g);
        paintReadoutAndMeter (g);
    }

private:
    EonLookAndFeel look;

    void drawLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                    const TypeToken& token, juce::Colour colour,
                    juce::Justification justification = juce::Justification::centredLeft) const
    {
        look.drawText (g, text, area, token, colour, justification);
    }

    static float textWidth (const juce::String& text, const TypeToken& token)
    {
        return juce::GlyphArrangement::getStringWidth (font (token), text);
    }

    void paintHeader (juce::Graphics& g) const
    {
        drawLabel (g, "EEF-JP8000", { 16.0f, 12.0f, 220.0f, title.lineHeight }, title, inkOnLight);
        drawLabel (g, "STYLE TILE " + dot() + " MACHINED ALUMINIUM CONSOLE",
               { 236.0f, 20.0f, 420.0f, micro.lineHeight }, micro, inkOnLightMuted);
        drawLabel (g, "IBM PLEX SANS " + dot() + " 10.5 / 11.5 / 13 / 20 / 24 " + dot() + " 1:1",
               { 700.0f, 20.0f, 484.0f, micro.lineHeight }, micro, inkOnLightMuted,
               juce::Justification::centredRight);
    }

    void paintMaterialBand (juce::Graphics& g) const
    {
        // Chassis, bay, well and hairline material swatches.
        look.drawChassisSwatch (g, { 16.0f, 56.0f, 148.0f, 44.0f });
        look.drawBay (g, { 172.0f, 56.0f, 148.0f, 44.0f });
        look.drawWell (g, { 328.0f, 56.0f, 112.0f, 44.0f });
        look.drawBay (g, { 448.0f, 56.0f, 112.0f, 44.0f });
        look.drawHairline (g, { 460.0f, 56.0f, 88.0f, 44.0f });

        drawLabel (g, "CHASSIS " + dot() + " CONVEX", { 16.0f, 102.0f, 148.0f, micro.lineHeight },
               micro, inkOnLightMuted, juce::Justification::centred);
        drawLabel (g, "BAY " + dot() + " RECESSED", { 172.0f, 102.0f, 148.0f, micro.lineHeight },
               micro, inkOnLightMuted, juce::Justification::centred);
        drawLabel (g, "WELL " + dot() + " RECESSED", { 328.0f, 102.0f, 112.0f, micro.lineHeight },
               micro, inkOnLightMuted, juce::Justification::centred);
        drawLabel (g, "HAIRLINE " + dot() + " 1 PX", { 448.0f, 102.0f, 112.0f, micro.lineHeight },
               micro, inkOnLightMuted, juce::Justification::centred);

        // Sounding lamp on/off sample.
        look.drawBay (g, { 568.0f, 56.0f, 100.0f, 44.0f });
        look.drawLamp (g, { 582.0f, 73.5f, 9.0f, 9.0f }, true);
        drawLabel (g, "ON", { 595.0f, 71.0f, 22.0f, micro.lineHeight }, micro, inkSecondary);
        look.drawLamp (g, { 630.0f, 73.5f, 9.0f, 9.0f }, false);
        drawLabel (g, "OFF", { 643.0f, 71.0f, 24.0f, micro.lineHeight }, micro, inkSecondary);
        drawLabel (g, "LAMP " + dot() + " ON / OFF", { 568.0f, 102.0f, 100.0f, micro.lineHeight },
               micro, inkOnLightMuted, juce::Justification::centred);

        // Signal spine: six stations, four oscillator pips (two sounding).
        drawLabel (g, "SIGNAL SPINE " + dot() + " 24 PX " + dot() + " 6 STATIONS " + dot() + " 4 PIPS",
               { 684.0f, 48.0f, 500.0f, micro.lineHeight }, micro, inkOnLightMuted);
        look.drawSpine (g, { 684.0f, 68.0f, 500.0f, 24.0f }, { true, true, false, false });
        drawLabel (g, "2 SOUNDING (ACCENT) " + dot() + " 2 OFF (CONTROL BORDER)",
               { 684.0f, 98.0f, 500.0f, micro.lineHeight }, micro, inkOnLightMuted);
    }

    void paintDials (juce::Graphics& g) const
    {
        look.drawBay (g, { 16.0f, 126.0f, 1168.0f, 196.0f });
        drawLabel (g, "DIAL GRADES", { 28.0f, 134.0f, 220.0f, body.lineHeight }, body, ink);
        drawLabel (g, "270" + degree() + " PRINTED SCALE " + dot() + " KNURLED SKIRT " + dot()
                      + " SATIN CAP " + dot() + " NO TEXT SHRINK",
               { 420.0f, 136.0f, 752.0f, micro.lineHeight }, micro, inkMuted,
               juce::Justification::centredRight);
        look.drawHairline (g, { 28.0f, 156.0f, 1144.0f, 1.0f });

        const float startX = 28.0f;
        const float totalWidth = 1144.0f;
        const auto cell = [startX, totalWidth] (int index)
        {
            const float left = startX + totalWidth * (float) index / 6.0f;
            const float right = startX + totalWidth * (float) (index + 1) / 6.0f;
            return juce::Rectangle<float> (left, 0.0f, right - left, 0.0f);
        };

        struct Sample { juce::String stateLabel; const char* caption; const char* dragValue; DialGrade grade; EonLookAndFeel::State state; float proportion; bool bipolar; };
        const std::array<Sample, 6> samples {{
            { "HERO 92 " + dot() + " DEFAULT", "LEVEL", "", DialGrade::hero, EonLookAndFeel::State::normal, 0.64f, false },
            { "PRIMARY 64 " + dot() + " HOVER", "COARSE", "", DialGrade::primary, EonLookAndFeel::State::hover, 0.72f, true },
            { "STANDARD 52 " + dot() + " ACTIVE", "CUTOFF", "4.82 kHz", DialGrade::standard, EonLookAndFeel::State::active, 0.78f, false },
            { "COMPACT 40 " + dot() + " FOCUS", "PULSE WIDTH", "", DialGrade::compact, EonLookAndFeel::State::focus, 0.55f, false },
            { "COMPACT 40 " + dot() + " AUTOMATION", "LFO CUTOFF", "", DialGrade::compact, EonLookAndFeel::State::automation, 0.36f, false },
            { "COMPACT 40 " + dot() + " DISABLED", "PHASE", "", DialGrade::compact, EonLookAndFeel::State::disabled, 0.58f, false },
        }};

        for (int index = 0; index < (int) samples.size(); ++index)
        {
            const auto& sample = samples[(size_t) index];
            const auto column = cell (index);
            drawLabel (g, sample.stateLabel, { column.getX(), 160.0f, column.getWidth(), micro.lineHeight },
                   micro, inkSecondary, juce::Justification::centred);

            const auto& spec = dialSpec (sample.grade);
            const float top = 178.0f + (112.0f - (float) spec.rowHeight) * 0.5f;
            look.drawDial (g, { column.getX(), top, column.getWidth(), (float) spec.rowHeight },
                           sample.grade, sample.state, sample.caption, sample.proportion,
                           sample.bipolar, sample.dragValue);
        }

        drawLabel (g, "REST 1.5 inkMuted " + dot() + " HOVER / FOCUS / AUTO 2.0 accent " + dot()
                      + " ACTIVE 2.5 accent " + dot() + " DRAG VALUE accentHot " + dot()
                      + " FOCUS RING 2 PX " + dot() + " AUTO UNDERLINE 2 PX",
               { 28.0f, 298.0f, 1144.0f, micro.lineHeight }, micro, inkMuted);
    }

    void paintKeysAndFields (juce::Graphics& g) const
    {
        // Keys: 5 × 64×36 on the light chassis.
        drawLabel (g, "KEYS " + dot() + " 64" + times() + "36 " + dot() + " 5 STATES",
               { 36.0f, 334.0f, 368.0f, micro.lineHeight }, micro, inkOnLightMuted);
        struct KeySample { const char* label; const char* state; EonLookAndFeel::State style; };
        const std::array<KeySample, 5> keys {{
            { "INIT", "DEFAULT", EonLookAndFeel::State::normal },
            { "SAVE", "HOVER", EonLookAndFeel::State::hover },
            { "LOAD", "PRESSED", EonLookAndFeel::State::active },
            { "INIT", "FOCUS", EonLookAndFeel::State::focus },
            { "SAVE", "DISABLED", EonLookAndFeel::State::disabled },
        }};
        for (int index = 0; index < (int) keys.size(); ++index)
        {
            const auto& sample = keys[(size_t) index];
            const float x = 36.0f + (float) index * 76.0f;
            look.drawKey (g, { x, 354.0f, 64.0f, 36.0f }, sample.label, sample.style);
            drawLabel (g, sample.state, { x - 4.0f, 396.0f, 72.0f, micro.lineHeight },
                   micro, inkOnLightMuted, juce::Justification::centred);
        }

        // Combos: 5 × 128×36 dark recessed fields on the light chassis.
        drawLabel (g, "COMBOS " + dot() + " 128" + times() + "36 " + dot() + " 5 STATES",
               { 428.0f, 334.0f, 736.0f, micro.lineHeight }, micro, inkOnLightMuted);
        struct FieldSample { const char* caption; const char* value; EonLookAndFeel::State style; };
        const std::array<FieldSample, 5> fields {{
            { "DEFAULT", "Analog", EonLookAndFeel::State::normal },
            { "HOVER", "Square", EonLookAndFeel::State::hover },
            { "OPEN / DOWN", "8x Ultra", EonLookAndFeel::State::active },
            { "FOCUS", "SINE", EonLookAndFeel::State::focus },
            { "DISABLED", "1x Eco", EonLookAndFeel::State::disabled },
        }};
        for (int index = 0; index < (int) fields.size(); ++index)
        {
            const auto& sample = fields[(size_t) index];
            const float x = 428.0f + (float) index * 152.0f;
            drawLabel (g, sample.caption, { x, 354.0f, 128.0f, micro.lineHeight },
                   micro, inkOnLightMuted, juce::Justification::centred);
            look.drawField (g, { x, 372.0f, 128.0f, 36.0f }, sample.value, sample.style);
        }
    }

    void paintSpecimen (juce::Graphics& g) const
    {
        look.drawBay (g, { 16.0f, 420.0f, 456.0f, 164.0f });
        drawLabel (g, "TYPE SPECIMEN", { 28.0f, 428.0f, 180.0f, body.lineHeight }, body, ink);
        drawLabel (g, "5 SIZE STEPS " + dot() + " 2 WEIGHTS", { 240.0f, 430.0f, 220.0f, micro.lineHeight },
               micro, inkMuted, juce::Justification::centredRight);

        const float tokenX = 28.0f, sampleX = 132.0f, tokenW = 96.0f, sampleW = 328.0f;
        const auto row = [&] (float y, const juce::String& tokenName, const TypeToken& token,
                              const juce::String& sample, juce::Colour sampleColour)
        {
            const float tokenTop = y + (token.lineHeight - micro.lineHeight) * 0.5f;
            drawLabel (g, tokenName, { tokenX, tokenTop, tokenW, micro.lineHeight }, micro, inkMuted);
            drawLabel (g, sample, { sampleX, y, sampleW, token.lineHeight }, token, sampleColour);
        };

        row (449.0f, "title " + dot() + " 24", title, "EEF-JP8000", ink);
        row (479.0f, "value " + dot() + " 20", value, "4.82 kHz", ink);
        row (503.0f, "body " + dot() + " 13", body, "OSCILLATOR 1", ink);
        row (520.0f, "label " + dot() + " 11.5", eon::style::label, "CUTOFF", ink);
        row (535.0f, "micro " + dot() + " 10.5", micro, "AOI YUME / QUALITY", inkSecondary);

        // Both caption cuts side by side, token names set in micro.
        const float captionY = 555.0f;
        float x = 28.0f;
        drawLabel (g, "captions", { x, captionY + 0.5f, 64.0f, micro.lineHeight }, micro, inkMuted);
        x += 68.0f;
        const auto inlineSample = [&] (const juce::String& tokenName, const TypeToken& token, const juce::String& sample)
        {
            const auto tag = tokenName;
            drawLabel (g, tag, { x, captionY + 0.5f, textWidth (tag, micro) + 2.0f, micro.lineHeight }, micro, inkMuted);
            x += textWidth (tag, micro) + 6.0f;
            drawLabel (g, sample, { x, captionY, textWidth (sample, token) + 2.0f, token.lineHeight }, token, ink);
            x += textWidth (sample, token) + 16.0f;
        };
        inlineSample ("compact 10.5", compactCaption, "PULSE WIDTH");
        inlineSample ("standard 11.5", eon::style::label, "LFO CUTOFF");
    }

    void paintReadoutAndMeter (juce::Graphics& g) const
    {
        drawLabel (g, "READOUT + METER", { 488.0f, 420.0f, 240.0f, body.lineHeight }, body, inkOnLight);
        drawLabel (g, "216" + times() + "48 WELLS " + dot() + " 12 SEGMENTS " + dot() + " 8 PX ROWS",
               { 900.0f, 422.0f, 284.0f, micro.lineHeight }, micro, inkOnLightMuted,
               juce::Justification::centredRight);

        drawLabel (g, "READOUT " + dot() + " DEFAULT", { 488.0f, 444.0f, 216.0f, micro.lineHeight },
               micro, inkOnLightMuted);
        drawLabel (g, "READOUT " + dot() + " PRESET PULSE", { 728.0f, 444.0f, 216.0f, micro.lineHeight },
               micro, inkOnLightMuted);
        drawLabel (g, "METER " + dot() + " L 7/12 " + dot() + " R 11/12",
               { 968.0f, 444.0f, 216.0f, micro.lineHeight }, micro, inkOnLightMuted);

        look.drawReadout (g, { 488.0f, 464.0f, 216.0f, 48.0f }, "CUTOFF", "4.82 kHz", false);
        look.drawReadout (g, { 728.0f, 464.0f, 216.0f, 48.0f }, "CUTOFF", "4.82 kHz", true);
        look.drawMeter (g, { 968.0f, 464.0f, 216.0f, 48.0f }, 7, 11, 8, 10, false, true);

        const std::array<juce::String, 4> notes {
            "METER " + dot() + " 0" + enDash() + "8 meterNormal " + dot() + " 9" + enDash() + "10 warn " + dot() + " 11 clip " + dot() + " L 7/12 " + dot() + " R 11/12",
            "PEAK HOLD = 2 PX accent TOP BAR " + dot() + " CLIP LATCH = LAST SEGMENT clip",
            "READOUT " + dot() + " title inkMuted " + dot() + " value accentHot " + dot() + " PRESET PULSE = 1 PX accent BORDER (110 MS)",
            "LAMP " + dot() + " ON accent / OFF controlBorder " + dot() + " SPINE pips 5" + times() + "5 " + dot() + " FOCUS = 2 PX accent RING"
        };
        for (size_t index = 0; index < notes.size(); ++index)
            drawLabel (g, notes[index], { 488.0f, 520.0f + (float) index * 14.0f, 696.0f, micro.lineHeight },
                   micro, inkOnLightMuted);
    }
};
}

// Renders the stage-1 style tile without opening a plugin window or host.
//
//   EonMiniEEF_UIStyleTile [output.png] [--scale=1.5]
int main (int argc, char** argv)
{
    const auto usage = []
    {
        std::cerr << "usage: EonMiniEEF_UIStyleTile [output.png] [--scale=<f>]\n";
        return 3;
    };

    float scale = 1.0f;
    std::string outputPath = "docs/ui/style-tile-1200x600.png";
    bool hasOutput = false;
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
        else if (arg.starts_with ("--") || hasOutput)
        {
            return usage();
        }
        else
        {
            outputPath = arg;
            hasOutput = true;
        }
    }

    const float scaledWidth = scale * 1200.0f;
    const float scaledHeight = scale * 600.0f;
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

    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    StyleTileComponent tile;
    tile.setSize (1200, 600);
    const auto snapshot = tile.createComponentSnapshot (tile.getLocalBounds(), true, scale);
    if (snapshot.getWidth() != expectedWidth || snapshot.getHeight() != expectedHeight)
    {
        std::cerr << "unexpected tile size: got " << snapshot.getWidth() << "x" << snapshot.getHeight()
                  << ", expected " << expectedWidth << "x" << expectedHeight << "\n";
        return 1;
    }

    const auto output = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (outputPath));
    output.deleteFile();
    auto stream = output.createOutputStream();
    juce::PNGImageFormat png;
    const bool ok = stream != nullptr && png.writeImageToStream (snapshot, *stream);
    if (stream != nullptr)
        stream->flush();
    return ok ? 0 : 1;
}
