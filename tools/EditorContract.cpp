// Editor checks that need no host: nothing clips, overlaps or falls below the
// minimum hit size at any supported window size, and values read with units.
#include "../Source/PluginEditor.h"
#include <iostream>

namespace
{
int failures = 0;
void check (bool ok, const juce::String& what)
{
    if (! ok) { ++failures; std::cerr << "FAIL " << what << "\n"; }
}

void checkText (const char* id, double value, const juce::String& expected)
{
    const auto text = editorValueText (id, value);
    check (text == expected, juce::String (id) + ": got '" + text + "', expected '" + expected + "'");
}

void checkLayout (EonMiniEEFEditor& editor, int width, int height)
{
    editor.setSize (width, height);
    const auto size = juce::String (editor.getWidth()) + "x" + juce::String (editor.getHeight()) + " ";
    std::vector<juce::Component*> controls;
    for (auto* child : editor.getChildren())
        if (dynamic_cast<juce::Slider*> (child) != nullptr || dynamic_cast<juce::ComboBox*> (child) != nullptr
            || dynamic_cast<juce::Button*> (child) != nullptr)
            controls.push_back (child);
    check (controls.size() == 80, size + "control count " + juce::String (controls.size()));

    for (size_t i = 0; i < controls.size(); ++i)
    {
        const auto& control = *controls[i];
        const auto name = size + control.getTitle() + "/" + control.getName() + " " + control.getBounds().toString();
        check (editor.getLocalBounds().contains (control.getBounds()), name + " leaves the editor");
        check (control.getWidth() >= 32 && control.getHeight() >= 32, name + " hit area below 32 px");
        for (size_t j = i + 1; j < controls.size(); ++j)
            check (! control.getBounds().intersects (controls[j]->getBounds()),
                   name + " overlaps " + controls[j]->getName() + " " + controls[j]->getBounds().toString());

        if (const auto* slider = dynamic_cast<const juce::Slider*> (&control))
        {
            const auto font = EonAnalogLookAndFeel::captionFont();
            const auto fits = [&] (const juce::String& text)
            {
                return juce::GlyphArrangement::getStringWidth (font, text) <= (float) slider->getWidth();
            };
            check (fits (slider->getName()), name + " caption is clipped");
            auto& mutableSlider = const_cast<juce::Slider&> (*slider);
            for (const double value : { slider->getMinimum(), slider->getMaximum() })
                check (fits (mutableSlider.getTextFromValue (value)), name + " value is clipped");
            const int grade = slider->getProperties()["eon.dialGrade"];
            check ((float) slider->getWidth() >= EonAnalogLookAndFeel::dialDiameter (grade)
                       && slider->getHeight() >= EonAnalogLookAndFeel::dialRowHeight (grade),
                   name + " is smaller than its dial grade");
        }
    }
}

// Silence, and the -68 dB analogue noise floor, must leave the meter dark and
// stop asking for repaints.
void checkMeterDecay()
{
    PeakMeter meter;
    check (meter.advance (1.0f) && meter.litSegments() == 12 && meter.heldSegment() == 11, "full scale lights every lamp");
    for (int tick = 0; tick < PeakMeter::holdLength; ++tick)
        meter.advance (0.0f);
    check (meter.heldSegment() == 11, "peak is not held for its hold time");
    for (int tick = 0; tick < 10; ++tick)
        meter.advance (4.0e-4f);
    check (meter.litSegments() == 0 && meter.heldSegment() == -1, "meter stays lit after silence");
    for (int tick = 0; tick < 100; ++tick)
        check (! meter.advance (4.0e-4f), "silent meter asks for a repaint");
    check (meter.holdTicks == 0, "hold counter runs past zero");
}

juce::Slider* findSlider (juce::Component& editor, const juce::String& title)
{
    for (auto* child : editor.getChildren())
        if (auto* slider = dynamic_cast<juce::Slider*> (child); slider != nullptr && slider->getTitle() == title)
            return slider;
    return nullptr;
}

// Hovering a control and then automating it must both reach the live readout.
juce::Image checkReadout (EonMiniEEFEditor& editor, EonMiniEEFProcessor& processor)
{
    const auto snapshot = [&editor]
    {
        editor.timerCallback();
        return editor.createComponentSnapshot (editor.getLocalBounds(), true);
    };
    // Only the header left of the selectors, where the readout lives.
    const auto headerDiffers = [] (const juce::Image& a, const juce::Image& b)
    {
        for (int y = 14; y < 60; ++y)
            for (int x = 200; x < 570; ++x)
                if (a.getPixelAt (x, y) != b.getPixelAt (x, y))
                    return true;
        return false;
    };
    auto* cutoff = findSlider (editor, "CUTOFF");
    check (cutoff != nullptr, "cutoff dial not found");
    if (cutoff == nullptr)
        return {};

    const auto idle = snapshot();
    const auto now = juce::Time::getCurrentTime();
    editor.mouseEnter ({ juce::Desktop::getInstance().getMainMouseSource(), {}, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                         cutoff, cutoff, now, {}, now, 0, false });
    cutoff->onDragStart();
    const auto hovered = snapshot();
    check (headerDiffers (idle, hovered), "readout ignores the hovered control");
    processor.apvts.getParameter (ParamIDs::cutoff)->setValueNotifyingHost (0.1f);
    const auto automated = snapshot();
    check (headerDiffers (hovered, automated), "readout ignores automation");
    cutoff->onDragEnd();

    auto* resonance = findSlider (editor, "RESO");
    check (resonance != nullptr, "resonance dial not found");
    if (resonance != nullptr)
    {
        resonance->onDragStart();
        check (headerDiffers (automated, editor.createComponentSnapshot (editor.getLocalBounds(), true)),
               "dragging without hovering waits for the timer");
        resonance->onDragEnd();
    }
    return automated;
}
}

