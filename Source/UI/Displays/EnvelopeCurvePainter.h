#pragma once

#include "../PanelStyle.h"
#include "FilterCurvePainter.h"

#include <cmath>

// Pure, state-free preview of the shaped amp and filter envelopes.
namespace eon::displays
{
struct EnvelopeParams
{
    float attack = 0.01f;
    float decay = 0.3f;
    float sustain = 0.8f;
    float release = 0.4f;
};

struct EnvelopeDisplayState
{
    EnvelopeParams amp;
    EnvelopeParams filter;
    float envCurve = 0.0f;
    float filterEnvAmount = 0.0f;
};

struct EnvelopeCurvePainter
{
    static float gammaForCurve (float envCurve) noexcept
    {
        return 1.0f + 3.0f * juce::jlimit (0.0f, 1.0f, finiteOr (envCurve, 0.0f));
    }

    static float shapedAttack (float t, float gamma) noexcept
    {
        return 1.0f - std::pow (1.0f - juce::jlimit (0.0f, 1.0f, finiteOr (t, 0.0f)),
                                juce::jmax (0.0f, finiteOr (gamma, 1.0f)));
    }

    static float shapedDecay (float t, float sustain, float gamma) noexcept
    {
        const float s = juce::jlimit (0.0f, 1.0f, finiteOr (sustain, 0.0f));
        return s + (1.0f - s) * std::pow (1.0f - juce::jlimit (0.0f, 1.0f, finiteOr (t, 0.0f)),
                                          juce::jmax (0.0f, finiteOr (gamma, 1.0f)));
    }

    static float shapedRelease (float t, float sustain, float gamma) noexcept
    {
        const float s = juce::jlimit (0.0f, 1.0f, finiteOr (sustain, 0.0f));
        return s * std::pow (1.0f - juce::jlimit (0.0f, 1.0f, finiteOr (t, 0.0f)),
                             juce::jmax (0.0f, finiteOr (gamma, 1.0f)));
    }

    static float stageWeight (float seconds) noexcept
    {
        // Log compression keeps 1 ms plucks and 8 s releases in one readable window.
        return std::log2 (1.0f + juce::jlimit (0.0f, 30.0f, finiteOr (seconds, 0.0f)) * 8.0f);
    }

    static juce::Rectangle<float> plot (juce::Rectangle<float> bounds) noexcept
    {
        const float inset = eon::style::space2 + eon::style::space1;
        return bounds.reduced (inset).withTrimmedTop (eon::style::micro.lineHeight);
    }

    static juce::Path pathFor (const EnvelopeParams& params, float envCurve,
                               const juce::Rectangle<float>& plotArea) noexcept
    {
        const float gamma = gammaForCurve (envCurve);
        const float attackW = stageWeight (finiteOr (params.attack, 0.0f));
        const float decayW = stageWeight (finiteOr (params.decay, 0.0f));
        const float holdW = stageWeight (1.0f);
        const float releaseW = stageWeight (finiteOr (params.release, 0.0f));
        const float total = juce::jmax (1.0e-4f, attackW + decayW + holdW + releaseW);
        const float scaleX = plotArea.getWidth() / total;
        const float sustain = juce::jlimit (0.0f, 1.0f, finiteOr (params.sustain, 0.0f));
        const auto valueY = [&plotArea] (float v)
        {
            return plotArea.getBottom() - juce::jlimit (0.0f, 1.0f, v) * plotArea.getHeight();
        };

        juce::Path path;
        path.startNewSubPath (plotArea.getX(), valueY (0.0f));
        float cursor = plotArea.getX();

        const auto segment = [&] (float width, auto&& sample)
        {
            const int steps = juce::jlimit (4, 64, juce::roundToInt (width * 0.5f));
            for (int i = 1; i <= steps; ++i)
            {
                const float t = (float) i / (float) steps;
                path.lineTo (cursor + width * t, valueY (sample (t)));
            }
            cursor += width;
        };

        segment (attackW * scaleX, [gamma] (float t) { return shapedAttack (t, gamma); });
        segment (decayW * scaleX, [sustain, gamma] (float t) { return shapedDecay (t, sustain, gamma); });
        path.lineTo (cursor + holdW * scaleX, valueY (sustain));
        cursor += holdW * scaleX;
        segment (releaseW * scaleX, [sustain, gamma] (float t) { return shapedRelease (t, sustain, gamma); });
        path.lineTo (plotArea.getRight(), valueY (0.0f));
        return path;
    }

