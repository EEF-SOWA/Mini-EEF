#include "FxSection.h"
#include "../../Identifiers/ParamIDs.h"

using namespace eon::style;

FxSection::FxSection (const EonLookAndFeel& lookAndFeel, EditorControlHost& host)
    : look (lookAndFeel)
{
    eon::binding::bindDial (*this, host, fxWet, ParamIDs::fxWet, "FX WET", DialGrade::standard);
    eon::binding::bindDial (*this, host, delayTime, ParamIDs::delayTime, "DLY TIME", DialGrade::standard);
    eon::binding::bindDial (*this, host, delayFeedback, ParamIDs::delayFeedback, "DLY FDBK", DialGrade::standard);
    eon::binding::bindDial (*this, host, delayStereo, ParamIDs::delayStereo, "DLY WIDE", DialGrade::standard);
    eon::binding::bindDial (*this, host, chorusDepth, ParamIDs::chorusDepth, "CHO DEPTH", DialGrade::standard);
    eon::binding::bindDial (*this, host, chorusRate, ParamIDs::chorusRate, "CHO RATE", DialGrade::standard);
    eon::binding::bindDial (*this, host, chorusMix, ParamIDs::chorusMix, "CHO MIX", DialGrade::standard);
    eon::binding::bindDial (*this, host, reverbMix, ParamIDs::reverbMix, "REVERB", DialGrade::standard);
    eon::binding::bindDial (*this, host, reverbModulation, ParamIDs::reverbModulation, "RVB MOD", DialGrade::standard);
}

void FxSection::resized ()
{
    const bool compact = getHeight () < 106;
    const int pad = compact ? 2 : (int) space1;
    const int gap = compact ? 2 : (int) space1;
    auto area = getLocalBounds ().reduced (pad);
    headerBounds = area.removeFromTop ((int) body.lineHeight);
    area.removeFromTop (gap);

    const auto dividerAt = [&] (int slice)
    {
        juce::Rectangle<int> divider (area.getX () + area.getWidth () * slice / 9, area.getY (), 1, area.getHeight ());
        return divider.withTrimmedTop (gap);
    };
    dividerBounds = { dividerAt (1), dividerAt (4), dividerAt (7) };

    eon::binding::layOutRow (area, { &fxWet, &delayTime, &delayFeedback, &delayStereo,
                                     &chorusDepth, &chorusRate, &chorusMix, &reverbMix, &reverbModulation });
}

void FxSection::paint (juce::Graphics& g)
{
    look.drawBay (g, getLocalBounds ().toFloat ());
    look.drawText (g, "05 GLOBAL FX " + eon::binding::dot () + " DELAY " + eon::binding::dot ()
                      + " CHORUS " + eon::binding::dot () + " REVERB",
                   headerBounds.toFloat (), body, ink);
    for (const auto& divider : dividerBounds)
        look.drawHairline (g, divider.toFloat (), true);
}
