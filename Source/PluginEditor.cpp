#include "PluginEditor.h"
#include "FactoryPresets.h"
#include <cmath>

#if JUCE_MAC
#include <objc/message.h>
#include <objc/runtime.h>
#endif

namespace
{
using namespace eon::style;

juce::String dot() { return juce::String::charToString (0x00B7); }

void layOutRow (juce::Rectangle<int> row, std::initializer_list<juce::Slider*> dials)
{
    const int count = (int) dials.size();
    int index = 0;
    for (auto* dial : dials)
    {
        const int left = row.getWidth() * index / count;
        dial->setBounds (row.getX() + left, row.getY(),
                         row.getWidth() * (index + 1) / count - left, row.getHeight());
        ++index;
    }
}

juce::Rectangle<int> captionAbove (juce::Rectangle<int> control)
{
    return { control.getX(), control.getY() - (int) labelGap - (int) micro.lineHeight,
             control.getWidth(), (int) micro.lineHeight };
}
}

EonMiniEEFEditor::EonMiniEEFEditor (EonMiniEEFProcessor& p)
    : AudioProcessorEditor (p), pluginProcessor (p)
{
    setLookAndFeel (&eonLookAndFeel);
    setOpaque (true);

    // Header: reading order is QUALITY, PATCH, INIT, SAVE, LOAD.
    bindCombo (oversamplingMode, ParamIDs::oversampling, "QUALITY",
               { "1x Eco", "2x Quality", "4x High", "8x Ultra" },
               "QUALITY - choose oversampling");

    presetMenu.addItemList (FactoryPresets::names(), 1);
    presetMenu.setSelectedItemIndex (0, juce::dontSendNotification);
    presetMenu.setColour (juce::ComboBox::textColourId, inkSecondary);
    presetMenu.setTitle ("PATCH");
    presetMenu.setTooltip ("PATCH - choose a factory preset");
    presetMenu.setWantsKeyboardFocus (true);
    presetMenu.setMouseClickGrabsKeyboardFocus (true);
    presetMenu.setRepaintsOnMouseActivity (true);
    presetMenu.setExplicitFocusOrder (++focusOrderCursor);
    addAndMakeVisible (presetMenu);
    presetMenu.onChange = [this]
    {
        FactoryPresets::apply (pluginProcessor, presetMenu.getSelectedItemIndex());
        pulsePreset();
    };

    prepareButton (initButton, "INIT - reset all parameters to Init");
    prepareButton (saveButton, "SAVE - write the current patch to a .eonpreset file");
    prepareButton (loadButton, "LOAD - open a .eonpreset file");
    initButton.onClick = [this]
    {
        FactoryPresets::apply (pluginProcessor, 0);
        presetMenu.setSelectedItemIndex (0, juce::dontSendNotification);
        pulsePreset();
    };
    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPreset(); };

    constexpr std::array<const char*, 4> waveIds { ParamIDs::osc1Wave, ParamIDs::osc2Wave,
                                                   ParamIDs::osc3Wave, ParamIDs::osc4Wave };
    constexpr std::array<const char*, 4> levelIds { ParamIDs::osc1Level, ParamIDs::osc2Level,
                                                    ParamIDs::osc3Level, ParamIDs::osc4Level };
    constexpr std::array<const char*, 4> coarseIds { ParamIDs::osc1Coarse, ParamIDs::osc2Coarse,
                                                     ParamIDs::osc3Coarse, ParamIDs::osc4Coarse };
    constexpr std::array<const char*, 4> fineIds { ParamIDs::osc1Fine, ParamIDs::osc2Fine,
                                                   ParamIDs::osc3Fine, ParamIDs::osc4Fine };
    constexpr std::array<const char*, 4> phaseIds { ParamIDs::osc1Phase, ParamIDs::osc2Phase,
                                                    ParamIDs::osc3Phase, ParamIDs::osc4Phase };
    constexpr std::array<const char*, 4> panIds { ParamIDs::osc1Pan, ParamIDs::osc2Pan,
                                                  ParamIDs::osc3Pan, ParamIDs::osc4Pan };
    constexpr std::array<const char*, 4> pulseWidthIds { ParamIDs::osc1PulseWidth, ParamIDs::osc2PulseWidth,
                                                         ParamIDs::osc3PulseWidth, ParamIDs::osc4PulseWidth };
    std::array<juce::ComboBox*, 4> waveBoxes { &osc1Wave, &osc2Wave, &osc3Wave, &osc4Wave };
    constexpr std::array<const char*, 6> dialNames { "LEVEL", "COARSE", "FINE", "PHASE", "PAN", "PULSE WIDTH" };

    for (size_t oscillator = 0; oscillator < 4; ++oscillator)
    {
        const auto titlePrefix = "OSC " + juce::String ((int) oscillator + 1) + " ";
        bindCombo (*waveBoxes[oscillator], waveIds[oscillator], "WAVE",
                   { "Saw", "Square", "Triangle", "Sine", "Analog" },
                   "WAVE - choose oscillator " + juce::String ((int) oscillator + 1) + " waveform");

        std::array<juce::Slider*, 6> oscDials {
            &oscLevel[oscillator], &oscCoarse[oscillator], &oscFine[oscillator],
            &oscPhase[oscillator], &oscPan[oscillator], &oscPulseWidth[oscillator]
        };
        const std::array<const char*, 6> ids {
            levelIds[oscillator], coarseIds[oscillator], fineIds[oscillator],
            phaseIds[oscillator], panIds[oscillator], pulseWidthIds[oscillator]
        };
        for (size_t dial = 0; dial < oscDials.size(); ++dial)
        {
            const bool large = oscillator == 0;
            const auto grade = large ? (dial < 3 ? eon::style::DialGrade::hero
                                                 : eon::style::DialGrade::primary)
                                     : eon::style::DialGrade::compact;
            bindDial (*oscDials[dial], ids[dial], dialNames[dial], grade, titlePrefix + dialNames[dial]);
        }
    }

    // Row B: VOICE · UNISON · MIX.
    bindCombo (voiceMode, ParamIDs::voiceMode, "VOICE", { "Poly", "Mono" },
               "VOICE - choose poly or mono");
    bindDial (unisonVoices, ParamIDs::unisonVoices, "UNISON", eon::style::DialGrade::standard);
    bindDial (unisonDetune, ParamIDs::unisonDetune, "DETUNE", eon::style::DialGrade::standard);
    bindDial (unisonSpread, ParamIDs::unisonSpread, "SPREAD", eon::style::DialGrade::standard);
    bindDial (unisonPhase, ParamIDs::unisonPhase, "UNI PHASE", eon::style::DialGrade::standard);
    bindDial (unisonDrift, ParamIDs::unisonDrift, "DRIFT", eon::style::DialGrade::standard);
    bindDial (voiceVariance, ParamIDs::voiceVariance, "VOICE VAR", eon::style::DialGrade::standard);
    bindDial (noiseMix, ParamIDs::noiseMix, "NOISE", eon::style::DialGrade::standard);
    bindDial (subOscLevel, ParamIDs::subOscLevel, "SUB", eon::style::DialGrade::standard);
    bindDial (oscSync, ParamIDs::oscSync, "SYNC", eon::style::DialGrade::standard);
    bindDial (amDepth, ParamIDs::amDepth, "AM DEPTH", eon::style::DialGrade::standard);

    // Row C: envelope, filter/output, modulation.
    bindDial (attack, ParamIDs::attack, "ATTACK", eon::style::DialGrade::standard);
    bindDial (decay, ParamIDs::decay, "DECAY", eon::style::DialGrade::standard);
    bindDial (sustain, ParamIDs::sustain, "SUSTAIN", eon::style::DialGrade::standard);
    bindDial (release, ParamIDs::release, "RELEASE", eon::style::DialGrade::standard);
    bindDial (envCurve, ParamIDs::envCurve, "ENV CRV", eon::style::DialGrade::standard);
    bindDial (filterAttack, ParamIDs::filterAttack, "F ATK", eon::style::DialGrade::standard);
    bindDial (filterDecay, ParamIDs::filterDecay, "F DEC", eon::style::DialGrade::standard);
    bindDial (filterSustain, ParamIDs::filterSustain, "F SUS", eon::style::DialGrade::standard);
    bindDial (filterRelease, ParamIDs::filterRelease, "F REL", eon::style::DialGrade::standard);
    bindDial (filterEnvAmount, ParamIDs::filterEnvAmount, "F AMT", eon::style::DialGrade::standard);

    bindCombo (filterMode, ParamIDs::filterMode, "FILTER", { "LPF", "HPF", "BPF", "LPF24" },
               "FILTER - choose filter type");
    bindDial (cutoff, ParamIDs::cutoff, "CUTOFF", eon::style::DialGrade::standard);
    bindDial (resonance, ParamIDs::resonance, "RESO", eon::style::DialGrade::standard);
    bindDial (filterDrive, ParamIDs::filterDrive, "FLT DRV", eon::style::DialGrade::standard);
    bindCombo (driveCurveMode, ParamIDs::driveCurve, "CURVE", { "SYM", "ASYM", "TUBE" },
               "CURVE - choose drive curve");
    bindDial (drive, ParamIDs::drive, "DRIVE", eon::style::DialGrade::standard);
    bindDial (ampSaturation, ParamIDs::ampSat, "SAT", eon::style::DialGrade::standard);
    bindDial (gain, ParamIDs::gain, "OUTPUT", eon::style::DialGrade::standard);

    bindCombo (lfoShapeMode, ParamIDs::lfoShape, "SHAPE", { "SINE", "TRI", "S&H" },
               "SHAPE - choose LFO waveform");
    bindDial (lfoRate, ParamIDs::lfoRate, "LFO RATE", eon::style::DialGrade::standard);
    bindDial (lfoDepth, ParamIDs::lfoDepth, "LFO CUTOFF", eon::style::DialGrade::standard);
    bindDial (lfoPitch, ParamIDs::lfoPitch, "LFO PITCH", eon::style::DialGrade::standard);
    bindDial (velocityAmount, ParamIDs::velocityAmount, "VELOCITY", eon::style::DialGrade::standard);
    for (int slot = 0; slot < 4; ++slot)
        bindDial (modAmount[(size_t) slot], ParamIDs::modAmount (slot),
                  "AMT " + juce::String (slot + 1), eon::style::DialGrade::standard,
                  "MOD AMOUNT " + juce::String (slot + 1));

    // Row D: Global FX.
    bindDial (fxWet, ParamIDs::fxWet, "FX WET", eon::style::DialGrade::standard);
    bindDial (delayTime, ParamIDs::delayTime, "DLY TIME", eon::style::DialGrade::standard);
    bindDial (delayFeedback, ParamIDs::delayFeedback, "DLY FDBK", eon::style::DialGrade::standard);
    bindDial (delayStereo, ParamIDs::delayStereo, "DLY WIDE", eon::style::DialGrade::standard);
    bindDial (chorusDepth, ParamIDs::chorusDepth, "CHO DEPTH", eon::style::DialGrade::standard);
    bindDial (chorusRate, ParamIDs::chorusRate, "CHO RATE", eon::style::DialGrade::standard);
    bindDial (chorusMix, ParamIDs::chorusMix, "CHO MIX", eon::style::DialGrade::standard);
    bindDial (reverbMix, ParamIDs::reverbMix, "REVERB", eon::style::DialGrade::standard);
    bindDial (reverbModulation, ParamIDs::reverbModulation, "RVB MOD", eon::style::DialGrade::standard);

    syncAllPreviousDialValues();

    // Keep every physical control visible, but never shrink the panel into an
    // overlapping layout. Hosts can still scale beyond this minimum.
    setResizable (true, true);
    setResizeLimits (eon::layout::minimumWidth, eon::layout::minimumHeight,
                     eon::layout::maximumWidth, eon::layout::maximumHeight);
    setSize (eon::layout::defaultWidth, eon::layout::defaultHeight);
    timerCallback();
    startTimerHz (30);
}

