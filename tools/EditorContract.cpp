// Editor checks that need no host: nothing clips, overlaps or falls below the
// minimum hit size at any supported window size, and values read with units.
#include "../Source/PluginEditor.h"
#include "../Source/FactoryPresets.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <set>
#include <vector>
#include <iomanip>
#if JUCE_MAC
#include <objc/message.h>
#include <objc/runtime.h>
#endif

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

bool isControl (const juce::Component* c)
{
    return dynamic_cast<const juce::Slider*> (c) != nullptr
           || dynamic_cast<const juce::ComboBox*> (c) != nullptr
           || dynamic_cast<const juce::Button*> (c) != nullptr;
}

void collectVisibleControls (juce::Component& root, std::vector<juce::Component*>& out)
{
    for (auto* child : root.getChildren ())
    {
        if (! child->isVisible ())
            continue;
        if (isControl (child))
            out.push_back (child);
        collectVisibleControls (*child, out);
    }
}

void collectAllControls (juce::Component& root, std::vector<juce::Component*>& out)
{
    for (auto* child : root.getChildren ())
    {
        if (isControl (child))
            out.push_back (child);
        collectAllControls (*child, out);
    }
}

void collectLeafComponents (juce::Component& root, std::vector<juce::Component*>& out)
{
    for (auto* child : root.getChildren ())
    {
        if (isControl (child))
            continue;
        if (child->getNumChildComponents () == 0)
            out.push_back (child);
        else
            collectLeafComponents (*child, out);
    }
}

juce::Slider* findSlider (juce::Component& root, const juce::String& title)
{
    std::vector<juce::Component*> all;
    collectAllControls (root, all);
    for (auto* c : all)
        if (auto* slider = dynamic_cast<juce::Slider*> (c); slider != nullptr && slider->getTitle () == title)
            return slider;
    return nullptr;
}

juce::ComboBox* findComboBox (juce::Component& root, const juce::String& title)
{
    std::vector<juce::Component*> all;
    collectAllControls (root, all);
    for (auto* c : all)
        if (auto* combo = dynamic_cast<juce::ComboBox*> (c); combo != nullptr && combo->getTitle () == title)
            return combo;
    return nullptr;
}

juce::TextButton* findButton (juce::Component& root, const juce::String& text)
{
    std::vector<juce::Component*> all;
    collectAllControls (root, all);
    for (auto* c : all)
        if (auto* button = dynamic_cast<juce::TextButton*> (c); button != nullptr && button->getButtonText () == text)
            return button;
    return nullptr;
}

void flipParameter (EonMiniEEFProcessor& processor, const char* id)
{
    auto* parameter = processor.apvts.getParameter (id);
    parameter->setValueNotifyingHost (parameter->getValue () > 0.5f ? 0.2f : 0.8f);
}

void setParameter (EonMiniEEFProcessor& processor, const char* id, float normalised)
{
    auto* parameter = processor.apvts.getParameter (id);
    parameter->setValueNotifyingHost (normalised);
}

