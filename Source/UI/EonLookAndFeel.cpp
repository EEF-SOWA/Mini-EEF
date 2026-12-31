#include "EonLookAndFeel.h"

#include <cmath>

namespace
{
using namespace eon::style;

constexpr float pi = juce::MathConstants<float>::pi;
constexpr float fillLight = 1.75f * pi;

juce::ColourGradient lit (juce::Colour light, juce::Colour shade, juce::Rectangle<float> area)
{
    return { light, area.getTopLeft(), shade, area.getBottomRight(), false };
}

juce::Path roundedClip (juce::Rectangle<float> area, float radius)
{
    juce::Path path;
    path.addRoundedRectangle (area, radius);
    return path;
}

juce::Path arcPath (juce::Point<float> centre, float radius, float from, float to)
{
    juce::Path path;
    path.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, from, to, true);
    return path;
}

juce::PathStrokeType stroke (float thickness)
{
    return { thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded };
}

void drawInsetFocusRing (juce::Graphics& g, juce::Rectangle<float> area, float radius)
{
    // JUCE clips child buttons and combos to their bounds, so the ring lives inside the control.
    const float ringRadius = juce::jmax (1.5f, radius - 2.0f);
    g.setColour (focusGap);
    g.drawRoundedRectangle (area.reduced (2.0f), ringRadius, 2.0f);
    g.setColour (accent);
    g.drawRoundedRectangle (area.reduced (4.0f), juce::jmax (1.5f, radius - 3.0f), 2.0f);
}

void drawInsetShadow (juce::Graphics& g, juce::Rectangle<float> area, float radius, float depth)
{
    g.saveState();
    g.reduceClipRegion (roundedClip (area, radius));
    juce::ColourGradient top (edgeShadow.withAlpha (0.55f), area.getTopLeft(),
                              edgeShadow.withAlpha (0.0f), area.getTopLeft().translated (0.0f, depth), false);
    g.setGradientFill (top);
    g.fillRect (area.withHeight (depth));
    juce::ColourGradient left (edgeShadow.withAlpha (0.35f), area.getTopLeft(),
                               edgeShadow.withAlpha (0.0f), area.getTopLeft().translated (depth, 0.0f), false);
    g.setGradientFill (left);
    g.fillRect (area.withWidth (depth));
    g.restoreState();
}

void drawWellEdge (juce::Graphics& g, juce::Rectangle<float> area, float radius)
{
    g.setColour (controlBorder);
    g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
}

void drawInsetTopHighlight (juce::Graphics& g, juce::Rectangle<float> area, float radius)
{
    g.saveState();
    g.reduceClipRegion (roundedClip (area, radius));
    g.setColour (edgeLight.withAlpha (0.26f));
    g.fillRect (area.withHeight (1.0f));
    g.setColour (edgeShadow.withAlpha (0.65f));
    g.fillRect (area.withTop (area.getBottom() - 1.0f));
    g.restoreState();
}

void drawRaisedEdge (juce::Graphics& g, juce::Rectangle<float> area, float radius, bool pressed)
{
    g.saveState();
    g.reduceClipRegion (roundedClip (area, radius));
    if (pressed)
    {
        juce::ColourGradient top (edgeShadow.withAlpha (0.50f), area.getTopLeft(),
                                  edgeShadow.withAlpha (0.0f), area.getTopLeft().translated (0.0f, 6.0f), false);
        g.setGradientFill (top);
        g.fillRect (area.withHeight (6.0f));
    }
    else
    {
        g.setColour (edgeLight.withAlpha (0.32f));
        g.fillRect (area.getX() + radius, area.getY() + 1.0f, area.getWidth() - radius * 2.0f, 1.0f);
        g.setColour (edgeShadow.withAlpha (0.55f));
        g.fillRect (area.getX() + radius, area.getBottom() - 2.0f, area.getWidth() - radius * 2.0f, 1.0f);
    }
    g.restoreState();
}

void drawArrow (juce::Graphics& g, juce::Point<float> centre)
{
    juce::Path arrow;
    const float half = 2.5f;
    arrow.startNewSubPath (centre.translated (-half, -half * 1.7f));
    arrow.lineTo (centre.translated (half, 0.0f));
    arrow.lineTo (centre.translated (-half, half * 1.7f));
    g.setColour (controlBorder.withAlpha (0.85f));
    g.strokePath (arrow, stroke (1.5f));
}

}