void EonMiniEEFEditor::bindCombo (juce::ComboBox& box, const char* paramId, const juce::String& caption,
                                  const juce::StringArray& items, const juce::String& tooltip)
{
    box.addItemList (items, 1);
    box.setColour (juce::ComboBox::textColourId, inkSecondary);
    box.setTitle (caption);
    box.setTooltip (tooltip);
    box.setWantsKeyboardFocus (true);
    box.setMouseClickGrabsKeyboardFocus (true);
    box.setRepaintsOnMouseActivity (true);
    box.setExplicitFocusOrder (++focusOrderCursor);
    addAndMakeVisible (box);
    comboAttachments.emplace_back (
        std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (pluginProcessor.apvts, paramId, box));
}

void EonMiniEEFEditor::bindDial (juce::Slider& s, const char* paramId, const juce::String& caption,
                                 eon::style::DialGrade grade, const juce::String& readoutName)
{
    s.setName (caption);
    s.setTitle (readoutName.isNotEmpty() ? readoutName : caption);
    s.getProperties().set ("eon.dialGrade", (int) grade);
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setRotaryParameters (dialStartAngle, dialEndAngle, true);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setWantsKeyboardFocus (true);
    s.setMouseClickGrabsKeyboardFocus (true);
    s.setRepaintsOnMouseActivity (true);
    s.setTooltip (s.getTitle() + " - drag to adjust, double-click to reset");
    s.setExplicitFocusOrder (++focusOrderCursor);
    s.onDragStart = [this, &s]
    {
        s.getProperties().set ("eon.dragging", true);
        s.getProperties().set ("eon.automationTicks", 0);
        s.getProperties().set ("eon.automationPulse", false);
        syncPreviousDialValue (s);
        s.repaint();
        readoutSlider = &s;
        refreshReadout();
    };
    s.onDragEnd = [this, &s]
    {
        s.getProperties().set ("eon.dragging", false);
        syncPreviousDialValue (s);
        s.repaint();
    };
    s.addKeyListener (this);
    s.addMouseListener (this, false);
    addAndMakeVisible (s);
    dials.push_back (&s);
    sliderAttachments.emplace_back (
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (pluginProcessor.apvts, paramId, s));
    // The attachment installs the raw parameter text, so this comes after it.
    s.textFromValueFunction = [parameter = juce::String (paramId)] (double rawValue)
    {
        return editorValueText (parameter, rawValue);
    };
}

