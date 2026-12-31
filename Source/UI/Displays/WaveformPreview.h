#pragma once

#include "../PanelStyle.h"
#include "FilterCurvePainter.h"

// Pure, state-free one-cycle waveform preview.
namespace eon::displays
{
struct WaveformPreview
{
    static juce::Path pathFor (juce::Rectangle<float> area, int waveIndex, float pulseWidth) noexcept
    {
        const int wave = juce::jlimit (0, 4, waveIndex);
        const float clampedPulseWidth = juce::jlimit (0.05f, 0.95f, finiteOr (pulseWidth, 0.5f));
        const float midY = area.getCentreY();
        const float amplitude = area.getHeight() * 0.38f;
        const auto point = [&area, midY, amplitude] (float phase, float value)
        {
            return juce::Point<float> (area.getX() + area.getWidth() * phase, midY - amplitude * value);
        };

        juce::Path path;
        switch (wave)
        {
            case 0: // Saw
                path.startNewSubPath (point (0.0f, -1.0f));
                path.lineTo (point (0.995f, 1.0f));
                path.lineTo (point (1.0f, -1.0f));
                break;
            case 1: // Square with pulse width
                path.startNewSubPath (point (0.0f, 1.0f));
                path.lineTo (point (clampedPulseWidth, 1.0f));
                path.lineTo (point (clampedPulseWidth, -1.0f));
                path.lineTo (point (1.0f, -1.0f));
                break;
            case 2: // Triangle
            {
                constexpr int steps = 24;
                for (int i = 0; i <= steps; ++i)
                {
                    const float phase = (float) i / (float) steps;
                    const float value = 1.0f - 4.0f * std::abs (phase - 0.5f);
                    const auto p = point (phase, value);
                    i == 0 ? path.startNewSubPath (p) : path.lineTo (p);
                }
                break;
            }
            case 3: // Sine
            {
                constexpr int steps = 48;
                for (int i = 0; i <= steps; ++i)
                {
                    const float phase = (float) i / (float) steps;
                    const auto p = point (phase, std::sin (phase * juce::MathConstants<float>::twoPi));
                    i == 0 ? path.startNewSubPath (p) : path.lineTo (p);
                }
                break;
            }
            default: // Analog: softened saw with a hint of second harmonic
            {
                constexpr int steps = 40;
                for (int i = 0; i <= steps; ++i)
                {
                    const float phase = (float) i / (float) steps;
                    const float saw = 1.0f - 2.0f * phase;
                    const float value = 0.82f * std::tanh (1.5f * saw)
                                      + 0.16f * std::sin (phase * juce::MathConstants<float>::twoPi);
                    const auto p = point (phase, value);
                    i == 0 ? path.startNewSubPath (p) : path.lineTo (p);
                }
                break;
            }
        }
        return path;
    }

    static void drawWaveform (juce::Graphics& g, juce::Rectangle<float> area, int waveIndex,
                              float pulseWidth, bool active, const juce::String& tag = {})
    {
        using namespace eon::style;
        if (area.getWidth() < 2.0f || area.getHeight() < 2.0f)
            return;

        g.setGradientFill ({ wellShade, area.getTopLeft(), wellLit, area.getBottomRight(), false });
        g.fillRoundedRectangle (area, radiusInput);
        g.setColour (controlBorder.withAlpha (0.85f));
        g.drawRoundedRectangle (area.reduced (0.5f), radiusInput, 1.0f);
        g.setColour (hairline.withAlpha (0.55f));
        g.drawLine (area.getX() + 3.0f, area.getCentreY(), area.getRight() - 3.0f, area.getCentreY(), 1.0f);

        auto plotArea = area.reduced (space2, space2);
        if (tag.isNotEmpty())
        {
            drawText (g, tag, area.withHeight (micro.lineHeight + space1).withTrimmedLeft (space2)
                                    .withTrimmedTop (space1),
                      micro, active ? accent : inkMuted);
            plotArea.removeFromTop (micro.lineHeight + 2.0f);
        }
        if (plotArea.getWidth() <= 0.0f || plotArea.getHeight() <= 0.0f)
            return;
        g.setColour (active ? accent : inkDisabled);
        g.strokePath (pathFor (plotArea, waveIndex, pulseWidth),
                      juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};
}
