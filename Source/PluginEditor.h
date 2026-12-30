#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/ControlBinder.h"
#include "UI/EonLookAndFeel.h"
#include "UI/PanelStyle.h"
#include "UI/Sections/HeaderBar.h"
#include "UI/Sections/OscillatorSection.h"
#include "UI/Sections/FilterSection.h"
#include "UI/Sections/EnvelopeSection.h"
#include "UI/Sections/ModulationSection.h"
#include "UI/Sections/FxSection.h"

class EonMiniEEFEditor final : public juce::AudioProcessorEditor, private juce::Timer,
                               public juce::KeyListener
{
public:
    explicit EonMiniEEFEditor (EonMiniEEFProcessor&);
    ~EonMiniEEFEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    void mouseEnter (const juce::MouseEvent&) override;
    using juce::Component::keyPressed;
    bool keyPressed (const juce::KeyPress& key, juce::Component* originatingComponent) override;

    void selectOscillatorTab (int index);
    juce::Rectangle<int> getReadoutBoundsInEditor() const;
    juce::Rectangle<int> getFilterCurveBoundsInEditor() const;
    juce::Component& getFilterSectionComponent();
    OscillatorSection& getOscillatorSectionComponent() { return oscillatorSection; }
    ModulationSection& getModulationSectionComponent() { return modulationSection; }
    HeaderBar& getHeaderBar() { return headerBar; }
    juce::Component* getLastFocusedControlForTest() const noexcept { return lastFocusedControl.getComponent(); }
    void refreshReadout();
    void pulsePreset();

    juce::KeyListener* asKeyListener() { return static_cast<juce::KeyListener*> (this); }
    juce::MouseListener* asMouseListener() { return this; }

private:
    void syncPreviousDialValue (juce::Slider&);
    void syncAllPreviousDialValues();
    void clearAutomationPulses();
    void savePreset();
    void loadPreset();

    EonLookAndFeel eonLookAndFeel;
    juce::TooltipWindow tooltipWindow { this, 700 };
    bool windowSharingConfigured = false;
    int focusOrderCursor = 0;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::vector<juce::Slider*> dials;
    std::vector<double> previousDialValues;

    EonMiniEEFProcessor& pluginProcessor;
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::Slider* readoutSlider = nullptr;
    int presetTicks = 0;
    std::array<bool, 4> oscillatorSounding {};
    juce::Rectangle<int> spineBounds;
    juce::Component::SafePointer<juce::Component> lastFocusedControl;

    EditorControlHost host;
    HeaderBar headerBar;
    OscillatorSection oscillatorSection;
    FilterSection filterSection;
    EnvelopeSection envelopeSection;
    ModulationSection modulationSection;
    FxSection fxSection;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EonMiniEEFEditor)
};
