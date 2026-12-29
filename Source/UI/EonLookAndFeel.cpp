#include "EonLookAndFeel.h"

#include <cmath>

namespace
{
using namespace eon::style;

constexpr float pi = juce::MathConstants<float>::pi;

juce::ColourGradient lit (juce::Colour light, juce::Colour shade, juce::Rectangle<float> area)
{
    return { light, area.getTopLeft(), shade, area.getBottomRight(), false };
}

juce::String enDash() { return juce::String::charToString (0x2013); }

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

void drawInsetFocusRing (juce::Graphics& g, juce::Rectangle<float> area, float radius)
{
    // JUCE clips child buttons and combos to their bounds, so the ring lives inside the control.
    const float ringRadius = juce::jmax (1.5f, radius - 2.0f);
    g.setColour (focusGap);
    g.drawRoundedRectangle (area.reduced (1.5f), ringRadius, 1.0f);
    g.setColour (accent);
    g.drawRoundedRectangle (area.reduced (3.0f), ringRadius, 2.0f);
}

void drawInsetShadow (juce::Graphics& g, juce::Rectangle<float> area, float radius, float depth)
{
    g.saveState();
    g.reduceClipRegion (roundedClip (area, radius));
    juce::ColourGradient top (edgeShadow.withAlpha (0.58f), area.getTopLeft(),
                              edgeShadow.withAlpha (0.0f), area.getTopLeft().translated (0.0f, depth), false);
    g.setGradientFill (top);
    g.fillRect (area.withHeight (depth));
    juce::ColourGradient left (edgeShadow.withAlpha (0.42f), area.getTopLeft(),
                               edgeShadow.withAlpha (0.0f), area.getTopLeft().translated (depth, 0.0f), false);
    g.setGradientFill (left);
    g.fillRect (area.withWidth (depth));
    g.restoreState();
}

void drawRecessEdge (juce::Graphics& g, juce::Rectangle<float> area, float radius)
{
    g.setGradientFill ({ edgeShadow.withAlpha (0.75f), area.getTopLeft(),
                         edgeLight.withAlpha (0.28f), area.getBottomRight(), false });
    g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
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
        g.setColour (edgeLight.withAlpha (0.62f));
        g.fillRect (area.getX() + 2.0f, area.getY() + 1.0f, area.getWidth() - 4.0f, 1.0f);
        g.setColour (edgeShadow.withAlpha (0.55f));
        g.fillRect (area.getX() + 2.0f, area.getBottom() - 2.0f, area.getWidth() - 4.0f, 1.0f);
    }
    g.restoreState();
}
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
    g.setGradientFill (lit (wellShade, wellLit, area));
    g.fillRect (area);
    g.setColour (controlBorder.withAlpha (0.75f));
    g.drawRect (area.reduced (0.5f), 1.0f);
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
    g.setColour (edgeLight);
    g.fillRect (area.getX(), area.getY(), area.getWidth(), 1.0f);
    g.setColour (edgeShadow);
    g.fillRect (area.getX(), area.getBottom() - 1.0f, area.getWidth(), 1.0f);
}

void EonLookAndFeel::drawChassisSwatch (juce::Graphics& g, juce::Rectangle<float> area) const
{
    const float radius = radiusPanel;
    g.setColour (shadow);
    g.fillRoundedRectangle (area.translated (1.5f, 1.5f), radius);
    g.setGradientFill (lit (chassisLit, chassisShade, area));
    g.fillRoundedRectangle (area, radius);
    g.setGradientFill ({ edgeLight, area.getTopLeft(), edgeShadow, area.getBottomRight(), false });
    g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    g.setColour (edgeLight.withAlpha (0.70f));
    g.drawLine (area.getX() + radius, area.getY() + 1.5f,
                area.getRight() - radius, area.getY() + 1.5f, 1.0f);
}

void EonLookAndFeel::drawBay (juce::Graphics& g, juce::Rectangle<float> area) const
{
    const float radius = radiusPanel;
    g.setGradientFill (lit (bayShade, bayLit, area));
    g.fillRoundedRectangle (area, radius);
    drawInsetShadow (g, area, radius, 8.0f);
    drawRecessEdge (g, area, radius);
}

