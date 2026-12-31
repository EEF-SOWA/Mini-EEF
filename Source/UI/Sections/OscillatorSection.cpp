#include "OscillatorSection.h"
#include "../../Identifiers/ParamIDs.h"

using namespace eon::style;

namespace
{
constexpr std::array<const char*, 4> waveIds { ParamIDs::osc1Wave, ParamIDs::osc2Wave,
                                               ParamIDs::osc3Wave, ParamIDs::osc4Wave };
constexpr std::array<const char*, 4> levelIds { ParamIDs::osc1Level, ParamIDs::osc2Level,
                                                ParamIDs::osc3Level, ParamIDs::osc4Level };
constexpr std::array<const char*, 4> coarseIds { ParamIDs::osc1Coarse, ParamIDs::osc2Coarse,
                                                 ParamIDs::osc3Coarse, ParamIDs::osc4Coarse };
constexpr std::array<const char*, 4> fineIds { ParamIDs::osc1Fine, ParamIDs::osc2Fine,
                                               ParamIDs::osc3Fine, ParamIDs::osc4Fine };
constexpr std::array<const char*, 4> phaseIds { ParamIDs::osc1Phase, ParamIDs::osc2Phase,
                                                ParamIDs::osc3Phase, ParamIDs::osc4Phase };
constexpr std::array<const char*, 4> panIds { ParamIDs::osc1Pan, ParamIDs::osc2Pan,
                                              ParamIDs::osc3Pan, ParamIDs::osc4Pan };
constexpr std::array<const char*, 4> pulseWidthIds { ParamIDs::osc1PulseWidth, ParamIDs::osc2PulseWidth,
                                                     ParamIDs::osc3PulseWidth, ParamIDs::osc4PulseWidth };
constexpr std::array<const char*, 6> dialNames { "LEVEL", "COARSE", "FINE", "PHASE", "PAN", "PULSE WIDTH" };
constexpr std::array<const char*, 6> waveTags { "SAW", "SQR", "TRI", "SINE", "ANLG" };
}

OscillatorSection::OscillatorSection (const EonLookAndFeel& lookAndFeel, EditorControlHost& host)
    : look (lookAndFeel)
{
    for (int i = 0; i < 4; ++i)
    {
        auto& tab = tabs[(size_t) i];
        tab.getProperties ().set ("eon.tab", true);
        tab.setColour (juce::TextButton::textColourOffId, ink);
        tab.setColour (juce::TextButton::textColourOnId, ink);
        tab.setTooltip ("OSC " + juce::String (i + 1) + " - select oscillator " + juce::String (i + 1));
        tab.setWantsKeyboardFocus (true);
        tab.setMouseClickGrabsKeyboardFocus (true);
        tab.setRepaintsOnMouseActivity (true);
        tab.setExplicitFocusOrder (++host.focusOrderCursor);
        tab.onClick = [this, i] { selectOscillator (i); };
        addAndMakeVisible (tab);
    }

    for (size_t oscillator = 0; oscillator < 4; ++oscillator)
    {
        eon::binding::bindCombo (*this, host, oscWave[oscillator], waveIds[oscillator], "WAVE",
                                 { "Saw", "Square", "Triangle", "Sine", "Analog" },
                                 "WAVE - choose oscillator " + juce::String ((int) oscillator + 1) + " waveform");

        std::array<const char*, 6> ids { levelIds[oscillator], coarseIds[oscillator], fineIds[oscillator],
                                         phaseIds[oscillator], panIds[oscillator], pulseWidthIds[oscillator] };
        const auto titlePrefix = "OSC " + juce::String ((int) oscillator + 1) + " ";
        for (size_t dial = 0; dial < 6; ++dial)
            eon::binding::bindDial (*this, host, oscDials[oscillator][dial], ids[dial], dialNames[dial],
                                    DialGrade::standard, titlePrefix + dialNames[dial]);
    }

    eon::binding::bindCombo (*this, host, voiceMode, ParamIDs::voiceMode, "VOICE", { "Poly", "Mono" },
                             "VOICE - choose poly or mono");

    const std::array<const char*, 10> utilityIds {
        ParamIDs::unisonVoices, ParamIDs::unisonDetune, ParamIDs::unisonSpread, ParamIDs::unisonPhase,
        ParamIDs::unisonDrift, ParamIDs::voiceVariance, ParamIDs::noiseMix, ParamIDs::subOscLevel,
        ParamIDs::oscSync, ParamIDs::amDepth
    };
    const std::array<const char*, 10> utilityCaptions {
        "UNISON", "DETUNE", "SPREAD", "UNI PHASE", "DRIFT",
        "VOICE VAR", "NOISE", "SUB", "SYNC", "AM DEPTH"
    };
    for (size_t i = 0; i < utilityDials.size (); ++i)
        eon::binding::bindDial (*this, host, utilityDials[i], utilityIds[i], utilityCaptions[i],
                                DialGrade::utility);
}

