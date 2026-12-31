#pragma once

#include "../PanelStyle.h"

#include <algorithm>
#include <cmath>

// Pure, state-free preview of the TPT SVF transfer function. Paint only: no
// child components and no DSP state.
namespace eon::displays
{
inline float finiteOr (float value, float fallback) noexcept
{
    return std::isfinite (value) ? value : fallback;
}

struct FilterCurveState
{
    int mode = 0;
    float cutoffHz = 1800.0f;
    float resonance = 0.0f;
    float filterEnvAmount = 0.0f;
    float filterDrive = 0.0f;
    float keyTracking = 0.0f;
};

struct FilterCurvePainter
{
    static constexpr float minHz = 20.0f;
    static constexpr float maxHz = 20000.0f;
    static constexpr float minDb = -24.0f;
    static constexpr float maxDb = 18.0f;

    static juce::Rectangle<float> plot (juce::Rectangle<float> bounds) noexcept
    {
        const float vertical = eon::style::space3;
        const float horizontal = eon::style::space2;
        return bounds.reduced (horizontal, vertical).withTrimmedTop (eon::style::micro.lineHeight);
    }

    static float cutoffHzToX (juce::Rectangle<float> bounds, float hz) noexcept
    {
        const auto area = plot (bounds);
        const auto clamped = juce::jlimit (minHz, maxHz, finiteOr (hz, minHz));
        const auto normalised = std::log (clamped / minHz) / std::log (maxHz / minHz);
        return area.getX() + normalised * area.getWidth();
    }

    static float xToCutoffHz (juce::Rectangle<float> bounds, float x) noexcept
    {
        const auto area = plot (bounds);
        if (area.getWidth() <= 0.0f)
            return minHz;
        const auto t = juce::jlimit (0.0f, 1.0f, (finiteOr (x, area.getX()) - area.getX()) / area.getWidth());
        return juce::jlimit (minHz, maxHz, minHz * std::pow (maxHz / minHz, t));
    }

    static float resonanceToY (juce::Rectangle<float> bounds, float res) noexcept
    {
        const auto area = plot (bounds);
        return area.getBottom() - juce::jlimit (0.0f, 1.0f, finiteOr (res, 0.0f)) * area.getHeight();
    }

    static float yToResonance (juce::Rectangle<float> bounds, float y) noexcept
    {
        const auto area = plot (bounds);
        if (area.getHeight() <= 0.0f)
            return 0.0f;
        return juce::jlimit (0.0f, 1.0f, (area.getBottom() - finiteOr (y, area.getBottom())) / area.getHeight());
    }

    static float dampingForResonance (float res) noexcept
    {
        res = finiteOr (res, 0.0f);
        return juce::jlimit (0.02f, 2.0f,
                             2.0f - 1.92f * res - 0.6f * juce::jmax (0.0f, res - 0.9f));
    }

    static float magnitudeForFrequency (const FilterCurveState& state, float hz) noexcept
    {
        if (! std::isfinite (hz) || ! std::isfinite (state.cutoffHz) || state.cutoffHz <= 0.0f)
            return 0.0f;
        const float frequency = juce::jlimit (minHz, maxHz, hz);
        const float cutoff = juce::jlimit (minHz, maxHz, state.cutoffHz);
        const float r = frequency / cutoff;
        const float damping = dampingForResonance (state.resonance);
        const float r2 = r * r;
        const float oneMinusR2 = 1.0f - r2;
        const float denom = std::sqrt (oneMinusR2 * oneMinusR2 + (damping * r) * (damping * r));
        if (! std::isfinite (denom) || denom <= 1.0e-6f)
            return 0.0f;

        float magnitude = 0.0f;
        switch (juce::jlimit (0, 3, state.mode))
        {
            case 0:  magnitude = 1.0f / denom; break;
            case 1:  magnitude = r2 / denom; break;
            case 2:  magnitude = r / denom; break;
            default: magnitude = 1.0f / (denom * (1.0f + r2)); break;
        }
        if (! std::isfinite (magnitude) || magnitude <= 0.0f)
            return 0.0f;
        return juce::jlimit (minDb, maxDb, 20.0f * std::log10 (magnitude));
    }

    static juce::String modeLabel (int mode)
    {
        switch (juce::jlimit (0, 3, mode))
        {
            case 1:  return "HPF";
            case 2:  return "BPF";
            case 3:  return "LPF24";
            default: return "LPF";
        }
    }