void checkLayout (EonMiniEEFEditor& editor, int width, int height, int osc)
{
    editor.setSize (width, height);
    editor.selectOscillatorTab (osc);
    auto& modulation = editor.getModulationSectionComponent ();
    auto& oscillator = editor.getOscillatorSectionComponent ();
    const auto size = juce::String (editor.getWidth ()) + "x" + juce::String (editor.getHeight ())
                      + " osc " + juce::String (osc) + " ";
    check (editor.getWidth () == width && editor.getHeight () == height,
           "editor size " + juce::String (editor.getWidth ()) + "x" + juce::String (editor.getHeight ())
               + " does not match requested " + juce::String (width) + "x" + juce::String (height));

    // Controls available on this tab.
    std::vector<juce::Component*> controls;
    collectVisibleControls (editor, controls);
    check ((int) controls.size () == 74,
           size + "visible control count " + juce::String ((int) controls.size ()) + ", expected 74");

    // 95 unique controls across all tabs.
    std::vector<juce::Component*> allControls;
    collectAllControls (editor, allControls);
    check ((int) allControls.size () == 95,
           size + "unique control count " + juce::String ((int) allControls.size ()) + ", expected 95");

    // The FX bay keeps the outer 8 px bottom margin at every supported size.
    const auto* fx = editor.getChildComponent (5);
    check (fx != nullptr && fx->getBottom () == editor.getHeight () - (int) eon::style::space2,
           size + "FX bay bottom " + juce::String (fx != nullptr ? fx->getBottom () : -1)
               + " != height - space2 (" + juce::String (editor.getHeight () - (int) eon::style::space2) + ")");

    // Leaf components: only TooltipWindow and ResizableCornerComponent are allowed.
    std::vector<juce::Component*> leaves;
    collectLeafComponents (editor, leaves);
    int tooltipCount = 0;
    int resizeCornerCount = 0;
    for (auto* leaf : leaves)
    {
        if (dynamic_cast<juce::TooltipWindow*> (leaf) != nullptr)
            ++tooltipCount;
        else if (dynamic_cast<juce::ResizableCornerComponent*> (leaf) != nullptr)
            ++resizeCornerCount;
        else
            check (false, size + "unexpected leaf component " + leaf->getTitle () + "/" + leaf->getName ());
    }
    check (tooltipCount == 1, size + "missing or duplicate TooltipWindow");
    check (resizeCornerCount <= 1, size + "more than one ResizableCornerComponent");
    int hero = 0, standard = 0, utility = 0;
    for (auto* c : allControls)
        if (auto* slider = dynamic_cast<juce::Slider*> (c))
        {
            const int grade = (int) slider->getProperties ().getWithDefault ("eon.dialGrade", -1);
            if (grade == 0) ++hero;
            else if (grade == 1) ++standard;
            else if (grade == 2) ++utility;
        }
    check (hero == 1 && standard == 43 && utility == 24,
           size + "dial grade distribution hero/standard/utility = "
               + juce::String (hero) + "/" + juce::String (standard) + "/" + juce::String (utility)
               + ", expected 1/43/24");
    std::set<int> focusOrders;
    const auto editorBounds = editor.getLocalBounds ();
    for (size_t i = 0; i < controls.size (); ++i)
    {
        const auto* control = controls[i];
        auto bounds = control->getBounds ();
        for (auto* p = control->getParentComponent (); p != nullptr && p != &editor; p = p->getParentComponent ())
            bounds.translate (p->getX (), p->getY ());
        const auto name = size + control->getTitle () + "/" + control->getName () + " " + bounds.toString ();
        check (editorBounds.contains (bounds), name + " leaves the editor");
        if (auto* parent = control->getParentComponent ())
            check (parent->getLocalBounds ().contains (control->getBounds ()),
                   name + " leaves parent section " + parent->getLocalBounds ().toString ());
        if (control->getTitle () == "MOD AMOUNT 1")
        {
            const auto& cards = modulation.getSlotCardBounds ();
            const auto& indexes = modulation.getSlotIndexBounds ();
            const auto& arrows = modulation.getSlotArrowBounds ();
            for (int slot = 0; slot < 4; ++slot)
            {
                const auto s = (size_t) slot;
                const juce::Component* const slotControls[] { &modulation.getModSource (s), &modulation.getModDestination (s),
                                                              &modulation.getModAmount (s) };
                for (auto* slotControl : slotControls)
                    check (cards[s].contains (slotControl->getBounds ()) && modulation.getLocalBounds ().contains (cards[s]),
                           size + "mod slot " + juce::String (slot + 1) + "/" + slotControl->getTitle ()
                               + " leaves card " + cards[s].toString ());
                check (cards[s].contains (indexes[s]) && cards[s].contains (arrows[s])
                           && indexes[s].getRight () <= slotControls[0]->getX ()
                           && slotControls[0]->getRight () <= slotControls[1]->getX ()
                           && slotControls[1]->getRight () <= slotControls[2]->getX (),
                       size + "mod slot " + juce::String (slot + 1) + " controls do not sit left-to-right in "
                           + cards[s].toString ());
            }
        }
        if (control->getTitle () == "WAVE")
        {
            const auto display = oscillator.getWaveDisplayBounds ();
            const auto caption = oscillator.getWaveCaptionBounds ();
            check (oscillator.getLocalBounds ().contains (display)
                       && oscillator.getLocalBounds ().contains (control->getBounds ())
                       && ! display.intersects (caption)
                       && caption.getY () >= display.getBottom () + (int) eon::style::space1
                       && caption.getBottom () + (int) eon::style::labelGap <= control->getY (),
                   size + "wave display " + display.toString () + " does not sit above caption "
                       + caption.toString () + " and combo " + control->getBounds ().toString ());
        }
        check (bounds.getWidth () >= 32 && bounds.getHeight () >= 32, name + " hit area below 32 px");
        const bool isDisabledDivision = control->getTitle () == "DIV" && ! control->isEnabled ();
        if (isDisabledDivision)
            check (control->getExplicitFocusOrder () > 0, name + " disabled DIV lost its explicit focus order");
        else
            check (control->getWantsKeyboardFocus (), name + " is not keyboard focusable");
        if (auto* tooltipClient = dynamic_cast<juce::SettableTooltipClient*> (const_cast<juce::Component*> (control)))
        {
            const auto tooltip = tooltipClient->getTooltip ();
            check (tooltip.isNotEmpty (), name + " has no tooltip");

            bool ascii = true;
            for (int index = 0; index < tooltip.length (); ++index)
                if (tooltip[index] > 127) { ascii = false; break; }
            check (ascii, name + " tooltip contains non-ASCII characters: '" + tooltip + "'");
        }
        else
            check (false, name + " is not a tooltip client");
        const int focusOrder = control->getExplicitFocusOrder ();
        check (focusOrder > 0, name + " has no explicit focus order");
        if (focusOrder > 0)
            check (focusOrders.insert (focusOrder).second, name + " duplicate focus order");
        for (size_t j = i + 1; j < controls.size (); ++j)
        {
            auto otherBounds = controls[j]->getBounds ();
            for (auto* p = controls[j]->getParentComponent (); p != nullptr && p != &editor; p = p->getParentComponent ())
                otherBounds.translate (p->getX (), p->getY ());
            check (! bounds.intersects (otherBounds),
                   name + " overlaps " + controls[j]->getName () + " " + otherBounds.toString ());
        }
        const auto fits = [&] (const juce::Font& font, const juce::String& sample, float availableWidth
                                  = 0.0f)
        {
            const float sampleWidth = juce::GlyphArrangement::getStringWidth (font, sample);
            const float avail = availableWidth > 0.0f ? availableWidth : (float) bounds.getWidth ();
            check (sampleWidth <= avail - 4.0f,
                   name + " text '" + sample + "' width " + juce::String (sampleWidth, 2)
                       + " leaves less than 4 px margin in " + juce::String (avail, 2));
        };
        if (auto* slider = dynamic_cast<const juce::Slider*> (control))
        {
            const int grade = (int) slider->getProperties ().getWithDefault ("eon.dialGrade", -1);
            check (grade >= 0 && grade <= 2, name + " has invalid dial grade " + juce::String (grade));
            const auto dial = static_cast<eon::style::DialGrade> (std::clamp (grade, 0, 2));
            const auto font = eon::style::captionFont (dial);
            check (font.getHeight () >= 10.5f, name + " caption font height "
                                                  + juce::String (font.getHeight (), 2) + " below 10.5 px");
            fits (font, slider->getName ());
            auto& mutableSlider = const_cast<juce::Slider&> (*slider);
            for (const double value : { slider->getMinimum (), slider->getMaximum () })
                fits (font, mutableSlider.getTextFromValue (value));
            check ((float) slider->getWidth () >= eon::style::dialDiameter (dial)
                       && slider->getHeight () >= eon::style::dialRowHeight (dial),
                   name + " is smaller than its dial grade");
        }
        else if (auto* combo = dynamic_cast<const juce::ComboBox*> (control))
        {
            const auto font = eon::style::bodyFont ();
            const float textWidth = (float) bounds.getWidth () - (eon::style::space2 + eon::style::space6);
            fits (font, combo->getTitle (), (float) bounds.getWidth ());
            for (int index = 0; index < combo->getNumItems (); ++index)
                fits (font, combo->getItemText (index), textWidth);
        }
        else if (auto* button = dynamic_cast<const juce::TextButton*> (control))
        {
            const bool tab = (bool) button->getProperties ().getWithDefault ("eon.tab", false);
            const bool toggle = (bool) button->getProperties ().getWithDefault ("eon.toggle", false);
            const auto font = tab || toggle ? eon::style::compactCaptionFont () : eon::style::labelFont ();
            const float textWidth = tab ? (float) bounds.getWidth () - (eon::style::space2 * 2.0f + 5.0f)
                                        : toggle ? (float) bounds.getWidth () - (eon::style::space3 + eon::style::space1 + eon::style::space2)
                                                 : (float) bounds.getWidth () - eon::style::space1 * 2.0f;
            fits (font, button->getButtonText (), textWidth);
        }
    }
}

void checkMeterDecay()
{
    PeakMeter meter;
    check (meter.advance (1.0f) && meter.litSegments () == 12 && meter.heldSegment () == 11, "full scale lights every lamp");
    check (meter.clipLatched, "full scale does not latch clip");
    for (int tick = 0; tick < PeakMeter::holdLength; ++tick)
        meter.advance (0.0f);
    check (meter.heldSegment () == 11, "peak is not held for its hold time");
    for (int tick = 0; tick < 10; ++tick)
        meter.advance (4.0e-4f);
    check (meter.litSegments () == 0 && meter.heldSegment () == -1, "meter stays lit after silence");
    for (int tick = 0; tick < 100; ++tick)
        check (! meter.advance (4.0e-4f), "silent meter asks for a repaint");
    check (meter.holdTicks == 0, "hold counter runs past zero");
    check (meter.clipLatched, "clip latch clears without user action");
    PeakMeter latched;
    check (latched.advance (0.998f), "sub-threshold input should update lamps");
    check (! latched.clipLatched, "clip latches below 0.999");
    latched.advance (0.999f);
    check (latched.clipLatched, "clip does not latch at 0.999");
    check (latched.clearClip (), "clearClip does not report clearing a latched clip");
    check (! latched.clipLatched, "clearClip leaves clip latched");
    check (! latched.clearClip (), "clearClip reports a change when unlatched");
    PeakMeter latchRepaint;
    check (latchRepaint.advance (1.2f), "post-limiter peak should light the meter");
    check (latchRepaint.clipLatched, "post-limiter peak does not latch clip");
    check (latchRepaint.clearClip (), "clearClip should report clearing after over-range peak");
    check (latchRepaint.advance (0.999f), "clip latch change must request a repaint");
    check (latchRepaint.clipLatched, "0.999 threshold did not re-latch");
    PeakMeter threshold;
    threshold.advance (0.999f);
    check (threshold.clipLatched, "exact 0.999 input does not latch");
    threshold.clearClip ();
    threshold.advance (0.9989f);
    check (! threshold.clipLatched, "input just below 0.999 latches");
}