void EonMiniEEFEditor::prepareButton (juce::TextButton& button, const juce::String& tooltip)
{
    button.setColour (juce::TextButton::textColourOffId, ink);
    button.setColour (juce::TextButton::textColourOnId, ink);
    button.setTooltip (tooltip);
    button.setWantsKeyboardFocus (true);
    button.setMouseClickGrabsKeyboardFocus (true);
    button.setRepaintsOnMouseActivity (true);
    button.setExplicitFocusOrder (++focusOrderCursor);
    addAndMakeVisible (button);
}

void EonMiniEEFEditor::syncPreviousDialValue (juce::Slider& dial)
{
    for (size_t index = 0; index < dials.size(); ++index)
    {
        if (dials[index] == &dial)
        {
            if (index < previousDialValues.size())
                previousDialValues[index] = dial.getValue();
            return;
        }
    }
}

void EonMiniEEFEditor::syncAllPreviousDialValues()
{
    previousDialValues.resize (dials.size());
    for (size_t index = 0; index < dials.size(); ++index)
        previousDialValues[index] = dials[index]->getValue();
}

void EonMiniEEFEditor::clearAutomationPulses()
{
    for (auto* dial : dials)
    {
        const bool hadPulse = (bool) dial->getProperties().getWithDefault ("eon.automationPulse", false);
        dial->getProperties().set ("eon.automationTicks", 0);
        dial->getProperties().set ("eon.automationPulse", false);
        if (hadPulse)
            dial->repaint();
    }
}

