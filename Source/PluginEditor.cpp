#include "PluginEditor.h"
#include "FactoryPresets.h"
#include <cmath>

#if JUCE_MAC
#include <objc/message.h>
#include <objc/runtime.h>
#endif

using namespace eon::style;

EonMiniEEFEditor::EonMiniEEFEditor (EonMiniEEFProcessor& p)
    : AudioProcessorEditor (p),
      pluginProcessor (p),
      host { p.apvts, asKeyListener (), asMouseListener (), focusOrderCursor, dials, sliderAttachments, comboAttachments, buttonAttachments,
             [this] (juce::Slider& slider)
             {
                 syncPreviousDialValue (slider);
                 readoutSlider = &slider;
                 refreshReadout();
             },
             [this] (juce::Slider& slider)
             {
                 syncPreviousDialValue (slider);
                 if (readoutSlider == &slider)
                     refreshReadout();
             } },
      headerBar (eonLookAndFeel, host),
      oscillatorSection (eonLookAndFeel, host),
      filterSection (eonLookAndFeel, host),
      envelopeSection (eonLookAndFeel, host),
      modulationSection (eonLookAndFeel, host),
      fxSection (eonLookAndFeel, host)
{
    addAndMakeVisible (headerBar);
    addAndMakeVisible (oscillatorSection);
    addAndMakeVisible (filterSection);
    addAndMakeVisible (envelopeSection);
    addAndMakeVisible (modulationSection);
    addAndMakeVisible (fxSection);

    setLookAndFeel (&eonLookAndFeel);
    setOpaque (true);

    headerBar.onPresetChosen = [this] (int presetIndex)
    {
        FactoryPresets::apply (pluginProcessor, presetIndex);
        pulsePreset();
    };
    headerBar.onInitClicked = [this]
    {
        FactoryPresets::apply (pluginProcessor, 0);
        headerBar.getPresetMenu().setSelectedItemIndex (0, juce::dontSendNotification);
        pulsePreset();
    };
    headerBar.onSaveClicked = [this] { savePreset(); };
    headerBar.onLoadClicked = [this] { loadPreset(); };

    oscillatorSection.selectOscillator (0);
    syncAllPreviousDialValues();
    readoutSlider = dials.empty() ? nullptr : dials.front();

    // Keep every physical control visible, but never shrink the panel into an
    // overlapping layout. Hosts can still scale beyond this minimum.
    setResizable (true, true);
    setResizeLimits (minimumWidth, minimumHeight, maximumWidth, maximumHeight);
    setSize (defaultWidth, defaultHeight);
    timerCallback();
    startTimerHz (30);
}

