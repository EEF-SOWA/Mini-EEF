#pragma once

#include <JuceHeader.h>
#include "PanelStyle.h"

// Pure geometry for the editor: resized() places controls from these rectangles,
// paint() and timerCallback() read the same regions, and EditorContract checks
// them directly.
namespace eon::layout
{
inline constexpr int minimumWidth = 1200;
inline constexpr int minimumHeight = 800;
inline constexpr int maximumWidth = 1600;
inline constexpr int maximumHeight = 1000;
inline constexpr int defaultWidth = 1320;
inline constexpr int defaultHeight = 860;

struct Bay
{
    juce::Rectangle<int> area, header, content;
};

struct Lane
{
    juce::Rectangle<int> area, block, wave, dialRow;
};

struct Editor
{
    juce::Rectangle<int> header, brand, readout;
    juce::Rectangle<int> quality, qualityCombo;
    juce::Rectangle<int> patch, patchCombo;
    juce::Rectangle<int> actions;
    std::array<juce::Rectangle<int>, 3> actionButtons;
    juce::Rectangle<int> meter, spine, body;

    Bay heroBay;
    juce::Rectangle<int> osc1RowTop, osc1RowBottom, osc1Wave;

    Bay stackBay;
    std::array<Lane, 3> lanes;

    Bay stripBay;
    juce::Rectangle<int> voiceMode, stripRow;

    Bay envelopeBay;
    std::array<juce::Rectangle<int>, 2> envelopeRows;

    Bay filterBay;
    juce::Rectangle<int> filterMode, driveCurve;
    std::array<juce::Rectangle<int>, 2> filterRows;

    Bay modBay;
    juce::Rectangle<int> lfoShape, modMatrix;
    std::array<juce::Rectangle<int>, 2> modRows;