void EonLookAndFeel::drawText (juce::Graphics& g, const juce::String& text,
                               juce::Rectangle<float> area, const eon::style::TypeToken& token,
                               juce::Colour colour, juce::Justification justification) const
{
    ::eon::style::drawText (g, text, area, token, colour, justification);
}

EonLookAndFeel::EonLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, ink);
    setColour (juce::Slider::textBoxBackgroundColourId, wellShade);
    setColour (juce::Slider::textBoxOutlineColourId, controlBorder);
    setColour (juce::ComboBox::textColourId, inkSecondary);
    setColour (juce::ComboBox::backgroundColourId, wellShade);
    setColour (juce::ComboBox::outlineColourId, controlBorder);
    setColour (juce::ComboBox::arrowColourId, inkSecondary);
    setColour (juce::TextButton::buttonColourId, knobCapShade);
    setColour (juce::TextButton::buttonOnColourId, knobCapLit);
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, ink);
    setColour (juce::Label::textColourId, ink);
    setColour (juce::PopupMenu::backgroundColourId, wellShade);
    setColour (juce::PopupMenu::textColourId, inkSecondary);
    setColour (juce::PopupMenu::headerTextColourId, inkMuted);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, bayLit);
    setColour (juce::PopupMenu::highlightedTextColourId, ink);
    setColour (juce::TooltipWindow::backgroundColourId, bayShade);
    setColour (juce::TooltipWindow::textColourId, ink);
    setColour (juce::TooltipWindow::outlineColourId, controlBorder);
}

//==============================================================================
// Fonts and popup menu
juce::Font EonLookAndFeel::getTextButtonFont (juce::TextButton&, int) { return bodyFont(); }
juce::Font EonLookAndFeel::getComboBoxFont (juce::ComboBox&) { return bodyFont(); }
juce::Font EonLookAndFeel::getLabelFont (juce::Label&) { return bodyFont(); }
juce::Font EonLookAndFeel::getPopupMenuFont() { return popupFont(); }

void EonLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    const auto area = juce::Rectangle<float> ((float) width, (float) height);
    g.setGradientFill (lit (bayLit, wellShade, area));
    g.fillRect (area);
    g.setColour (controlBorder);
    g.drawRoundedRectangle (area.reduced (0.5f), radiusPopup, 1.0f);
}

void EonLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area,
                                                 const juce::String& sectionName)
{
    // JUCE's V2 header calls Font::boldened(), which loses an in-memory face in JUCE 8.
    g.setFont (popupHeaderFont());
    g.setColour (findColour (juce::PopupMenu::headerTextColourId));
    g.drawText (sectionName, area.withTrimmedLeft (12).withTrimmedRight (4),
                juce::Justification::centredLeft, false);
}

//==============================================================================
// Material painters
void EonLookAndFeel::drawChassis (juce::Graphics& g, juce::Rectangle<float> area) const
{
    g.setGradientFill (lit (chassisLit, chassisShade, area));
    g.fillRect (area);
    g.setColour (edgeLight.withAlpha (0.38f));
    g.fillRect (area.getX(), area.getY(), area.getWidth(), 1.0f);
    g.setColour (edgeShadow.withAlpha (0.85f));
    g.fillRect (area.getX(), area.getBottom() - 1.0f, area.getWidth(), 1.0f);
}

void EonLookAndFeel::drawChassisSwatch (juce::Graphics& g, juce::Rectangle<float> area) const
{
    g.setGradientFill (lit (chassisLit, chassisShade, area));
    g.fillRoundedRectangle (area.reduced (0.5f), radiusPanel);
    g.setColour (hairline);
    g.drawRoundedRectangle (area.reduced (0.5f), radiusPanel, 1.0f);
    g.setColour (edgeLight.withAlpha (0.32f));
    g.fillRect (area.getX() + radiusPanel, area.getY() + 1.0f, area.getWidth() - radiusPanel * 2.0f, 1.0f);
}

void EonLookAndFeel::drawBay (juce::Graphics& g, juce::Rectangle<float> area) const
{
    const float radius = radiusPanel;
    g.setGradientFill (lit (bayLit, bayShade, area));
    g.fillRoundedRectangle (area, radius);
    drawInsetTopHighlight (g, area, radius);
    g.setColour (hairline);
    g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
}

void EonLookAndFeel::drawWell (juce::Graphics& g, juce::Rectangle<float> area, float radius) const
{
    g.setGradientFill (lit (wellShade, wellLit, area));
    g.fillRoundedRectangle (area, radius);
    drawInsetShadow (g, area, radius, 5.0f);
    drawWellEdge (g, area, radius);
}

