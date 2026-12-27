#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/PeakMeter.h"
#include "UI/ValueText.h"

// One accent, spent only on state: the control in use, sounding oscillators
// and the live readout.  Everything at rest is cream ink on dark metal.
namespace EonPalette
{
const juce::Colour ink       (0xffece0c8);
const juce::Colour accent    (0xffd9a441);
const juce::Colour accentHot (0xfff6d78c);
const juce::Colour face      (0xff2f2a22);
const juce::Colour well      (0xff100c09);
}

// A hardware-style control layer: compact engraved typography, a powder-coated
// chassis and physically layered knobs make fast sound shaping possible
// without copying a particular commercial synth's artwork or layout.
class EonAnalogLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    EonAnalogLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, EonPalette::ink);
        setColour (juce::Slider::textBoxBackgroundColourId, EonPalette::well);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xFF8A7550));
    }

    // Dial sizing is declared, not inferred.  The layout and the renderer both
    // read these diameters, so a row can be resized without silently
    // changing how big its knobs look.  See
    // docs/superpowers/specs/2026-09-30-dial-grade-adr.md for the reasoning.
    // Diameters include the printed scale around the cap.  Only oscillator 1
    // uses the two large grades, which is what makes it the hero.
    enum DialGrade { compact = 0, standard = 1, primary = 2, hero = 3 };

    static constexpr float dialDiameter (int grade) noexcept
    {
        return grade == compact ? 44.0f : grade == primary ? 68.0f : grade == hero ? 100.0f : 52.0f;
    }

    static constexpr float captionBand = 18.0f;

    static constexpr int dialRowHeight (int grade) noexcept
    {
        return (int) (dialDiameter (grade) + captionBand);
    }

    // The five type steps used on the panel.
    static constexpr float smallText = 10.5f, captionText = 11.5f, bodyText = 13.0f,
                           valueText = 20.0f, titleText = 24.0f;

    static juce::Font captionFont() { return panelFont (captionText, true, 0.93f); }

    static juce::String interfaceFontFamily()
    {
#if JUCE_MAC
        return "Avenir Next";
#elif JUCE_WINDOWS
        return "Segoe UI";
#else
        return juce::Font::getDefaultSansSerifFontName();
#endif
    }

    static juce::Font panelFont (float height, bool emphatic = false, float horizontalScale = 0.98f)
    {
        // A humanist sans-serif keeps the hardware hierarchy but feels calmer
        // and more refined than the previous technical monospaced face.
        return juce::Font (juce::FontOptions (interfaceFontFamily(),
                                               height,
                                               emphatic ? juce::Font::bold : juce::Font::plain)
                                   .withHorizontalScale (juce::jlimit (0.97f, 1.02f, horizontalScale))
                                   .withKerningFactor (emphatic ? 0.055f : 0.025f));
    }

    static juce::Font displayFont (float height)
    {
        return juce::Font (juce::FontOptions (interfaceFontFamily(), height, juce::Font::bold)
                                   .withHorizontalScale (0.98f)
                                   .withKerningFactor (0.085f));
    }

    static juce::Font readoutFont (float height)
    {
        return juce::Font (juce::FontOptions (interfaceFontFamily(),
                                               height, juce::Font::bold)
                                   .withHorizontalScale (0.98f)
                                   .withKerningFactor (0.035f));
    }

    static juce::Font signatureFont (float height)
    {
       #if JUCE_MAC
        constexpr auto family = "Snell Roundhand";
       #elif JUCE_WINDOWS
        constexpr auto family = "Segoe Script";
       #else
        constexpr auto family = "URW Chancery L";
       #endif
        return juce::Font (juce::FontOptions (family, height, juce::Font::italic)
                                   .withHorizontalScale (1.04f)
                                   .withKerningFactor (0.045f));
    }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return panelFont (bodyText, true, 0.93f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return panelFont (bodyText, true, 0.93f); }
    juce::Font getLabelFont (juce::Label&) override { return panelFont (bodyText, true, 0.93f); }
    juce::Font getPopupMenuFont() override { return panelFont (bodyText, true, 0.92f); }

    // Every part is lit from the upper left, so all gradients run corner to
    // corner and all shadows fall down and to the right.
    static juce::ColourGradient lit (juce::Colour light, juce::Colour shade, juce::Rectangle<float> area)
    {
        return { light, area.getTopLeft(), shade, area.getBottomRight(), false };
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                               bool highlighted, bool down) override
    {
        // The hit area is 32 px tall; the drawn cap is 28.
        const auto bounds = button.getLocalBounds().toFloat().reduced (1.0f, 2.0f);
        if (! down)
        {
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRoundedRectangle (bounds.translated (1.0f, 1.0f), 4.0f);
        }
        const auto light = EonPalette::face.brighter (highlighted ? 0.24f : 0.10f);
        const auto shade = EonPalette::face.darker (0.35f);
        g.setGradientFill (down ? lit (shade, light, bounds) : lit (light, shade, bounds));
        g.fillRoundedRectangle (bounds, 4.0f);
        const bool active = highlighted || down || button.hasKeyboardFocus (false);
        g.setColour (active ? EonPalette::accent : EonPalette::ink.withAlpha (0.28f));
        g.drawRoundedRectangle (bounds, 4.0f, 1.0f);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool down,
                       int, int, int, int, juce::ComboBox& box) override
    {
        const auto bounds = juce::Rectangle<float> ((float) width, (float) height).reduced (1.0f, 2.0f);
        g.setGradientFill (lit (EonPalette::well, EonPalette::well.brighter (0.06f), bounds));
        g.fillRoundedRectangle (bounds, 4.0f);
        const bool active = down || box.isMouseOver (true) || box.hasKeyboardFocus (true) || box.isPopupActive();
        g.setColour (active ? EonPalette::accent : EonPalette::ink.withAlpha (0.28f));
        g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

        const auto centre = juce::Point<float> ((float) width - 14.0f, (float) height * 0.5f);
        juce::Path chevron;
        chevron.startNewSubPath (centre.translated (-4.0f, -2.0f));
        chevron.lineTo (centre.translated (0.0f, 2.0f));
        chevron.lineTo (centre.translated (4.0f, -2.0f));
        g.setColour (EonPalette::ink.withAlpha (0.8f));
        g.strokePath (chevron, juce::PathStrokeType (1.5f));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 1, box.getWidth() - 28, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override
    {
        const int grade = slider.getProperties().getWithDefault ("eon.dialGrade", (int) standard);
        const float diameter = juce::jmin (dialDiameter (grade), (float) width, (float) height - captionBand);
        const auto centre = juce::Point<float> ((float) x + (float) width * 0.5f,
                                                (float) y + diameter * 0.5f);
        const float scaleRadius = diameter * 0.5f - 1.0f;
        const float radius = scaleRadius - 4.0f;
        constexpr float pi = juce::MathConstants<float>::pi;
        // Angles run clockwise from twelve o'clock, as JUCE's arcs do.
        constexpr float lightAngle = 1.75f * pi;
        const auto circle = [centre] (float r)
        {
            return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre);
        };
        const auto pointAt = [centre] (float angle, float distance)
        {
            return centre.getPointOnCircumference (distance, angle);
        };
        const auto strokeArc = [&g, centre] (float r, float from, float to, float thickness)
        {
            juce::Path arc;
            arc.addCentredArc (centre.x, centre.y, r, r, 0.0f, from, to, true);
            g.strokePath (arc, juce::PathStrokeType (thickness, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
        };

        // Skirt, with its shadow on the panel.
        g.setColour (juce::Colours::black.withAlpha (0.50f));
        g.fillEllipse (circle (radius).translated (1.5f, 1.5f));
        g.setGradientFill (lit (juce::Colour (0xFF4A4237), juce::Colour (0xFF14110D), circle (radius)));
        g.fillEllipse (circle (radius));
        const int ridges = juce::roundToInt (radius * 1.9f);
        for (int ridge = 0; ridge < ridges; ++ridge)
        {
            const float angle = 2.0f * pi * (float) ridge / (float) ridges;
            const float facing = 0.5f + 0.5f * std::cos (angle - lightAngle);
            g.setColour (juce::Colour (0xFFE6D8BD).withAlpha (0.03f + 0.17f * facing));
            g.drawLine ({ pointAt (angle, radius - 2.5f), pointAt (angle, radius - 0.5f) }, 0.6f);
        }

        // Matte cream cap: rim, core, then the lit and shaded shoulders.
        const float capRadius = radius * 0.76f;
        g.setColour (juce::Colours::black.withAlpha (0.40f));
        g.fillEllipse (circle (capRadius).translated (1.0f, 1.0f));
        g.setGradientFill (lit (juce::Colour (0xFFF7EEDC), juce::Colour (0xFFA99A7D), circle (capRadius)));
        g.fillEllipse (circle (capRadius));
        g.setGradientFill (lit (juce::Colour (0xFFF1E6D0), juce::Colour (0xFFCCC0A6), circle (capRadius - 1.5f)));
        g.fillEllipse (circle (capRadius - 1.5f));
        g.setColour (juce::Colour (0xFFFFF8EA).withAlpha (0.60f));
        strokeArc (capRadius - 1.5f, lightAngle - 0.22f * pi, lightAngle + 0.22f * pi, 1.2f);
        g.setColour (juce::Colour (0xFF7A684A).withAlpha (0.35f));
        strokeArc (capRadius - 1.5f, lightAngle - 1.22f * pi, lightAngle - 0.78f * pi, 1.2f);

        // Printed scale, and the value arc in ink.  Bipolar controls are read
        // from their zero, so a neutral setting shows no arc.
        const auto angleFor = [=] (float proportion)
        {
            return rotaryStartAngle + proportion * (rotaryEndAngle - rotaryStartAngle);
        };
        for (int tick = 0; tick <= 10; ++tick)
        {
            const float angle = angleFor ((float) tick / 10.0f);
            g.setColour (EonPalette::ink.withAlpha (tick % 5 == 0 ? 0.55f : 0.25f));
            g.drawLine ({ pointAt (angle, radius + 1.5f), pointAt (angle, scaleRadius) }, 1.0f);
        }
        const bool dragging = slider.getProperties().getWithDefault ("eon.dragging", false);
        const bool active = dragging || slider.isMouseOverOrDragging();
        const float valueAngle = angleFor (sliderPosProportional);
        const float originAngle = slider.getMinimum() < 0.0
            ? angleFor ((float) slider.valueToProportionOfLength (0.0)) : rotaryStartAngle;
        g.setColour (active ? EonPalette::accent : EonPalette::ink.withAlpha (0.50f));
        if (std::abs (valueAngle - originAngle) > 0.001f)
            strokeArc (scaleRadius - 1.0f, juce::jmin (originAngle, valueAngle),
                       juce::jmax (originAngle, valueAngle), active ? 2.5f : 1.5f);

        g.setColour (juce::Colour (0xff241d16));
        g.drawLine ({ pointAt (valueAngle, capRadius * 0.15f), pointAt (valueAngle, capRadius - 1.0f) },
                    juce::jmax (2.0f, radius * 0.07f));

        const auto caption = juce::Rectangle<int> (x, y + height - (int) captionBand + 2, width, (int) captionBand - 2);
        g.setFont (captionFont());
        g.setColour (active ? EonPalette::accentHot : EonPalette::ink.withAlpha (0.90f));
        g.drawFittedText (dragging ? slider.getTextFromValue (slider.getValue()) : slider.getName(),
                          caption, juce::Justification::centred, 1, 0.90f);
    }
};

class EonMiniEEFEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EonMiniEEFEditor(EonMiniEEFProcessor&);
    ~EonMiniEEFEditor() override { stopTimer(); setLookAndFeel (nullptr); }
    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    void mouseEnter (const juce::MouseEvent&) override;
private:
    EonAnalogLookAndFeel analogLookAndFeel;
    bool windowSharingConfigured = false;
    void knob(juce::Slider&, const juce::String&, EonAnalogLookAndFeel::DialGrade = EonAnalogLookAndFeel::standard);
    void applyPreset (int index);
    void savePreset();
    void loadPreset();
    EonMiniEEFProcessor& processor;
    juce::ComboBox osc1Wave, osc2Wave, osc3Wave, osc4Wave, voiceMode, filterMode, driveCurveMode, lfoShapeMode;
    juce::ComboBox oversamplingMode;
    juce::ComboBox presetMenu;
    juce::TextButton initButton { "INIT" }, saveButton { "SAVE" }, loadButton { "LOAD" };
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::array<juce::Slider, 4> oscLevel, oscCoarse, oscFine, oscPhase, oscPan, oscPulseWidth;
    juce::Slider noiseMix, subOscLevel, oscSync, amDepth, unisonVoices, unisonDetune, unisonSpread, unisonPhase, unisonDrift, voiceVariance, attack, decay, sustain, release, envCurve, filterAttack, filterDecay, filterSustain, filterRelease, filterEnvAmount, cutoff, resonance, filterDrive, gain, drive, ampSaturation;
    juce::Slider lfoRate, lfoDepth, lfoPitch, velocityAmount;
    std::array<juce::Slider, 4> modAmount;
    juce::Slider fxWet, delayTime, delayFeedback, delayStereo, chorusDepth, chorusRate, chorusMix, reverbMix, reverbModulation;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osc1Attachment, osc2Attachment, osc3Attachment, osc4Attachment, modeAttachment, filterModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> oversamplingAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> driveCurveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lfoShapeAttachment;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> oscLevelAttachment, oscCoarseAttachment, oscFineAttachment, oscPhaseAttachment, oscPanAttachment, oscPulseWidthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> noiseMixAttachment, subOscLevelAttachment, oscSyncAttachment, amDepthAttachment, unisonVoicesAttachment, unisonDetuneAttachment, unisonSpreadAttachment, unisonPhaseAttachment, unisonDriftAttachment, voiceVarianceAttachment, attackAttachment, decayAttachment, sustainAttachment, releaseAttachment, envCurveAttachment, cutoffAttachment, resonanceAttachment, filterDriveAttachment, gainAttachment, driveAttachment, ampSatAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> filterAttackAttachment, filterDecayAttachment, filterSustainAttachment, filterReleaseAttachment, filterEnvAmountAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfoRateAttachment, lfoDepthAttachment, lfoPitchAttachment, velocityAttachment;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> modAmountAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fxWetAttachment, delayTimeAttachment, delayFeedbackAttachment, delayStereoAttachment, chorusDepthAttachment, chorusRateAttachment, chorusMixAttachment, reverbMixAttachment, reverbModulationAttachment;
    void drawReadout (juce::Graphics&) const;
    void refreshReadout();
    void rebuildWoodCache();
    // Follows the control under the pointer and keeps showing the last one.
    juce::Slider* readoutSlider = &oscLevel[0];
    juce::String readoutTitle, readoutValue;
    std::array<bool, 4> oscillatorSounding {};
    std::array<PeakMeter, 2> meters;
    juce::Image woodCache;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EonMiniEEFEditor)
};
