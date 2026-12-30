#pragma once

#include <JuceHeader.h>
#include "../ControlBinder.h"
#include "../EonLookAndFeel.h"
#include "../Displays/FilterCurvePainter.h"

class FilterSection final : public juce::Component
{
public:
    FilterSection (const EonLookAndFeel&, EditorControlHost&);
    ~FilterSection () override { cancelCurveDrag (false); }

    void paint (juce::Graphics&) override;
    void resized () override;
    void visibilityChanged () override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    juce::Rectangle<int> getCurveBounds () const { return curveBounds; }
    void refreshCurveIfNeeded (float filterEnvAmount);
    void cancelCurveDrag (bool notifyUi = true);

private:
    void applyCurveDrag (const juce::MouseEvent&, bool startGesture);

    const EonLookAndFeel& look;
    EditorControlHost& host;
    juce::ComboBox filterMode;
    juce::Slider cutoff { "CUTOFF" };
    juce::Slider resonance { "RESO" };
    juce::Slider filterDrive { "FLT DRV" };
    juce::Slider keyTracking { "KEY TRK" };
    juce::ComboBox driveCurveMode;
    juce::Slider drive { "DRIVE" };
    juce::Slider ampSaturation { "SAT" };
    juce::Slider gain { "OUTPUT" };

    juce::Rectangle<int> headerBounds, curveBounds, filterCaptionBounds, curveCaptionBounds;
    juce::Rectangle<int> filterComboBounds, driveComboBounds;
    float lastFilterEnvAmount = 0.0f;
    int lastMode = 0;
    float lastCutoff = 0.0f;
    float lastResonance = 0.0f;
    float lastKeyTracking = 0.0f;
    float lastFilterDrive = -1.0f;
    bool draggingCurve = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FilterSection)
};
