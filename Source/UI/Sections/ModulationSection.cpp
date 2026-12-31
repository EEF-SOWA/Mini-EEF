#include "ModulationSection.h"
#include "../../Identifiers/ParamIDs.h"

using namespace eon::style;

ModulationSection::ModulationSection (const EonLookAndFeel& lookAndFeel, EditorControlHost& host)
    : look (lookAndFeel), apvts (host.apvts)
{
    eon::binding::bindCombo (*this, host, lfoShapeMode, ParamIDs::lfoShape, "SHAPE", { "SINE", "TRI", "S&H" },
                             "SHAPE - choose LFO waveform");
    eon::binding::bindToggle (*this, host, lfoSyncButton, ParamIDs::lfoSync, "SYNC",
                              "SYNC - lock LFO rate to tempo division");
    eon::binding::bindCombo (*this, host, lfoDivisionMode, ParamIDs::lfoDivision, "DIV",
                             { "4/1", "2/1", "1/1", "1/2", "1/4" }, "DIV - choose tempo division");

    eon::binding::bindDial (*this, host, lfoDials[0], ParamIDs::lfoRate, "LFO RATE", DialGrade::standard);
    eon::binding::bindDial (*this, host, lfoDials[1], ParamIDs::lfoDepth, "LFO CUTOFF", DialGrade::standard);
    eon::binding::bindDial (*this, host, lfoDials[2], ParamIDs::lfoPitch, "LFO PITCH", DialGrade::standard);
    eon::binding::bindDial (*this, host, lfoDials[3], ParamIDs::velocityAmount, "VELOCITY", DialGrade::standard);

    for (int slot = 0; slot < 4; ++slot)
    {
        const auto index = juce::String (slot + 1);
        eon::binding::bindCombo (*this, host, modSource[(size_t) slot], ParamIDs::modSource (slot),
                                 "MOD SRC " + index,
                                 { "Off", "LFO", "Amp Env", "Velocity", "Osc 1", "Filter Env" },
                                 "MOD SRC " + index + " - choose modulation source");
        eon::binding::bindCombo (*this, host, modDestination[(size_t) slot], ParamIDs::modDestination (slot),
                                 "MOD DST " + index,
                                 { "Off", "Pitch", "Cutoff", "Amp", "Osc 2 FM", "PWM" },
                                 "MOD DST " + index + " - choose modulation destination");
        eon::binding::bindDial (*this, host, modAmount[(size_t) slot], ParamIDs::modAmount (slot),
                                "AMT " + index, DialGrade::utility, "MOD AMOUNT " + index);
    }
    syncDynamicStates ();
}

void ModulationSection::syncDynamicStates ()
{
    const bool synced = apvts.getParameter (ParamIDs::lfoSync) != nullptr
                        && apvts.getParameter (ParamIDs::lfoSync)->getValue () > 0.5f;
    if (! wasSyncedInitialised || synced != wasSynced)
    {
        wasSyncedInitialised = true;
        lfoDivisionMode.setEnabled (synced);
        lfoDials[0].getProperties ().set ("eon.inactiveRoute", synced);
        lfoDials[0].repaint ();
        wasSynced = synced;
    }
    for (int slot = 0; slot < 4; ++slot)
    {
        const bool inactive = modSource[(size_t) slot].getSelectedItemIndex () <= 0
                              || modDestination[(size_t) slot].getSelectedItemIndex () <= 0;
        if ((bool) modAmount[(size_t) slot].getProperties ().getWithDefault ("eon.inactiveRoute", false) != inactive)
        {
            modAmount[(size_t) slot].getProperties ().set ("eon.inactiveRoute", inactive);
            modAmount[(size_t) slot].repaint ();
            repaint (slotArrowBounds[(size_t) slot]);
        }
    }
}

