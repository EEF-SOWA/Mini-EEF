#pragma once

#include <JuceHeader.h>
#include "../ControlBinder.h"
#include "../EonLookAndFeel.h"

class ModulationSection final : public juce::Component
{
public:
    ModulationSection (const EonLookAndFeel&, EditorControlHost&);

    void paint (juce::Graphics&) override;
    void resized () override;

    void syncDynamicStates ();
    const std::array<juce::Rectangle<int>, 4>& getSlotCardBounds () const { return slotCardBounds; }
    const std::array<juce::Rectangle<int>, 4>& getSlotIndexBounds () const { return slotIndexBounds; }
    const std::array<juce::Rectangle<int>, 4>& getSlotArrowBounds () const { return slotArrowBounds; }
    const juce::ComboBox& getModSource (size_t slot) const { return modSource[slot]; }
    const juce::ComboBox& getModDestination (size_t slot) const { return modDestination[slot]; }
    const juce::Slider& getModAmount (size_t slot) const { return modAmount[slot]; }

private:
    const EonLookAndFeel& look;
    juce::AudioProcessorValueTreeState& apvts;

    juce::ComboBox lfoShapeMode;
    juce::TextButton lfoSyncButton { "SYNC" };
    juce::ComboBox lfoDivisionMode;
    std::array<juce::Slider, 4> lfoDials;
    std::array<juce::ComboBox, 4> modSource;
    std::array<juce::ComboBox, 4> modDestination;
    std::array<juce::Slider, 4> modAmount;

    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> shapeCaptionBounds, shapeComboBounds;
    juce::Rectangle<int> divCaptionBounds, divComboBounds;
    juce::Rectangle<int> lfoRowBounds;
    juce::Rectangle<int> dividerBounds, matrixHeaderBounds;
    std::array<juce::Rectangle<int>, 4> slotCardBounds, slotIndexBounds,
                                          slotSrcBounds, slotArrowBounds, slotDstBounds, slotAmountBounds;
    bool wasSynced = false;
    bool wasSyncedInitialised = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModulationSection)
};
