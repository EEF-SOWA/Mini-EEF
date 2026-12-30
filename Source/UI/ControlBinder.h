#pragma once

#include <JuceHeader.h>
#include "../Identifiers/ParamIDs.h"
#include "PanelStyle.h"
#include "EonLookAndFeel.h"
#include "ValueText.h"

#include <functional>
#include <initializer_list>
#include <memory>
#include <vector>

struct EditorControlHost
{
    juce::AudioProcessorValueTreeState& apvts;
    juce::KeyListener* keyListener = nullptr;
    juce::MouseListener* mouseListener = nullptr;
    int& focusOrderCursor;
    std::vector<juce::Slider*>& dials;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>>& sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>>& comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>>& buttonAttachments;
    std::function<void (juce::Slider&)> onDragStart;
    std::function<void (juce::Slider&)> onDragEnd;
};

namespace eon::binding
{
inline juce::String dot() { return juce::String::charToString (0x00B7); }

inline void layOutRow (juce::Rectangle<int> rowRect, std::initializer_list<juce::Component*> controls)
{
    const int count = (int) controls.size();
    if (count <= 0 || rowRect.isEmpty())
        return;
    int index = 0;
    for (auto* control : controls)
    {
        const int left = rowRect.getWidth() * index / count;
        control->setBounds (rowRect.getX() + left, rowRect.getY(),
                            rowRect.getWidth() * (index + 1) / count - left, rowRect.getHeight());
        ++index;
    }
}

inline void bindDial (juce::Component& parent, EditorControlHost& host, juce::Slider& slider,
                      const char* paramId, const juce::String& caption,
                      eon::style::DialGrade grade, const juce::String& readoutName = {})
{
    using namespace eon::style;
    slider.setName (caption);
    slider.setTitle (readoutName.isNotEmpty() ? readoutName : caption);
    slider.getProperties().set ("eon.dialGrade", (int) grade);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setRotaryParameters (dialStartAngle, dialEndAngle, true);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setWantsKeyboardFocus (true);
    slider.setMouseClickGrabsKeyboardFocus (true);
    slider.setRepaintsOnMouseActivity (true);
    slider.setTooltip (slider.getTitle() + " - drag to adjust, double-click to reset");
    slider.setExplicitFocusOrder (++host.focusOrderCursor);
    slider.onDragStart = [&host, &slider]
    {
        slider.getProperties().set ("eon.dragging", true);
        slider.getProperties().set ("eon.automationTicks", 0);
        slider.getProperties().set ("eon.automationPulse", false);
        if (host.onDragStart != nullptr)
            host.onDragStart (slider);
        slider.repaint();
    };
    slider.onDragEnd = [&host, &slider]
    {
        slider.getProperties().set ("eon.dragging", false);
        if (host.onDragEnd != nullptr)
            host.onDragEnd (slider);
        slider.repaint();
    };
    if (host.keyListener != nullptr)
        slider.addKeyListener (host.keyListener);
    if (host.mouseListener != nullptr)
        slider.addMouseListener (host.mouseListener, false);
    parent.addAndMakeVisible (slider);
    host.dials.push_back (&slider);
    host.sliderAttachments.emplace_back (
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (host.apvts, paramId, slider));
    // The attachment installs the raw parameter text, so this comes after it.
    slider.textFromValueFunction = [parameter = juce::String (paramId)] (double rawValue)
    {
        return editorValueText (parameter, rawValue);
    };
}

inline void bindCombo (juce::Component& parent, EditorControlHost& host, juce::ComboBox& box,
                       const char* paramId, const juce::String& caption,
                       const juce::StringArray& items, const juce::String& tooltip)
{
    box.addItemList (items, 1);
    box.setColour (juce::ComboBox::textColourId, eon::style::inkSecondary);
    box.setTitle (caption);
    box.setTooltip (tooltip);
    box.setWantsKeyboardFocus (true);
    box.setMouseClickGrabsKeyboardFocus (true);
    box.setRepaintsOnMouseActivity (true);
    box.setExplicitFocusOrder (++host.focusOrderCursor);
    parent.addAndMakeVisible (box);
    host.comboAttachments.emplace_back (
        std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (host.apvts, paramId, box));
}

inline void bindToggle (juce::Component& parent, EditorControlHost& host, juce::TextButton& button,
                        const char* paramId, const juce::String& caption, const juce::String& tooltip)
{
    button.setButtonText (caption);
    button.setClickingTogglesState (true);
    button.getProperties().set ("eon.toggle", true);
    button.setColour (juce::TextButton::textColourOffId, eon::style::ink);
    button.setColour (juce::TextButton::textColourOnId, eon::style::ink);
    button.setTooltip (tooltip);
    button.setWantsKeyboardFocus (true);
    button.setMouseClickGrabsKeyboardFocus (true);
    button.setRepaintsOnMouseActivity (true);
    button.setExplicitFocusOrder (++host.focusOrderCursor);
    parent.addAndMakeVisible (button);
    host.buttonAttachments.emplace_back (
        std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (host.apvts, paramId, button));
}

inline void prepareButton (juce::Component& parent, EditorControlHost& host, juce::TextButton& button,
                           const juce::String& tooltip)
{
    button.setColour (juce::TextButton::textColourOffId, eon::style::ink);
    button.setColour (juce::TextButton::textColourOnId, eon::style::ink);
    button.setTooltip (tooltip);
    button.setWantsKeyboardFocus (true);
    button.setMouseClickGrabsKeyboardFocus (true);
    button.setRepaintsOnMouseActivity (true);
    button.setExplicitFocusOrder (++host.focusOrderCursor);
    parent.addAndMakeVisible (button);
}
}