void ModulationSection::resized ()
{
    const int pad = 4;
    const int gap = getHeight () < 252 ? 2 : 3;
    auto area = getLocalBounds ().reduced (pad);
    headerBounds = area.removeFromTop ((int) body.lineHeight);
    area.removeFromTop (gap);

    const int comboWidth = juce::jmin (84, area.getWidth () * 12 / 100);
    const int blockHeight = (int) micro.lineHeight + (int) labelGap + controlHeight;
    const int lfoRowHeight = juce::jmin (area.getHeight (),
                                         juce::jmax (blockHeight, (int) dialRowHeight (DialGrade::standard)));
    auto lfoRow = area.removeFromTop (lfoRowHeight);

    auto shapeCol = lfoRow.removeFromLeft (comboWidth);
    const int comboTop = lfoRow.getY () + (lfoRow.getHeight () - blockHeight) / 2;
    shapeCol = shapeCol.withY (comboTop).withHeight (blockHeight);
    shapeCaptionBounds = shapeCol.removeFromTop ((int) micro.lineHeight);
    shapeCol.removeFromTop ((int) labelGap);
    shapeComboBounds = shapeCol.removeFromTop (controlHeight);
    lfoShapeMode.setBounds (shapeComboBounds);

    lfoRow.removeFromLeft (gap);
    auto syncCol = lfoRow.removeFromLeft (juce::jmin ((int) (space8 * 2.0f), lfoRow.getWidth () / 7));
    lfoSyncButton.setBounds (syncCol.withY (shapeComboBounds.getY ()).withHeight (controlHeight));

    lfoRow.removeFromLeft (gap);
    auto divCol = lfoRow.removeFromLeft (juce::jmin (76, lfoRow.getWidth () / 6));
    divCol = divCol.withY (comboTop).withHeight (blockHeight);
    divCaptionBounds = divCol.removeFromTop ((int) micro.lineHeight);
    divCol.removeFromTop ((int) labelGap);
    divComboBounds = divCol.removeFromTop (controlHeight);
    lfoDivisionMode.setBounds (divComboBounds);

    lfoRow.removeFromLeft (gap);
    lfoRowBounds = lfoRow;
    eon::binding::layOutRow (lfoRowBounds, { &lfoDials[0], &lfoDials[1], &lfoDials[2], &lfoDials[3] });

    area.removeFromTop (gap);
    dividerBounds = area.removeFromTop (1);
    area.removeFromTop (gap);
    matrixHeaderBounds = area.removeFromTop ((int) micro.lineHeight);
    area.removeFromTop (gap);

    const int slotGap = gap;
    const int colWidth = (area.getWidth () - slotGap) / 2;
    const int rowHeight = (area.getHeight () - slotGap) / 2;
    const int dialHeight = dialRowHeight (DialGrade::utility);
    for (int slot = 0; slot < 4; ++slot)
    {
        const int col = slot % 2;
        const int row = slot / 2;
        auto card = juce::Rectangle<int> (area.getX () + col * (colWidth + slotGap),
                                          area.getY () + row * (rowHeight + slotGap),
                                          colWidth, rowHeight);
        slotCardBounds[(size_t) slot] = card;
        const int comboHeight = juce::jlimit (32, controlHeight, card.getHeight () - (int) space2);
        auto cardInner = card;
        const int amountWidth = juce::jmin (68, cardInner.getWidth () * 20 / 100);
        slotAmountBounds[(size_t) slot] = cardInner.removeFromRight (amountWidth);
        cardInner.removeFromLeft ((int) space3);
        slotAmountBounds[(size_t) slot] = slotAmountBounds[(size_t) slot].withHeight (dialHeight)
                                                                .withY (card.getCentreY () - dialHeight / 2);
        auto controls = cardInner.withHeight (comboHeight).withY (card.getCentreY () - comboHeight / 2);
        slotIndexBounds[(size_t) slot] = controls.removeFromLeft ((int) space5);
        const int arrowWidth = (int) space4;
        const int sourceWidth = (controls.getWidth () - arrowWidth) / 2;
        slotSrcBounds[(size_t) slot] = controls.removeFromLeft (sourceWidth);
        slotArrowBounds[(size_t) slot] = controls.removeFromLeft (arrowWidth);
        slotDstBounds[(size_t) slot] = controls;

        modSource[(size_t) slot].setBounds (slotSrcBounds[(size_t) slot]);
        modDestination[(size_t) slot].setBounds (slotDstBounds[(size_t) slot]);
        modAmount[(size_t) slot].setBounds (slotAmountBounds[(size_t) slot]);
    }
}

void ModulationSection::paint (juce::Graphics& g)
{
    look.drawBay (g, getLocalBounds ().toFloat ());
    look.drawText (g, "04 LFO & MOD MATRIX", headerBounds.toFloat (), body, ink);
    look.drawText (g, "SHAPE", shapeCaptionBounds.toFloat (), micro, inkMuted);
    look.drawText (g, "DIV", divCaptionBounds.toFloat (), micro, inkMuted);
    look.drawHairline (g, dividerBounds.toFloat ());
    look.drawText (g, "MODULATION MATRIX " + eon::binding::dot () + " 4 SLOTS",
                   matrixHeaderBounds.toFloat (), micro, inkMuted);

    for (int slot = 0; slot < 4; ++slot)
    {
        const auto s = (size_t) slot;
        look.drawWell (g, slotCardBounds[s].toFloat (), radiusInput);
        const bool active = modSource[s].getSelectedItemIndex () > 0
                            && modDestination[s].getSelectedItemIndex () > 0;
        look.drawText (g, "0" + juce::String (slot + 1), slotIndexBounds[s].toFloat (),
                       compactCaption, inkMuted, juce::Justification::centred);
        look.drawText (g, juce::String::charToString (0x2192), slotArrowBounds[s].toFloat (),
                       body, active ? accentWarm : inkMuted, juce::Justification::centred);
    }
}