bool EonMiniEEFEditor::keyPressed (const juce::KeyPress& key, juce::Component* originatingComponent)
{
    auto* slider = dynamic_cast<juce::Slider*> (originatingComponent);
    if (slider == nullptr || key.getModifiers().isAnyModifierKeyDown())
        return false;
    const bool isArrow = key == juce::KeyPress::leftKey || key == juce::KeyPress::rightKey
                         || key == juce::KeyPress::upKey || key == juce::KeyPress::downKey;
    if (! isArrow)
        return false;
    // ScopedDragNotification clears eon.dragging after option-click/wheel/double-click resets even while the mouse is down.
    if ((bool) slider->getProperties().getWithDefault ("eon.dragging", false))
        return false;
    // JUCE 8 Slider::keyPressed skips drag notifications; bracket the edit so the
    // attachment emits beginChangeGesture/endChangeGesture around the value change.
    juce::Slider::ScopedDragNotification drag (*slider);
    return slider->keyPressed (key);
}

void EonMiniEEFEditor::timerCallback()
{
#if JUCE_MAC
    if (! windowSharingConfigured)
    {
        if (auto* peer = getPeer())
        {
            using ObjCId = void*;
            using SendId = ObjCId (*) (ObjCId, SEL);
            using SendSharing = void (*) (ObjCId, SEL, unsigned long);
            auto* view = static_cast<ObjCId> (peer->getNativeHandle());
            if (view != nullptr)
            {
                auto* window = reinterpret_cast<SendId> (objc_msgSend) (view, sel_registerName ("window"));
                if (window != nullptr)
                {
                    reinterpret_cast<SendSharing> (objc_msgSend) (window, sel_registerName ("setSharingType:"), 1UL);
                    windowSharingConfigured = true;
                }
            }
        }
    }
#endif
    const auto layout = eon::layout::makeEditorLayout (getLocalBounds());

    // Keyboard focus rings are painted by the LookAndFeel; repaint on focus changes.
    auto* focused = juce::Component::getCurrentlyFocusedComponent();
    while (focused != nullptr && focused->getParentComponent() != this)
        focused = focused->getParentComponent();
    if (focused != lastFocusedControl)
    {
        if (lastFocusedControl != nullptr)
            lastFocusedControl->repaint();
        if (focused != nullptr)
            focused->repaint();
        lastFocusedControl = focused;
    }

    const bool leftChanged = meters[0].advance (pluginProcessor.consumePeakLeft());
    const bool rightChanged = meters[1].advance (pluginProcessor.consumePeakRight());
    if (leftChanged || rightChanged)
        repaint (layout.meter);

    const bool presetPulseWasActive = presetTicks > 0;
    if (presetTicks > 0)
    {
        --presetTicks;
        if (presetTicks == 0)
        {
            presetMenu.getProperties().set ("eon.presetPulse", false);
            presetMenu.repaint();
            repaint (layout.readout);
        }
    }

    for (auto* dial : dials)
    {
        const int ticks = (int) dial->getProperties().getWithDefault ("eon.automationTicks", 0);
        if (ticks > 0)
        {
            const int remaining = ticks - 1;
            dial->getProperties().set ("eon.automationTicks", remaining);
            if (remaining == 0)
            {
                dial->getProperties().set ("eon.automationPulse", false);
                dial->repaint();
            }
        }
    }

    int changedCount = 0;
    juce::Slider* changedDial = nullptr;
    for (size_t index = 0; index < dials.size(); ++index)
    {
        const double current = dials[index]->getValue();
        const bool changed = std::abs (current - previousDialValues[index]) > 1.0e-12;
        const bool dragging = (bool) dials[index]->getProperties().getWithDefault ("eon.dragging", false)
                              || dials[index]->isMouseButtonDown();
        if (changed && ! dragging)
        {
            ++changedCount;
            changedDial = dials[index];
        }
        previousDialValues[index] = current;
    }

    if (! presetPulseWasActive && presetTicks == 0)
    {
        if (changedCount == 1 && changedDial != nullptr)
        {
            changedDial->getProperties().set ("eon.automationTicks", 3);
            changedDial->getProperties().set ("eon.automationPulse", true);
            changedDial->repaint();
        }
        else if (changedCount >= 2)
        {
            pulsePreset();
        }
    }

    refreshReadout();

    std::array<bool, 4> sounding {};
    for (size_t oscillator = 0; oscillator < sounding.size(); ++oscillator)
        sounding[oscillator] = oscLevel[oscillator].getValue() > 0.0;
    if (sounding != oscillatorSounding)
    {
        oscillatorSounding = sounding;
        repaint (layout.spine);
    }
}