void EonLookAndFeel::drawHairline (juce::Graphics& g, juce::Rectangle<float> area, bool vertical) const
{
    g.setColour (hairline);
    if (vertical)
        g.fillRect (area.getCentreX() - 0.5f, area.getY(), 1.0f, area.getHeight());
    else
        g.fillRect (area.getX(), area.getCentreY() - 0.5f, area.getWidth(), 1.0f);
}

void EonLookAndFeel::drawLamp (juce::Graphics& g, juce::Rectangle<float> area, bool on) const
{
    g.setColour (on ? accent : controlBorder);
    g.fillEllipse (area);
    g.setColour (on ? accentHot.withAlpha (0.65f) : edgeShadow.withAlpha (0.40f));
    const auto core = area.reduced (area.getWidth() * 0.26f);
    g.fillEllipse (on ? core.translated (-area.getWidth() * 0.09f, -area.getWidth() * 0.09f) : core);
}

void EonLookAndFeel::drawSpine (juce::Graphics& g, juce::Rectangle<float> area,
                                const std::array<bool, 4>& sounding) const
{
    drawWell (g, area, radiusInput);

    const std::array<juce::String, 6> labels { "01 OSC", "02 FILTER", "03 ENV", "04 MOD", "05 FX", "OUT" };
    const auto& token = micro;
    const float lineHeight = token.lineHeight;
    const float pipSize = 5.0f, pipGap = 2.5f;
    const auto f = font (token);
    std::array<float, 6> labelWidths {};
    for (size_t index = 0; index < labels.size(); ++index)
        labelWidths[index] = juce::GlyphArrangement::getStringWidth (f, labels[index]);

    const float station0BlockWidth = labelWidths[0] + space2
                                     + (float) sounding.size() * pipSize
                                     + (float) (sounding.size() - 1) * pipGap;
    const float station0Width = juce::jmax (area.getWidth() / (float) labels.size(),
                                            station0BlockWidth + space4);
    const float remainingWidth = (area.getWidth() - station0Width) / (float) (labels.size() - 1);

    for (size_t index = 0; index < labels.size(); ++index)
    {
        const float stationX = index == 0 ? area.getX()
                                          : area.getX() + station0Width + remainingWidth * (float) (index - 1);
        const float stationWidth = index == 0 ? station0Width : remainingWidth;
        const auto station = juce::Rectangle<float> (stationX, area.getY(),
                                                      stationWidth, area.getHeight());
        if (index > 0)
            drawArrow (g, { station.getX(), area.getCentreY() });
        const float labelWidth = labelWidths[index];
        float textX = station.getCentreX() - labelWidth * 0.5f;
        if (index == 0)
            textX = station.getX() + space2;
        drawText (g, labels[index], { textX, area.getCentreY() - lineHeight * 0.5f, labelWidth, lineHeight },
                  token, index == 1 ? ink : inkSecondary);

        if (index == 0)
        {
            const float startX = textX + labelWidth + space2;
            for (size_t pip = 0; pip < sounding.size(); ++pip)
                drawLamp (g, { startX + (float) pip * (pipSize + pipGap),
                               area.getCentreY() - pipSize * 0.5f, pipSize, pipSize }, sounding[pip]);
        }
    }
}

