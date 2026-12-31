#include "FilterSection.h"
#include "../../Identifiers/ParamIDs.h"

using namespace eon::style;

FilterSection::FilterSection (const EonLookAndFeel& lookAndFeel, EditorControlHost& hostRef)
    : look (lookAndFeel), host (hostRef)
{
    eon::binding::bindCombo (*this, host, filterMode, ParamIDs::filterMode, "FILTER",
                             { "LPF", "HPF", "BPF", "LPF24" }, "FILTER - choose filter type");
    eon::binding::bindDial (*this, host, cutoff, ParamIDs::cutoff, "CUTOFF", DialGrade::hero);
    eon::binding::bindDial (*this, host, resonance, ParamIDs::resonance, "RESO", DialGrade::standard);
    eon::binding::bindDial (*this, host, filterDrive, ParamIDs::filterDrive, "FLT DRV", DialGrade::standard);
    eon::binding::bindDial (*this, host, keyTracking, ParamIDs::keyTracking, "KEY TRK", DialGrade::standard);
    eon::binding::bindCombo (*this, host, driveCurveMode, ParamIDs::driveCurve, "CURVE",
                             { "SYM", "ASYM", "TUBE" }, "CURVE - choose drive curve");
    eon::binding::bindDial (*this, host, drive, ParamIDs::drive, "DRIVE", DialGrade::standard);
    eon::binding::bindDial (*this, host, ampSaturation, ParamIDs::ampSat, "SAT", DialGrade::standard);
    eon::binding::bindDial (*this, host, gain, ParamIDs::gain, "OUTPUT", DialGrade::standard);
    setWantsKeyboardFocus (false);
}

void FilterSection::resized ()
{
    const bool compact = getHeight () < 280;
    const int pad = compact ? 2 : (int) space1;
    const int gap = compact ? 2 : (int) labelGap;
    auto area = getLocalBounds ().reduced (pad);
    headerBounds = area.removeFromTop ((int) body.lineHeight);
    area.removeFromTop (gap);
    const int curveHeight = juce::jlimit (84, 96, compact ? 84 : area.getHeight () * 28 / 100);
    curveBounds = area.removeFromTop (juce::jmin (curveHeight, area.getHeight ()));
    area.removeFromTop (gap);

    const int comboWidth = juce::jmin (96, (int) (space8 * 3.0f));
    const int rowGapPx = compact ? 2 : (int) space2;
    const int rowHeight = (area.getHeight () - rowGapPx) / 2;
    auto firstRow = area.removeFromTop (rowHeight);
    area.removeFromTop (rowGapPx);
    auto secondRow = area.removeFromTop (rowHeight);

    auto placeCombo = [] (juce::Rectangle<int> row, int width, juce::ComboBox& box,
                          juce::Rectangle<int>& caption, juce::Rectangle<int>& control)
    {
        const int blockHeight = (int) micro.lineHeight + (int) labelGap + controlHeight;
        const int top = row.getY () + (row.getHeight () - blockHeight) / 2;
        caption = { row.getX (), top, width, (int) micro.lineHeight };
        control = { row.getX (), top + (int) micro.lineHeight + (int) labelGap, width, controlHeight };
        box.setBounds (control);
    };

    auto filterRow = firstRow.removeFromLeft (firstRow.getWidth () * 22 / 100);
    placeCombo (filterRow, comboWidth, filterMode, filterCaptionBounds, filterComboBounds);
    firstRow.removeFromLeft ((int) space1);
    eon::binding::layOutRow (firstRow, { &cutoff, &resonance, &filterDrive, &keyTracking });

    auto curveRow = secondRow.removeFromLeft (secondRow.getWidth () * 22 / 100);
    placeCombo (curveRow, comboWidth, driveCurveMode, curveCaptionBounds, driveComboBounds);
    secondRow.removeFromLeft ((int) space1);
    eon::binding::layOutRow (secondRow, { &drive, &ampSaturation, &gain });
}

void FilterSection::paint (juce::Graphics& g)
{
    look.drawBay (g, getLocalBounds ().toFloat ());
    look.drawText (g, "02 FILTER " + eon::binding::dot () + " DRIVE " + eon::binding::dot () + " OUTPUT",
                   headerBounds.toFloat (), body, ink);

    eon::displays::FilterCurveState state;
    state.mode = filterMode.getSelectedItemIndex ();
    state.cutoffHz = (float) cutoff.getValue ();
    state.resonance = (float) resonance.getValue ();
    state.filterDrive = (float) filterDrive.getValue ();
    state.keyTracking = (float) keyTracking.getValue ();
    state.filterEnvAmount = lastFilterEnvAmount;
    eon::displays::FilterCurvePainter::draw (g, curveBounds.toFloat (), state);

    look.drawText (g, "FILTER", filterCaptionBounds.toFloat (), micro, inkMuted);
    look.drawText (g, "CURVE", curveCaptionBounds.toFloat (), micro, inkMuted);
}

