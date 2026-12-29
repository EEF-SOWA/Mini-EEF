// Editor checks that need no host: nothing clips, overlaps or falls below the
// minimum hit size at any supported window size, and values read with units.
#include "../Source/PluginEditor.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <vector>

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

void checkInside (const juce::Rectangle<int>& inner, const juce::Rectangle<int>& outer, const juce::String& what)
{
    check (! inner.isEmpty(), what + " is empty");
    check (outer.contains (inner), what + " " + inner.toString() + " leaves " + outer.toString());
}

void checkBay (const eon::layout::Bay& bay, const juce::Rectangle<int>& parent,
               const juce::String& name, bool hasHeader)
{
    checkInside (bay.area, parent, name + ".area");
    if (hasHeader)
    {
        checkInside (bay.header, bay.area, name + ".header");
        check (! bay.header.isEmpty(), name + ".header is empty");
    }
    checkInside (bay.content, bay.area, name + ".content");
}

void checkGeometry (const eon::layout::Editor& layout, int width, int height)
{
    const auto bounds = juce::Rectangle<int> (0, 0, width, height);
    check (layout.header == juce::Rectangle<int> (0, 0, width, 64), "header geometry drifted");
    check (layout.brand == juce::Rectangle<int> (16, 8, 196, 48), "brand geometry drifted");
    check (layout.spine == juce::Rectangle<int> (16, 64, width - 32, 24), "spine geometry drifted");
    check (layout.meter == juce::Rectangle<int> (width - 196, 8, 180, 48), "meter geometry drifted");
    check (layout.qualityCombo == juce::Rectangle<int> (width - 756, 24, 128, 36), "quality combo geometry drifted");
    check (layout.patchCombo == juce::Rectangle<int> (width - 612, 24, 176, 36), "patch combo geometry drifted");
    check (layout.actionButtons[0] == juce::Rectangle<int> (width - 420, 24, 64, 36), "INIT geometry drifted");
    check (layout.actionButtons[1] == juce::Rectangle<int> (width - 348, 24, 64, 36), "SAVE geometry drifted");
    check (layout.actionButtons[2] == juce::Rectangle<int> (width - 276, 24, 64, 36), "LOAD geometry drifted");

    checkInside (layout.header, bounds, "header");
    checkInside (layout.brand, layout.header, "brand");
    checkInside (layout.readout, layout.header, "readout");
    checkInside (layout.quality, layout.header, "quality label");
    checkInside (layout.qualityCombo, layout.header, "quality combo");
    checkInside (layout.patch, layout.header, "patch label");
    checkInside (layout.patchCombo, layout.header, "patch combo");
    checkInside (layout.actions, layout.header, "actions label");
    for (size_t i = 0; i < layout.actionButtons.size(); ++i)
        checkInside (layout.actionButtons[i], layout.header, "action button " + juce::String ((int) i));
    checkInside (layout.spine, bounds, "spine");
    checkInside (layout.body, bounds, "body");
    checkInside (layout.meter, layout.header, "meter");

    checkBay (layout.heroBay, layout.body, "heroBay", true);
    checkInside (layout.osc1RowTop, layout.heroBay.content, "osc1RowTop");
    checkInside (layout.osc1RowBottom, layout.heroBay.content, "osc1RowBottom");
    checkInside (layout.osc1Wave, layout.osc1RowTop, "osc1Wave");
    check (! layout.osc1RowTop.intersects (layout.osc1RowBottom), "hero rows overlap");

    checkBay (layout.stackBay, layout.body, "stackBay", false);
    for (size_t i = 0; i < layout.lanes.size(); ++i)
    {
        const auto& lane = layout.lanes[i];
        const auto prefix = "lane " + juce::String ((int) i + 1);
        checkInside (lane.area, layout.stackBay.content, prefix + ".area");
        checkInside (lane.block, lane.area, prefix + ".block");
        checkInside (lane.wave, lane.block, prefix + ".wave");
        checkInside (lane.dialRow, lane.area, prefix + ".dialRow");
        if (i + 1 < layout.lanes.size())
            check (! lane.area.intersects (layout.lanes[i + 1].area), prefix + " overlaps next lane");
    }

    checkBay (layout.stripBay, layout.body, "stripBay", true);
    checkInside (layout.voiceMode, layout.stripBay.content, "voiceMode");
    checkInside (layout.stripRow, layout.stripBay.content, "stripRow");

    checkBay (layout.envelopeBay, layout.body, "envelopeBay", true);
    for (size_t i = 0; i < layout.envelopeRows.size(); ++i)
        checkInside (layout.envelopeRows[i], layout.envelopeBay.content,
                     "envelopeRows[" + juce::String ((int) i) + "]");
    check (! layout.envelopeRows[0].intersects (layout.envelopeRows[1]), "envelope rows overlap");

    checkBay (layout.filterBay, layout.body, "filterBay", true);
    checkInside (layout.filterMode, layout.filterBay.content, "filterMode");
    checkInside (layout.driveCurve, layout.filterBay.content, "driveCurve");
    for (size_t i = 0; i < layout.filterRows.size(); ++i)
        checkInside (layout.filterRows[i], layout.filterBay.content,
                     "filterRows[" + juce::String ((int) i) + "]");
    check (! layout.filterRows[0].intersects (layout.filterRows[1]), "filter rows overlap");

    checkBay (layout.modBay, layout.body, "modBay", true);
    checkInside (layout.lfoShape, layout.modBay.content, "lfoShape");
    checkInside (layout.modMatrix, layout.modBay.content, "modMatrix");
    for (size_t i = 0; i < layout.modRows.size(); ++i)
        checkInside (layout.modRows[i], layout.modBay.content,
                     "modRows[" + juce::String ((int) i) + "]");
    check (! layout.modRows[0].intersects (layout.modRows[1]), "mod rows overlap");

    checkBay (layout.fxBay, layout.body, "fxBay", true);
    checkInside (layout.fxRow, layout.fxBay.content, "fxRow");
    check (layout.fxBay.area.getBottom() == height - 16, "bottom margin drifted");
}