//==============================================================================
// Dial
void EonLookAndFeel::drawDial (juce::Graphics& g, juce::Rectangle<float> area,
                               eon::style::DialGrade grade, State state,
                               const juce::String& caption, float proportion,
                               bool bipolar, const juce::String& dragValue,
                               bool automationPulse, bool inactiveRoute) const
{
    const auto& spec = dialSpec (grade);
    const float diameter = juce::jmin (spec.diameter, juce::jmin (area.getWidth(), area.getHeight() - spec.captionBand));
    if (diameter <= 0.0f)
        return;

    const auto centre = juce::Point<float> (area.getCentreX(), area.getY() + diameter * 0.5f);
    const float radius = diameter * 0.5f;
    const float skirtRadius = radius * 0.79f;
    const float capRadius = skirtRadius * 0.76f;
    const float arcRadius = radius * 0.69f;
    const float tickOuter = radius - 2.0f;
    const float tickMajor = juce::jmax (3.0f, radius * 0.11f);
    const float tickMinor = juce::jmax (2.0f, radius * 0.07f);
    const float startAngle = dialStartAngle;
    const float endAngle = dialEndAngle;
    const float clamped = juce::jlimit (0.0f, 1.0f, proportion);
    const float valueAngle = startAngle + clamped * (endAngle - startAngle);
    const float originAngle = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    const bool dimmed = state == State::disabled;
    const bool muted = dimmed || inactiveRoute;
    const bool stateUnderline = state == State::active ? false
                                : (state == State::automation || automationPulse) && state != State::disabled;

    const auto pointAt = [centre] (float angle, float distance)
    {
        return centre.getPointOnCircumference (distance, angle);
    };
    const auto circle = [centre] (float r)
    {
        return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre);
    };

    if (! dimmed)
    {
        g.setColour (shadow);
        g.fillEllipse (circle (skirtRadius).translated (1.25f, 1.5f));
    }
    else
        g.beginTransparencyLayer (0.38f);

    // Printed 270-degree scale: 11 ticks, major at the ends and twelve o'clock.
    const int tickCount = grade == DialGrade::hero ? 16 : grade == DialGrade::standard ? 12 : 8;
    for (int tick = 0; tick <= tickCount; ++tick)
    {
        const bool end = tick == 0 || tick == tickCount;
        const bool major = end || tick * 2 == tickCount;
        const float angle = startAngle + (float) tick / (float) tickCount * (endAngle - startAngle);
        const float inner = tickOuter - (major ? tickMajor : tickMinor);
        g.setColour (muted ? inkDisabled.withAlpha (0.75f) : (major ? inkMuted : arcRest.withAlpha (0.85f)));
        g.drawLine ({ pointAt (angle, inner), pointAt (angle, tickOuter) }, end ? 1.5f : 1.0f);
    }

    // Knurled dark petrol skirt, lit from the top-left.
    const auto skirtArea = circle (skirtRadius);
    g.setGradientFill ({ knobSkirtLit, skirtArea.getTopLeft(), knobSkirtShade, skirtArea.getBottomRight(), false });
    g.fillEllipse (skirtArea);
    const int ridges = juce::jmax (24, juce::roundToInt (skirtRadius * 2.6f));
    const float ridgeWidth = juce::jmax (0.6f, diameter * 0.010f);
    const float ridgeInner = capRadius + 0.8f;
    const float ridgeOuter = skirtRadius - 1.0f;
    for (int ridge = 0; ridge < ridges; ++ridge)
    {
        const float angle = 2.0f * pi * (float) ridge / (float) ridges;
        // Single 45-degree top-left light; opposite face falls into shade.
        const float facing = 0.5f + 0.5f * std::cos (angle - fillLight);
        g.setColour (knobRimLight.withAlpha (0.06f + 0.26f * facing * facing));
        g.drawLine ({ pointAt (angle, ridgeInner), pointAt (angle, ridgeOuter) }, ridgeWidth);
        g.setColour (edgeShadow.withAlpha (0.12f + 0.28f * (1.0f - facing)));
        g.drawLine ({ pointAt (angle + 0.5f * pi / (float) ridges, ridgeInner),
                      pointAt (angle + 0.5f * pi / (float) ridges, ridgeOuter) }, ridgeWidth);
    }
    g.setColour (muted ? controlBorder.withAlpha (0.55f) : controlBorder);
    g.drawEllipse (skirtArea.reduced (0.5f), 1.0f);

    // Satin cap with a top-left rim light and bottom-right shadow.
    const auto capArea = circle (capRadius);
    g.setColour (shadow.withAlpha (0.55f));
    g.fillEllipse (capArea.translated (0.75f, 1.0f));
    g.setGradientFill ({ knobCapLit, capArea.getTopLeft(), knobCapShade, capArea.getBottomRight(), false });
    g.fillEllipse (capArea);
    g.setColour (edgeShadow.withAlpha (0.72f));
    g.drawEllipse (capArea.reduced (0.5f), 1.0f);
    const float rimWidth = juce::jmax (1.0f, diameter * 0.012f);
    g.setColour (knobRimLight.withAlpha (muted ? 0.35f : 0.85f));
    g.strokePath (arcPath (centre, capRadius - 1.4f, fillLight - 0.24f * pi, fillLight + 0.24f * pi), stroke (rimWidth));
    g.setColour (edgeShadow.withAlpha (0.60f));
    g.strokePath (arcPath (centre, capRadius - 1.4f, fillLight + 0.80f * pi, fillLight + 1.20f * pi), stroke (rimWidth));

    // Pointer: crisp ink bar from inside the cap to the skirt edge.
    const float pointerWidth = grade == DialGrade::hero ? 2.6f : grade == DialGrade::standard ? 2.2f : 2.0f;
    g.setColour (muted ? inkDisabled : ink);
    g.strokePath (arcPath (centre, skirtRadius - 0.4f, valueAngle - (pointerWidth + 2.0f) / skirtRadius,
                           valueAngle + (pointerWidth + 2.0f) / skirtRadius), stroke (pointerWidth));

    // Value arc: arcRest at rest, accent on hover/focus, amber on drag/automation.
    float arcWidth = 1.75f;
    juce::Colour arcColour = arcRest;
    juce::Colour underlineColour = accentWarm;
    switch (state)
    {
        case State::normal:     arcWidth = 1.75f; arcColour = arcRest; underlineColour = accentWarm; break;
        case State::hover:      arcWidth = 2.0f; arcColour = accent; underlineColour = accentWarm; break;
        case State::active:     arcWidth = 2.5f; arcColour = accentWarm; underlineColour = accentWarm; break;
        case State::focus:      arcWidth = 2.0f; arcColour = accent; underlineColour = accentWarm; break;
        case State::automation: arcWidth = 2.0f; arcColour = accentWarm; underlineColour = accentWarm; break;
        case State::disabled:   arcWidth = 1.25f; arcColour = inkDisabled; underlineColour = inkDisabled; break;
    }
    if (inactiveRoute && ! dimmed)
        arcColour = (state == State::hover || state == State::focus) ? inkMuted : arcRest.withAlpha (0.85f);
    if (automationPulse && state != State::disabled && state != State::active)
    {
        arcWidth = 2.0f;
        arcColour = accentWarm;
        underlineColour = accentWarm;
    }
    if (std::abs (valueAngle - originAngle) > 0.01f)
    {
        const float from = juce::jmin (originAngle, valueAngle);
        const float to = juce::jmax (originAngle, valueAngle);
        g.setColour (arcColour);
        g.strokePath (arcPath (centre, arcRadius, from, to), stroke (arcWidth));
    }
    if (dimmed)
        g.endTransparencyLayer();

    if (state == State::focus)
    {
        g.setColour (focusGap);
        g.drawEllipse (circle (radius - 2.0f), 2.0f);
        g.setColour (accent);
        g.drawEllipse (circle (radius - 4.0f), 2.0f);
    }

    const auto captionArea = juce::Rectangle<float> (area.getX(), area.getY() + diameter,
                                                      area.getWidth(), spec.captionBand);
    const auto shown = (state == State::active && dragValue.isNotEmpty()) ? dragValue : caption;
    juce::Colour captionColour = inkSecondary;
    if (dimmed) captionColour = inkDisabled;
    else if (state == State::active || state == State::automation || automationPulse) captionColour = accentWarmHot;
    else if (state == State::hover || state == State::focus || inactiveRoute) captionColour = ink;

    drawText (g, shown, captionArea, spec.caption, captionColour, juce::Justification::centred);

    if (stateUnderline)
    {
        const float textWidth = juce::GlyphArrangement::getStringWidth (captionFont (grade), shown);
        const float underlineWidth = juce::jmin (captionArea.getWidth() - 2.0f, juce::jmax (20.0f, textWidth + 8.0f));
        g.setColour (underlineColour);
        g.fillRect (captionArea.getCentreX() - underlineWidth * 0.5f, captionArea.getBottom() - 3.0f,
                    underlineWidth, 2.0f);
    }
}