void EonMiniEEFEditor::refreshReadout()
{
    if (readoutSlider == nullptr)
        return;
    const auto newValue = readoutSlider->getTextFromValue (readoutSlider->getValue());
    if (newValue == readoutValue && readoutSlider->getTitle() == readoutTitle)
        return;
    readoutValue = newValue;
    readoutTitle = readoutSlider->getTitle();
    if (getWidth() > 0 && getHeight() > 0)
        repaint (eon::layout::makeEditorLayout (getLocalBounds()).readout);
}

void EonMiniEEFEditor::pulsePreset()
{
    clearAutomationPulses();
    syncAllPreviousDialValues();
    presetTicks = 3;
    presetMenu.getProperties().set ("eon.presetPulse", true);
    presetMenu.repaint();
    if (getWidth() > 0 && getHeight() > 0)
        repaint (eon::layout::makeEditorLayout (getLocalBounds()).readout);
}

void EonMiniEEFEditor::savePreset()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Save EON preset", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.eonpreset");
    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis = juce::Component::SafePointer<EonMiniEEFEditor> (this)] (const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;
            auto file = chooser.getResult();
            if (file != juce::File())
            {
                juce::MemoryBlock state;
                safeThis->pluginProcessor.getStateInformation (state);
                file.replaceWithData (state.getData(), state.getSize());
            }
            safeThis->fileChooser.reset();
        });
}