    static void draw (juce::Graphics& g, juce::Rectangle<float> bounds, const EnvelopeDisplayState& state)
    {
        using namespace eon::style;
        if (bounds.getWidth() < 2.0f || bounds.getHeight() < 2.0f)
            return;

        g.setGradientFill ({ wellShade, bounds.getTopLeft(), wellLit, bounds.getBottomRight(), false });
        g.fillRoundedRectangle (bounds, radiusInput);
        g.setColour (controlBorder);
        g.drawRoundedRectangle (bounds.reduced (0.5f), radiusInput, 1.0f);

        const auto area = plot (bounds);
        if (area.getWidth() <= 0.0f || area.getHeight() <= 0.0f)
            return;

        for (int i = 1; i < 4; ++i)
        {
            g.setColour (hairline.withAlpha (0.65f));
            g.drawLine ({ area.getX(), area.getY() + area.getHeight() * (float) i / 4.0f,
                          area.getRight(), area.getY() + area.getHeight() * (float) i / 4.0f }, 1.0f);
        }
        for (int i = 1; i < 3; ++i)
        {
            const float x = area.getX() + area.getWidth() * (float) i / 3.0f;
            g.setColour (hairline.withAlpha (0.45f));
            g.drawLine (x, area.getY(), x, area.getBottom(), 1.0f);
        }
        g.setColour (hairline);
        g.drawLine (area.getX(), area.getBottom(), area.getRight(), area.getBottom(), 1.0f);

        const bool filterActive = std::abs (finiteOr (state.filterEnvAmount, 0.0f)) > 0.01f;
        const auto ampPath = pathFor (state.amp, state.envCurve, area);
        const auto filterPath = pathFor (state.filter, state.envCurve, area);

        g.saveState();
        g.reduceClipRegion (area.toNearestInt().expanded (0.0f, 1.0f));

        auto fillUnder = [&] (const juce::Path& path)
        {
            juce::Path fill (path);
            fill.lineTo (area.getRight(), area.getBottom());
            fill.lineTo (area.getX(), area.getBottom());
            fill.closeSubPath();
            return fill;
        };

        g.setColour (accent.withAlpha (0.10f));
        g.fillPath (fillUnder (ampPath));
        g.setColour (accent);
        g.strokePath (ampPath, juce::PathStrokeType (1.75f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));
        g.setColour (filterActive ? accentWarm : accentWarm.withAlpha (0.35f));
        g.strokePath (filterPath, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
        g.restoreState();

        // Top-right legend: cyan dot + AMP, amber dot + FLT.
        const auto legendFont = microFont();
        const float dotSize = 5.0f;
        const float y = bounds.getY() + space1;
        const float ampWidth = juce::GlyphArrangement::getStringWidth (legendFont, "AMP") + 4.0f;
        const float fltWidth = juce::GlyphArrangement::getStringWidth (legendFont, "FLT") + 4.0f;
        float x = bounds.getRight() - space2;

        const auto legend = [&] (juce::Colour colour, const juce::String& label, float textWidth)
        {
            x -= textWidth;
            eon::style::drawText (g, label, { x, y, textWidth, micro.lineHeight }, micro, inkSecondary,
                                  juce::Justification::centredLeft);
            x -= dotSize + space1;
            g.setColour (colour);
            g.fillEllipse (x, y + (micro.lineHeight - dotSize) * 0.5f, dotSize, dotSize);
            x -= space3;
        };
        legend (filterActive ? accentWarm : accentWarm.withAlpha (0.35f), "FLT", fltWidth);
        legend (accent, "AMP", ampWidth);
    }
};
}