void FilterSection::applyCurveDrag (const juce::MouseEvent& event, bool startGesture)
{
    const auto bounds = curveBounds.toFloat ();
    const auto position = event.getPosition ().toFloat ();
    const float hz = eon::displays::FilterCurvePainter::xToCutoffHz (bounds, position.x);
    const float res = eon::displays::FilterCurvePainter::yToResonance (bounds, position.y);

    auto* cutoffParam = host.apvts.getParameter (ParamIDs::cutoff);
    auto* resonanceParam = host.apvts.getParameter (ParamIDs::resonance);
    if (cutoffParam == nullptr || resonanceParam == nullptr)
        return;

    if (startGesture)
    {
        if (draggingCurve
            || (bool) cutoff.getProperties ().getWithDefault ("eon.dragging", false)
            || (bool) resonance.getProperties ().getWithDefault ("eon.dragging", false))
            return;
        draggingCurve = true;
        cutoffParam->beginChangeGesture ();
        resonanceParam->beginChangeGesture ();
        cutoff.getProperties ().set ("eon.dragging", true);
        resonance.getProperties ().set ("eon.dragging", true);
        cutoff.getProperties ().set ("eon.automationPulse", false);
        resonance.getProperties ().set ("eon.automationPulse", false);
        cutoff.getProperties ().set ("eon.automationTicks", 0);
        resonance.getProperties ().set ("eon.automationTicks", 0);
        if (host.onDragStart != nullptr)
            host.onDragStart (cutoff);
    }

    cutoffParam->setValueNotifyingHost (cutoffParam->convertTo0to1 (hz));
    resonanceParam->setValueNotifyingHost (resonanceParam->convertTo0to1 (res));
    cutoff.repaint ();
    resonance.repaint ();
    repaint (curveBounds);
}

void FilterSection::mouseDown (const juce::MouseEvent& event)
{
    if (! event.mods.isLeftButtonDown () || event.mods.isPopupMenu ())
        return;
    if (curveBounds.contains (event.getPosition ()))
        applyCurveDrag (event, true);
}

void FilterSection::mouseDrag (const juce::MouseEvent& event)
{
    if (draggingCurve && event.mods.isLeftButtonDown ())
        applyCurveDrag (event, false);
}

void FilterSection::cancelCurveDrag (bool notifyUi)
{
    if (! draggingCurve)
        return;
    draggingCurve = false;
    if (auto* cutoffParam = host.apvts.getParameter (ParamIDs::cutoff))
        cutoffParam->endChangeGesture ();
    if (auto* resonanceParam = host.apvts.getParameter (ParamIDs::resonance))
        resonanceParam->endChangeGesture ();
    cutoff.getProperties ().set ("eon.dragging", false);
    resonance.getProperties ().set ("eon.dragging", false);
    cutoff.repaint ();
    resonance.repaint ();
    if (notifyUi)
    {
        if (host.onDragEnd != nullptr)
        {
            host.onDragEnd (cutoff);
            host.onDragEnd (resonance);
        }
        repaint (curveBounds);
    }
}

void FilterSection::visibilityChanged ()
{
    if (! isShowing ())
        cancelCurveDrag (true);
}

void FilterSection::mouseUp (const juce::MouseEvent& event)
{
    // A release of another button during a left drag carries both button flags; ignore it.
    if (! event.mods.isLeftButtonDown () || event.mods.isRightButtonDown () || event.mods.isMiddleButtonDown ())
        return;
    cancelCurveDrag ();
}

void FilterSection::refreshCurveIfNeeded (float filterEnvAmount)
{
    const int mode = filterMode.getSelectedItemIndex ();
    const float cutoffValue = (float) cutoff.getValue ();
    const float resonanceValue = (float) resonance.getValue ();
    const float trackingValue = (float) keyTracking.getValue ();
    const float driveValue = (float) filterDrive.getValue ();
    const auto same = [] (float a, float b) { return std::abs (a - b) < 1.0e-6f; };
    if (mode == lastMode && same (cutoffValue, lastCutoff) && same (resonanceValue, lastResonance)
        && same (trackingValue, lastKeyTracking) && same (driveValue, lastFilterDrive)
        && same (filterEnvAmount, lastFilterEnvAmount))
        return;
    lastMode = mode;
    lastCutoff = cutoffValue;
    lastResonance = resonanceValue;
    lastKeyTracking = trackingValue;
    lastFilterDrive = driveValue;
    lastFilterEnvAmount = filterEnvAmount;
    repaint (curveBounds);
}
