#pragma once

#include <JuceHeader.h>
#include "PanelStyle.h"

// Production material and state system for the neo-retro technical console. The JUCE
// overrides and the standalone style tile call the same painters.
namespace eon::style
{
inline void drawText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                      const TypeToken& token, juce::Colour colour,
                      juce::Justification justification = juce::Justification::centredLeft)
{
    g.setFont (font (token));
    g.setColour (colour);
    g.drawText (text, area, justification, false);
}
}

class EonLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    enum class State { normal, hover, active, focus, automation, disabled };

    EonLookAndFeel();

    //==========================================================================
    // JUCE overrides
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>& area,
                                     const juce::String& sectionName) override;

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getPopupMenuFont() override;

    //==========================================================================
    // Shared painters (JUCE overrides and UiStyleTile use these directly)
    void drawChassis (juce::Graphics&, juce::Rectangle<float> area) const;
    void drawChassisSwatch (juce::Graphics&, juce::Rectangle<float> area) const;
    void drawBay (juce::Graphics&, juce::Rectangle<float> area) const;
    void drawWell (juce::Graphics&, juce::Rectangle<float> area,
                   float radius = eon::style::radiusPanel) const;
    void drawHairline (juce::Graphics&, juce::Rectangle<float> area, bool vertical = false) const;
    void drawSpine (juce::Graphics&, juce::Rectangle<float> area,
                    const std::array<bool, 4>& sounding) const;

    void drawDial (juce::Graphics&, juce::Rectangle<float> area, eon::style::DialGrade grade,
                   State state, const juce::String& caption, float proportion,
                   bool bipolar = false, const juce::String& dragValue = {},
                   bool automationPulse = false, bool inactiveRoute = false) const;
    void drawKey (juce::Graphics&, juce::Rectangle<float> area, const juce::String& labelText,
                  State state, bool destructive = false) const;
    void drawField (juce::Graphics&, juce::Rectangle<float> area, const juce::String& text,
                    State state, bool presetPulse = false) const;
    void drawReadout (juce::Graphics&, juce::Rectangle<float> area, const juce::String& titleText,
                      const juce::String& valueText, bool presetPulse = false,
                      bool activeDrag = false) const;
    void drawMeter (juce::Graphics&, juce::Rectangle<float> area, int leftLit, int rightLit,
                    int leftHold, int rightHold, bool leftClip, bool rightClip) const;
    void drawMeterChannel (juce::Graphics&, juce::Rectangle<float> area, const juce::String& channel,
                           int litSegments, int heldSegment, bool clipLatched) const;
    void drawLamp (juce::Graphics&, juce::Rectangle<float> area, bool on) const;
    void drawTab (juce::Graphics&, juce::Rectangle<float> area, const juce::String& labelText,
                  State state, bool tabActive, bool sounding, bool hiddenAutomation = false) const;
    void drawToggle (juce::Graphics&, juce::Rectangle<float> area, const juce::String& labelText,
                     State state, bool toggled) const;

    void drawText (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area,
                   const eon::style::TypeToken& token, juce::Colour colour,
                   juce::Justification justification = juce::Justification::centredLeft) const;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EonLookAndFeel)
};