void EonMiniEEFEditor::loadPreset()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Load EON preset", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.eonpreset");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis = juce::Component::SafePointer<EonMiniEEFEditor> (this)] (const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;
            auto file = chooser.getResult();
            if (file.existsAsFile())
            {
                juce::MemoryBlock state;
                if (file.loadFileAsData (state))
                {
                    safeThis->pluginProcessor.setStateInformation (state.getData(), (int) state.getSize());
                    safeThis->pulsePreset();
                }
            }
            safeThis->fileChooser.reset();
        });
}

void EonMiniEEFEditor::paintComboCaption (juce::Graphics& g, const juce::Rectangle<int>& control,
                                          const juce::String& caption) const
{
    eonLookAndFeel.drawText (g, caption, captionAbove (control).toFloat(), micro, inkMuted);
}

void EonMiniEEFEditor::paintHeader (juce::Graphics& g, const eon::layout::Editor& layout) const
{
    const auto& look = eonLookAndFeel;
    look.drawText (g, "EEF-JP8000",
                   { (float) layout.brand.getX(), (float) layout.brand.getY(),
                     (float) layout.brand.getWidth(), title.lineHeight },
                   title, inkOnLight);
    look.drawText (g, "AOI YUME",
                   { (float) layout.brand.getX(), (float) (layout.brand.getY() + (int) title.lineHeight),
                     (float) layout.brand.getWidth(), micro.lineHeight },
                   micro, inkOnLightMuted);

    look.drawText (g, "QUALITY", layout.quality.toFloat(), micro, inkOnLightMuted);
    look.drawText (g, "PATCH", layout.patch.toFloat(), micro, inkOnLightMuted);
    look.drawText (g, "ACTIONS", layout.actions.toFloat(), micro, inkOnLightMuted);

    look.drawReadout (g, layout.readout.toFloat(), readoutTitle, readoutValue, presetTicks > 0);
    look.drawMeter (g, layout.meter.toFloat(),
                    meters[0].litSegments(), meters[1].litSegments(),
                    meters[0].heldSegment(), meters[1].heldSegment(),
                    meters[0].clipLatched, meters[1].clipLatched);
    look.drawSpine (g, layout.spine.toFloat(), oscillatorSounding);
}