void EonLookAndFeel::drawWell (juce::Graphics& g, juce::Rectangle<float> area, float radius) const
{
    g.setGradientFill (lit (wellShade, wellLit, area));
    g.fillRoundedRectangle (area, radius);
    drawInsetShadow (g, area, radius, 6.0f);
    drawRecessEdge (g, area, radius);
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
    if (on)
    {
        g.setColour (accent);
        g.fillEllipse (area);
        if (area.getWidth() >= 8.0f)
        {
            g.setColour (accentHot.withAlpha (0.75f));
            const auto core = area.reduced (area.getWidth() * 0.34f)
                                  .translated (-area.getWidth() * 0.10f, -area.getWidth() * 0.10f);
            g.fillEllipse (core);
        }
    }
    else
    {
        g.setColour (controlBorder);
        g.fillEllipse (area);
        if (area.getWidth() >= 8.0f)
        {
            g.setColour (edgeShadow.withAlpha (0.35f));
            g.drawEllipse (area.reduced (0.5f), 1.0f);
        }
    }
}

void EonLookAndFeel::drawSpine (juce::Graphics& g, juce::Rectangle<float> area,
                                const std::array<bool, 4>& sounding) const
{
    drawWell (g, area, radiusInput);

    const std::array<juce::String, 6> labels {
        "OSC 1" + enDash() + "4", "FILTER", "AMP", "FX", "DRIVE", "OUT"
    };
    const auto font = microFont();
    const float stationWidth = area.getWidth() / 6.0f;
    const float labelLine = micro.lineHeight;
    const float pipSize = 5.0f, pipGap = 2.0f;

    for (size_t index = 0; index < labels.size(); ++index)
    {
        const auto station = juce::Rectangle<float> (area.getX() + stationWidth * (float) index,
                                                      area.getY(), stationWidth, area.getHeight());
        if (index > 0)
        {
            g.setColour (hairline);
            g.fillRect (station.getX(), area.getY() + 5.0f, 1.0f, area.getHeight() - 10.0f);
        }
        g.setColour (controlBorder);
        g.fillRect (station.getCentreX() - 0.5f, area.getY() + 3.0f, 1.0f, 4.0f);

        const auto labelWidth = juce::GlyphArrangement::getStringWidth (font, labels[index]);
        const auto labelRect = juce::Rectangle<float> (0.0f, area.getCentreY() - labelLine * 0.5f,
                                                       labelWidth, labelLine);
        if (index == 0)
        {
            const float pipsWidth = 4.0f * pipSize + 3.0f * pipGap;
            const float groupWidth = labelWidth + 6.0f + pipsWidth;
            const float startX = station.getX() + (stationWidth - groupWidth) * 0.5f;
            drawText (g, labels[index], labelRect.withX (startX), micro, inkSecondary);
            const float pipX = startX + labelWidth + 6.0f;
            for (size_t pip = 0; pip < sounding.size(); ++pip)
            {
                const auto pipRect = juce::Rectangle<float> (pipX + (float) pip * (pipSize + pipGap),
                                                             area.getCentreY() - pipSize * 0.5f,
                                                             pipSize, pipSize);
                drawLamp (g, pipRect, sounding[pip]);
            }
        }
        else
        {
            drawText (g, labels[index], labelRect.withX (station.getCentreX() - labelWidth * 0.5f),
                      micro, inkSecondary);
        }
    }
}

