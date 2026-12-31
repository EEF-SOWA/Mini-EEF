#pragma once

#include <JuceHeader.h>
#include "../ControlBinder.h"
#include "../EonLookAndFeel.h"
#include "../PeakMeter.h"

class HeaderBar final : public juce::Component
{
public:
    HeaderBar (const EonLookAndFeel&, EditorControlHost&);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    juce::Rectangle<int> getReadoutBounds() const { return readoutBounds; }
    juce::Rectangle<int> getMeterBounds() const { return meterBounds; }
    void setReadout (const juce::String& readoutTitleText, const juce::String& readoutValueText, bool activeDrag);
    void setPresetPulse (bool active);
    void advanceMeters (float left, float right);

    juce::ComboBox& getPresetMenu() { return presetMenu; }
    juce::TextButton& getInitButton() { return initButton; }
    juce::TextButton& getSaveButton() { return saveButton; }
    juce::TextButton& getLoadButton() { return loadButton; }

    std::function<void (int)> onPresetChosen;
    std::function<void ()> onInitClicked;
    std::function<void ()> onSaveClicked;
    std::function<void ()> onLoadClicked;

private:
    const EonLookAndFeel& look;
    juce::ComboBox oversamplingMode;
    juce::ComboBox presetMenu;
    juce::TextButton saveButton { "SAVE" };
    juce::TextButton loadButton { "LOAD" };
    juce::TextButton initButton { "INIT" };
    juce::TextButton* actionButtons[3] { &initButton, &saveButton, &loadButton };

    std::array<PeakMeter, 2> meters;
    juce::String readoutTitle;
    juce::String readoutValue;
    bool presetPulse = false;
    bool readoutDragging = false;

    juce::Rectangle<int> brandBounds;
    juce::Rectangle<int> qualityCaptionBounds, qualityComboBounds;
    juce::Rectangle<int> patchCaptionBounds, patchComboBounds;
    juce::Rectangle<int> actionsCaptionBounds, actionRowBounds;
    juce::Rectangle<int> readoutBounds;
    juce::Rectangle<int> meterBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderBar)
};