void EonMiniEEFEditor::paintBays (juce::Graphics& g, const eon::layout::Editor& layout) const
{
    const auto& look = eonLookAndFeel;

    look.drawBay (g, layout.heroBay.area.toFloat());
    look.drawText (g, "OSCILLATOR 1", layout.heroBay.header.toFloat(), body, ink);
    paintComboCaption (g, layout.osc1Wave, "WAVE");

    look.drawBay (g, layout.stackBay.area.toFloat());
    for (int index = 0; index < 3; ++index)
    {
        const auto& lane = layout.lanes[(size_t) index];
        look.drawText (g, "OSC " + juce::String (index + 2),
                       lane.block.withHeight ((int) body.lineHeight).toFloat(), body, ink);
        if (index < 2)
        {
            const int lineY = (lane.area.getBottom() + layout.lanes[(size_t) (index + 1)].area.getY()) / 2;
            look.drawHairline (g, { (float) layout.stackBay.content.getX(), (float) lineY,
                                    (float) layout.stackBay.content.getWidth(), 1.0f });
        }
    }

    look.drawBay (g, layout.stripBay.area.toFloat());
    look.drawText (g, "VOICE " + dot() + " UNISON " + dot() + " MIX",
                   layout.stripBay.header.toFloat(), body, ink);
    paintComboCaption (g, layout.voiceMode, "VOICE");

    look.drawBay (g, layout.envelopeBay.area.toFloat());
    look.drawText (g, "AMP " + dot() + " FILTER ENVELOPE",
                   layout.envelopeBay.header.toFloat(), body, ink);

    look.drawBay (g, layout.filterBay.area.toFloat());
    look.drawText (g, "FILTER " + dot() + " OUTPUT", layout.filterBay.header.toFloat(), body, ink);
    paintComboCaption (g, layout.filterMode, "FILTER");
    paintComboCaption (g, layout.driveCurve, "CURVE");

    look.drawBay (g, layout.modBay.area.toFloat());
    look.drawText (g, "MODULATION", layout.modBay.header.toFloat(), body, ink);
    paintComboCaption (g, layout.lfoShape, "SHAPE");
    look.drawText (g, "MATRIX", layout.modMatrix.toFloat(), micro, inkMuted);

    look.drawBay (g, layout.fxBay.area.toFloat());
    look.drawText (g, "GLOBAL FX " + dot() + " DELAY " + dot() + " CHORUS " + dot() + " REVERB",
                   layout.fxBay.header.toFloat(), body, ink);
}

void EonMiniEEFEditor::paint (juce::Graphics& g)
{
    const auto layout = eon::layout::makeEditorLayout (getLocalBounds());
    eonLookAndFeel.drawChassis (g, getLocalBounds().toFloat());
    paintHeader (g, layout);
    paintBays (g, layout);
}

void EonMiniEEFEditor::mouseEnter (const juce::MouseEvent& event)
{
    if (auto* slider = dynamic_cast<juce::Slider*> (event.eventComponent))
    {
        readoutSlider = slider;
        refreshReadout();
    }
}

