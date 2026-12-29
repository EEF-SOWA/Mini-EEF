#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/EditorLayout.h"
#include "UI/EonLookAndFeel.h"
#include "UI/PanelStyle.h"
#include "UI/PeakMeter.h"
#include "UI/ValueText.h"

class EonMiniEEFEditor final : public juce::AudioProcessorEditor, private juce::Timer, public juce::KeyListener
{
public:
    explicit EonMiniEEFEditor (EonMiniEEFProcessor&);
    ~EonMiniEEFEditor() override { stopTimer(); setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    using juce::Component::keyPressed;
    bool keyPressed (const juce::KeyPress& key, juce::Component* originatingComponent) override;

private:
    EonLookAndFeel eonLookAndFeel;
    juce::TooltipWindow tooltipWindow { this, 700 };
    bool windowSharingConfigured = false;
    int focusOrderCursor = 0;

    void bindCombo (juce::ComboBox&, const char* paramId, const juce::String& caption,
                    const juce::StringArray& items, const juce::String& tooltip);
    void bindDial (juce::Slider&, const char* paramId, const juce::String& caption,
                   eon::style::DialGrade grade, const juce::String& readoutName = {});
    void prepareButton (juce::TextButton&, const juce::String& tooltip);
    void syncPreviousDialValue (juce::Slider&);
    void syncAllPreviousDialValues();
    void clearAutomationPulses();
    void savePreset();
    void loadPreset();
    void pulsePreset();
    void refreshReadout();
    void paintHeader (juce::Graphics&, const eon::layout::Editor&) const;
    void paintBays (juce::Graphics&, const eon::layout::Editor&) const;
    void paintComboCaption (juce::Graphics&, const juce::Rectangle<int>& control,
                            const juce::String& caption) const;

    EonMiniEEFProcessor& pluginProcessor;
    juce::ComboBox osc1Wave, osc2Wave, osc3Wave, osc4Wave, voiceMode, filterMode, driveCurveMode, lfoShapeMode;
    juce::ComboBox oversamplingMode;
    juce::ComboBox presetMenu;
    juce::TextButton initButton { "INIT" }, saveButton { "SAVE" }, loadButton { "LOAD" };
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::array<juce::Slider, 4> oscLevel, oscCoarse, oscFine, oscPhase, oscPan, oscPulseWidth;
    juce::Slider noiseMix, subOscLevel, oscSync, amDepth, unisonVoices, unisonDetune, unisonSpread, unisonPhase, unisonDrift, voiceVariance, attack, decay, sustain, release, envCurve, filterAttack, filterDecay, filterSustain, filterRelease, filterEnvAmount, cutoff, resonance, filterDrive, gain, drive, ampSaturation;
    juce::Slider lfoRate, lfoDepth, lfoPitch, velocityAmount;
    std::array<juce::Slider, 4> modAmount;
    juce::Slider fxWet, delayTime, delayFeedback, delayStereo, chorusDepth, chorusRate, chorusMix, reverbMix, reverbModulation;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<juce::Slider*> dials;
    std::vector<double> previousDialValues;
    // Follows the control under the pointer and keeps showing the last one.
    juce::Slider* readoutSlider = &oscLevel[0];
    juce::String readoutTitle, readoutValue;
    std::array<bool, 4> oscillatorSounding {};
    std::array<PeakMeter, 2> meters;
    int presetTicks = 0;
    juce::Component* lastFocusedControl = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EonMiniEEFEditor)
};