EonMiniEEFEditor::~EonMiniEEFEditor()
{
    stopTimer();
    filterSection.cancelCurveDrag (false);
    // Attachment listeners must leave the section sliders before the sliders are destroyed.
    sliderAttachments.clear();
    comboAttachments.clear();
    buttonAttachments.clear();
    setLookAndFeel (nullptr);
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

void EonMiniEEFEditor::mouseEnter (const juce::MouseEvent& event)
{
    auto* slider = dynamic_cast<juce::Slider*> (event.eventComponent);
    if (slider == nullptr || slider == readoutSlider)
        return;
    readoutSlider = slider;
    refreshReadout();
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

    // Keyboard focus rings are painted by the LookAndFeel; repaint on focus changes.
    juce::Component* focused = juce::Component::getCurrentlyFocusedComponent();
    juce::Component* control = nullptr;
    if (focused != nullptr && this->isParentOf (focused))
    {
        for (auto* probe = focused; probe != nullptr && probe != this; probe = probe->getParentComponent())
        {
            if (dynamic_cast<juce::Slider*> (probe) != nullptr
                || dynamic_cast<juce::ComboBox*> (probe) != nullptr
                || dynamic_cast<juce::Button*> (probe) != nullptr)
            {
                control = probe;
                break;
            }
            auto* parent = probe->getParentComponent();
            if (parent != nullptr && parent->getParentComponent() == this)
                control = probe;
        }
    }
    if (control != lastFocusedControl.getComponent())
    {
        if (lastFocusedControl != nullptr)
            lastFocusedControl->repaint();
        if (control != nullptr)
            control->repaint();
        lastFocusedControl = control;
    }

    headerBar.advanceMeters (pluginProcessor.consumePeakLeft(), pluginProcessor.consumePeakRight());

    const bool presetPulseWasActive = presetTicks > 0;
    if (presetTicks > 0)
    {
        --presetTicks;
        if (presetTicks == 0)
            headerBar.setPresetPulse (false);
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

    oscillatorSection.syncVisualState();
    modulationSection.syncDynamicStates();
    const auto* envAmount = pluginProcessor.apvts.getRawParameterValue (ParamIDs::filterEnvAmount);
    filterSection.refreshCurveIfNeeded (envAmount != nullptr ? envAmount->load () : 0.0f);
    envelopeSection.refreshCurveIfNeeded();
    refreshReadout();

    const auto sounding = oscillatorSection.getSoundingState();
    if (sounding != oscillatorSounding)
    {
        oscillatorSounding = sounding;
        repaint (spineBounds);
    }
}

void EonMiniEEFEditor::refreshReadout()
{
    if (readoutSlider == nullptr)
        return;
    const bool activeDrag = (bool) readoutSlider->getProperties().getWithDefault ("eon.dragging", false)
                            || readoutSlider->isMouseButtonDown();
    headerBar.setReadout (readoutSlider->getTitle(),
                          readoutSlider->getTextFromValue (readoutSlider->getValue ()), activeDrag);
}

void EonMiniEEFEditor::pulsePreset()
{
    clearAutomationPulses();
    syncAllPreviousDialValues();
    presetTicks = 3;
    headerBar.setPresetPulse (true);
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

void EonMiniEEFEditor::selectOscillatorTab (int index)
{
    oscillatorSection.selectOscillator (index);
}

juce::Rectangle<int> EonMiniEEFEditor::getReadoutBoundsInEditor() const
{
    return headerBar.getReadoutBounds().translated (headerBar.getX(), headerBar.getY());
}

juce::Rectangle<int> EonMiniEEFEditor::getFilterCurveBoundsInEditor() const
{
    return filterSection.getCurveBounds().translated (filterSection.getX(), filterSection.getY());
}

juce::Component& EonMiniEEFEditor::getFilterSectionComponent()
{
    return filterSection;
}

void EonMiniEEFEditor::paint (juce::Graphics& g)
{
    eonLookAndFeel.drawChassis (g, getLocalBounds().toFloat());
    eonLookAndFeel.drawSpine (g, spineBounds.toFloat(), oscillatorSounding);
}

void EonMiniEEFEditor::resized()
{
    // Below the minimum the fixed rows overlap by construction, and a resize
    // limit is only a request to the host, so grow back to the minimum.
    if (getHeight() < minimumHeight || getWidth() < minimumWidth)
    {
        setSize (juce::jmax (minimumWidth, getWidth()), juce::jmax (minimumHeight, getHeight()));
        return;
    }

    auto area = getLocalBounds();
    const int headerH = juce::jmin (area.getHeight(), headerHeight);
    headerBar.setBounds (area.removeFromTop (headerH));
    // Reserve the outer bottom margin first so the FX bay keeps its 8 px gap below row 2.
    const int bottomMargin = (int) space2;
    area = area.reduced ((int) space4, 0);
    const int spineH = juce::jmin (area.getHeight(), spineHeight);
    spineBounds = area.removeFromTop (spineH);
    area.removeFromTop (juce::jmin (area.getHeight(), rowGap));
    area.removeFromBottom (bottomMargin);
    const int fxHeight = juce::jmin (area.getHeight (), 96);
    fxSection.setBounds (area.removeFromBottom (fxHeight));
    area.removeFromBottom (juce::jmin (area.getHeight(), rowGap));
    const int rowGapPx = juce::jmin (area.getHeight (), rowGap);
    const int availableH = juce::jmax (0, area.getHeight () - rowGapPx);
    const int baseRow1H = 328;
    const int baseRow2H = 244;
    const int extraH = juce::jmax (0, availableH - baseRow1H - baseRow2H);
    const int row1H = juce::jmax (1, baseRow1H + extraH * 55 / 100);
    const int row2H = juce::jmax (1, availableH - row1H);
    auto rows = area;
    auto row1 = rows.removeFromTop (row1H);
    rows.removeFromTop (rowGapPx);
    auto row2 = rows.removeFromTop (row2H);

    const int row1W = row1.getWidth() - rowGap;
    const int oscW = juce::jmax (1, row1W * 54 / 100);
    oscillatorSection.setBounds (row1.removeFromLeft (oscW));
    row1.removeFromLeft (rowGap);
    filterSection.setBounds (row1);

    const int row2W = row2.getWidth() - rowGap;
    const int envW = juce::jmax (1, row2W * 30 / 100);
    envelopeSection.setBounds (row2.removeFromLeft (envW));
    row2.removeFromLeft (rowGap);
    modulationSection.setBounds (row2);
}