//==============================================================================
// Keys and fields
void EonLookAndFeel::drawKey (juce::Graphics& g, juce::Rectangle<float> area,
                              const juce::String& labelText, State state, bool destructive) const
{
    const float radius = radiusInput;
    const bool dimmed = state == State::disabled;
    const bool pressed = state == State::active;
    const bool hovered = state == State::hover || state == State::focus;
    const auto hotBorder = destructive ? clip : accent;

    if (! pressed && ! dimmed)
    {
        g.setColour (shadow);
        g.fillRoundedRectangle (area.translated (0.0f, 1.5f), radius);
    }

    const auto top = dimmed ? bayShade : (pressed ? surfaceLift : bayLit);
    const auto bottom = dimmed ? wellShade : (pressed ? bayLit : bayShade);
    g.setGradientFill (lit (top, bottom, area));
    g.fillRoundedRectangle (area, radius);
    drawRaisedEdge (g, area, radius, pressed);

    if (dimmed)
    {
        g.setColour (controlBorder.withAlpha (0.45f));
        g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    }
    else if (pressed)
    {
        g.setColour (hotBorder);
        g.drawRoundedRectangle (area.reduced (0.75f), radius, 1.5f);
    }
    else if (hovered)
    {
        g.setColour (hotBorder);
        g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    }
    else
    {
        g.setColour (controlBorder);
        g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    }

    if (state == State::focus)
        drawInsetFocusRing (g, area, radius);

    if (labelText.isNotEmpty())
        drawText (g, labelText, area.reduced (2.0f, 0.0f), body,
                  dimmed ? inkDisabled : (destructive && (hovered || pressed) ? accentWarmHot : ink),
                  juce::Justification::centred);
}