void OscillatorSection::selectOscillator (int index)
{
    activeOsc = juce::jlimit (0, 3, index);
    for (size_t i = 0; i < 4; ++i)
    {
        tabs[i].getProperties ().set ("eon.tabActive", i == (size_t) activeOsc);
        tabs[i].repaint ();
        const bool visible = i == (size_t) activeOsc;
        oscWave[i].setVisible (visible);
        for (auto& dial : oscDials[i])
            dial.setVisible (visible);
    }
    repaint ();
}

std::array<bool, 4> OscillatorSection::getSoundingState () const
{
    std::array<bool, 4> sounding {};
    for (size_t i = 0; i < 4; ++i)
        sounding[i] = oscDials[i][0].getValue () > 0.0;
    return sounding;
}

void OscillatorSection::syncVisualState ()
{
    const auto sounding = getSoundingState ();
    bool tabChanged = false;
    for (size_t i = 0; i < 4; ++i)
    {
        const bool oldSounding = (bool) tabs[i].getProperties ().getWithDefault ("eon.tabSounding", false);
        const bool autoDot = (int) i != activeOsc
                             && std::any_of (oscDials[i].begin (), oscDials[i].end (),
                                             [] (const juce::Slider& dial)
                                             {
                                                 return (bool) dial.getProperties ().getWithDefault ("eon.automationPulse", false);
                                             });
        const bool oldAutoDot = (bool) tabs[i].getProperties ().getWithDefault ("eon.tabAutoDot", false);
        if (sounding[i] != oldSounding || autoDot != oldAutoDot)
        {
            tabs[i].getProperties ().set ("eon.tabSounding", sounding[i]);
            tabs[i].getProperties ().set ("eon.tabAutoDot", autoDot);
            tabs[i].repaint ();
            tabChanged = true;
        }
    }
    if (tabChanged)
        repaint (tabBounds);
    const int waveIndex = juce::jlimit (0, 4, oscWave[(size_t) activeOsc].getSelectedItemIndex ());
    const bool waveActive = oscDials[(size_t) activeOsc][0].getValue () > 0.0;
    const float pulseWidth = (float) oscDials[(size_t) activeOsc][5].getValue ();
    if (activeOsc != lastActiveOsc || waveIndex != lastWaveIndex || waveActive != lastWaveActive
        || std::abs (pulseWidth - lastPulseWidth) > 1.0e-6f)
    {
        lastActiveOsc = activeOsc;
        lastWaveIndex = waveIndex;
        lastWaveActive = waveActive;
        lastPulseWidth = pulseWidth;
        repaint (waveDisplayBounds);
    }
}