void checkLayout (EonMiniEEFEditor& editor, int width, int height)
{
    editor.setSize (width, height);
    const auto size = juce::String (editor.getWidth()) + "x" + juce::String (editor.getHeight()) + " ";
    check (editor.getWidth() == width && editor.getHeight() == height,
           "editor size " + juce::String (editor.getWidth()) + "x" + juce::String (editor.getHeight())
               + " does not match requested " + juce::String (width) + "x" + juce::String (height));

    const auto layout = eon::layout::makeEditorLayout (editor.getLocalBounds());
    checkGeometry (layout, editor.getWidth(), editor.getHeight());

    std::vector<juce::Component*> controls;
    int nonControlChildren = 0;
    int tooltipCount = 0;
    int resizeCornerCount = 0;
    for (auto* child : editor.getChildren())
    {
        if (dynamic_cast<juce::Slider*> (child) != nullptr
            || dynamic_cast<juce::ComboBox*> (child) != nullptr
            || dynamic_cast<juce::Button*> (child) != nullptr)
            controls.push_back (child);
        else
        {
            ++nonControlChildren;
            if (dynamic_cast<juce::TooltipWindow*> (child) != nullptr)
                ++tooltipCount;
            else if (dynamic_cast<juce::ResizableCornerComponent*> (child) != nullptr)
                ++resizeCornerCount;
            else
                check (false, size + "unexpected non-control child " + child->getName());
        }
    }
    check (controls.size() == 80, size + "control count " + juce::String ((int) controls.size()));
    check (tooltipCount <= 1, size + "more than one TooltipWindow child");
    check (tooltipCount == 1, size + "missing TooltipWindow child");
    // setResizable(true, true) makes JUCE add its own resize corner child.
    check (resizeCornerCount <= 1, size + "more than one ResizableCornerComponent child");
    check (nonControlChildren == tooltipCount + resizeCornerCount,
           size + "unexpected non-control children");

    std::array<int, 4> gradeCounts {};
    std::vector<int> focusOrders;
    for (size_t i = 0; i < controls.size(); ++i)
    {
        const auto& control = *controls[i];
        const auto name = size + control.getTitle() + "/" + control.getName() + " " + control.getBounds().toString();
        check (editor.getLocalBounds().contains (control.getBounds()), name + " leaves the editor");
        check (control.getWidth() >= 32 && control.getHeight() >= 32, name + " hit area below 32 px");
        check (control.getWantsKeyboardFocus(), name + " is not keyboard focusable");
        if (auto* tooltipClient = dynamic_cast<juce::SettableTooltipClient*> (const_cast<juce::Component*> (&control)))
        {
            const auto tooltip = tooltipClient->getTooltip();
            check (tooltip.isNotEmpty(), name + " has no tooltip");
            bool ascii = true;
            for (int index = 0; index < tooltip.length(); ++index)
                if (tooltip[index] > 127)
                {
                    ascii = false;
                    break;
                }
            check (ascii, name + " tooltip contains non-ASCII characters: '" + tooltip + "'");
        }
        else
            check (false, name + " is not a tooltip client");
        const int focusOrder = control.getExplicitFocusOrder();
        check (focusOrder > 0, name + " has no explicit focus order");
        focusOrders.push_back (focusOrder);
        for (size_t j = i + 1; j < controls.size(); ++j)
            check (! control.getBounds().intersects (controls[j]->getBounds()),
                   name + " overlaps " + controls[j]->getName() + " " + controls[j]->getBounds().toString());

        if (const auto* slider = dynamic_cast<const juce::Slider*> (&control))
        {
            const int grade = (int) slider->getProperties().getWithDefault ("eon.dialGrade", -1);
            check (grade >= 0 && grade <= 3, name + " has invalid dial grade " + juce::String (grade));
            if (grade >= 0 && grade <= 3)
            {
                ++gradeCounts[(size_t) grade];
                const auto dial = static_cast<eon::style::DialGrade> (grade);
                const auto font = eon::style::captionFont (dial);
                check (font.getHeight() >= 10.5f, name + " caption font height "
                                                      + juce::String (font.getHeight(), 2) + " below 10.5 px");
                check (eon::style::dialSpec (dial).caption.size >= 10.5f,
                       name + " caption token below 10.5 px");
                const float available = (float) slider->getWidth() - 4.0f;
                const auto fits = [&] (const juce::String& text)
                {
                    const float textWidth = juce::GlyphArrangement::getStringWidth (font, text);
                    check (textWidth <= available,
                           name + " text '" + text + "' width " + juce::String (textWidth, 2)
                               + " exceeds available " + juce::String (available, 2));
                };
                fits (slider->getName());
                auto& mutableSlider = const_cast<juce::Slider&> (*slider);
                for (const double value : { slider->getMinimum(), slider->getMaximum() })
                    fits (mutableSlider.getTextFromValue (value));
                check ((float) slider->getWidth() >= eon::style::dialDiameter (dial)
                           && slider->getHeight() >= eon::style::dialRowHeight (dial),
                       name + " is smaller than its dial grade");
            }
        }
    }

    std::sort (focusOrders.begin(), focusOrders.end());
    for (size_t i = 0; i < focusOrders.size(); ++i)
        check (focusOrders[i] >= 1 && (i == 0 || focusOrders[i] != focusOrders[i - 1]),
               size + "focus order repeats " + juce::String (focusOrders[i]));
    check (gradeCounts[0] == 3, size + "hero count " + juce::String (gradeCounts[0]) + ", expected 3");
    check (gradeCounts[1] == 3, size + "primary count " + juce::String (gradeCounts[1]) + ", expected 3");
    check (gradeCounts[2] == 43, size + "standard count " + juce::String (gradeCounts[2]) + ", expected 43");
    check (gradeCounts[3] == 18, size + "compact count " + juce::String (gradeCounts[3]) + ", expected 18");
}