// Hovering a control and then automating it must both reach the live readout.
juce::Image checkReadout (EonMiniEEFEditor& editor, EonMiniEEFProcessor& processor)
{
    const auto snapshot = [&editor]
    {
        editor.timerCallback ();
        return editor.createComponentSnapshot (editor.getLocalBounds (), true);
    };
    const auto readout = editor.getReadoutBoundsInEditor ();
    check (! readout.isEmpty (), "readout region is empty");
    const auto readoutDiffers = [readout] (const juce::Image& a, const juce::Image& b)
    {
        for (int y = readout.getY (); y < readout.getBottom (); ++y)
            for (int x = readout.getX (); x < readout.getRight (); ++x)
                if (a.getPixelAt (x, y) != b.getPixelAt (x, y))
                    return true;
        return false;
    };
    auto* cutoff = findSlider (editor, "CUTOFF");
    check (cutoff != nullptr, "cutoff dial not found");
    if (cutoff == nullptr)
        return {};
    const auto idle = snapshot ();
    const auto now = juce::Time::getCurrentTime ();
    editor.mouseEnter ({ juce::Desktop::getInstance ().getMainMouseSource (), {}, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                         cutoff, cutoff, now, {}, now, 0, false });
    const auto hovered = snapshot ();
    check (readoutDiffers (idle, hovered), "readout ignores the hovered control");
    cutoff->onDragStart ();
    const auto dragging = snapshot ();
    processor.apvts.getParameter (ParamIDs::cutoff)->setValueNotifyingHost (0.1f);
    const auto automated = snapshot ();
    check (readoutDiffers (dragging, automated), "readout ignores automation");
    check (! (bool) cutoff->getProperties ().getWithDefault ("eon.automationPulse", false),
           "dragging dial also raised an automation pulse");
    cutoff->onDragEnd ();
    auto* resonance = findSlider (editor, "RESO");
    check (resonance != nullptr, "resonance dial not found");
    if (resonance != nullptr)
    {
        resonance->onDragStart ();
        check (readoutDiffers (automated, editor.createComponentSnapshot (editor.getLocalBounds (), true)),
               "dragging without hovering waits for the timer");
        resonance->onDragEnd ();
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
    editor.timerCallback ();
    flipParameter (processor, ParamIDs::noiseMix);
    editor.timerCallback ();
    check ((bool) noise->getProperties ().getWithDefault ("eon.automationPulse", false),
           "single parameter change did not start automation pulse");
    check ((int) noise->getProperties ().getWithDefault ("eon.automationTicks", 0) == 3,
           "automation pulse is not three timer ticks");
    for (int tick = 0; tick < 3; ++tick)
        editor.timerCallback ();
    check (! (bool) noise->getProperties ().getWithDefault ("eon.automationPulse", false),
           "automation pulse did not expire after three ticks");
    flipParameter (processor, ParamIDs::attack);
    flipParameter (processor, ParamIDs::decay);
    editor.timerCallback ();
    check (! (bool) attack->getProperties ().getWithDefault ("eon.automationPulse", false)
               && ! (bool) decay->getProperties ().getWithDefault ("eon.automationPulse", false),
           "multi-slider change raised per-control automation pulses");
    check ((bool) patch->getProperties ().getWithDefault ("eon.presetPulse", false),
           "multi-slider change did not start preset pulse");
    for (int tick = 0; tick < 3; ++tick)
        editor.timerCallback ();
    check (! (bool) patch->getProperties ().getWithDefault ("eon.presetPulse", false),
           "preset pulse did not expire after three ticks");
    auto* tab1 = findButton (editor, "OSC 1");
    auto* tab2 = findButton (editor, "OSC 2");
    check (tab1 != nullptr && tab2 != nullptr, "oscillator tab buttons not found");
    if (tab1 != nullptr && tab2 != nullptr)
    {
        editor.selectOscillatorTab (0);
        editor.timerCallback ();
        flipParameter (processor, ParamIDs::osc2Level);
        editor.timerCallback ();
        check ((bool) tab2->getProperties ().getWithDefault ("eon.tabAutoDot", false),
               "hidden OSC 2 automation did not light tabAutoDot");
        check (! (bool) tab1->getProperties ().getWithDefault ("eon.tabAutoDot", false),
               "active OSC 1 tab received hidden automation dot");
        for (int tick = 0; tick < 3; ++tick)
            editor.timerCallback ();
        check (! (bool) tab2->getProperties ().getWithDefault ("eon.tabAutoDot", false),
               "hidden OSC 2 automation dot did not clear after three ticks");
        flipParameter (processor, ParamIDs::osc2Level);
        editor.timerCallback ();
        check ((bool) tab2->getProperties ().getWithDefault ("eon.tabAutoDot", false),
               "second hidden OSC 2 automation did not light tabAutoDot");
        editor.selectOscillatorTab (1);
        editor.timerCallback ();
        check (! (bool) tab2->getProperties ().getWithDefault ("eon.tabAutoDot", false),
               "selecting OSC 2 did not clear its hidden automation dot");
        editor.selectOscillatorTab (0);
        for (int tick = 0; tick < 4; ++tick)
            editor.timerCallback ();
        check (! (bool) tab2->getProperties ().getWithDefault ("eon.tabAutoDot", false),
               "tab switch left a stale OSC 2 automation dot");
    }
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
        editor.timerCallback ();
    ParameterGestureRecorder recorder;
    parameter->addListener (&recorder);
    const double beforeSlider = noise->getValue ();
    const float beforeParameter = parameter->getValue ();
    const double midpoint = 0.5 * (noise->getMinimum () + noise->getMaximum ());
    const juce::KeyPress key (noise->getValue () < midpoint ? juce::KeyPress::rightKey
                                                            : juce::KeyPress::leftKey);
    juce::KeyListener* listener = &editor;
    const bool handled = listener->keyPressed (key, noise);
    parameter->removeListener (&recorder);
    check (handled, "keyboard arrow key was not handled by a dial");
    check (std::abs (noise->getValue () - beforeSlider) > 1.0e-9,
           "keyboard arrow key did not change the slider value");
    check (std::abs (parameter->getValue () - beforeParameter) > 1.0e-6f,
           "keyboard arrow key did not change the parameter value");
    const auto begin = std::find (recorder.events.begin (), recorder.events.end (), 0);
    const auto end = std::find (recorder.events.begin (), recorder.events.end (), 2);
    check (begin != recorder.events.end (), "keyboard edit did not begin a parameter gesture");
    check (end != recorder.events.end (), "keyboard edit did not end a parameter gesture");
    check (begin != recorder.events.end () && end != recorder.events.end () && begin < end,
           "keyboard parameter gesture begin/end are out of order");
    if (begin != recorder.events.end () && end != recorder.events.end () && begin < end)
    {
        check (std::find (begin, end, 1) != end,
               "keyboard parameter value did not change between gesture begin and end");
        check (std::find (recorder.events.begin (), begin, 1) == begin,
               "keyboard parameter value changed before gesture begin");
        check (std::find (end, recorder.events.end (), 1) == recorder.events.end (),
               "keyboard parameter value changed after gesture end");
    }
    check (std::count (recorder.events.begin (), recorder.events.end (), 0) == 1
               && std::count (recorder.events.begin (), recorder.events.end (), 2) == 1,
           "keyboard edit emitted unbalanced parameter gestures");
    editor.timerCallback ();
    check (! (bool) noise->getProperties ().getWithDefault ("eon.automationPulse", false),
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
    const auto settle = [&editor] () { for (int tick = 0; tick < 4; ++tick) editor.timerCallback (); };
    const auto toggledValue = [] (juce::Slider& slider)
    {
        const double span = slider.getMaximum () - slider.getMinimum ();
        return slider.getValue () > slider.getMinimum () + span * 0.5
                   ? slider.getMinimum () + span * 0.25
                   : slider.getMinimum () + span * 0.75;
    };

    // (i) A completed gesture between timer ticks must not become an automation pulse.
    settle ();

    {
        const double before = noise->getValue ();
        const double target = toggledValue (*noise);
        check (std::abs (target - before) > 1.0e-9, "gesture test target did not differ");

        {
            juce::Slider::ScopedDragNotification drag (*noise);
            noise->setValue (target, juce::sendNotificationSync);
        }
        check (std::abs (noise->getValue () - before) > 1.0e-9, "completed gesture did not change NOISE");
        check (! (bool) patch->getProperties ().getWithDefault ("eon.presetPulse", false),
               "completed gesture started a preset pulse");
        editor.timerCallback ();
        check (! (bool) noise->getProperties ().getWithDefault ("eon.automationPulse", false),
               "completed gesture leaked into an automation pulse");
    }

    // (ii) A single NOISE change observed, then INIT reset: no per-dial automation pulse.
    settle ();
    init->onClick ();
    settle ();
    check (! (bool) patch->getProperties ().getWithDefault ("eon.presetPulse", false),
           "INIT pulse did not expire before reset test");
    flipParameter (processor, ParamIDs::noiseMix);
    editor.timerCallback ();
    check ((bool) noise->getProperties ().getWithDefault ("eon.automationPulse", false),
           "single NOISE change was not classified as automation before INIT test");
    init->onClick ();
    editor.timerCallback ();
    check (! (bool) noise->getProperties ().getWithDefault ("eon.automationPulse", false),
           "INIT reset produced a per-dial automation pulse");
    check ((bool) patch->getProperties ().getWithDefault ("eon.presetPulse", false),
           "INIT reset did not keep the preset pulse active");
    settle ();
    check (! (bool) patch->getProperties ().getWithDefault ("eon.presetPulse", false),
           "INIT pulse did not expire after reset");

    // (iii) Active drag plus one autonomous change: automated dial pulses, no preset pulse.
    settle ();
    const double attackBefore = attack->getValue ();
    const double noiseTarget = toggledValue (*noise);

    {
        juce::Slider::ScopedDragNotification drag (*noise);
        noise->setValue (noiseTarget, juce::sendNotificationSync);
        flipParameter (processor, ParamIDs::attack);
        editor.timerCallback ();
        check (! (bool) patch->getProperties ().getWithDefault ("eon.presetPulse", false),
               "active drag plus automated dial triggered a preset pulse");
        check ((bool) attack->getProperties ().getWithDefault ("eon.automationPulse", false),
               "automated dial did not pulse while another dial was dragged");
        check (! (bool) noise->getProperties ().getWithDefault ("eon.automationPulse", false),
               "actively dragged dial received an automation pulse");
    }
    check (std::abs (attack->getValue () - attackBefore) > 1.0e-9, "automated dial did not change");
    settle ();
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
        for (int y = 0; y < a.getHeight (); ++y)
            for (int x = 0; x < a.getWidth (); ++x)
                if (a.getPixelAt (x, y) != b.getPixelAt (x, y))
                    ++count;
        return count;
    };
    const auto accentPixelsInRows = [] (const juce::Image& image, int firstRow, int lastRow)
    {
        int count = 0;
        for (int y = firstRow; y < lastRow; ++y)
            for (int x = 0; x < image.getWidth (); ++x)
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
    const auto tabBounds = juce::Rectangle<float> (0.0f, 0.0f, 96.0f, 34.0f);
    checkControl ("tab", 96, 34,
                  [&] (juce::Graphics& g)
                  {
                      look.drawTab (g, tabBounds, "OSC 1", EonLookAndFeel::State::normal, false, false);
                  },
                  [&] (juce::Graphics& g)
                  {
                      look.drawTab (g, tabBounds, "OSC 1", EonLookAndFeel::State::focus, false, false);
                  });
    const auto toggleBounds = juce::Rectangle<float> (0.0f, 0.0f, 64.0f, 34.0f);
    checkControl ("toggle", 64, 34,
                  [&] (juce::Graphics& g)
                  {
                      look.drawToggle (g, toggleBounds, "SYNC", EonLookAndFeel::State::normal, true);
                  },
                  [&] (juce::Graphics& g)
                  {
                      look.drawToggle (g, toggleBounds, "SYNC", EonLookAndFeel::State::focus, true);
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
    check (meter.heldSegment () == 11, "0.95 -> 0.0 hold did not stay on segment 11");
    check (! meter.clipLatched, "0.95 -> 0.0 unexpectedly latched clip");
    check (meter.litSegments () < 12, "0.95 -> 0.0 did not drop the lit level below full scale");
    const EonLookAndFeel look;
    juce::Image image (juce::Image::ARGB, 200, 14, true);
    juce::Graphics g (image);
    look.drawMeterChannel (g, { 0.0f, 0.0f, 200.0f, 14.0f }, "L",
                           meter.litSegments (), meter.heldSegment (), meter.clipLatched);
    check (image.getPixelAt (192, 7) == eon::style::clip,
           "held clip-zone segment is not lit clip-red");
    check (image.getPixelAt (192, 7) != eon::style::accent,
           "held clip-zone segment turned accent instead of clip-red");
}

void checkDisplayPainters()
{
    using eon::displays::EnvelopeCurvePainter;
    using eon::displays::FilterCurvePainter;
    using eon::displays::WaveformPreview;
    const juce::Rectangle<float> area { 0.0f, 0.0f, 240.0f, 90.0f };
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    const auto finiteInRange = [] (float value, float minimum, float maximum)
    {
        return std::isfinite (value) && value >= minimum && value <= maximum;
    };
    const auto drawOnImage = [] (const std::function<void (juce::Graphics&)>& draw)
    {
        juce::Image image (juce::Image::ARGB, 240, 90, true);
        juce::Graphics g (image);
        draw (g);
        return image;
    };
    for (int mode = 0; mode < 4; ++mode)
    {
        eon::displays::FilterCurveState state;
        state.mode = mode;
        state.cutoffHz = 1800.0f;
        state.resonance = 0.6f;
        state.filterEnvAmount = 0.5f;
        state.filterDrive = 0.4f;
        state.keyTracking = 0.5f;
        for (float hz = 20.0f; hz <= 20000.0f; hz *= 3.0f)
        {
            const float mag = eon::displays::FilterCurvePainter::magnitudeForFrequency (state, hz);
            check (std::isfinite (mag), "FilterCurvePainter returned non-finite magnitude");
        }

        const float x = eon::displays::FilterCurvePainter::cutoffHzToX (area, 1800.0f);
        const float hz = eon::displays::FilterCurvePainter::xToCutoffHz (area, x);
        check (std::isfinite (x) && std::abs (hz - 1800.0f) < 5.0f, "FilterCurvePainter cutoff round-trip failed");
        const float y = eon::displays::FilterCurvePainter::resonanceToY (area, 0.6f);
        const float res = eon::displays::FilterCurvePainter::yToResonance (area, y);
        check (std::isfinite (y) && std::abs (res - 0.6f) < 0.01f, "FilterCurvePainter resonance round-trip failed");
    }

    const std::array<std::pair<float, float>, 3> filterCases {
        std::pair { 20000.0f, 0.5f }, std::pair { 20.0f, -0.5f }, std::pair { 1800.0f, 0.02f }

    };
    for (const auto& [cutoffHz, envAmount] : filterCases)
        for (const float resonance : { 0.0f, 0.6f, 1.0f })
            for (const float drive : { 0.0f, 0.4f })
                for (const float tracking : { 0.0f, 0.5f })
                    for (const float value : { 0.0f, nan, inf, -inf })
                    {
                        eon::displays::FilterCurveState state;
                        state.cutoffHz = cutoffHz;
                        state.resonance = resonance;
                        state.filterEnvAmount = envAmount;
                        state.filterDrive = drive;
                        state.keyTracking = tracking;
                        for (const int mode : { 0, 3 })
                        {
                            state.mode = mode;
                            const auto image = drawOnImage ([&] (juce::Graphics& g) { FilterCurvePainter::draw (g, area, state); });
                            check (image.getWidth () == 240 && image.getHeight () == 90, "FilterCurvePainter draw produced no image");
                        }
                        for (const float input : { cutoffHz, value })
                        {
                            const float x = FilterCurvePainter::cutoffHzToX (area, input);
                            check (finiteInRange (x, area.getX (), area.getRight ()), "FilterCurvePainter cutoff x out of range");
                            const float hz = FilterCurvePainter::xToCutoffHz (area, x);
                            check (finiteInRange (hz, FilterCurvePainter::minHz, FilterCurvePainter::maxHz), "FilterCurvePainter xToCutoffHz out of range");
                            const float y = FilterCurvePainter::resonanceToY (area, input);
                            check (finiteInRange (y, area.getY (), area.getBottom ()), "FilterCurvePainter resonance y out of range");
                            const float res = FilterCurvePainter::yToResonance (area, y);
                            check (finiteInRange (res, 0.0f, 1.0f), "FilterCurvePainter yToResonance out of range");
                        }
                    }
    const auto checkFilterNonFinite = [&] (const float input)
    {
        eon::displays::FilterCurveState state;
        state.cutoffHz = input;
        state.resonance = input;
        state.filterEnvAmount = input;
        state.filterDrive = input;
        state.keyTracking = input;
        drawOnImage ([&] (juce::Graphics& g) { FilterCurvePainter::draw (g, area, state); });
        check (std::isfinite (FilterCurvePainter::magnitudeForFrequency (state, input)), "FilterCurvePainter magnitude is not finite");
        check (std::isfinite (FilterCurvePainter::dampingForResonance (state.resonance)), "FilterCurvePainter damping is not finite");
    };
    checkFilterNonFinite (nan);
    checkFilterNonFinite (inf);
    checkFilterNonFinite (-inf);
    for (const float value : { 0.0f, nan, inf, -inf, -1.0f, 1.0e30f })
    {
        check (std::isfinite (EnvelopeCurvePainter::gammaForCurve (value)), "EnvelopeCurvePainter gamma is not finite");
        check (std::isfinite (EnvelopeCurvePainter::shapedAttack (value, value)), "EnvelopeCurvePainter attack is not finite");
        check (std::isfinite (EnvelopeCurvePainter::shapedDecay (value, value, value)), "EnvelopeCurvePainter decay is not finite");
        check (std::isfinite (EnvelopeCurvePainter::shapedRelease (value, value, value)), "EnvelopeCurvePainter release is not finite");
        check (finiteInRange (EnvelopeCurvePainter::shapedAttack (0.5f, value), 0.0f, 1.0f), "EnvelopeCurvePainter attack leaves 0..1 for negative gamma");
        check (finiteInRange (EnvelopeCurvePainter::shapedDecay (0.5f, 0.4f, value), 0.0f, 1.0f), "EnvelopeCurvePainter decay leaves 0..1 for negative gamma");
        check (finiteInRange (EnvelopeCurvePainter::shapedRelease (0.5f, 0.4f, value), 0.0f, 1.0f), "EnvelopeCurvePainter release leaves 0..1 for negative gamma");
        check (finiteInRange (EnvelopeCurvePainter::stageWeight (value), 0.0f, std::log2 (1.0f + 30.0f * 8.0f) + 1.0e-5f),
               "EnvelopeCurvePainter stage weight is not finite and bounded");
        const auto path = EnvelopeCurvePainter::pathFor ({ value, value, value, value }, value, area);
        check (path.getBounds ().getWidth () >= 0.0f && std::isfinite (path.getBounds ().getX ()), "EnvelopeCurvePainter path bounds are not finite");
    }
    eon::displays::EnvelopeDisplayState env;
    env.amp = { 0.01f, 0.3f, 0.8f, 0.4f };
    env.filter = { 0.02f, 0.2f, 0.3f, 0.5f };
    env.envCurve = 0.5f;
    env.filterEnvAmount = 0.5f;
    drawOnImage ([&] (juce::Graphics& g) { EnvelopeCurvePainter::draw (g, area, env); });
    for (const float value : { 0.0f, nan, inf, -inf })
    {
        auto extreme = env;
        extreme.amp = { value, value, value, value };
        extreme.filter = { value, value, value, value };
        extreme.envCurve = value;
        extreme.filterEnvAmount = value;
        const auto image = drawOnImage ([&] (juce::Graphics& g) { EnvelopeCurvePainter::draw (g, area, extreme); });
        check (image.getWidth () == 240 && image.getHeight () == 90, "EnvelopeCurvePainter draw produced no image");
    }
    for (int wave = 0; wave < 5; ++wave)
    {
        for (const float pulseWidth : { 0.0f, 0.5f, 1.0f, nan, inf, -inf })
        {
            const auto path = WaveformPreview::pathFor (area, wave, pulseWidth);
            const auto bounds = path.getBounds ();
            check (std::isfinite (bounds.getX ()) && std::isfinite (bounds.getY ())
                       && std::isfinite (bounds.getWidth ()) && std::isfinite (bounds.getHeight ()),
                   "WaveformPreview returned non-finite bounds");
            const auto image = drawOnImage ([&] (juce::Graphics& g)
            {
                WaveformPreview::drawWaveform (g, area, wave, pulseWidth, true, "SAW");
            });
            check (image.getWidth () == 240 && image.getHeight () == 90, "WaveformPreview draw produced no image");
        }
    }
}

void checkLfoAndMatrixState (EonMiniEEFEditor& editor, EonMiniEEFProcessor& processor)
{
    auto* division = findComboBox (editor, "DIV");
    auto* lfoRate = findSlider (editor, "LFO RATE");
    auto* amount0 = findSlider (editor, "MOD AMOUNT 1");
    auto* src0 = findComboBox (editor, "MOD SRC 1");
    auto* dst0 = findComboBox (editor, "MOD DST 1");
    auto* syncToggle = findButton (editor, "SYNC");
    check (division != nullptr && lfoRate != nullptr && amount0 != nullptr && src0 != nullptr
               && dst0 != nullptr && syncToggle != nullptr,
           "LFO/matrix controls not found");
    if (division == nullptr || lfoRate == nullptr || amount0 == nullptr || src0 == nullptr
        || dst0 == nullptr || syncToggle == nullptr)
        return;
    setParameter (processor, ParamIDs::lfoSync, 0.0f);
    editor.timerCallback ();
    check (division->isEnabled () == false, "lfoDivision should be disabled when lfoSync is false");
    check (division->getExplicitFocusOrder () > 0, "disabled lfoDivision lost its explicit focus order");
    setParameter (processor, ParamIDs::lfoSync, 1.0f);
    editor.timerCallback ();
    check (division->isEnabled () == true, "lfoSync true should enable lfoDivision");
    check ((bool) lfoRate->getProperties ().getWithDefault ("eon.inactiveRoute", false),
           "lfoSync true should mark lfoRate inactiveRoute");
    setParameter (processor, ParamIDs::lfoSync, 0.0f);
    editor.timerCallback ();
    check (division->isEnabled () == false, "lfoSync false should disable lfoDivision again");
    check (! (bool) lfoRate->getProperties ().getWithDefault ("eon.inactiveRoute", false),
           "lfoSync false should restore lfoRate active route");
    setParameter (processor, ParamIDs::modSource (0), 0.0f);
    setParameter (processor, ParamIDs::modDestination (0), 0.0f);
    editor.timerCallback ();
    check ((bool) amount0->getProperties ().getWithDefault ("eon.inactiveRoute", false),
           "mod slot 0 inactive route should mark modAmount0 inactive");
    setParameter (processor, ParamIDs::modSource (0), 0.5f);
    setParameter (processor, ParamIDs::modDestination (0), 0.5f);
    editor.timerCallback ();
    check (! (bool) amount0->getProperties ().getWithDefault ("eon.inactiveRoute", false),
           "mod slot 0 active route should clear modAmount0 inactiveRoute");
}

void checkCurveDrag (EonMiniEEFEditor& editor, EonMiniEEFProcessor& processor)
{
    editor.setSize (1280, 840);
    editor.timerCallback ();
    auto* patch = findComboBox (editor, "PATCH");
    auto* cutoff = findSlider (editor, "CUTOFF");
    auto* resonance = findSlider (editor, "RESO");
    auto* filterDrive = findSlider (editor, "FLT DRV");
    auto* cutoffParam = processor.apvts.getParameter (ParamIDs::cutoff);
    auto* resonanceParam = processor.apvts.getParameter (ParamIDs::resonance);
    auto* filterDriveParam = processor.apvts.getParameter (ParamIDs::filterDrive);
    check (patch != nullptr && cutoff != nullptr && resonance != nullptr && filterDrive != nullptr
               && cutoffParam != nullptr && resonanceParam != nullptr,
           "curve drag controls not found");
    if (patch == nullptr || cutoff == nullptr || resonance == nullptr
        || filterDrive == nullptr || cutoffParam == nullptr || resonanceParam == nullptr
        || filterDriveParam == nullptr)
        return;
    for (int tick = 0; tick < 4; ++tick)
        editor.timerCallback ();
    check (! (bool) patch->getProperties ().getWithDefault ("eon.presetPulse", false),
           "curve drag precondition: preset pulse still active");
    ParameterGestureRecorder cutoffRecorder, resonanceRecorder;
    cutoffParam->addListener (&cutoffRecorder);
    resonanceParam->addListener (&resonanceRecorder);
    const auto curve = editor.getFilterCurveBoundsInEditor ();
    auto& section = editor.getFilterSectionComponent ();
    const auto plot = eon::displays::FilterCurvePainter::plot (curve.toFloat ());
    const auto now = juce::Time::getCurrentTime ();
    const auto mouseSource = juce::Desktop::getInstance ().getMainMouseSource ();
    const auto makeEvent = [&] (juce::Point<float> pos)
    {
        return juce::MouseEvent (mouseSource, pos,
                                 juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier),
                                 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &section, &section, now, pos, now, 1, false);
    };
    const auto localStart = juce::Point<float> (plot.getX () - (float) section.getX () + plot.getWidth () * 0.7f,
                                                plot.getY () - (float) section.getY () + plot.getHeight () * 0.3f);
    const auto localEnd = juce::Point<float> (plot.getX () - (float) section.getX () + plot.getWidth () * 0.35f,
                                              plot.getY () - (float) section.getY () + plot.getHeight () * 0.6f);
    section.mouseDown (makeEvent (localStart));
    section.mouseDrag (makeEvent (localEnd));
    section.mouseUp (makeEvent (localEnd).withNewPosition (localEnd));
    const auto checkGesture = [&] (const ParameterGestureRecorder& rec, const juce::String& name)
    {
        const auto begin = std::find (rec.events.begin (), rec.events.end (), 0);
        const auto endEvent = std::find (rec.events.begin (), rec.events.end (), 2);
        check (std::count (rec.events.begin (), rec.events.end (), 0) == 1
                   && std::count (rec.events.begin (), rec.events.end (), 2) == 1,
               "curve drag emitted unbalanced parameter gestures on " + name);
        check (begin != rec.events.end () && endEvent != rec.events.end () && begin < endEvent,
               "curve drag gesture begin/end out of order on " + name);
    };
    checkGesture (cutoffRecorder, "CUTOFF");
    checkGesture (resonanceRecorder, "RESO");
    const auto localCurve = curve.withPosition (curve.getX () - section.getX (),
                                                curve.getY () - section.getY ()).toFloat ();
    const auto expectedHz = eon::displays::FilterCurvePainter::xToCutoffHz (localCurve, (float) juce::roundToInt (localEnd.x));
    const auto expectedRes = eon::displays::FilterCurvePainter::yToResonance (localCurve, (float) juce::roundToInt (localEnd.y));
    check (std::abs (cutoffParam->convertFrom0to1 (cutoffParam->getValue ()) - expectedHz) < 5.0f,
           "curve drag did not update cutoff to the dragged frequency");
    check (std::abs (resonanceParam->convertFrom0to1 (resonanceParam->getValue ()) - expectedRes) < 0.02f,
           "curve drag did not update resonance to the dragged value");
    check (! (bool) patch->getProperties ().getWithDefault ("eon.presetPulse", false),
           "curve drag triggered a false preset pulse");
    editor.timerCallback ();
    check (! (bool) patch->getProperties ().getWithDefault ("eon.presetPulse", false),
           "curve drag triggered a preset pulse on the timer tick");
    check (! (bool) cutoff->getProperties ().getWithDefault ("eon.automationPulse", false)
               && ! (bool) resonance->getProperties ().getWithDefault ("eon.automationPulse", false),
           "curve drag leaked into per-dial automation pulses");

    // Changing filter drive must repaint the curve and its DRV badge.
    {
        EonMiniEEFProcessor driveProcessor;
        EonMiniEEFEditor driveEditor (driveProcessor);
        driveEditor.setSize (1280, 840);
        driveEditor.timerCallback ();
        const auto driveCurve = driveEditor.getFilterCurveBoundsInEditor ();
        const auto snap = [&] { return driveEditor.createComponentSnapshot (driveCurve, true); };
        setParameter (driveProcessor, ParamIDs::filterDrive, 0.0f);
        driveEditor.timerCallback ();
        const auto clean = snap ();
        setParameter (driveProcessor, ParamIDs::filterDrive, 0.5f);
        driveEditor.timerCallback ();
        const auto driven = snap ();
        setParameter (driveProcessor, ParamIDs::filterDrive, 0.0f);
        driveEditor.timerCallback ();
        const auto restored = snap ();
        const auto differs = [] (const juce::Image& a, const juce::Image& b)
        {
            for (int y = 0; y < a.getHeight (); ++y)
                for (int x = 0; x < a.getWidth (); ++x)
                    if (a.getPixelAt (x, y) != b.getPixelAt (x, y))
                        return true;
            return false;
        };
        check (differs (driven, clean), "filterDrive change did not change the filter curve snapshot");
        check (! differs (restored, clean), "filterDrive repaint did not restore the filter curve snapshot");
    }

    const auto makeDragEvent = [&] (juce::Point<float> pos, juce::ModifierKeys mods)
    {
        const float pressure = mods.isAnyMouseButtonDown () ? 1.0f : 0.0f;
        juce::MouseEvent event (mouseSource, pos, mods, pressure, 0.0f, 0.0f, 0.0f, 0.0f,
                                &section, &section, now, pos, now, 0, false);
        return event;
    };
    const auto clearRecorders = [&]
    {
        cutoffRecorder.events.clear ();
        resonanceRecorder.events.clear ();
    };
    const auto left = juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier);
    const auto makeLeftDrag = [&] (juce::Point<float> pos, juce::Point<float> downPos)
    {
        return juce::MouseEvent (mouseSource, pos, left, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                 &section, &section, now, downPos, now, 1, true);
    };

    // Non-left clicks inside the curve do not own the drag or emit parameter gestures.
    const float beforeRightCutoff = cutoffParam->getValue ();
    const float beforeRightRes = resonanceParam->getValue ();
    clearRecorders ();
    const auto rightClick = makeDragEvent (
        localStart, juce::ModifierKeys (juce::ModifierKeys::rightButtonModifier
                                        | juce::ModifierKeys::popupMenuClickModifier));
    section.mouseDown (rightClick);
    section.mouseDrag (rightClick);
    section.mouseUp (rightClick);
    section.mouseDown (makeDragEvent (localStart, juce::ModifierKeys ()));
    section.mouseUp (makeDragEvent (localStart, juce::ModifierKeys ()));
    check (cutoffRecorder.events.empty () && resonanceRecorder.events.empty (),
           "right-click/no-button inside curve emitted drag gestures");
    check (std::abs (cutoffParam->getValue () - beforeRightCutoff) < 1.0e-7f
               && std::abs (resonanceParam->getValue () - beforeRightRes) < 1.0e-7f,
           "right-click inside curve changed cutoff or resonance");
    check (! (bool) cutoff->getProperties ().getWithDefault ("eon.dragging", false)
               && ! (bool) resonance->getProperties ().getWithDefault ("eon.dragging", false),
           "non-left click left curve drag state behind");

    // Dragging outside the curve clamps to finite, in-range cutoff/resonance.
    clearRecorders ();
    section.mouseDown (makeDragEvent (localStart, left));
    section.mouseDrag (makeLeftDrag ({ -1000.0f, -1000.0f }, localStart));
    section.mouseUp (makeLeftDrag ({ -1000.0f, -1000.0f }, localStart));
    const float farLeftHz = cutoffParam->convertFrom0to1 (cutoffParam->getValue ());
    const float farTopRes = resonanceParam->convertFrom0to1 (resonanceParam->getValue ());
    check (std::isfinite (farLeftHz) && std::isfinite (farTopRes), "far curve drag produced non-finite values");
    check (std::abs (farLeftHz - 20.0f) < 0.5f, "far-left curve drag did not clamp cutoff to 20 Hz");
    check (std::abs (farTopRes - 1.0f) < 0.01f, "far-top curve drag did not clamp resonance to 1");
    check (std::count (cutoffRecorder.events.begin (), cutoffRecorder.events.end (), 0) == 1
               && std::count (cutoffRecorder.events.begin (), cutoffRecorder.events.end (), 2) == 1
               && std::count (resonanceRecorder.events.begin (), resonanceRecorder.events.end (), 0) == 1
               && std::count (resonanceRecorder.events.begin (), resonanceRecorder.events.end (), 2) == 1,
           "far curve drag emitted unbalanced gestures");

    // A dial drag in progress must reject a nested curve drag.
    clearRecorders ();
    cutoff->onDragStart ();
    const float beforeNestedCutoff = cutoffParam->getValue ();
    const float beforeNestedRes = resonanceParam->getValue ();
    section.mouseDown (makeDragEvent (localStart, left));
    section.mouseDrag (makeLeftDrag (localEnd, localStart));
    section.mouseUp (makeLeftDrag (localEnd, localStart));
    check (cutoffRecorder.events.empty () && resonanceRecorder.events.empty (),
           "curve drag nested a gesture while cutoff dial was already dragging");
    check (std::abs (cutoffParam->getValue () - beforeNestedCutoff) < 1.0e-7f
               && std::abs (resonanceParam->getValue () - beforeNestedRes) < 1.0e-7f,
           "rejected nested curve drag changed values");
    check ((bool) cutoff->getProperties ().getWithDefault ("eon.dragging", false),
           "rejected nested curve drag cleared cutoff dial dragging state");
    check (! (bool) resonance->getProperties ().getWithDefault ("eon.dragging", false),
           "rejected nested curve drag set resonance dragging state");
    cutoff->onDragEnd ();
    clearRecorders ();
    resonance->onDragStart ();
    section.mouseDown (makeDragEvent (localStart, left));
    section.mouseUp (makeDragEvent (localStart, left));
    check (cutoffRecorder.events.empty () && resonanceRecorder.events.empty (),
           "curve drag nested a gesture while resonance dial was already dragging");
    resonance->onDragEnd ();

    // A right-button (popup) release while the left drag is active must not close the curve gesture.
    clearRecorders ();
    section.mouseDown (makeDragEvent (localStart, left));
    section.mouseDrag (makeLeftDrag (localEnd, localStart));
    const auto eventsBeforeRightRelease = cutoffRecorder.events.size ();
    const auto rightRelease = makeDragEvent (
        localEnd, juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier
                                      | juce::ModifierKeys::rightButtonModifier
                                      | juce::ModifierKeys::popupMenuClickModifier));
    section.mouseUp (rightRelease);
    check (eventsBeforeRightRelease != 0 && cutoffRecorder.events.size () == eventsBeforeRightRelease
               && (bool) cutoff->getProperties ().getWithDefault ("eon.dragging", false)
               && (bool) resonance->getProperties ().getWithDefault ("eon.dragging", false),
           "right release closed an active curve drag");
    section.mouseUp (makeDragEvent (localEnd, left));
    check (std::count (cutoffRecorder.events.begin (), cutoffRecorder.events.end (), 2) == 1
               && cutoffRecorder.events.back () == 2,
           "drag release left curve gesture unbalanced");
    check (! (bool) cutoff->getProperties ().getWithDefault ("eon.dragging", false)
               && ! (bool) resonance->getProperties ().getWithDefault ("eon.dragging", false),
           "left release did not clear curve dragging state");

    // Destroying an editor mid-curve-drag closes both gestures without UI callbacks.
    clearRecorders ();

    {
        EonMiniEEFEditor temporary (processor);
        temporary.setSize (1280, 840);
        temporary.timerCallback ();
        auto& tempSection = temporary.getFilterSectionComponent ();
        const auto tempCurve = temporary.getFilterCurveBoundsInEditor ();
        const auto tempPlot = eon::displays::FilterCurvePainter::plot (tempCurve.toFloat ());
        const auto tempStart = juce::Point<float> (
            tempPlot.getX () - (float) tempSection.getX () + tempPlot.getWidth () * 0.6f,
            tempPlot.getY () - (float) tempSection.getY () + tempPlot.getHeight () * 0.4f);
        juce::MouseEvent tempEvent (mouseSource, tempStart, left,
                                    1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &tempSection, &tempSection, now,
                                    tempStart, now, 1, false);
        tempSection.mouseDown (tempEvent);
        auto* tempCutoff = findSlider (temporary, "CUTOFF");
        auto* tempResonance = findSlider (temporary, "RESO");
        check (tempCutoff != nullptr && tempResonance != nullptr
                   && (bool) tempCutoff->getProperties ().getWithDefault ("eon.dragging", false)
                   && (bool) tempResonance->getProperties ().getWithDefault ("eon.dragging", false),
               "temporary curve drag did not start");
    }
    cutoffParam->removeListener (&cutoffRecorder);
    resonanceParam->removeListener (&resonanceRecorder);
    check (std::count (cutoffRecorder.events.begin (), cutoffRecorder.events.end (), 0) == 1
               && std::count (cutoffRecorder.events.begin (), cutoffRecorder.events.end (), 2) == 1
               && std::count (resonanceRecorder.events.begin (), resonanceRecorder.events.end (), 0) == 1
               && std::count (resonanceRecorder.events.begin (), resonanceRecorder.events.end (), 2) == 1,
           "temporary editor teardown emitted unbalanced curve gestures");
    check (! (bool) cutoff->getProperties ().getWithDefault ("eon.dragging", false)
               && ! (bool) resonance->getProperties ().getWithDefault ("eon.dragging", false),
           "temporary editor teardown left live slider drag state set");
    editor.timerCallback ();

    // Mod slot 0 arrow must repaint from muted to warm when its route becomes active.
    auto* source0 = findComboBox (editor, "MOD SRC 1");
    auto* destination0 = findComboBox (editor, "MOD DST 1");
    check (source0 != nullptr && destination0 != nullptr, "mod matrix slot 0 controls not found");
    if (source0 != nullptr && destination0 != nullptr)
    {
        auto* modulation = source0->findParentComponentOfClass<ModulationSection> ();
        check (modulation != nullptr, "mod matrix section not found");
        if (modulation != nullptr)
        {
            setParameter (processor, ParamIDs::modSource (0), 0.0f);
            setParameter (processor, ParamIDs::modDestination (0), 0.0f);
            editor.timerCallback ();
            const auto inactiveArrow = modulation->createComponentSnapshot (modulation->getLocalBounds (), true);
            setParameter (processor, ParamIDs::modSource (0), 0.5f);
            setParameter (processor, ParamIDs::modDestination (0), 0.5f);
            editor.timerCallback ();
            const auto activeArrow = modulation->createComponentSnapshot (modulation->getLocalBounds (), true);
            int different = 0;
            for (int y = 0; y < activeArrow.getHeight (); ++y)
                for (int x = 0; x < activeArrow.getWidth (); ++x)
                    if (activeArrow.getPixelAt (x, y) != inactiveArrow.getPixelAt (x, y))
                        ++different;
            check (different > 0, "mod matrix slot 0 arrow did not change color when route became active");
        }
    }
}

void checkTabCounts (EonMiniEEFEditor& editor, int width, int height)
{
    editor.setSize (width, height);
    std::set<juce::Component*> unique;
    for (int osc = 0; osc < 4; ++osc)
    {
        editor.selectOscillatorTab (osc);
        std::vector<juce::Component*> visible;
        collectVisibleControls (editor, visible);
        check ((int) visible.size () == 74,
               juce::String (width) + "x" + juce::String (height) + " osc " + juce::String (osc)
                   + " visible count " + juce::String ((int) visible.size ()) + ", expected 74");
        unique.insert (visible.begin (), visible.end ());
        checkLayout (editor, width, height, osc);
    }
    check (unique.size () == 95, "unique controls across tabs " + juce::String ((int) unique.size ()) + ", expected 95");
}

void checkLiveFocusTracking()
{
    EonMiniEEFProcessor processor;
    EonMiniEEFEditor editor (processor);
    editor.setSize (1280, 840);
#if JUCE_MAC
    using ObjCId = void*;
    const auto sendObject = [] (ObjCId object, SEL selector)
    {
        return reinterpret_cast<ObjCId (*) (ObjCId, SEL)> (objc_msgSend) (object, selector);
    };
    ObjCId app = sendObject (reinterpret_cast<ObjCId> (objc_getClass ("NSApplication")),
                             sel_registerName ("sharedApplication"));
    reinterpret_cast<void (*) (ObjCId, SEL, long)> (objc_msgSend) (app, sel_registerName ("setActivationPolicy:"), 0L);
    editor.addToDesktop (juce::ComponentPeer::windowIsTemporary | juce::ComponentPeer::windowHasTitleBar);
    editor.setVisible (true);
#endif
    auto* cutoff = findSlider (editor, "CUTOFF");
    auto* init = findButton (editor, "INIT");
    check (cutoff != nullptr && init != nullptr, "focus tracking controls not found");
    if (cutoff == nullptr || init == nullptr)
        return;
    juce::Component::unfocusAllComponents ();
    editor.timerCallback ();
    check (editor.getLastFocusedControlForTest () == nullptr, "focus tracking started with stale control");
#if JUCE_MAC
    cutoff->grabKeyboardFocus ();
    editor.timerCallback ();
    check (editor.getLastFocusedControlForTest () == cutoff, "focus tracking did not capture nested CUTOFF slider");
    init->grabKeyboardFocus ();
    editor.timerCallback ();
    check (editor.getLastFocusedControlForTest () == init, "focus tracking did not move from CUTOFF to header INIT");
    cutoff->grabKeyboardFocus ();
    editor.timerCallback ();
    check (editor.getLastFocusedControlForTest () == cutoff, "focus tracking did not return from header INIT to CUTOFF");
    juce::Component::unfocusAllComponents ();
    editor.timerCallback ();
    check (editor.getLastFocusedControlForTest () == nullptr, "focus tracking did not clear when focus was released");
    editor.removeFromDesktop ();

#else
    juce::ignoreUnused (cutoff, init);
    check (false, "live focus peer test is macOS-only in this contract");
#endif
}
}

