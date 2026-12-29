#pragma once

#include <JuceHeader.h>

// Single source of truth for the daylight console design system. All paint code
// derives from these tokens; alpha variants are created in the painters.
namespace eon::style
{
//==============================================================================
// Colour tokens
inline const juce::Colour chassisLit       { 0xFFE7E8E4 };
inline const juce::Colour chassisShade     { 0xFFCBCFCC };
inline const juce::Colour bayShade         { 0xFF141A1F };
inline const juce::Colour bayLit           { 0xFF242D34 };
inline const juce::Colour wellShade        { 0xFF0B0E11 };
inline const juce::Colour wellLit          { 0xFF12181D };
inline const juce::Colour inkOnLight       { 0xFF13181B };
inline const juce::Colour inkOnLightMuted  { 0xFF46525A };
inline const juce::Colour ink              { 0xFFF0EEE8 };
inline const juce::Colour inkSecondary     { 0xFFBAC4CB };
inline const juce::Colour inkMuted         { 0xFF8E9AA3 };
inline const juce::Colour inkDisabled      { 0xFF6E7D88 };
inline const juce::Colour controlBorder    { 0xFF6E7D88 };
inline const juce::Colour hairline         { 0xFF3B464F };
inline const juce::Colour edgeLight        { 0xFFF4F5F1 };
inline const juce::Colour edgeShadow       { 0xFF0A0C0E };
inline const juce::Colour accent           { 0xFFFF6B3D };
inline const juce::Colour accentHot        { 0xFFFFB08F };
inline const juce::Colour meterNormal      { 0xFFB8C2C9 };
inline const juce::Colour warn             { 0xFFF2B24C };
inline const juce::Colour clip             { 0xFFFF5D55 };
inline const juce::Colour knobSkirtLit     { 0xFF5E6B76 };
inline const juce::Colour knobSkirtShade   { 0xFF222930 };
inline const juce::Colour knobCapLit       { 0xFF3C4751 };
inline const juce::Colour knobCapShade     { 0xFF171D22 };
inline const juce::Colour knobRimLight     { 0xFFB6C2CB };
inline const juce::Colour shadow           { juce::Colour::fromFloatRGBA (0.0f, 0.0f, 0.0f, 0.45f) };
inline const juce::Colour focusGap         { bayShade };

//==============================================================================
// Spacing, radius, motion and fixed layout constants
inline constexpr float space1 = 4.0f;
inline constexpr float space2 = 8.0f;
inline constexpr float space3 = 12.0f;
inline constexpr float space4 = 16.0f;
inline constexpr float space6 = 24.0f;
inline constexpr float space8 = 32.0f;
inline constexpr float labelGap = 6.0f;

inline constexpr float radiusInput = 4.0f;
inline constexpr float radiusPanel = 8.0f;
inline constexpr float radiusPopup = 12.0f;

inline constexpr int motionPressMs = 120;
inline constexpr int motionPopupMs = 170;
inline constexpr int motionDragMs = 20;
inline constexpr int motionAutoMs = 110;
inline constexpr int motionPresetMs = 110;

inline constexpr int headerHeight = 64;
inline constexpr int spineHeight = 24;
inline constexpr int controlHeight = 36;
inline constexpr int rowGap = 12;
inline constexpr int bayPad = 8;

inline constexpr float dialStartAngle = 1.25f * juce::MathConstants<float>::pi;
inline constexpr float dialEndAngle = 2.75f * juce::MathConstants<float>::pi;

//==============================================================================
// Typography: exactly five size steps (10.5 / 11.5 / 13 / 20 / 24).
enum class Weight { regular, semiBold };

struct TypeToken
{
    float size;
    Weight weight;
    float tracking;
    float lineHeight;
    const char* name;
};

inline constexpr TypeToken micro          { 10.5f, Weight::regular,  0.08f, 14.0f, "micro" };
// Same 10.5 px step, heavier cut for compact-grade captions.
inline constexpr TypeToken compactCaption { 10.5f, Weight::semiBold, 0.04f, 14.0f, "compact caption" };
inline constexpr TypeToken label          { 11.5f, Weight::semiBold, 0.03f, 15.0f, "label" };
inline constexpr TypeToken body           { 13.0f, Weight::semiBold, 0.02f, 17.0f, "body" };
inline constexpr TypeToken value          { 20.0f, Weight::semiBold, 0.01f, 24.0f, "value" };
inline constexpr TypeToken title          { 24.0f, Weight::semiBold, 0.04f, 30.0f, "title" };

juce::Font font (float size, Weight weight, float tracking);
inline juce::Font font (const TypeToken& token) { return font (token.size, token.weight, token.tracking); }
juce::Font microFont();
juce::Font compactCaptionFont();
juce::Font labelFont();
juce::Font bodyFont();
juce::Font valueFont();
juce::Font titleFont();
juce::Font popupFont();
juce::Font popupHeaderFont();

//==============================================================================
// Dial grades
enum class DialGrade { hero = 0, primary = 1, standard = 2, compact = 3 };

struct DialSpec
{
    float diameter;
    float captionBand;
    int rowHeight;
    TypeToken caption;
};

inline constexpr float captionBand = 20.0f;

inline constexpr DialSpec dialTable[] = {
    { 92.0f, captionBand, 112, label },
    { 64.0f, captionBand,  84, label },
    { 52.0f, captionBand,  72, label },
    { 40.0f, captionBand,  60, compactCaption },
};

inline constexpr const DialSpec& dialSpec (DialGrade grade) noexcept
{
    return dialTable[static_cast<int> (grade)];
}

inline constexpr float dialDiameter (DialGrade grade) noexcept { return dialSpec (grade).diameter; }
inline constexpr int dialRowHeight (DialGrade grade) noexcept { return dialSpec (grade).rowHeight; }
inline constexpr float dialCaptionBand (DialGrade grade) noexcept { return dialSpec (grade).captionBand; }

juce::Font captionFont (DialGrade grade);
}