// Silence, the analogue floor, peak hold and clip latch semantics.
void checkMeterDecay()
{
    PeakMeter meter;
    check (meter.advance (1.0f) && meter.litSegments() == 12 && meter.heldSegment() == 11, "full scale lights every lamp");
    check (meter.clipLatched, "full scale does not latch clip");
    for (int tick = 0; tick < PeakMeter::holdLength; ++tick)
        meter.advance (0.0f);
    check (meter.heldSegment() == 11, "peak is not held for its hold time");
    for (int tick = 0; tick < 10; ++tick)
        meter.advance (4.0e-4f);
    check (meter.litSegments() == 0 && meter.heldSegment() == -1, "meter stays lit after silence");
    for (int tick = 0; tick < 100; ++tick)
        check (! meter.advance (4.0e-4f), "silent meter asks for a repaint");
    check (meter.holdTicks == 0, "hold counter runs past zero");
    check (meter.clipLatched, "clip latch clears without user action");

    PeakMeter latched;
    check (latched.advance (0.998f), "sub-threshold input should update lamps");
    check (! latched.clipLatched, "clip latches below 0.999");
    latched.advance (0.999f);
    check (latched.clipLatched, "clip does not latch at 0.999");
    check (latched.clearClip(), "clearClip does not report clearing a latched clip");
    check (! latched.clipLatched, "clearClip leaves clip latched");
    check (! latched.clearClip(), "clearClip reports a change when unlatched");

    // Lit set and held segment are unchanged here; only the latch changes.
    PeakMeter latchRepaint;
    check (latchRepaint.advance (1.2f), "post-limiter peak should light the meter");
    check (latchRepaint.clipLatched, "post-limiter peak does not latch clip");
    check (latchRepaint.clearClip(), "clearClip should report clearing after over-range peak");
    check (latchRepaint.advance (0.999f), "clip latch change must request a repaint");
    check (latchRepaint.clipLatched, "0.999 threshold did not re-latch");

    PeakMeter threshold;
    threshold.advance (0.999f);
    check (threshold.clipLatched, "exact 0.999 input does not latch");
    threshold.clearClip();
    threshold.advance (0.9989f);
    check (! threshold.clipLatched, "input just below 0.999 latches");
}