// An optional path argument saves the active-state render for review.
int main (int argc, char** argv)
{
    checkText (ParamIDs::osc1Level, 0.5, "50 %");
    checkText (ParamIDs::osc2Coarse, 7.0, "+7 st");
    checkText (ParamIDs::osc2Coarse, -12.0, "-12 st");
    checkText (ParamIDs::osc1Fine, -0.01, "0.0 ct");
    checkText (ParamIDs::osc1Phase, 0.25, juce::String ("90") + juce::String::charToString (0x00B0));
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
    checkText (ParamIDs::keyTracking, 0.5, "50 %");
    checkText ("osc", 0.5, "50 %");
    checkMeterDecay ();
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    checkFocusRingClipping ();
    checkMeterClipHoldPainting ();
    checkDisplayPainters ();
    EonMiniEEFProcessor processor;
    EonMiniEEFEditor editor (processor);
    checkTabCounts (editor, 1180, 784);
    checkTabCounts (editor, 1280, 840);
    checkTabCounts (editor, 1600, 1000);
    checkTabCounts (editor, 1435, 923);

    // A host may ignore the resize limits; the editor has to grow back.
    editor.setSize (800, 600);
    check (editor.getWidth () == 1180 && editor.getHeight () == 784,
           "editor did not clamp 800x600 to 1180x784, got "
               + juce::String (editor.getWidth ()) + "x" + juce::String (editor.getHeight ()));
    checkTabCounts (editor, 1180, 784);
    checkLiveFocusTracking ();
    checkLfoAndMatrixState (editor, processor);
    editor.selectOscillatorTab (0);
    editor.setSize (1280, 840);
    const auto active = checkReadout (editor, processor);
    if (argc > 1 && active.isValid ())
    {
        juce::FileOutputStream stream { juce::File::getCurrentWorkingDirectory ().getChildFile (argv[1]) };
        check (stream.openedOk () && stream.setPosition (0) && stream.truncate ().wasOk ()
                   && juce::PNGImageFormat ().writeImageToStream (active, stream), "active-state render not written");
    }
    checkStatePulses (editor, processor);
    checkKeyboardGesture (editor, processor);
    checkFalsePulses (editor, processor);
    checkCurveDrag (editor, processor);
    std::cout << (failures == 0 ? "PASS" : "FAIL") << " editor contract\n";
    return failures == 0 ? 0 : 1;
}