void EonMiniEEFEditor::mouseDown (const juce::MouseEvent& event)
{
    if (event.eventComponent != this)
        return;
    const auto layout = eon::layout::makeEditorLayout (getLocalBounds());
    if (! layout.meter.contains (event.getPosition()))
        return;
    const bool leftCleared = meters[0].clearClip();
    const bool rightCleared = meters[1].clearClip();
    if (leftCleared || rightCleared)
        repaint (layout.meter);
}

void EonMiniEEFEditor::resized()
{
    // Below the minimum the fixed rows overlap by construction, and a resize
    // limit is only a request to the host, so grow back to the minimum.
    if (getHeight() < eon::layout::minimumHeight || getWidth() < eon::layout::minimumWidth)
    {
        setSize (juce::jmax (eon::layout::minimumWidth, getWidth()),
                 juce::jmax (eon::layout::minimumHeight, getHeight()));
        return;
    }

    const auto layout = eon::layout::makeEditorLayout (getLocalBounds());
    oversamplingMode.setBounds (layout.qualityCombo);
    presetMenu.setBounds (layout.patchCombo);
    initButton.setBounds (layout.actionButtons[0]);
    saveButton.setBounds (layout.actionButtons[1]);
    loadButton.setBounds (layout.actionButtons[2]);

    osc1Wave.setBounds (layout.osc1Wave);
    auto heroRowOne = layout.osc1RowTop;
    heroRowOne.setX (layout.osc1Wave.getRight() + (int) eon::style::space3);
    heroRowOne.setRight (layout.osc1RowTop.getRight());
    layOutRow (heroRowOne, { &oscLevel[0], &oscCoarse[0], &oscFine[0] });
    layOutRow (layout.osc1RowBottom, { &oscPhase[0], &oscPan[0], &oscPulseWidth[0] });

    std::array<juce::ComboBox*, 3> laneWaves { &osc2Wave, &osc3Wave, &osc4Wave };
    for (size_t lane = 0; lane < layout.lanes.size(); ++lane)
    {
        laneWaves[lane]->setBounds (layout.lanes[lane].wave);
        const auto oscillator = lane + 1;
        layOutRow (layout.lanes[lane].dialRow,
                   { &oscLevel[oscillator], &oscCoarse[oscillator], &oscFine[oscillator],
                     &oscPhase[oscillator], &oscPan[oscillator], &oscPulseWidth[oscillator] });
    }

    voiceMode.setBounds (layout.voiceMode);
    layOutRow (layout.stripRow, { &unisonVoices, &unisonDetune, &unisonSpread, &unisonPhase, &unisonDrift,
                                  &voiceVariance, &noiseMix, &subOscLevel, &oscSync, &amDepth });

    layOutRow (layout.envelopeRows[0], { &attack, &decay, &sustain, &release, &envCurve });
    layOutRow (layout.envelopeRows[1], { &filterAttack, &filterDecay, &filterSustain, &filterRelease, &filterEnvAmount });

    filterMode.setBounds (layout.filterMode);
    layOutRow (layout.filterRows[0], { &cutoff, &resonance, &filterDrive });
    driveCurveMode.setBounds (layout.driveCurve);
    layOutRow (layout.filterRows[1], { &drive, &ampSaturation, &gain });

    lfoShapeMode.setBounds (layout.lfoShape);
    layOutRow (layout.modRows[0], { &lfoRate, &lfoDepth, &lfoPitch, &velocityAmount });
    layOutRow (layout.modRows[1], { &modAmount[0], &modAmount[1], &modAmount[2], &modAmount[3] });

    layOutRow (layout.fxRow, { &fxWet, &delayTime, &delayFeedback, &delayStereo, &chorusDepth, &chorusRate,
                               &chorusMix, &reverbMix, &reverbModulation });
}
