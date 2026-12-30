#include "EnvelopeSection.h"
#include "../../Identifiers/ParamIDs.h"

using namespace eon::style;

EnvelopeSection::EnvelopeSection (const EonLookAndFeel& lookAndFeel, EditorControlHost& host)
    : look (lookAndFeel)
{
    const std::array<const char*, 5> ampIds { ParamIDs::attack, ParamIDs::decay, ParamIDs::sustain,
                                              ParamIDs::release, ParamIDs::envCurve };
    const std::array<const char*, 5> ampCaptions { "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "ENV CRV" };
    for (size_t i = 0; i < ampDials.size (); ++i)
        eon::binding::bindDial (*this, host, ampDials[i], ampIds[i], ampCaptions[i], DialGrade::utility);

    const std::array<const char*, 5> filterIds { ParamIDs::filterAttack, ParamIDs::filterDecay,
                                                 ParamIDs::filterSustain, ParamIDs::filterRelease,
                                                 ParamIDs::filterEnvAmount };
    const std::array<const char*, 5> filterCaptions { "F ATK", "F DEC", "F SUS", "F REL", "F AMT" };
    for (size_t i = 0; i < filterDials.size (); ++i)
        eon::binding::bindDial (*this, host, filterDials[i], filterIds[i], filterCaptions[i], DialGrade::utility);
}

void EnvelopeSection::resized ()
{
    const bool compact = getHeight () < 180;
    const int pad = compact ? 2 : (int) space1;
    const int gap = compact ? 2 : (int) space1;
    auto area = getLocalBounds ().reduced (pad);
    headerBounds = area.removeFromTop ((int) body.lineHeight);
    area.removeFromTop (gap);
    const int minRowHeight = eon::style::dialRowHeight (DialGrade::utility);
    const int rowsHeight = minRowHeight * 2 + gap;
    const int displayHeight = juce::jmin (88, area.getHeight () - rowsHeight - (int) space2);
    displayBounds = displayHeight >= 56 ? area.removeFromTop (displayHeight) : juce::Rectangle<int> ();
    hasDisplay = displayHeight >= 56;
    if (displayHeight >= 56)
        area.removeFromTop ((int) space2);

    const int rowHeight = (area.getHeight () - gap) / 2;
    ampRowBounds = area.removeFromTop (rowHeight);
    area.removeFromTop (gap);
    filterRowBounds = area.removeFromTop (rowHeight);

    eon::binding::layOutRow (ampRowBounds, { &ampDials[0], &ampDials[1], &ampDials[2], &ampDials[3], &ampDials[4] });
    eon::binding::layOutRow (filterRowBounds, { &filterDials[0], &filterDials[1], &filterDials[2],
                                                &filterDials[3], &filterDials[4] });
}

void EnvelopeSection::paint (juce::Graphics& g)
{
    look.drawBay (g, getLocalBounds ().toFloat ());
    look.drawText (g, "03 ENVELOPES", headerBounds.toFloat (), body, ink);

    if (! hasDisplay)
        return;

    eon::displays::EnvelopeDisplayState state;
    state.amp = { (float) ampDials[0].getValue (), (float) ampDials[1].getValue (),
                  (float) ampDials[2].getValue (), (float) ampDials[3].getValue () };
    state.filter = { (float) filterDials[0].getValue (), (float) filterDials[1].getValue (),
                     (float) filterDials[2].getValue (), (float) filterDials[3].getValue () };
    state.envCurve = (float) ampDials[4].getValue ();
    state.filterEnvAmount = (float) filterDials[4].getValue ();
    eon::displays::EnvelopeCurvePainter::draw (g, displayBounds.toFloat (), state);
}

void EnvelopeSection::refreshCurveIfNeeded ()
{
    const float attack = (float) ampDials[0].getValue ();
    const float decay = (float) ampDials[1].getValue ();
    const float sustain = (float) ampDials[2].getValue ();
    const float release = (float) ampDials[3].getValue ();
    const float envCurve = (float) ampDials[4].getValue ();
    const float filterAttack = (float) filterDials[0].getValue ();
    const float filterDecay = (float) filterDials[1].getValue ();
    const float filterSustain = (float) filterDials[2].getValue ();
    const float filterRelease = (float) filterDials[3].getValue ();
    const float filterEnvAmount = (float) filterDials[4].getValue ();
    const auto same = [] (float a, float b) { return std::abs (a - b) < 1.0e-6f; };
    if (hasSnapshot && same (attack, lastAttack) && same (decay, lastDecay) && same (sustain, lastSustain)
        && same (release, lastRelease) && same (envCurve, lastEnvCurve) && same (filterAttack, lastFilterAttack)
        && same (filterDecay, lastFilterDecay) && same (filterSustain, lastFilterSustain)
        && same (filterRelease, lastFilterRelease) && same (filterEnvAmount, lastFilterEnvAmount))
        return;
    hasSnapshot = true;
    lastAttack = attack;
    lastDecay = decay;
    lastSustain = sustain;
    lastRelease = release;
    lastEnvCurve = envCurve;
    lastFilterAttack = filterAttack;
    lastFilterDecay = filterDecay;
    lastFilterSustain = filterSustain;
    lastFilterRelease = filterRelease;
    lastFilterEnvAmount = filterEnvAmount;
    repaint (displayBounds);
}
