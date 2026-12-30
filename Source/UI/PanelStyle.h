#pragma once

#include <JuceHeader.h>

// Single source of truth for the petrol-slate console design system. All paint code
// derives from these tokens; alpha variants are created in the painters.
namespace eon::style
{
//==============================================================================
// Colour tokens
inline const juce::Colour wellShade        { 0xFF091319 };
inline const juce::Colour wellLit          { 0xFF0E1C24 };
inline const juce::Colour chassisLit       { 0xFF142733 };
inline const juce::Colour chassisShade     { 0xFF0F1E28 };
inline const juce::Colour bayLit           { 0xFF19303E };
inline const juce::Colour bayShade         { 0xFF132530 };
inline const juce::Colour surfaceLift      { 0xFF203B4B };
inline const juce::Colour knobSkirtLit     { 0xFF395768 };
inline const juce::Colour knobSkirtShade   { 0xFF1B2E3A };
inline const juce::Colour knobCapLit       { 0xFF274150 };
inline const juce::Colour knobCapShade     { 0xFF162833 };
inline const juce::Colour knobRimLight     { 0xFF7CA4B8 };
inline const juce::Colour hairline         { 0xFF2B4959 };
inline const juce::Colour controlBorder    { 0xFF4D7082 };
inline const juce::Colour edgeLight        { 0xFF6B94A8 };
inline const juce::Colour edgeShadow       { 0xFF060D12 };
inline const juce::Colour ink              { 0xFFE8F0F3 };
inline const juce::Colour inkSecondary     { 0xFFAFC7D2 };
inline const juce::Colour inkMuted         { 0xFF7F9EAB };
inline const juce::Colour inkDisabled      { 0xFF4E6A78 };
inline const juce::Colour arcRest          { 0xFF6B9BB0 };
inline const juce::Colour accent           { 0xFF3CC8D4 };
inline const juce::Colour accentHot        { 0xFF85ECF4 };
inline const juce::Colour accentWarm       { 0xFFE89B3C };
inline const juce::Colour accentWarmHot    { 0xFFF6C582 };
inline const juce::Colour meterNormal      { 0xFF4BB6C4 };
inline const juce::Colour warn             { 0xFFE89B3C };
inline const juce::Colour clip             { 0xFFE5534B };
inline const juce::Colour shadow           { juce::Colour::fromFloatRGBA (0.0f, 0.0f, 0.0f, 0.48f) };
inline const juce::Colour focusGap         { wellShade };

//==============================================================================
// Spacing, radius, motion and fixed layout constants
inline constexpr float space1 = 4.0f;
inline constexpr float space2 = 8.0f;
inline constexpr float space3 = 12.0f;
inline constexpr float space4 = 16.0f;
inline constexpr float space5 = 20.0f;
inline constexpr float space6 = 24.0f;
inline constexpr float space8 = 32.0f;
inline constexpr float labelGap = 4.0f;

inline constexpr float radiusInput = 4.0f;
inline constexpr float radiusPanel = 6.0f;
inline constexpr float radiusPopup = 10.0f;

inline constexpr int headerHeight = 60;
inline constexpr int spineHeight = 24;
inline constexpr int controlHeight = 34;
inline constexpr int rowGap = 8;
inline constexpr int bayPad = 8;

inline constexpr int minimumWidth = 1180;
inline constexpr int minimumHeight = 784;
inline constexpr int defaultWidth = 1280;
inline constexpr int defaultHeight = 840;
inline constexpr int maximumWidth = 1600;
inline constexpr int maximumHeight = 1000;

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
enum class DialGrade { hero = 0, standard = 1, utility = 2 };

struct DialSpec
{
    float diameter;
    float captionBand;
    int rowHeight;
    TypeToken caption;
};

inline constexpr float captionBand = 18.0f;

inline constexpr DialSpec dialTable[] = {
    { 76.0f, captionBand, 94, label },
    { 50.0f, captionBand, 68, label },
    { 40.0f, captionBand, 58, compactCaption },
};

inline constexpr const DialSpec& dialSpec (DialGrade grade) noexcept
{
    return dialTable[juce::jlimit (0, 2, static_cast<int> (grade))];
}

inline constexpr float dialDiameter (DialGrade grade) noexcept { return dialSpec (grade).diameter; }
inline constexpr int dialRowHeight (DialGrade grade) noexcept { return dialSpec (grade).rowHeight; }
inline constexpr float dialCaptionBand (DialGrade grade) noexcept { return dialSpec (grade).captionBand; }

juce::Font captionFont (DialGrade grade);
}