juce::Slider* findSlider (juce::Component& editor, const juce::String& title)
{
    for (auto* child : editor.getChildren())
        if (auto* slider = dynamic_cast<juce::Slider*> (child); slider != nullptr && slider->getTitle() == title)
            return slider;
    return nullptr;
}

juce::ComboBox* findComboBox (juce::Component& editor, const juce::String& title)
{
    for (auto* child : editor.getChildren())
        if (auto* combo = dynamic_cast<juce::ComboBox*> (child); combo != nullptr && combo->getTitle() == title)
            return combo;
    return nullptr;
}

juce::TextButton* findButton (juce::Component& editor, const juce::String& text)
{
    for (auto* child : editor.getChildren())
        if (auto* button = dynamic_cast<juce::TextButton*> (child); button != nullptr && button->getButtonText() == text)
            return button;
    return nullptr;
}

void flipParameter (EonMiniEEFProcessor& processor, const char* id)
{
    auto* parameter = processor.apvts.getParameter (id);
    parameter->setValueNotifyingHost (parameter->getValue() > 0.5f ? 0.2f : 0.8f);
}

// Hovering a control and then automating it must both reach the live readout.
juce::Image checkReadout (EonMiniEEFEditor& editor, EonMiniEEFProcessor& processor)
{
    const auto snapshot = [&editor]
    {
        editor.timerCallback();
        return editor.createComponentSnapshot (editor.getLocalBounds(), true);
    };
    const auto readout = eon::layout::makeEditorLayout (editor.getLocalBounds()).readout;
    check (! readout.isEmpty(), "readout region is empty");
    const auto headerDiffers = [readout] (const juce::Image& a, const juce::Image& b)
    {
        for (int y = readout.getY(); y < readout.getBottom(); ++y)
            for (int x = readout.getX(); x < readout.getRight(); ++x)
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
    const auto hovered = snapshot();
    check (headerDiffers (idle, hovered), "readout ignores the hovered control");
    cutoff->onDragStart();
    const auto dragging = snapshot();
    processor.apvts.getParameter (ParamIDs::cutoff)->setValueNotifyingHost (0.1f);
    const auto automated = snapshot();
    check (headerDiffers (dragging, automated), "readout ignores automation");
    check (! (bool) cutoff->getProperties().getWithDefault ("eon.automationPulse", false),
           "dragging dial also raised an automation pulse");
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

void checkStatePulses (EonMiniEEFEditor& editor, EonMiniEEFProcessor& processor)
{
    auto* noise = findSlider (editor, "NOISE");
    auto* attack = findSlider (editor, "ATTACK");
    auto* decay = findSlider (editor, "DECAY");
    auto* patch = findComboBox (editor, "PATCH");
    check (noise != nullptr && attack != nullptr && decay != nullptr && patch != nullptr,
           "state-pulse controls not found");
    if (noise == nullptr || attack == nullptr || decay == nullptr || patch == nullptr)
        return;

    editor.timerCallback();
    flipParameter (processor, ParamIDs::noiseMix);
    editor.timerCallback();
    check ((bool) noise->getProperties().getWithDefault ("eon.automationPulse", false),
           "single parameter change did not start automation pulse");
    check ((int) noise->getProperties().getWithDefault ("eon.automationTicks", 0) == 3,
           "automation pulse is not three timer ticks");
    for (int tick = 0; tick < 3; ++tick)
        editor.timerCallback();
    check (! (bool) noise->getProperties().getWithDefault ("eon.automationPulse", false),
           "automation pulse did not expire after three ticks");

    flipParameter (processor, ParamIDs::attack);
    flipParameter (processor, ParamIDs::decay);
    editor.timerCallback();
    check (! (bool) attack->getProperties().getWithDefault ("eon.automationPulse", false)
               && ! (bool) decay->getProperties().getWithDefault ("eon.automationPulse", false),
           "multi-slider change raised per-control automation pulses");
    check ((bool) patch->getProperties().getWithDefault ("eon.presetPulse", false),
           "multi-slider change did not start preset pulse");
    for (int tick = 0; tick < 3; ++tick)
        editor.timerCallback();
    check (! (bool) patch->getProperties().getWithDefault ("eon.presetPulse", false),
           "preset pulse did not expire after three ticks");
}

struct ParameterGestureRecorder final : public juce::AudioProcessorParameter::Listener
{
    std::vector<int> events;
    void parameterValueChanged (int, float) override { events.push_back (1); }
    void parameterGestureChanged (int, bool gestureIsStarting) override
    {
        events.push_back (gestureIsStarting ? 0 : 2);
    }
};

void checkKeyboardGesture (EonMiniEEFEditor& editor, EonMiniEEFProcessor& processor)
{
    auto* noise = findSlider (editor, "NOISE");
    auto* parameter = processor.apvts.getParameter (ParamIDs::noiseMix);
    check (noise != nullptr && parameter != nullptr, "keyboard gesture controls not found");
    if (noise == nullptr || parameter == nullptr)
        return;

    for (int tick = 0; tick < 4; ++tick)
        editor.timerCallback();

    ParameterGestureRecorder recorder;
    parameter->addListener (&recorder);
    const double beforeSlider = noise->getValue();
    const float beforeParameter = parameter->getValue();
    const double midpoint = 0.5 * (noise->getMinimum() + noise->getMaximum());
    const juce::KeyPress key (noise->getValue() < midpoint ? juce::KeyPress::rightKey
                                                           : juce::KeyPress::leftKey);
    juce::KeyListener* listener = &editor;
    const bool handled = listener->keyPressed (key, noise);
    parameter->removeListener (&recorder);

    check (handled, "keyboard arrow key was not handled by a dial");
    check (std::abs (noise->getValue() - beforeSlider) > 1.0e-9,
           "keyboard arrow key did not change the slider value");
    check (std::abs (parameter->getValue() - beforeParameter) > 1.0e-6f,
           "keyboard arrow key did not change the parameter value");

    const auto begin = std::find (recorder.events.begin(), recorder.events.end(), 0);
    const auto end = std::find (recorder.events.begin(), recorder.events.end(), 2);
    check (begin != recorder.events.end(), "keyboard edit did not begin a parameter gesture");
    check (end != recorder.events.end(), "keyboard edit did not end a parameter gesture");
    check (begin != recorder.events.end() && end != recorder.events.end() && begin < end,
           "keyboard parameter gesture begin/end are out of order");
    if (begin != recorder.events.end() && end != recorder.events.end() && begin < end)
    {
        check (std::find (begin, end, 1) != end,
               "keyboard parameter value did not change between gesture begin and end");
        check (std::find (recorder.events.begin(), begin, 1) == begin,
               "keyboard parameter value changed before gesture begin");
        check (std::find (end, recorder.events.end(), 1) == recorder.events.end(),
               "keyboard parameter value changed after gesture end");
    }
    check (std::count (recorder.events.begin(), recorder.events.end(), 0) == 1
               && std::count (recorder.events.begin(), recorder.events.end(), 2) == 1,
           "keyboard edit emitted unbalanced parameter gestures");

    editor.timerCallback();
    check (! (bool) noise->getProperties().getWithDefault ("eon.automationPulse", false),
           "keyboard gesture leaked into an automation pulse");
}

void checkFalsePulses (EonMiniEEFEditor& editor, EonMiniEEFProcessor& processor)
{
    auto* noise = findSlider (editor, "NOISE");
    auto* attack = findSlider (editor, "ATTACK");
    auto* patch = findComboBox (editor, "PATCH");
    auto* init = findButton (editor, "INIT");
    check (noise != nullptr && attack != nullptr && patch != nullptr && init != nullptr,
           "false-pulse controls not found");
    if (noise == nullptr || attack == nullptr || patch == nullptr || init == nullptr)
        return;

    const auto settle = [&editor]
    {
        for (int tick = 0; tick < 4; ++tick)
            editor.timerCallback();
    };
    const auto toggledValue = [] (juce::Slider& slider)
    {
        const double span = slider.getMaximum() - slider.getMinimum();
        return slider.getValue() > slider.getMinimum() + span * 0.5
                   ? slider.getMinimum() + span * 0.25
                   : slider.getMinimum() + span * 0.75;
    };

    // (i) A completed gesture between timer ticks must not become an automation pulse.
    settle();
    {
        const double before = noise->getValue();
        const double target = toggledValue (*noise);
        check (std::abs (target - before) > 1.0e-9, "gesture test target did not differ");
        {
            juce::Slider::ScopedDragNotification drag (*noise);
            noise->setValue (target, juce::sendNotificationSync);
        }
        check (std::abs (noise->getValue() - before) > 1.0e-9, "completed gesture did not change NOISE");
        check (! (bool) patch->getProperties().getWithDefault ("eon.presetPulse", false),
               "completed gesture started a preset pulse");
        editor.timerCallback();
        check (! (bool) noise->getProperties().getWithDefault ("eon.automationPulse", false),
               "completed gesture leaked into an automation pulse");
    }

    // (ii) A single NOISE change observed, then INIT reset: no per-dial automation pulse.
    settle();
    init->onClick();
    settle();
    check (! (bool) patch->getProperties().getWithDefault ("eon.presetPulse", false),
           "INIT pulse did not expire before reset test");
    flipParameter (processor, ParamIDs::noiseMix);
    editor.timerCallback();
    check ((bool) noise->getProperties().getWithDefault ("eon.automationPulse", false),
           "single NOISE change was not classified as automation before INIT test");
    init->onClick();
    editor.timerCallback();
    check (! (bool) noise->getProperties().getWithDefault ("eon.automationPulse", false),
           "INIT reset produced a per-dial automation pulse");
    check ((bool) patch->getProperties().getWithDefault ("eon.presetPulse", false),
           "INIT reset did not keep the preset pulse active");
    settle();
    check (! (bool) patch->getProperties().getWithDefault ("eon.presetPulse", false),
           "INIT pulse did not expire after reset");

    // (iii) Active drag plus one autonomous change: automated dial pulses, no preset pulse.
    settle();
    const double attackBefore = attack->getValue();
    const double noiseTarget = toggledValue (*noise);
    {
        juce::Slider::ScopedDragNotification drag (*noise);
        noise->setValue (noiseTarget, juce::sendNotificationSync);
        flipParameter (processor, ParamIDs::attack);
        editor.timerCallback();
        check (! (bool) patch->getProperties().getWithDefault ("eon.presetPulse", false),
               "active drag plus automated dial triggered a preset pulse");
        check ((bool) attack->getProperties().getWithDefault ("eon.automationPulse", false),
               "automated dial did not pulse while another dial was dragged");
        check (! (bool) noise->getProperties().getWithDefault ("eon.automationPulse", false),
               "actively dragged dial received an automation pulse");
    }
    check (std::abs (attack->getValue() - attackBefore) > 1.0e-9, "automated dial did not change");
    settle();
}

void checkFocusRingClipping()
{
    const EonLookAndFeel look;
    const auto paint = [] (int width, int height, auto&& draw)
    {
        juce::Image image (juce::Image::ARGB, width, height, true);
        juce::Graphics g (image);
        draw (g);
        return image;
    };
    const auto differingPixels = [] (const juce::Image& a, const juce::Image& b)
    {
        int count = 0;
        for (int y = 0; y < a.getHeight(); ++y)
            for (int x = 0; x < a.getWidth(); ++x)
                if (a.getPixelAt (x, y) != b.getPixelAt (x, y))
                    ++count;
        return count;
    };
    const auto accentPixelsInRows = [] (const juce::Image& image, int firstRow, int lastRow)
    {
        int count = 0;
        for (int y = firstRow; y < lastRow; ++y)
            for (int x = 0; x < image.getWidth(); ++x)
                if (image.getPixelAt (x, y) == eon::style::accent)
                    ++count;
        return count;
    };

    const auto checkControl = [&] (const juce::String& name, int width, int height, auto&& normal, auto&& focused)
    {
        const auto normalImage = paint (width, height, normal);
        const auto focusedImage = paint (width, height, focused);
        check (differingPixels (normalImage, focusedImage) > 0,
               name + " focus state does not paint inside its component bounds");
        check (accentPixelsInRows (normalImage, 0, 6) == 0, name + " normal state paints accent in the focus band");
        check (accentPixelsInRows (focusedImage, 0, 6) > 0,
               name + " focus ring is clipped outside the component bounds");
    };

    const auto keyBounds = juce::Rectangle<float> (0.0f, 0.0f, 64.0f, 36.0f);
    checkControl ("key", 64, 36,
                  [&] (juce::Graphics& g) { look.drawKey (g, keyBounds, "INIT", EonLookAndFeel::State::normal); },
                  [&] (juce::Graphics& g) { look.drawKey (g, keyBounds, "INIT", EonLookAndFeel::State::focus); });

    const auto fieldBounds = juce::Rectangle<float> (0.0f, 0.0f, 128.0f, 36.0f);
    checkControl ("field", 128, 36,
                  [&] (juce::Graphics& g) { look.drawField (g, fieldBounds, "Analog", EonLookAndFeel::State::normal); },
                  [&] (juce::Graphics& g) { look.drawField (g, fieldBounds, "Analog", EonLookAndFeel::State::focus); });

    const auto dialBounds = juce::Rectangle<float> (0.0f, 0.0f, 72.0f, 72.0f);
    checkControl ("dial", 72, 72,
                  [&] (juce::Graphics& g)
                  {
                      look.drawDial (g, dialBounds, eon::style::DialGrade::standard,
                                     EonLookAndFeel::State::normal, "CUTOFF", 0.5f);
                  },
                  [&] (juce::Graphics& g)
                  {
                      look.drawDial (g, dialBounds, eon::style::DialGrade::standard,
                                     EonLookAndFeel::State::focus, "CUTOFF", 0.5f);
                  });

    const auto focusedField = paint (128, 36, [&] (juce::Graphics& g)
    {
        look.drawField (g, fieldBounds, "Analog", EonLookAndFeel::State::focus, false);
    });
    const auto pulseField = paint (128, 36, [&] (juce::Graphics& g)
    {
        look.drawField (g, fieldBounds, "Analog", EonLookAndFeel::State::focus, true);
    });
    check (accentPixelsInRows (focusedField, 0, 2) == 0, "focused field paints accent before the pulse state");
    check (accentPixelsInRows (pulseField, 0, 2) > 0,
           "preset pulse border is hidden when the field is focused");
    check (accentPixelsInRows (pulseField, 2, 6) > 0, "focused field lost its focus ring during the preset pulse");

    const auto hoverField = paint (128, 36, [&] (juce::Graphics& g)
    {
        look.drawField (g, fieldBounds, "Analog", EonLookAndFeel::State::hover, false);
    });
    const auto hoverPulseField = paint (128, 36, [&] (juce::Graphics& g)
    {
        look.drawField (g, fieldBounds, "Analog", EonLookAndFeel::State::hover, true);
    });
    check (differingPixels (hoverField, hoverPulseField) > 0,
           "preset pulse is visually identical to hover");
    check (accentPixelsInRows (hoverPulseField, 0, 4) > accentPixelsInRows (hoverField, 0, 4),
           "preset pulse border is not stronger than the hover border");
}

void checkMeterClipHoldPainting()
{
    PeakMeter meter;
    meter.advance (0.95f);
    meter.advance (0.0f);
    check (meter.heldSegment() == 11, "0.95 -> 0.0 hold did not stay on segment 11");
    check (! meter.clipLatched, "0.95 -> 0.0 unexpectedly latched clip");
    check (meter.litSegments() < 12, "0.95 -> 0.0 did not drop the lit level below full scale");

    const EonLookAndFeel look;
    juce::Image image (juce::Image::ARGB, 200, 14, true);
    juce::Graphics g (image);
    look.drawMeterChannel (g, { 0.0f, 0.0f, 200.0f, 14.0f }, "L",
                           meter.litSegments(), meter.heldSegment(), meter.clipLatched);
    check (image.getPixelAt (192, 7) == eon::style::clip,
           "held clip-zone segment is not lit clip-red");
    check (image.getPixelAt (192, 7) != eon::style::accent,
           "held clip-zone segment turned accent instead of clip-red");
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
    checkFocusRingClipping();
    checkMeterClipHoldPainting();
    EonMiniEEFProcessor processor;
    EonMiniEEFEditor editor (processor);
    checkLayout (editor, 1200, 800);
    checkLayout (editor, 1320, 860);
    checkLayout (editor, 1600, 1000);
    checkLayout (editor, 1435, 923);

    // A host may ignore the resize limits; the editor has to grow back.
    editor.setSize (800, 600);
    check (editor.getWidth() == 1200 && editor.getHeight() == 800,
           "editor did not clamp 800x600 to 1200x800, got "
               + juce::String (editor.getWidth()) + "x" + juce::String (editor.getHeight()));
    checkLayout (editor, 1200, 800);

    editor.setSize (1320, 860);
    const auto active = checkReadout (editor, processor);
    if (argc > 1 && active.isValid())
    {
        juce::FileOutputStream stream { juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) };
        check (stream.openedOk() && stream.setPosition (0) && stream.truncate().wasOk()
                   && juce::PNGImageFormat().writeImageToStream (active, stream), "active-state render not written");
    }
    checkStatePulses (editor, processor);
    checkKeyboardGesture (editor, processor);
    checkFalsePulses (editor, processor);

    std::cout << (failures == 0 ? "PASS" : "FAIL") << " editor contract\n";
    return failures == 0 ? 0 : 1;
}
