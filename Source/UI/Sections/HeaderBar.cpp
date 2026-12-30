#include "HeaderBar.h"
#include "../../FactoryPresets.h"

using namespace eon::style;

HeaderBar::HeaderBar (const EonLookAndFeel& lookAndFeel, EditorControlHost& host)
    : look (lookAndFeel)
{
    eon::binding::bindCombo (*this, host, oversamplingMode, ParamIDs::oversampling, "QUALITY",
                             { "1x Eco", "2x Quality", "4x High", "8x Ultra" },
                             "QUALITY - choose oversampling");

    presetMenu.addItemList (FactoryPresets::names(), 1);
    presetMenu.setSelectedItemIndex (0, juce::dontSendNotification);
    presetMenu.setColour (juce::ComboBox::textColourId, inkSecondary);
    presetMenu.setTitle ("PATCH");
    presetMenu.setTooltip ("PATCH - choose a factory preset");
    presetMenu.setWantsKeyboardFocus (true);
    presetMenu.setMouseClickGrabsKeyboardFocus (true);
    presetMenu.setRepaintsOnMouseActivity (true);
    presetMenu.setExplicitFocusOrder (++host.focusOrderCursor);
    presetMenu.onChange = [this]
    {
        if (onPresetChosen != nullptr)
            onPresetChosen (presetMenu.getSelectedItemIndex ());
    };
    addAndMakeVisible (presetMenu);

    eon::binding::prepareButton (*this, host, initButton, "INIT - reset all parameters to Init");
    eon::binding::prepareButton (*this, host, saveButton, "SAVE - write the current patch to a .eonpreset file");
    eon::binding::prepareButton (*this, host, loadButton, "LOAD - open a .eonpreset file");
    initButton.getProperties().set ("eon.destructive", true);
    initButton.onClick = [this]
    {
        if (onInitClicked != nullptr)
            onInitClicked ();
    };
    saveButton.onClick = [this]
    {
        if (onSaveClicked != nullptr)
            onSaveClicked ();
    };
    loadButton.onClick = [this]
    {
        if (onLoadClicked != nullptr)
            onLoadClicked ();
    };
}

void HeaderBar::resized()
{
    auto area = getLocalBounds ();
    auto strip = area.removeFromTop (headerHeight);
    strip.removeFromLeft ((int) space4);
    strip.removeFromRight ((int) space4);

    meterBounds = strip.removeFromRight ((int) (space8 * 5.0f + space4))
                       .withTrimmedTop ((int) space1).withTrimmedBottom ((int) space1);
    brandBounds = strip.removeFromLeft ((int) (space8 * 7.0f));

    auto actions = strip.removeFromRight ((int) (space8 * 7.0f));
    actions.removeFromTop ((int) space1 + (int) micro.lineHeight + (int) labelGap);
    actionRowBounds = actions.removeFromTop (controlHeight);
    actionsCaptionBounds = { actionRowBounds.getX(), actionRowBounds.getY() - (int) labelGap - (int) micro.lineHeight,
                             actionRowBounds.getWidth(), (int) micro.lineHeight };

    auto buttons = actionRowBounds;
    const int buttonWidth = (actionRowBounds.getWidth () - (int) (space2 * 2.0f)) / 3;
    actionButtons[0]->setBounds (buttons.removeFromLeft (buttonWidth));
    buttons.removeFromLeft ((int) space2);
    actionButtons[1]->setBounds (buttons.removeFromLeft (buttonWidth));
    buttons.removeFromLeft ((int) space2);
    actionButtons[2]->setBounds (buttons);

    auto fields = strip.reduced ((int) space4, 0);
    auto patch = fields.removeFromRight ((int) (space8 * 6.0f));
    fields.removeFromRight ((int) space3);
    auto quality = fields.removeFromRight ((int) (space8 * 4.0f + space4));
    fields.removeFromRight ((int) space4);
    readoutBounds = fields.withTrimmedTop ((int) space1).withTrimmedBottom ((int) space1);

    const auto placeField = [] (juce::Rectangle<int> field, juce::Rectangle<int>& caption, juce::ComboBox& combo)
    {
        const int totalHeight = (int) micro.lineHeight + (int) labelGap + controlHeight;
        const int top = field.getY () + (field.getHeight () - totalHeight) / 2;
        caption = { field.getX (), top, field.getWidth (), (int) micro.lineHeight };
        combo.setBounds (field.getX (), top + (int) micro.lineHeight + (int) labelGap,
                         field.getWidth (), controlHeight);
    };
    placeField (quality, qualityCaptionBounds, oversamplingMode);
    placeField (patch, patchCaptionBounds, presetMenu);
}

void HeaderBar::paint (juce::Graphics& g)
{
    auto brand = brandBounds;
    look.drawText (g, "EEF-JP8000", brand.removeFromTop ((int) title.lineHeight).toFloat (), title, ink);
    look.drawText (g, "EON AUDIO", brand.removeFromTop ((int) micro.lineHeight).toFloat (), micro, inkMuted);

    look.drawText (g, "QUALITY", qualityCaptionBounds.toFloat (), micro, inkMuted);
    look.drawText (g, "PATCH", patchCaptionBounds.toFloat (), micro, inkMuted);
    look.drawText (g, "ACTIONS", actionsCaptionBounds.toFloat (), micro, inkMuted);

    look.drawReadout (g, readoutBounds.toFloat (), readoutTitle, readoutValue, presetPulse, readoutDragging);
    look.drawMeter (g, meterBounds.toFloat (),
                    meters[0].litSegments (), meters[1].litSegments (),
                    meters[0].heldSegment (), meters[1].heldSegment (),
                    meters[0].clipLatched, meters[1].clipLatched);
}

void HeaderBar::mouseDown (const juce::MouseEvent& event)
{
    if (! meterBounds.contains (event.getPosition ()))
        return;
    const bool leftCleared = meters[0].clearClip ();
    const bool rightCleared = meters[1].clearClip ();
    if (leftCleared || rightCleared)
        repaint (meterBounds);
}

void HeaderBar::setReadout (const juce::String& readoutTitleText, const juce::String& readoutValueText, bool activeDrag)
{
    if (readoutTitleText == readoutTitle && readoutValueText == readoutValue && activeDrag == readoutDragging)
        return;
    readoutTitle = readoutTitleText;
    readoutValue = readoutValueText;
    readoutDragging = activeDrag;
    repaint (readoutBounds);
}

void HeaderBar::setPresetPulse (bool active)
{
    presetPulse = active;
    presetMenu.getProperties ().set ("eon.presetPulse", active);
    presetMenu.repaint ();
    repaint (readoutBounds);
}

void HeaderBar::advanceMeters (float left, float right)
{
    const bool leftChanged = meters[0].advance (left);
    const bool rightChanged = meters[1].advance (right);
    if (leftChanged || rightChanged)
        repaint (meterBounds);
}