void EonLookAndFeel::drawField (juce::Graphics& g, juce::Rectangle<float> area,
                                const juce::String& text, State state, bool presetPulse) const
{
    const float radius = radiusInput;
    drawWell (g, area, radius);

    if (state == State::disabled)
    {
        g.setColour (controlBorder.withAlpha (0.45f));
        g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    }
    else if (state == State::hover)
    {
        g.setColour (accent);
        g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    }
    else if (state == State::active)
    {
        g.setColour (accent);
        g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.5f);
    }
    else
    {
        g.setColour (controlBorder);
        g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    }
    if (presetPulse && state != State::disabled)
    {
        g.setColour (accent);
        g.drawRoundedRectangle (area.reduced (1.0f), radius - 1.0f, 2.0f);
    }

    // Chevron flips up while the popup is open, so open is not just a hue change.
    const auto centre = juce::Point<float> (area.getRight() - space3, area.getCentreY());
    juce::Path chevron;
    const float dir = state == State::active ? -1.0f : 1.0f;
    chevron.startNewSubPath (centre.translated (-space1, dir * -2.0f));
    chevron.lineTo (centre.translated (0.0f, dir * 2.0f));
    chevron.lineTo (centre.translated (space1, dir * -2.0f));
    const auto chevronColour = state == State::disabled ? inkDisabled
                              : state == State::active ? accent
                              : (state == State::hover || state == State::focus) ? ink : inkSecondary;
    g.setColour (chevronColour);
    g.strokePath (chevron, stroke (1.5f));

    if (state == State::focus)
        drawInsetFocusRing (g, area, radius);

    if (text.isNotEmpty())
    {
        const auto textArea = area.withTrimmedLeft (space2).withTrimmedRight (space6);
        const auto textColour = state == State::disabled ? inkDisabled
                              : (state == State::hover || state == State::active || state == State::focus)
                                  ? ink : inkSecondary;
        drawText (g, text, textArea, body, textColour, juce::Justification::centredLeft);
    }
}

//==============================================================================
// Readout and meter
void EonLookAndFeel::drawReadout (juce::Graphics& g, juce::Rectangle<float> area,
                                  const juce::String& titleText, const juce::String& valueText,
                                  bool presetPulse, bool activeDrag) const
{
    drawWell (g, area, radiusPanel);
    g.setColour (presetPulse ? accent : controlBorder);
    g.drawRoundedRectangle (area.reduced (0.5f), radiusPanel, 1.0f);

    const auto titleArea = juce::Rectangle<float> (area.getX() + space2, area.getY() + space1,
                                                    area.getWidth() - space4, micro.lineHeight);
    const auto valueArea = juce::Rectangle<float> (area.getX() + space2, area.getY() + space4,
                                                    area.getWidth() - space4, value.lineHeight);
    drawText (g, titleText, titleArea, micro, inkMuted, juce::Justification::centredLeft);
    drawText (g, valueText, valueArea, eon::style::value, activeDrag ? accentWarmHot : accentHot,
              juce::Justification::centredLeft);
}

void EonLookAndFeel::drawMeterChannel (juce::Graphics& g, juce::Rectangle<float> area,
                                       const juce::String& channel, int litSegments,
                                       int heldSegment, bool clipLatched) const
{
    drawText (g, channel, { area.getX(), area.getY(), space4, area.getHeight() },
              compactCaption, inkMuted, juce::Justification::centredLeft);

    const auto row = juce::Rectangle<float> (area.getX() + space4, area.getCentreY() - 4.0f,
                                              area.getWidth() - space4, 8.0f);
    const float pitch = row.getWidth() / 12.0f;
    const float gap = 2.0f;
    for (int segment = 0; segment < 12; ++segment)
    {
        const auto slot = juce::Rectangle<float> (row.getX() + (float) segment * pitch + gap * 0.5f,
                                                   row.getY(), pitch - gap, row.getHeight());
        const auto lamp = segment <= 8 ? meterNormal : segment <= 10 ? warn : clip;
        const bool heldClip = segment == 11 && heldSegment == 11;
        const bool lit = segment < litSegments || (segment == 11 && (clipLatched || heldClip));
        g.setColour (lit ? lamp : lamp.withAlpha (0.16f));
        g.fillRoundedRectangle (slot, 1.0f);

        // Peak hold is an accent top bar; a held clip segment stays clip-red.
        if (segment == heldSegment && segment < 11 && segment >= 0)
        {
            g.setColour (accent);
            g.fillRect (slot.withHeight (2.0f).reduced (0.0f, 0.0f));
        }
        if (segment == 11 && heldClip)
        {
            g.setColour (clip);
            g.fillRoundedRectangle (slot, 1.0f);
        }
    }
}