void OscillatorSection::resized ()
{
    activeOsc = juce::jlimit (0, 3, activeOsc);
    const bool compact = getHeight () < 354;
    const int pad = compact ? 2 : 4;
    const int gap = compact ? 2 : 4;
    auto area = getLocalBounds ().reduced (pad);
    if (compact)
    {
        auto titleRow = area.removeFromTop (juce::jlimit (32, controlHeight, area.getHeight ()));
        headerBounds = titleRow;
        const int tabAreaWidth = juce::jmin (titleRow.getWidth () / 2, (int) (space8 * 13.0f));
        headerBounds.setRight (titleRow.getRight () - tabAreaWidth - gap);
        tabBounds = titleRow.withLeft (titleRow.getRight () - tabAreaWidth);
    }
    else
    {
        headerBounds = area.removeFromTop ((int) body.lineHeight);
        area.removeFromTop (gap);
        tabBounds = area.removeFromTop (controlHeight);
    }
    {
        auto tabRow = tabBounds;
        const int tabGap = gap;
        const int tabWidth = (tabRow.getWidth () - tabGap * 3) / 4;
        for (int i = 0; i < 4; ++i)
        {
            tabs[(size_t) i].setBounds (tabRow.removeFromLeft (tabWidth));
            if (i < 3)
                tabRow.removeFromLeft (tabGap);
        }
        if (! tabRow.isEmpty ())
        {
            auto last = tabs[3].getBounds ();
            last.setRight (tabBounds.getRight ());
            tabs[3].setBounds (last);
        }
    }
    area.removeFromTop (compact ? (int) space2 : gap);
    const int utilityMinHeight = eon::style::dialRowHeight (DialGrade::utility) * 2 + gap;
    const int utilityHeight = juce::jmax (utilityMinHeight, area.getHeight () * (compact ? 30 : 36) / 100);
    utilityBounds = area.removeFromBottom (juce::jmin (area.getHeight (), utilityHeight));
    area.removeFromBottom (juce::jmin (area.getHeight (), gap));
    subHeaderBounds = area.removeFromBottom (juce::jmin (area.getHeight (), (int) label.lineHeight));
    area.removeFromBottom (juce::jmin (area.getHeight (), gap));
    dividerBounds = area.removeFromBottom (1);
    area.removeFromBottom (juce::jmin (area.getHeight (), gap));

    auto top = area;
    auto waveCol = top.removeFromLeft (top.getWidth () * 34 / 100);
    waveComboBounds = waveCol.removeFromBottom (controlHeight).withTrimmedRight ((int) space2);
    waveCol.removeFromBottom ((int) space1);
    waveCaptionBounds = waveCol.removeFromBottom ((int) micro.lineHeight).withTrimmedRight ((int) space2);
    waveCol.removeFromBottom ((int) space1);
    waveDisplayBounds = waveCol.withTrimmedRight ((int) space2);
    top.removeFromLeft ((int) space2);

    auto voiceCol = top.removeFromLeft (top.getWidth () * 28 / 100);
    voiceComboBounds = voiceCol.removeFromBottom (controlHeight).withTrimmedRight ((int) space2);
    voiceCaptionBounds = { voiceComboBounds.getX (), voiceComboBounds.getY () - (int) labelGap - (int) micro.lineHeight,
                           voiceComboBounds.getWidth (), (int) micro.lineHeight };
    top.removeFromLeft (gap);

    auto dialRows = top;
    const int rowGapPx = gap;
    const int rowHeight = (dialRows.getHeight () - rowGapPx) / 2;
    auto firstRow = dialRows.removeFromTop (rowHeight);
    dialRows.removeFromTop (rowGapPx);
    auto secondRow = dialRows.removeFromTop (rowHeight);

    for (size_t i = 0; i < 4; ++i)
    {
        oscWave[i].setBounds (waveComboBounds);
        const bool visible = i == (size_t) activeOsc;
        for (int dial = 0; dial < 3; ++dial)
            oscDials[i][(size_t) dial].setBounds (firstRow.withX (
                firstRow.getX () + firstRow.getWidth () * dial / 3).withWidth (firstRow.getWidth () / 3));
        for (int dial = 0; dial < 3; ++dial)
            oscDials[i][(size_t) (dial + 3)].setBounds (secondRow.withX (
                secondRow.getX () + secondRow.getWidth () * dial / 3).withWidth (secondRow.getWidth () / 3));
        for (auto& dial : oscDials[i])
            dial.setVisible (visible);
    }

    voiceMode.setBounds (voiceComboBounds);

    auto grid = utilityBounds;
    const int rowH = (grid.getHeight () - gap) / 2;
    auto row1 = grid.removeFromTop (rowH);
    grid.removeFromTop (gap);
    auto row2 = grid.removeFromTop (rowH);
    eon::binding::layOutRow (row1, { &utilityDials[0], &utilityDials[1], &utilityDials[2], &utilityDials[3], &utilityDials[4] });
    eon::binding::layOutRow (row2, { &utilityDials[5], &utilityDials[6], &utilityDials[7], &utilityDials[8], &utilityDials[9] });
}

void OscillatorSection::paint (juce::Graphics& g)
{
    const auto dot = eon::binding::dot ();
    look.drawBay (g, getLocalBounds ().toFloat ());
    look.drawText (g, "01 OSCILLATORS", headerBounds.toFloat (), body, ink);

    const auto waveIndex = juce::jlimit (0, 4, oscWave[(size_t) activeOsc].getSelectedItemIndex ());
    const auto& active = oscDials[(size_t) activeOsc];
    const auto tag = waveTags[(size_t) waveIndex];
    const bool activeWave = active[0].getValue () > 0.0;
    eon::displays::WaveformPreview::drawWaveform (g, waveDisplayBounds.toFloat (),
                                                     waveIndex, (float) active[5].getValue (),
                                                     activeWave, tag);

    look.drawText (g, "WAVE", waveCaptionBounds.toFloat (), micro, inkMuted);
    look.drawText (g, "VOICE", voiceCaptionBounds.toFloat (), micro, inkMuted);

    look.drawHairline (g, dividerBounds.toFloat ());
    look.drawText (g, "VOICE " + dot + " UNISON " + dot + " MIX", subHeaderBounds.toFloat (), label, inkSecondary);
}