    static void draw (juce::Graphics& g, juce::Rectangle<float> bounds, const FilterCurveState& state)
    {
        using namespace eon::style;
        if (bounds.getWidth() < 2.0f || bounds.getHeight() < 2.0f)
            return;

        g.setGradientFill ({ wellShade, bounds.getTopLeft(), wellLit, bounds.getBottomRight(), false });
        g.fillRoundedRectangle (bounds, radiusInput);
        g.setColour (controlBorder);
        g.drawRoundedRectangle (bounds.reduced (0.5f), radiusInput, 1.0f);
        g.setColour (hairline.withAlpha (0.75f));
        g.fillRect (bounds.getX() + radiusInput, bounds.getY() + 1.0f, bounds.getWidth() - radiusInput * 2.0f, 1.0f);
        g.fillRect (bounds.getX() + 1.0f, bounds.getY() + radiusInput, 1.0f, bounds.getHeight() - radiusInput * 2.0f);

        const auto area = plot (bounds);
        if (area.getWidth() <= 0.0f || area.getHeight() <= 0.0f)
            return;
        const auto valueGutter = area.toNearestInt();

        const auto dbToY = [&area] (float db)
        {
            const float normalised = (db - minDb) / (maxDb - minDb);
            return area.getBottom() - juce::jlimit (0.0f, 1.0f, normalised) * area.getHeight();
        };
        const float zeroDbY = dbToY (0.0f);

        const std::array<float, 3> gridHz { 100.0f, 1000.0f, 10000.0f };
        for (const float hz : gridHz)
        {
            const float x = cutoffHzToX (bounds, hz);
            g.setColour (hairline.withAlpha (0.65f));
            g.drawLine (x, area.getY(), x, area.getBottom(), 1.0f);
        }
        g.setColour (hairline.withAlpha (0.85f));
        g.drawLine (area.getX(), zeroDbY, area.getRight(), zeroDbY, 1.0f);

        const float clampedCutoff = juce::jlimit (minHz, maxHz, finiteOr (state.cutoffHz, 1800.0f));
        const float envAmount = finiteOr (state.filterEnvAmount, 0.0f);
        const bool hasEnv = std::abs (envAmount) > 0.01f;
        const auto targetHz = juce::jlimit (minHz, maxHz, finiteOr (clampedCutoff * std::exp2 (envAmount * 5.0f),
                                                                   clampedCutoff));
        const float cutoffX = cutoffHzToX (bounds, clampedCutoff);

        if (hasEnv)
        {
            const float targetX = cutoffHzToX (bounds, targetHz);
            const auto band = juce::Rectangle<float>::leftTopRightBottom (
                juce::jmin (cutoffX, targetX), area.getY(), juce::jmax (cutoffX, targetX), area.getBottom());
            if (band.getWidth() >= 1.5f)
            {
                g.setColour (accentWarm.withAlpha (0.14f));
                g.fillRect (band);
                g.setColour (accentWarm.withAlpha (0.85f));
                const float targetLine = juce::jlimit (area.getX() + 0.75f, area.getRight() - 0.75f, targetX);
                g.drawLine (targetLine, area.getY() + 1.0f, targetLine, area.getBottom() - 1.0f, 1.25f);
            }
        }

        juce::Path curve, fill;
        const int steps = juce::jmax (32, juce::roundToInt (area.getWidth() * 1.5f));
        for (int i = 0; i <= steps; ++i)
        {
            const float t = (float) i / (float) steps;
            const float hz = minHz * std::pow (maxHz / minHz, t);
            const float y = dbToY (magnitudeForFrequency (state, hz));
            const float x = area.getX() + t * area.getWidth();
            if (i == 0)
            {
                curve.startNewSubPath (x, y);
                fill.startNewSubPath (x, area.getBottom());
                fill.lineTo (x, y);
            }
            else
            {
                curve.lineTo (x, y);
                fill.lineTo (x, y);
            }
        }
        fill.lineTo (area.getRight(), area.getBottom());
        fill.closeSubPath();

        g.saveState();
        g.reduceClipRegion (valueGutter);
        g.setColour (accent.withAlpha (0.12f));
        g.fillPath (fill);
        g.setColour (accent);
        g.strokePath (curve, juce::PathStrokeType (1.75f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
        g.setColour (accent.withAlpha (0.55f));
        g.drawLine (cutoffX, area.getY(), cutoffX, area.getBottom(), 1.0f);
        g.setColour (accentHot);
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ cutoffX, dbToY (
            magnitudeForFrequency (state, clampedCutoff)) }));
        g.restoreState();

        auto badgeRight = bounds.getRight() - space2;
        const float badgeY = bounds.getY() + space1;
        const auto badge = [&] (const juce::String& text, juce::Colour colour)
        {
            const float width = juce::GlyphArrangement::getStringWidth (microFont(), text) + space2 + 4.0f;
            const auto rect = juce::Rectangle<float> (badgeRight - width, badgeY, width, micro.lineHeight + 2.0f);
            g.setColour (wellShade.withAlpha (0.85f));
            g.fillRoundedRectangle (rect, 2.0f);
            g.setColour (hairline);
            g.drawRoundedRectangle (rect.reduced (0.5f), 2.0f, 1.0f);
            eon::style::drawText (g, text, rect, micro, colour, juce::Justification::centred);
            badgeRight = rect.getX() - space1;
        };
        badge (modeLabel (state.mode), accent);
        if (finiteOr (state.filterDrive, 0.0f) > 0.01f)
            badge ("DRV", accentWarm);
        if (finiteOr (state.keyTracking, 0.0f) > 0.01f)
            badge ("KT", accentWarm);
    }
};
}