void EonLookAndFeel::drawMeter (juce::Graphics& g, juce::Rectangle<float> area,
                                int leftLit, int rightLit, int leftHold, int rightHold,
                                bool leftClip, bool rightClip) const
{
    drawWell (g, area, radiusPanel);
    g.setColour (controlBorder);
    g.drawRoundedRectangle (area.reduced (0.5f), radiusPanel, 1.0f);

    drawText (g, "OUTPUT", { area.getX() + space2, area.getY() + 2.0f, area.getWidth() - space4, micro.lineHeight },
              micro, inkMuted, juce::Justification::centredLeft);

    const float rowHeight = 11.0f;
    const float channelsHeight = rowHeight * 2.0f;
    const float channelsTop = area.getBottom() - 4.0f - channelsHeight;
    drawMeterChannel (g, { area.getX() + space2, channelsTop, area.getWidth() - space4, rowHeight },
                      "L", leftLit, leftHold, leftClip);
    drawMeterChannel (g, { area.getX() + space2, channelsTop + rowHeight, area.getWidth() - space4,
                           rowHeight }, "R", rightLit, rightHold, rightClip);
}

//==============================================================================
// Tabs and toggles
void EonLookAndFeel::drawTab (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& labelText,
                              State state, bool tabActive, bool sounding, bool hiddenAutomation) const
{
    const float radius = radiusInput;
    const bool dimmed = state == State::disabled;
    const bool hovered = state == State::hover || state == State::focus || state == State::active;

    g.setGradientFill (lit (tabActive ? surfaceLift : bayShade, tabActive ? bayLit : wellShade, area));
    g.fillRoundedRectangle (area, radius);
    if (tabActive)
    {
        g.setColour (accent);
        g.fillRoundedRectangle (area.withHeight (2.0f), 1.0f);
    }
    else
    {
        drawInsetShadow (g, area, radius, 3.0f);
    }
    const bool focused = state == State::focus;
    g.setColour ((hovered && ! focused && ! dimmed) ? accent.withAlpha (tabActive ? 0.9f : 0.8f)
                   : (tabActive || focused ? controlBorder : hairline));
    g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    if (state == State::focus)
        drawInsetFocusRing (g, area, radius);

    // Sounding LED pip and optional hidden-automation dot share one slot on the left.
    const float indicator = 5.0f;
    const float leftX = area.getX() + space2;
    if (hiddenAutomation)
    {
        g.setColour (accentWarm);
        g.fillEllipse (leftX + 0.5f, area.getCentreY() - 2.0f, 4.0f, 4.0f);
    }
    else
    {
        g.setColour (sounding ? accent : controlBorder);
        g.fillEllipse (leftX, area.getCentreY() - indicator * 0.5f, indicator, indicator);
    }

    const auto textArea = area.withTrimmedLeft (space2 * 2.0f + indicator).withTrimmedRight (space2);
    const auto textColour = dimmed ? inkDisabled : tabActive ? ink : inkSecondary;
    drawText (g, labelText, textArea, compactCaption, textColour, juce::Justification::centredLeft);
}

void EonLookAndFeel::drawToggle (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& labelText,
                                 State state, bool toggled) const
{
    const float radius = radiusInput;
    const bool dimmed = state == State::disabled;
    const bool hovered = state == State::hover || state == State::focus || state == State::active;

    g.setGradientFill (lit (toggled ? surfaceLift : bayShade, toggled ? bayLit : wellShade, area));
    g.fillRoundedRectangle (area, radius);
    if (toggled)
    {
        g.setColour (accent);
        g.fillRect (area.getX() + radius, area.getY() + 6.0f, 2.0f, area.getHeight() - 10.0f);
    }
    const bool focused = state == State::focus;
    g.setColour ((hovered && ! focused && ! dimmed) ? accent
                  : (toggled || focused ? controlBorder : hairline));
    g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    if (state == State::focus)
        drawInsetFocusRing (g, area, radius);

    drawText (g, labelText, area.withTrimmedLeft (space3 + space1).withTrimmedRight (space2), compactCaption,
              dimmed ? inkDisabled : (toggled || state == State::hover || state == State::focus ? ink : inkSecondary),
              juce::Justification::centredLeft);
}