    Bay fxBay;
    juce::Rectangle<int> fxRow;
};

namespace detail
{
inline constexpr int comboHeight = eon::style::controlHeight;
inline constexpr int comboSlotWidth = 104;
inline constexpr int filterComboWidth = 88;
inline constexpr int comboCtlGap = 12;

// Two fixed-height dial rows: keep the base-size 4 px middle gap, otherwise
// share the extra height as three balanced gaps (top / middle / bottom).
inline std::array<juce::Rectangle<int>, 2> splitRows (juce::Rectangle<int> area,
                                                      int firstHeight, int secondHeight)
{
    const int slack = juce::jmax (0, area.getHeight() - firstHeight - secondHeight);
    int top = 0, middle = slack;
    if (slack > 4)
    {
        top = slack / 3;
        middle = slack - 2 * top;
    }
    const int firstY = area.getY() + top;
    const int secondY = firstY + firstHeight + middle;
    return { juce::Rectangle<int> (area.getX(), firstY, area.getWidth(), firstHeight),
             juce::Rectangle<int> (area.getX(), secondY, area.getWidth(), secondHeight) };
}

inline juce::Rectangle<int> comboControl (juce::Rectangle<int> row, int width)
{
    const int captionHeight = (int) eon::style::micro.lineHeight;
    const int gap = (int) eon::style::labelGap;
    const int blockHeight = captionHeight + gap + comboHeight;
    const int top = row.getY() + (row.getHeight() - blockHeight) / 2;
    return { row.getX(), top + captionHeight + gap, width, comboHeight };
}

inline juce::Rectangle<int> makeBay (juce::Rectangle<int> area)
{
    return { area.getX() + (int) eon::style::space3, area.getY() + (int) eon::style::space2,
             area.getWidth() - 2 * (int) eon::style::space3, 20 };
}
}

inline Editor makeEditorLayout (juce::Rectangle<int> bounds)
{
    const int ox = bounds.getX(), oy = bounds.getY();
    const int w = bounds.getWidth(), h = bounds.getHeight();
    const auto r = [ox, oy] (int x, int y, int width, int height)
    {
        return juce::Rectangle<int> (ox + x, oy + y, width, height);
    };

    Editor layout;
    layout.header = r (0, 0, w, eon::style::headerHeight);
    layout.brand = r (16, 8, 196, 48);
    const int readoutWidth = juce::jlimit (200, 280, (w - 756 - 212) - 16);
    const int readoutSpan = (w - 756) - 212;
    layout.readout = r (212 + (readoutSpan - readoutWidth) / 2, 8, readoutWidth, 48);

    layout.quality = r (w - 756, 4, 128, (int) eon::style::micro.lineHeight);
    layout.qualityCombo = r (w - 756, 24, 128, eon::style::controlHeight);
    layout.patch = r (w - 612, 4, 176, (int) eon::style::micro.lineHeight);
    layout.patchCombo = r (w - 612, 24, 176, eon::style::controlHeight);
    layout.actions = r (w - 420, 4, 208, (int) eon::style::micro.lineHeight);
    layout.actionButtons = { r (w - 420, 24, 64, 36), r (w - 348, 24, 64, 36), r (w - 276, 24, 64, 36) };
    layout.meter = r (w - 196, 8, 180, 48);
    layout.spine = r (16, 64, w - 32, eon::style::spineHeight);

    const int bodyWidth = w - 32;
    const int yA = 96;
    const int extraH = juce::jmax (0, h - 800);
    const int growA = extraH * 2 / 3;
    const int growC = extraH - growA;
    const int rowAH = 240 + growA;
    const int rowBH = 112;
    const int rowCH = 188 + growC;
    const int rowDH = 112;
    const int yB = yA + rowAH + eon::style::rowGap;
    const int yC = yB + rowBH + eon::style::rowGap;
    const int yD = yC + rowCH + eon::style::rowGap;
    layout.body = r (16, 96, bodyWidth, h - 112);

    // Row A: OSC 1 hero bay + OSC 2-4 stacked bay.
    const int rowAWidth = bodyWidth - eon::style::rowGap;
    const int heroWidth = rowAWidth * 44 / 100;
    const int stackWidth = rowAWidth - heroWidth;
    const auto heroArea = r (16, yA, heroWidth, rowAH);
    layout.heroBay.area = heroArea;
    layout.heroBay.header = detail::makeBay (heroArea);
    layout.heroBay.content = r (heroArea.getX() + 12, heroArea.getY() + 8 + 20 + 4,
                                heroArea.getWidth() - 24, heroArea.getHeight() - 8 - 20 - 4 - 8);
    const auto heroRows = detail::splitRows (layout.heroBay.content, 112, 84);
    layout.osc1RowTop = heroRows[0];
    layout.osc1RowBottom = heroRows[1];
    layout.osc1Wave = detail::comboControl (layout.osc1RowTop.withWidth (detail::comboSlotWidth), detail::comboSlotWidth);

    const auto stackArea = r (16 + heroWidth + eon::style::rowGap, yA, stackWidth, rowAH);
    layout.stackBay.area = stackArea;
    layout.stackBay.header = {};
    layout.stackBay.content = r (stackArea.getX() + 8, stackArea.getY(), stackArea.getWidth() - 16, stackArea.getHeight());
    const int laneGap = 8;
    const int laneHeight = juce::jmax (1, (rowAH - 2 * laneGap) / 3);
    const int laneTop = stackArea.getY() + (rowAH - (3 * laneHeight + 2 * laneGap)) / 2;
    const int laneBlockHeight = (int) eon::style::body.lineHeight + (int) eon::style::labelGap + 36;
    for (int i = 0; i < 3; ++i)
    {
        auto& lane = layout.lanes[(size_t) i];
        const int laneY = laneTop + i * (laneHeight + laneGap);
        lane.area = r (layout.stackBay.content.getX(), laneY, layout.stackBay.content.getWidth(), laneHeight);
        const int blockY = laneY + (laneHeight - laneBlockHeight) / 2;
        lane.block = r (lane.area.getX(), blockY, 104, laneBlockHeight);
        lane.wave = r (lane.block.getX(), lane.block.getY() + (int) eon::style::body.lineHeight + (int) eon::style::labelGap,
                       104, 36);
        const int dialX = lane.area.getX() + 104 + 12;
        const int dialY = laneY + (laneHeight - eon::style::dialRowHeight (eon::style::DialGrade::compact)) / 2;
        lane.dialRow = r (dialX, dialY, lane.area.getRight() - dialX,
                          eon::style::dialRowHeight (eon::style::DialGrade::compact));
    }

    // Row B: VOICE / UNISON / MIX strip.
    const auto stripArea = r (16, yB, bodyWidth, rowBH);
    layout.stripBay.area = stripArea;
    layout.stripBay.header = detail::makeBay (stripArea);
    layout.stripBay.content = r (stripArea.getX() + 12, stripArea.getY() + 32,
                                 stripArea.getWidth() - 24, rowBH - 40);
    layout.voiceMode = detail::comboControl (layout.stripBay.content.withWidth (detail::comboSlotWidth), detail::comboSlotWidth);
    layout.stripRow = r (layout.stripBay.content.getX() + detail::comboSlotWidth + detail::comboCtlGap,
                         layout.stripBay.content.getY(),
                         layout.stripBay.content.getWidth() - detail::comboSlotWidth - detail::comboCtlGap,
                         layout.stripBay.content.getHeight());

    // Row C: three unequal bays.
    const int rowCAvailable = bodyWidth - 2 * eon::style::rowGap;
    const int envWidth = rowCAvailable * 32 / 100;
    const int filterWidth = rowCAvailable * 29 / 100;
    const int modWidth = rowCAvailable - envWidth - filterWidth;
    const int envX = 16;
    const int filterX = envX + envWidth + eon::style::rowGap;
    const int modX = filterX + filterWidth + eon::style::rowGap;

    const auto envArea = r (envX, yC, envWidth, rowCH);
    layout.envelopeBay.area = envArea;
    layout.envelopeBay.header = detail::makeBay (envArea);
    layout.envelopeBay.content = r (envArea.getX() + 12, envArea.getY() + 32, envArea.getWidth() - 24, rowCH - 40);
    layout.envelopeRows = detail::splitRows (layout.envelopeBay.content, 72, 72);

    const auto filterArea = r (filterX, yC, filterWidth, rowCH);
    layout.filterBay.area = filterArea;
    layout.filterBay.header = detail::makeBay (filterArea);
    layout.filterBay.content = r (filterArea.getX() + 12, filterArea.getY() + 32, filterArea.getWidth() - 24, rowCH - 40);
    const auto filterSplit = detail::splitRows (layout.filterBay.content, 72, 72);
    const int filterDialX = layout.filterBay.content.getX() + detail::filterComboWidth + (int) eon::style::space2;
    const int filterDialWidth = layout.filterBay.content.getRight() - filterDialX;
    layout.filterRows = { r (filterDialX, filterSplit[0].getY(), filterDialWidth, 72),
                          r (filterDialX, filterSplit[1].getY(), filterDialWidth, 72) };
    layout.filterMode = r (layout.filterBay.content.getX(), filterSplit[0].getY() + 28, detail::filterComboWidth, 36);
    layout.driveCurve = r (layout.filterBay.content.getX(), filterSplit[1].getY() + 28, detail::filterComboWidth, 36);

    const auto modArea = r (modX, yC, modWidth, rowCH);
    layout.modBay.area = modArea;
    layout.modBay.header = detail::makeBay (modArea);
    layout.modBay.content = r (modArea.getX() + 12, modArea.getY() + 32, modArea.getWidth() - 24, rowCH - 40);
    const auto modSplit = detail::splitRows (layout.modBay.content, 72, 72);
    const int modDialX = layout.modBay.content.getX() + detail::filterComboWidth + (int) eon::style::space2;
    const int modDialWidth = layout.modBay.content.getRight() - modDialX;
    layout.modRows = { r (modDialX, modSplit[0].getY(), modDialWidth, 72),
                       r (modDialX, modSplit[1].getY(), modDialWidth, 72) };
    layout.lfoShape = r (layout.modBay.content.getX(), modSplit[0].getY() + 28, detail::filterComboWidth, 36);
    layout.modMatrix = r (layout.modBay.content.getX(),
                          modSplit[1].getY() + (72 - (int) eon::style::micro.lineHeight) / 2,
                          detail::filterComboWidth, (int) eon::style::micro.lineHeight);

    // Row D: Global FX.
    const auto fxArea = r (16, yD, bodyWidth, rowDH);
    layout.fxBay.area = fxArea;
    layout.fxBay.header = detail::makeBay (fxArea);
    layout.fxBay.content = r (fxArea.getX() + 12, fxArea.getY() + 32, fxArea.getWidth() - 24, rowDH - 40);
    layout.fxRow = layout.fxBay.content;

    return layout;
}
}
