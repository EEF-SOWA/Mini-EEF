#pragma once

#include <JuceHeader.h>
#include "../ControlBinder.h"
#include "../EonLookAndFeel.h"
#include "../Displays/WaveformPreview.h"

class OscillatorSection final : public juce::Component
{
public:
    OscillatorSection (const EonLookAndFeel&, EditorControlHost&);

    void paint (juce::Graphics&) override;
    void resized() override;

    void selectOscillator (int index);
    int getActiveOscillator () const { return activeOsc; }
    std::array<bool, 4> getSoundingState () const;
    void syncVisualState ();
    juce::Rectangle<int> getWaveDisplayBounds () const { return waveDisplayBounds; }
    juce::Rectangle<int> getWaveCaptionBounds () const { return waveCaptionBounds; }

private:
    const EonLookAndFeel& look;
    std::array<juce::TextButton, 4> tabs { juce::TextButton ("OSC 1"), juce::TextButton ("OSC 2"),
                                           juce::TextButton ("OSC 3"), juce::TextButton ("OSC 4") };
    std::array<juce::TextButton*, 4> tabPointers { &tabs[0], &tabs[1], &tabs[2], &tabs[3] };
    std::array<juce::ComboBox, 4> oscWave;
    std::array<std::array<juce::Slider, 6>, 4> oscDials;
    juce::ComboBox voiceMode;
    std::array<juce::Slider, 10> utilityDials;
    int activeOsc = 0;

    juce::Rectangle<int> headerBounds, tabBounds, waveCaptionBounds, waveDisplayBounds;
    juce::Rectangle<int> voiceCaptionBounds, dividerBounds, subHeaderBounds, utilityBounds;
    juce::Rectangle<int> waveComboBounds, voiceComboBounds;
    int lastActiveOsc = -1;
    int lastWaveIndex = -1;
    bool lastWaveActive = false;
    float lastPulseWidth = -1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OscillatorSection)
};