//==============================================================================
// JUCE control overrides
void EonLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPosProportional, float, float, juce::Slider& slider)
{
    const int gradeValue = slider.getProperties().getWithDefault ("eon.dialGrade",
                                                                  (int) DialGrade::standard);
    const auto grade = static_cast<DialGrade> (juce::jlimit (0, 2, gradeValue));
    const bool dimmed = ! slider.isEnabled();
    const bool dragging = (bool) slider.getProperties().getWithDefault ("eon.dragging", false)
                          || slider.isMouseButtonDown();
    const bool focus = slider.hasKeyboardFocus (true);
    const bool automation = (bool) slider.getProperties().getWithDefault ("eon.automationPulse", false);
    const bool hover = slider.isMouseOverOrDragging (true);
    const bool inactiveRoute = (bool) slider.getProperties().getWithDefault ("eon.inactiveRoute", false);

    State state = State::normal;
    if (dimmed) state = State::disabled;
    else if (dragging) state = State::active;
    else if (focus) state = State::focus;
    else if (hover) state = State::hover;
    const bool automationOverlay = automation && state != State::disabled && state != State::active;

    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
    const auto dragValue = dragging ? slider.getTextFromValue (slider.getValue()) : juce::String();
    drawDial (g, bounds, grade, state, slider.getName(), sliderPosProportional, bipolar, dragValue,
              automationOverlay, inactiveRoute);
}

void EonLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                           bool highlighted, bool down)
{
    State state = State::normal;
    if (! button.isEnabled()) state = State::disabled;
    else if (down) state = State::active;
    else if (button.hasKeyboardFocus (true)) state = State::focus;
    else if (highlighted || button.isMouseOver (true)) state = State::hover;

    const auto bounds = button.getLocalBounds().toFloat();
    if ((bool) button.getProperties().getWithDefault ("eon.tab", false))
    {
        drawTab (g, bounds, button.getButtonText(), state,
                 (bool) button.getProperties().getWithDefault ("eon.tabActive", false)
                     || button.getToggleState(),
                 (bool) button.getProperties().getWithDefault ("eon.tabSounding", false),
                 (bool) button.getProperties().getWithDefault ("eon.tabAutoDot", false));
        return;
    }
    if ((bool) button.getProperties().getWithDefault ("eon.toggle", false))
    {
        drawToggle (g, bounds, button.getButtonText(), state, button.getToggleState());
        return;
    }
    drawKey (g, bounds, {}, state,
             (bool) button.getProperties().getWithDefault ("eon.destructive", false));
}

void EonLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    // Tabs and toggles paint their own captions inside their indicator layout.
    if ((bool) button.getProperties().getWithDefault ("eon.tab", false)
        || (bool) button.getProperties().getWithDefault ("eon.toggle", false))
        return;

    const bool destructive = (bool) button.getProperties().getWithDefault ("eon.destructive", false);
    const bool hot = destructive && button.isEnabled()
                     && (button.isDown() || button.isMouseOver (true) || button.hasKeyboardFocus (true));
    drawText (g, button.getButtonText(), button.getLocalBounds().toFloat().reduced (space1, 0.0f),
              label, button.isEnabled() ? (hot ? accentWarmHot : ink) : inkDisabled, juce::Justification::centred);
}

void EonLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                   int, int, int, int, juce::ComboBox& box)
{
    State state = State::normal;
    if (! box.isEnabled()) state = State::disabled;
    else if (isButtonDown || box.isPopupActive()) state = State::active;
    else if (box.hasKeyboardFocus (true)) state = State::focus;
    else if (box.isMouseOver (true)) state = State::hover;
    const bool presetPulse = (bool) box.getProperties().getWithDefault ("eon.presetPulse", false);
    drawField (g, juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height), {}, state, presetPulse);
}

void EonLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& textLabel)
{
    textLabel.setBounds ((int) space2, 1, box.getWidth() - (int) (space6 + space2), box.getHeight() - 2);
    textLabel.setFont (getComboBoxFont (box));
}
