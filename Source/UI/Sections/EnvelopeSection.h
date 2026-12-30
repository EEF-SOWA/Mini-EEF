#pragma once

#include <JuceHeader.h>
#include "../ControlBinder.h"
#include "../EonLookAndFeel.h"
#include "../Displays/EnvelopeCurvePainter.h"

class EnvelopeSection final : public juce::Component
{
public:
    EnvelopeSection (const EonLookAndFeel&, EditorControlHost&);

    void paint (juce::Graphics&) override;
    void resized () override;

    void refreshCurveIfNeeded ();

private:
    const EonLookAndFeel& look;
    std::array<juce::Slider, 5> ampDials;
    std::array<juce::Slider, 5> filterDials;
    juce::Rectangle<int> headerBounds, displayBounds, ampRowBounds, filterRowBounds;
    bool hasDisplay = false;

    float lastAttack = 0.0f, lastDecay = 0.0f, lastSustain = 0.0f, lastRelease = 0.0f;
    float lastEnvCurve = 0.0f, lastFilterAttack = 0.0f, lastFilterDecay = 0.0f;
    float lastFilterSustain = 0.0f, lastFilterRelease = 0.0f, lastFilterEnvAmount = 0.0f;
    bool hasSnapshot = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EnvelopeSection)
};
