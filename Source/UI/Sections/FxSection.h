#pragma once

#include <JuceHeader.h>
#include "../ControlBinder.h"
#include "../EonLookAndFeel.h"

class FxSection final : public juce::Component
{
public:
    FxSection (const EonLookAndFeel&, EditorControlHost&);

    void paint (juce::Graphics&) override;
    void resized () override;

private:
    const EonLookAndFeel& look;
    juce::Slider fxWet { "FX WET" };
    juce::Slider delayTime { "DLY TIME" }, delayFeedback { "DLY FDBK" }, delayStereo { "DLY WIDE" };
    juce::Slider chorusDepth { "CHO DEPTH" }, chorusRate { "CHO RATE" }, chorusMix { "CHO MIX" };
    juce::Slider reverbMix { "REVERB" }, reverbModulation { "RVB MOD" };

    juce::Rectangle<int> headerBounds;
    std::array<juce::Rectangle<int>, 3> dividerBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxSection)
};