// An optional path argument saves the active-state render for review.
int main (int argc, char** argv)
{
    checkText (ParamIDs::osc1Level, 0.5, "50 %");
    checkText (ParamIDs::osc2Coarse, 7.0, "+7 st");
    checkText (ParamIDs::osc2Coarse, -12.0, "-12 st");
    checkText (ParamIDs::osc1Fine, -0.01, "0.0 ct");
    checkText (ParamIDs::osc1Phase, 0.25, juce::String ("90") + juce::String::charToString (0x00b0));
    checkText (ParamIDs::osc1Pan, 0.0, "C");
    checkText (ParamIDs::osc1Pan, -0.5, "L50");
    checkText (ParamIDs::cutoff, 440.0, "440 Hz");
    checkText (ParamIDs::cutoff, 999.7, "1.00 kHz");
    checkText (ParamIDs::cutoff, 12000.0, "12.00 kHz");
    checkText (ParamIDs::attack, 0.01, "10.0 ms");
    checkText (ParamIDs::attack, 0.0999, "99.9 ms");
    checkText (ParamIDs::attack, 0.09996, "100 ms");
    checkText (ParamIDs::attack, 0.123456, "123 ms");
    checkText (ParamIDs::release, 0.4, "400 ms");
    checkText (ParamIDs::release, 0.9996, "1.00 s");
    checkText (ParamIDs::unisonPhase, 1.0, "100 %");
    checkText (ParamIDs::unisonVoices, 8.0, "x8");
    checkText (ParamIDs::filterEnvAmount, -0.25, "-25 %");
    checkText (ParamIDs::modAmount (0), 1.0, "+100 %");
    checkText ("osc", 0.5, "50 %");
    checkMeterDecay();

    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    EonMiniEEFProcessor processor;
    EonMiniEEFEditor editor (processor);
    checkLayout (editor, 1200, 800);
    checkLayout (editor, 1320, 860);
    checkLayout (editor, 1600, 1000);
    // A host may ignore the resize limits; the editor has to grow back.
    checkLayout (editor, 800, 600);

    editor.setSize (1320, 860);
    const auto active = checkReadout (editor, processor);
    if (argc > 1 && active.isValid())
    {
        juce::FileOutputStream stream { juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) };
        check (stream.openedOk() && stream.setPosition (0) && stream.truncate().wasOk()
                   && juce::PNGImageFormat().writeImageToStream (active, stream), "active-state render not written");
    }

    std::cout << (failures == 0 ? "PASS" : "FAIL") << " editor contract\n";
    return failures == 0 ? 0 : 1;
}