//==============================================================================
// Dial
void EonLookAndFeel::drawDial (juce::Graphics& g, juce::Rectangle<float> area,
                               eon::style::DialGrade grade, State state,
                               const juce::String& caption, float proportion,
                               bool bipolar, const juce::String& dragValue,
                               bool automationPulse) const
{
    const auto& spec = dialSpec (grade);
    const float diameter = juce::jmin (spec.diameter, juce::jmin (area.getWidth(), area.getHeight() - spec.captionBand));
    if (diameter <= 0.0f)
        return;

    const auto centre = juce::Point<float> (area.getCentreX(), area.getY() + diameter * 0.5f);
    const float radius = diameter * 0.5f;
    const float skirtRadius = radius * 0.61f;
    const float capRadius = skirtRadius * 0.78f;
    const float arcRadius = radius * 0.70f;
    const float scaleOuter = radius - 3.4f;
    const float majorLength = juce::jmax (2.4f, radius * 0.10f);
    const float minorLength = juce::jmax (1.5f, radius * 0.065f);
    const float tickWidth = juce::jmax (1.0f, diameter * 0.012f);
    const float lightAngle = 1.75f * pi;
    const float startAngle = dialStartAngle;
    const float endAngle = dialEndAngle;
    const float clamped = juce::jlimit (0.0f, 1.0f, proportion);
    const float valueAngle = startAngle + clamped * (endAngle - startAngle);
    const float originAngle = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    const bool dimmed = state == State::disabled;

    const auto pointAt = [centre] (float angle, float distance)
    {
        return centre.getPointOnCircumference (distance, angle);
    };
    const auto circle = [centre] (float r)
    {
        return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre);
    };

    if (dimmed)
        g.beginTransparencyLayer (0.45f);
    else
    {
        g.setColour (shadow);
        g.fillEllipse (circle (skirtRadius).translated (1.5f, 1.5f));
    }

    // Printed 270-degree scale: 11 ticks, major at the ends and twelve o'clock.
    for (int tick = 0; tick <= 10; ++tick)
    {
        const float angle = startAngle + (float) tick / 10.0f * (endAngle - startAngle);
        const bool major = tick % 5 == 0;
        const float inner = scaleOuter - (major ? majorLength : minorLength);
        g.setColour (major ? inkMuted : controlBorder);
        g.drawLine ({ pointAt (angle, inner), pointAt (angle, scaleOuter) }, tickWidth);
    }

    // Knurled dark aluminium skirt.
    g.setGradientFill (lit (knobSkirtLit, knobSkirtShade, circle (skirtRadius)));
    g.fillEllipse (circle (skirtRadius));
    const int ridges = juce::jmax (28, juce::roundToInt (skirtRadius * 2.4f));
    const float ridgeWidth = juce::jmax (0.6f, diameter * 0.009f);
    const float ridgeInner = capRadius + 0.9f;
    const float ridgeOuter = skirtRadius - 1.1f;
    for (int ridge = 0; ridge < ridges; ++ridge)
    {
        const float angle = 2.0f * pi * (float) ridge / (float) ridges;
        const float facing = 0.5f + 0.5f * std::cos (angle - lightAngle);
        g.setColour (knobSkirtLit.withAlpha (0.12f + 0.30f * facing));
        g.drawLine ({ pointAt (angle, ridgeInner), pointAt (angle, ridgeOuter) }, ridgeWidth);
        g.setColour (edgeShadow.withAlpha (0.18f + 0.20f * (1.0f - facing)));
        g.drawLine ({ pointAt (angle + 0.5f * pi / (float) ridges, ridgeInner),
                      pointAt (angle + 0.5f * pi / (float) ridges, ridgeOuter) }, ridgeWidth);
    }
    g.setColour (controlBorder.withAlpha (0.90f));
    g.drawEllipse (circle (skirtRadius).reduced (0.5f), 1.0f);

    // Satin-anodised cap with a top-left rim light and bottom-right shadow.
    g.setColour (shadow.withAlpha (0.42f));
    g.fillEllipse (circle (capRadius).translated (1.0f, 1.2f));
    g.setGradientFill (lit (knobCapLit, knobCapShade, circle (capRadius)));
    g.fillEllipse (circle (capRadius));
    g.setColour (edgeShadow.withAlpha (0.65f));
    g.drawEllipse (circle (capRadius).reduced (0.5f), 1.0f);
    const float rimWidth = juce::jmax (1.0f, diameter * 0.012f);
    g.setColour (knobRimLight.withAlpha (0.85f));
    g.strokePath (arcPath (centre, capRadius - 1.3f, lightAngle - 0.20f * pi, lightAngle + 0.20f * pi),
                  juce::PathStrokeType (rimWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (edgeShadow.withAlpha (0.60f));
    g.strokePath (arcPath (centre, capRadius - 1.3f, lightAngle + 0.82f * pi, lightAngle + 1.18f * pi),
                  juce::PathStrokeType (rimWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Pointer: proportional ink bar from 18% of the cap to its edge.
    juce::Path pointer;
    pointer.startNewSubPath (pointAt (valueAngle, capRadius * 0.18f));
    pointer.lineTo (pointAt (valueAngle, capRadius - 1.3f));
    g.setColour (dimmed ? inkDisabled : ink);
    g.strokePath (pointer, juce::PathStrokeType (juce::jmax (1.8f, diameter * 0.022f),
                                                 juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Value arc: inkMuted at rest, accent for live/focus/automation.
    float arcWidth = 1.5f;
    juce::Colour arcColour = inkMuted;
    switch (state)
    {
        case State::normal:     arcWidth = 1.5f; arcColour = inkMuted; break;
        case State::hover:      arcWidth = 2.0f; arcColour = accent; break;
        case State::active:     arcWidth = 2.5f; arcColour = accent; break;
        case State::focus:      arcWidth = 2.0f; arcColour = accent; break;
        case State::automation: arcWidth = 2.0f; arcColour = accent; break;
        case State::disabled:   arcWidth = 1.2f; arcColour = inkDisabled; break;
    }
    if (automationPulse && state != State::disabled && state != State::active)
    {
        arcWidth = 2.0f;
        arcColour = accent;
    }
    if (std::abs (valueAngle - originAngle) > 0.01f)
    {
        const float from = juce::jmin (originAngle, valueAngle);
        const float to = juce::jmax (originAngle, valueAngle);
        g.setColour (arcColour);
        g.strokePath (arcPath (centre, arcRadius, from, to),
                      juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (dimmed)
        g.endTransparencyLayer();

    if (state == State::focus)
    {
        g.setColour (accent);
        g.drawEllipse (circle (radius - 1.25f), 2.0f);
    }

    const auto captionArea = juce::Rectangle<float> (area.getX(), area.getY() + diameter,
                                                      area.getWidth(), spec.captionBand);
    const auto font = captionFont (grade);
    const auto shown = (state == State::active && dragValue.isNotEmpty()) ? dragValue : caption;
    juce::Colour captionColour = inkSecondary;
    if (dimmed) captionColour = inkDisabled;
    else if (state == State::hover) captionColour = ink;
    else if (state == State::active) captionColour = accentHot;

    drawText (g, shown, captionArea, spec.caption, captionColour, juce::Justification::centred);

    if ((state == State::automation || automationPulse)
        && state != State::disabled && state != State::active)
    {
        const float textWidth = juce::GlyphArrangement::getStringWidth (font, shown);
        const float underlineWidth = juce::jmin (captionArea.getWidth() - 2.0f, juce::jmax (28.0f, textWidth + 8.0f));
        g.setColour (accent);
        g.fillRect (captionArea.getCentreX() - underlineWidth * 0.5f, captionArea.getBottom() - 3.0f,
                    underlineWidth, 2.0f);
    }
}

//==============================================================================
// Keys and fields
void EonLookAndFeel::drawKey (juce::Graphics& g, juce::Rectangle<float> area,
                              const juce::String& labelText, State state) const
{
    const float radius = radiusInput;
    const bool dimmed = state == State::disabled;
    const bool pressed = state == State::active;
    const bool hovered = state == State::hover;

    if (!pressed && !dimmed)
    {
        g.setColour (shadow);
        g.fillRoundedRectangle (area.translated (1.5f, 1.5f), radius);
    }

    const auto top = dimmed ? bayLit : (pressed ? knobCapShade : knobCapLit);
    const auto bottom = dimmed ? wellShade : (pressed ? knobCapLit : knobCapShade);
    g.setGradientFill (lit (top, bottom, area));
    g.fillRoundedRectangle (area, radius);
    drawRaisedEdge (g, area, radius, pressed);

    if (dimmed)
    {
        g.setColour (controlBorder.withAlpha (0.50f));
        g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    }
    else if (pressed)
    {
        g.setColour (accent);
        g.drawRoundedRectangle (area.reduced (0.75f), radius, 1.5f);
    }
    else if (hovered)
    {
        g.setColour (accent);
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
                  dimmed ? inkDisabled : ink, juce::Justification::centred);
}

void EonLookAndFeel::drawField (juce::Graphics& g, juce::Rectangle<float> area,
                                const juce::String& text, State state, bool presetPulse) const
{
    const float radius = radiusInput;
    drawWell (g, area, radius);

    if (state == State::disabled)
    {
        g.setColour (controlBorder.withAlpha (0.50f));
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
        g.drawRoundedRectangle (area.reduced (0.75f), radius, 1.5f);
    }
    else
    {
        g.setColour (controlBorder);
        g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
    }
    if (presetPulse && state != State::disabled)
    {
        g.setColour (accent);
        g.drawRoundedRectangle (area.reduced (1.0f), radius, 2.0f);
    }

    // Chevron flips up while the popup is open, so open is not just a hue change.
    const auto centre = juce::Point<float> (area.getRight() - 14.0f, area.getCentreY());
    juce::Path chevron;
    const float dir = state == State::active ? -1.0f : 1.0f;
    chevron.startNewSubPath (centre.translated (-4.0f, dir * -2.0f));
    chevron.lineTo (centre.translated (0.0f, dir * 2.0f));
    chevron.lineTo (centre.translated (4.0f, dir * -2.0f));
    const auto chevronColour = state == State::disabled ? inkDisabled
                              : state == State::active ? accent
                              : (state == State::hover || state == State::focus) ? ink : inkSecondary;
    g.setColour (chevronColour);
    g.strokePath (chevron, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

    if (state == State::focus)
        drawInsetFocusRing (g, area, radius);

    if (text.isNotEmpty())
    {
        const auto textArea = area.withTrimmedLeft (10.0f).withTrimmedRight (26.0f);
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
                                  bool presetPulse) const
{
    drawWell (g, area, radiusPanel);
    g.setColour (presetPulse ? accent : controlBorder);
    g.drawRoundedRectangle (area.reduced (0.5f), radiusPanel, 1.0f);

    const auto titleArea = juce::Rectangle<float> (area.getX() + 10.0f, area.getY() + 4.0f,
                                                    area.getWidth() - 20.0f, micro.lineHeight);
    const auto valueArea = juce::Rectangle<float> (area.getX() + 10.0f, area.getY() + 18.0f,
                                                    area.getWidth() - 20.0f, value.lineHeight);
    drawText (g, titleText, titleArea, micro, inkMuted, juce::Justification::centredLeft);
    drawText (g, valueText, valueArea, eon::style::value, accentHot, juce::Justification::centredLeft);
}

void EonLookAndFeel::drawMeterChannel (juce::Graphics& g, juce::Rectangle<float> area,
                                       const juce::String& channel, int litSegments,
                                       int heldSegment, bool clipLatched) const
{
    drawText (g, channel, { area.getX(), area.getY(), 16.0f, area.getHeight() },
              micro, inkMuted, juce::Justification::centredLeft);

    const auto row = juce::Rectangle<float> (area.getX() + 20.0f, area.getCentreY() - 4.0f,
                                              area.getWidth() - 20.0f, 8.0f);
    const float pitch = row.getWidth() / 12.0f;
    for (int segment = 0; segment < 12; ++segment)
    {
        const auto slot = juce::Rectangle<float> (row.getX() + (float) segment * pitch + 1.0f,
                                                   row.getY(), pitch - 2.0f, row.getHeight());
        const auto lamp = segment <= 8 ? meterNormal : segment <= 10 ? warn : clip;
        const bool heldClip = segment == 11 && heldSegment == 11;
        const bool lit = segment < litSegments || (segment == 11 && (clipLatched || heldClip));
        g.setColour (lit ? lamp : lamp.withAlpha (0.18f));
        g.fillRoundedRectangle (slot, 2.0f);

        // Peak hold is an accent bar; the clip segment stays clip-red even when held.
        if (segment == heldSegment && segment < 11)
        {
            g.setColour (accent);
            g.fillRoundedRectangle (slot.withHeight (2.0f), 1.0f);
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

    drawText (g, "OUTPUT", { area.getX() + 8.0f, area.getY() + 2.0f, area.getWidth() - 16.0f, micro.lineHeight },
              micro, inkMuted, juce::Justification::centredLeft);

    drawMeterChannel (g, { area.getX() + 8.0f, area.getY() + 15.0f, area.getWidth() - 16.0f, 14.0f },
                      "L", leftLit, leftHold, leftClip);
    drawMeterChannel (g, { area.getX() + 8.0f, area.getY() + 31.0f, area.getWidth() - 16.0f, 14.0f },
                      "R", rightLit, rightHold, rightClip);
}

//==============================================================================
// Text helper
void EonLookAndFeel::drawText (juce::Graphics& g, const juce::String& text,
                               juce::Rectangle<float> area, const eon::style::TypeToken& token,
                               juce::Colour colour, juce::Justification justification) const
{
    g.setFont (eon::style::font (token));
    g.setColour (colour);
    g.drawText (text, area, justification, false);
}

//==============================================================================
// JUCE control overrides
void EonLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPosProportional, float, float, juce::Slider& slider)
{
    const int gradeValue = slider.getProperties().getWithDefault ("eon.dialGrade",
                                                                  (int) DialGrade::standard);
    const auto grade = static_cast<DialGrade> (juce::jlimit (0, 3, gradeValue));
    const bool dimmed = ! slider.isEnabled();
    const bool dragging = (bool) slider.getProperties().getWithDefault ("eon.dragging", false)
                          || slider.isMouseButtonDown();
    const bool focus = slider.hasKeyboardFocus (true);
    const bool automation = (bool) slider.getProperties().getWithDefault ("eon.automationPulse", false);
    const bool hover = slider.isMouseOverOrDragging (true);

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
              automationOverlay);
}

void EonLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                           bool highlighted, bool down)
{
    State state = State::normal;
    if (! button.isEnabled()) state = State::disabled;
    else if (down) state = State::active;
    else if (button.hasKeyboardFocus (true)) state = State::focus;
    else if (highlighted || button.isMouseOver (true)) state = State::hover;
    drawKey (g, button.getLocalBounds().toFloat(), {}, state);
}

void EonLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    drawText (g, button.getButtonText(), button.getLocalBounds().toFloat().reduced (2.0f, 0.0f),
              body, button.isEnabled() ? ink : inkDisabled, juce::Justification::centred);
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
    textLabel.setBounds (10, 1, box.getWidth() - 36, box.getHeight() - 2);
    textLabel.setFont (getComboBoxFont (box));
}
