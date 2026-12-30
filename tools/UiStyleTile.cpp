#include "../Source/UI/EonLookAndFeel.h"
#include "../Source/UI/Displays/EnvelopeCurvePainter.h"
#include "../Source/UI/Displays/FilterCurvePainter.h"
#include "../Source/UI/Displays/WaveformPreview.h"
#include "../Source/UI/PanelStyle.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace
{
using namespace eon::style;

juce::String dot()    { return juce::String::charToString (0x00B7); }
juce::String degree() { return juce::String::charToString (0x00B0); }

class StyleTileComponent final : public juce::Component
{
public:
    // Rows/columns derive from the style tokens; the only literals here are the
    // tile's own 12 px outer gutter (space3) and 4 px micro spacing.
    void paint (juce::Graphics& g) override
    {
        texts.clear();
        boxes.clear();
        const auto bounds = getLocalBounds().toFloat();
        look.drawChassis (g, bounds);

        auto y = paintHeader (g);
        y = paintMaterialBand (g, y);
        const auto dialRow = paintDials (g, y);
        paintControls (g, y);
        y = paintDisplays (g, dialRow);
        paintSpecimen (g, y);
        paintReadoutAndMeter (g, y);
    }

    juce::String diagnostics() const
    {
        if (texts.empty())
            return "tile was not painted\n";
        juce::String report;
        const auto bounds = getLocalBounds().toFloat();
        for (const auto& text : texts)
        {
            const auto font = eon::style::font (text.token);
            const auto glyphs = juce::GlyphArrangement::getStringBounds (font, text.text);
            if (glyphs.getWidth() > text.area.getWidth() || glyphs.getHeight() > text.area.getHeight() + 0.5f)
                report << "CLIPPED '" << text.text << "' (" << text.token.name << ") needs "
                       << glyphs.getWidth() << "x" << glyphs.getHeight() << " got "
                       << text.area.getWidth() << "x" << text.area.getHeight() << "\n";
            if (! bounds.contains (text.area))
                report << "OUTSIDE '" << text.text << "'\n";
        }
        for (size_t i = 0; i < texts.size(); ++i)
            for (size_t j = i + 1; j < texts.size(); ++j)
                if (texts[i].area.intersects (texts[j].area))
                    report << "TEXT OVERLAP '" << texts[i].text << "' with '" << texts[j].text << "'\n";
        const std::array<juce::String, 5> panels { "dial bay", "controls bay", "display bay", "type bay", "readout bay" };
        std::vector<juce::Rectangle<float>> panelAreas;
        for (const auto& placed : boxes)
            if (panels[0] == placed.name || panels[1] == placed.name || panels[2] == placed.name
                || panels[3] == placed.name || panels[4] == placed.name)
                panelAreas.push_back (placed.area);
        for (size_t i = 0; i < panelAreas.size(); ++i)
            for (size_t j = i + 1; j < panelAreas.size(); ++j)
                if (panelAreas[i].intersects (panelAreas[j]))
                    report << "PANEL OVERLAP\n";
        for (const auto& text : texts)
        {
            bool inside = false;
            for (const auto& placed : boxes)
                if (panelAreas.empty() || placed.area.contains (text.area))
                    inside = inside || (placed.name == "dial bay" || placed.name == "controls bay"
                                        || placed.name == "display bay" || placed.name == "type bay"
                                        || placed.name == "readout bay" || placed.name == "header"
                                        || placed.name == "material band");
            if (! inside)
                report << "TEXT OUTSIDE BAY '" << text.text << "'\n";
        }
        return report;
    }

private:
    struct PlacedText
    {
        juce::String text;
        TypeToken token;
        juce::Rectangle<float> area;
    };

    struct PlacedBox
    {
        juce::String name;
        juce::Rectangle<float> area;
    };

    EonLookAndFeel look;
    mutable std::vector<PlacedText> texts;
    mutable std::vector<PlacedBox> boxes;

    void placeText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                    const TypeToken& token, juce::Colour colour,
                    juce::Justification justification = juce::Justification::centredLeft) const
    {
        look.drawText (g, text, area, token, colour, justification);
        texts.push_back ({ text, token, area });
    }

    void box (const juce::String& name, juce::Rectangle<float> area) const
    {
        boxes.push_back ({ name, area });
    }

    void drawBay (juce::Graphics& g, juce::Rectangle<float> area, const char* name,
                  const juce::String& title, juce::Rectangle<float>& content) const
    {
        look.drawBay (g, area);
        box (name, area);
        content = area.reduced ((float) bayPad);
        placeText (g, title, content.removeFromTop (body.lineHeight), body, ink);
    }

    float paintHeader (juce::Graphics& g) const
    {
        const auto bounds = getLocalBounds().toFloat();
        const float height = space3 + title.lineHeight + space3;
        box ("header", { 0.0f, 0.0f, bounds.getWidth(), height - 1.0f });
        placeText (g, "EEF-JP8000", { space4, space3, title.lineHeight * 7.0f, title.lineHeight },
                   title, ink);
        placeText (g, "EON AUDIO " + dot() + " STYLE TILE " + dot() + " NEO-RETRO TECHNICAL CONSOLE",
                   { 232.0f, space3 + (title.lineHeight - micro.lineHeight) * 0.5f,
                     520.0f, micro.lineHeight },
                   micro, inkSecondary);
        placeText (g, "IBM PLEX SANS " + dot() + " 10.5 / 11.5 / 13 / 20 / 24 " + dot() + " 1:1",
                   { bounds.getRight() - space4 - 430.0f,
                     space3 + (title.lineHeight - micro.lineHeight) * 0.5f, 430.0f, micro.lineHeight },
                   micro, inkMuted, juce::Justification::centredRight);
        return height;
    }

    float paintMaterialBand (juce::Graphics& g, float bandY) const
    {
        const float swatchHeight = space6;
        const float labelY = bandY + swatchHeight + space1;
        const float labelHeight = micro.lineHeight;
        const float bandBottom = labelY + labelHeight + 1.0f;
        box ("material band", { 0.0f, bandY, 1200.0f, bandBottom - bandY });
        const auto swatch = [&] (juce::Rectangle<float> area, const juce::String& name, auto&& paint)
        {
            paint (area);
            box (name.getCharPointer(), area);
            placeText (g, name, { area.getX(), labelY, area.getWidth(), labelHeight },
                       compactCaption, inkMuted, juce::Justification::centred);
        };
        swatch ({ space4, bandY, 86.0f, swatchHeight }, "CHASSIS", [this, &g] (juce::Rectangle<float> a)
        {
            look.drawChassisSwatch (g, a);
        });
        swatch ({ 112.0f, bandY, 86.0f, swatchHeight }, "DECK / BAY", [this, &g] (juce::Rectangle<float> a)
        {
            look.drawBay (g, a);
        });
        swatch ({ 212.0f, bandY, 86.0f, swatchHeight }, "WELL", [this, &g] (juce::Rectangle<float> a)
        {
            look.drawWell (g, a, radiusInput);
        });
        swatch ({ 312.0f, bandY, 86.0f, swatchHeight }, "HAIRLINE", [this, &g] (juce::Rectangle<float> a)
        {
            for (int i = 0; i < 3; ++i)
                look.drawHairline (g, { a.getX() + space2, a.getY() + space2 * (float) (i + 1), a.getWidth() - space4, 1.0f });
            look.drawHairline (g, { a.getX() + a.getWidth() * 0.5f, a.getY() + space2,
                                    a.getX() + a.getWidth() * 0.5f, a.getBottom() - space2 }, true);
        });
        swatch ({ 416.0f, bandY, 124.0f, swatchHeight }, "LAMP ON / OFF", [this, &g] (juce::Rectangle<float> a)
        {
            look.drawBay (g, a);
            const float cy = a.getCentreY() - 4.5f;
            look.drawLamp (g, { a.getX() + space3, cy, 9.0f, 9.0f }, true);
            look.drawText (g, "ON", { a.getX() + 26.0f, a.getCentreY() - micro.lineHeight * 0.5f, 22.0f, micro.lineHeight },
                           micro, inkSecondary);
            look.drawLamp (g, { a.getX() + 60.0f, cy, 9.0f, 9.0f }, false);
            look.drawText (g, "OFF", { a.getX() + 74.0f, a.getCentreY() - micro.lineHeight * 0.5f, 30.0f, micro.lineHeight },
                           micro, inkSecondary);
        });

        placeText (g, "SIGNAL SPINE " + dot() + " 6 STATIONS " + dot() + " 4 OSC PIPS",
                   { 568.0f, bandY + space1, 616.0f, micro.lineHeight }, compactCaption, inkMuted,
                   juce::Justification::centredRight);
        const juce::Rectangle<float> spine { 568.0f, bandY + space1 + micro.lineHeight + space1, 616.0f, (float) spineHeight };
        box ("signal spine", spine);
        look.drawSpine (g, spine, { true, true, false, false });
        look.drawHairline (g, { space3, bandBottom, 1200.0f - space3 * 2.0f, 1.0f });
        return bandBottom + space2;
    }

    static constexpr float tileLeft = space3;
    static constexpr float tileRight = 1200.0f - space3;
    static constexpr float narrowColumn = 304.0f;
    static constexpr float wideColumn = 860.0f;
    static constexpr float gap = space3;

    float paintDials (juce::Graphics& g, float top) const
    {
        const float height = 188.0f;
        const juce::Rectangle<float> bounds { tileLeft, top, wideColumn, height };
        juce::Rectangle<float> content;
        drawBay (g, bounds, "dial bay", "DIAL GRADES", content);
        placeText (g, "270" + degree() + " SCALE " + dot() + " SINGLE TL LIGHT " + dot() + " 3 GRADES",
                   content.removeFromTop (micro.lineHeight), compactCaption, inkMuted,
                   juce::Justification::centredRight);
        look.drawHairline (g, content.removeFromTop (1.0f));
        content.removeFromTop (space2);

        struct Sample
        {
            const char* stateName;
            const char* caption;
            const char* dragValue;
            const char* sampleName;
            DialGrade grade;
            EonLookAndFeel::State state;
            float proportion;
            bool bipolar;
            bool inactive;
        };
        const std::array<Sample, 7> samples {{
            { "HERO 76", "LEVEL", "", "heroDial", DialGrade::hero, EonLookAndFeel::State::normal, 0.64f, false, false },
            { "STANDARD 50", "COARSE", "", "standardDialHover", DialGrade::standard, EonLookAndFeel::State::hover, 0.72f, true, false },
            { "STANDARD 50", "CUTOFF", "4.82 kHz", "standardDialDrag", DialGrade::standard, EonLookAndFeel::State::active, 0.78f, false, false },
            { "UTILITY 40", "PULSE WIDTH", "", "utilityDialFocus", DialGrade::utility, EonLookAndFeel::State::focus, 0.55f, false, false },
            { "UTILITY 40", "LFO CUTOFF", "", "utilityDialAuto", DialGrade::utility, EonLookAndFeel::State::automation, 0.36f, false, false },
            { "UTILITY 40", "PHASE", "", "utilityDialInactive", DialGrade::utility, EonLookAndFeel::State::normal, 0.42f, false, true },
            { "UTILITY 40", "LFO PITCH", "", "utilityDialDisabled", DialGrade::utility, EonLookAndFeel::State::disabled, 0.58f, false, false },
        }};

        const float cellWidth = content.getWidth() / (float) samples.size();
        for (size_t index = 0; index < samples.size(); ++index)
        {
            const auto& sample = samples[index];
            const float left = content.getX() + cellWidth * (float) index;
            const auto labelArea = juce::Rectangle<float> (left, content.getY(), cellWidth, micro.lineHeight);
            static constexpr std::array<const char*, 7> stateNames {
                "NORMAL", "HOVER", "DRAG", "FOCUS", "AUTO", "INACTIVE", "DISABLED"
            };
            placeText (g, juce::String (sample.stateName) + " " + dot() + " " + stateNames[index],
                       labelArea, compactCaption, inkSecondary, juce::Justification::centred);
            const auto& spec = dialSpec (sample.grade);
            const float rowTop = labelArea.getBottom() + space1;
            const float dialTop = rowTop + (content.getBottom() - rowTop - (float) spec.rowHeight) * 0.5f;
            const juce::Rectangle<float> dial { left, dialTop, cellWidth, (float) spec.rowHeight };
            box (sample.sampleName, dial);
            look.drawDial (g, dial, sample.grade, sample.state, sample.caption, sample.proportion,
                           sample.bipolar, sample.dragValue, false, sample.inactive);
            const auto caption = sample.state == EonLookAndFeel::State::active ? sample.dragValue : sample.caption;
            texts.push_back ({ caption, spec.caption,
                               dial.withTop (dial.getY() + spec.diameter).withHeight (spec.captionBand) });
        }
        return top + height + space2;
    }

    float paintControls (juce::Graphics& g, float top)
    {
        const float height = 188.0f;
        const juce::Rectangle<float> bounds { tileRight - narrowColumn, top, narrowColumn, height };
        juce::Rectangle<float> content;
        drawBay (g, bounds, "controls bay", "KEYS / TABS / TOGGLES / COMBOS", content);

        struct KeySample { const char* label; EonLookAndFeel::State style; bool destructive; bool focus; };
        const std::array<KeySample, 6> keys {{
            { "SAVE", EonLookAndFeel::State::normal, false, false },
            { "LOAD", EonLookAndFeel::State::hover, false, false },
            { "SAVE", EonLookAndFeel::State::active, false, false },
            { "LOAD", EonLookAndFeel::State::focus, false, true },
            { "SAVE", EonLookAndFeel::State::disabled, false, false },
            { "INIT", EonLookAndFeel::State::hover, true, false },
        }};
        for (size_t index = 0; index < keys.size(); ++index)
        {
            const juce::Rectangle<float> key { content.getX() + (float) index * 48.0f, content.getY(), 40.0f, 24.0f };
            box (keys[index].destructive ? "key INIT destructive" : "key", key);
            look.drawKey (g, key, keys[index].label, keys[index].style, keys[index].destructive);
        }
        content.removeFromTop (24.0f + space1);

        struct TabSample { const char* label; EonLookAndFeel::State style; bool active; bool sounding; bool autoDot; };
        const std::array<TabSample, 4> tabs {{
            { "OSC 1", EonLookAndFeel::State::normal, true, true, false },
            { "OSC 2", EonLookAndFeel::State::normal, false, true, false },
            { "OSC 3", EonLookAndFeel::State::normal, false, false, true },
            { "OSC 4", EonLookAndFeel::State::focus, false, false, false },
        }};
        const float tabWidth = (content.getWidth() - space2 * 3.0f) / 4.0f;
        for (size_t index = 0; index < tabs.size(); ++index)
        {
            const juce::Rectangle<float> tab { content.getX() + (float) index * (tabWidth + space2),
                                               content.getY(), tabWidth, 26.0f };
            box (tabs[index].active ? "tab active" : tabs[index].style == EonLookAndFeel::State::focus ? "tab focus" : "tab", tab);
            look.drawTab (g, tab, tabs[index].label, tabs[index].style, tabs[index].active,
                          tabs[index].sounding, tabs[index].autoDot);
            texts.push_back ({ tabs[index].label, compactCaption,
                               tab.withTrimmedLeft (space2 * 2.0f + 5.0f).withTrimmedRight (space2) });
        }
        content.removeFromTop (26.0f + space1);

        struct ToggleSample { const char* label; EonLookAndFeel::State style; bool on; };
        const std::array<ToggleSample, 3> toggles {{
            { "SYNC", EonLookAndFeel::State::normal, false },
            { "SYNC", EonLookAndFeel::State::normal, true },
            { "SYNC", EonLookAndFeel::State::focus, true },
        }};
        for (size_t index = 0; index < toggles.size(); ++index)
        {
            const float width = (content.getWidth() - space2 * 2.0f) / 3.0f;
            const juce::Rectangle<float> toggle { content.getX() + (float) index * (width + space2),
                                                  content.getY(), width, 24.0f };
            box ("toggle", toggle);
            look.drawToggle (g, toggle, toggles[index].label, toggles[index].style, toggles[index].on);
            texts.push_back ({ toggles[index].label, compactCaption,
                               toggle.withTrimmedLeft (space3 + space1).withTrimmedRight (space2) });
        }
        content.removeFromTop (24.0f + space1);
        struct FieldSample { const char* caption; const char* value; EonLookAndFeel::State style; };
        const std::array<FieldSample, 5> fields {{
            { "DEFAULT", "Anlg", EonLookAndFeel::State::normal },
            { "HOVER", "Sqr", EonLookAndFeel::State::hover },
            { "OPEN", "8x", EonLookAndFeel::State::active },
            { "FOCUS", "Sine", EonLookAndFeel::State::focus },
            { "DISABLED", "1x", EonLookAndFeel::State::disabled },
        }};
        const float fieldW = (content.getWidth() - space1 * 4.0f) / 5.0f;
        const float fieldH = 34.0f;
        for (size_t index = 0; index < fields.size(); ++index)
        {
            const float x = content.getX() + (float) index * (fieldW + space1);
            const juce::Rectangle<float> field { x, content.getY(), fieldW, fieldH };
            box ("field", field);
            look.drawField (g, field, fields[index].value, fields[index].style, false);
            const auto valueArea = field.withTrimmedLeft (space2).withTrimmedRight (space6);
            texts.push_back ({ fields[index].value, compactCaption, valueArea });
        }
        return top + height + space2;
    }

    float paintDisplays (juce::Graphics& g, float top) const
    {
        const float height = 130.0f;
        const juce::Rectangle<float> bounds { tileLeft, top, (tileRight - tileLeft - gap) - narrowColumn, height };
        juce::Rectangle<float> content;
        drawBay (g, bounds, "display bay", "LIVE DISPLAY PAINTERS", content);
        placeText (g, "TPT TRANSFER " + dot() + " GAMMA ENVELOPES " + dot() + " 1-CYCLE WELLS",
                   content.removeFromTop (micro.lineHeight), compactCaption, inkMuted,
                   juce::Justification::centredRight);
        content.removeFromTop (space1);

        const float filterWidth = 200.0f;
        const float envelopeWidth = 190.0f;
        const float displayHeight = content.getHeight() - space1 - micro.lineHeight;

        const auto filter = content.removeFromLeft (filterWidth);
        placeText (g, "FILTER " + dot() + " LPF24", filter.withHeight (micro.lineHeight), compactCaption, inkSecondary);
        const juce::Rectangle<float> filterWell { filter.getX(), filter.getY() + micro.lineHeight + space1,
                                                  filterWidth, displayHeight };
        box ("filter curve", filterWell);
        eon::displays::FilterCurveState filterState;
        filterState.mode = 3;
        filterState.cutoffHz = 1800.0f;
        filterState.resonance = 0.65f;
        filterState.filterEnvAmount = 0.55f;
        filterState.filterDrive = 0.4f;
        filterState.keyTracking = 0.5f;
        eon::displays::FilterCurvePainter::draw (g, filterWell, filterState);
        content.removeFromLeft (space2);

        const auto envelope = content.removeFromLeft (envelopeWidth);
        placeText (g, "ENVELOPE " + dot() + " AMP + FLT", envelope.withHeight (micro.lineHeight), compactCaption, inkSecondary);
        const juce::Rectangle<float> envWell { envelope.getX(), envelope.getY() + micro.lineHeight + space1,
                                               envelopeWidth, displayHeight };
        box ("envelope curve", envWell);
        eon::displays::EnvelopeDisplayState envState;
        envState.amp = { 0.008f, 0.35f, 0.72f, 0.45f };
        envState.filter = { 0.02f, 0.22f, 0.28f, 0.55f };
        envState.envCurve = 0.5f;
        envState.filterEnvAmount = 0.55f;
        eon::displays::EnvelopeCurvePainter::draw (g, envWell, envState);
        content.removeFromLeft (space2);

        placeText (g, "WAVES " + dot() + " 1 CYCLE",
                   { content.getX(), content.getY(), content.getWidth(), micro.lineHeight },
                   compactCaption, inkSecondary, juce::Justification::centred);
        content.removeFromTop (micro.lineHeight + space1);
        struct Wave { const char* label; int index; float pulseWidth; bool active; };
        const std::array<Wave, 3> waves {{
            { "SAW", 0, 0.5f, true },
            { "SQR", 1, 0.28f, true },
            { "ANLG", 4, 0.5f, false },
        }};
        const float eachWidth = (content.getWidth() - space2 * 2.0f) / 3.0f;
        for (size_t index = 0; index < waves.size(); ++index)
        {
            const juce::Rectangle<float> waveWell { content.getX() + (float) index * (eachWidth + space2),
                                                    content.getY(), eachWidth, content.getHeight() };
            box ("wave well", waveWell);
            eon::displays::WaveformPreview::drawWaveform (g, waveWell, waves[index].index, waves[index].pulseWidth, waves[index].active, waves[index].label);
            // drawWaveform paints the tag; keep only its diagnostics box.
            texts.push_back ({ waves[index].label, micro,
                               waveWell.withHeight (micro.lineHeight + space1)
                                   .withTrimmedLeft (space2).withTrimmedTop (space1) });
        }
        return top + height + space2;
    }

    void paintSpecimen (juce::Graphics& g, float top) const
    {
        const float height = 112.0f;
        const juce::Rectangle<float> bounds { tileLeft, top, narrowColumn, height };
        juce::Rectangle<float> content;
        drawBay (g, bounds, "type bay", "TYPE SPECIMEN", content);
        content.removeFromTop (space1);
        struct Row { const char* tag; const TypeToken* token; const char* sample; const juce::Colour* colour; };
        const std::array<Row, 6> rows {{
            { "24", &title, "EEF-JP8000", &ink },
            { "20", &value, "4.82 kHz", &accentHot },
            { "13", &body, "OSC 1", &ink },
            { "11.5", &eon::style::label, "CUTOFF", &ink },
            { "10.5", &micro, "EON AUDIO", &inkSecondary },
            { "compact", &compactCaption, "PULSE WIDTH", &ink },
        }};
        const float rowH = 24.0f;
        for (size_t pair = 0; pair < 3; ++pair)
        {
            const float y = content.getY() + (float) pair * rowH;
            const float nextY = y + rowH;
            for (size_t side = 0; side < 2; ++side)
            {
                const auto& item = rows[pair * 2 + side];
                const auto token = *item.token;
                const float x = content.getX() + (side == 0 ? 0.0f : content.getWidth() * 0.5f);
                const float w = content.getWidth() * 0.5f;
                auto line = juce::Rectangle<float> (x, y, w, nextY - y);
                const float tagW = item.token->size > 18.0f ? 22.0f : juce::String (item.tag) == "compact" ? 38.0f : 32.0f;
                placeText (g, item.tag, line.removeFromLeft (tagW).withSizeKeepingCentre (tagW, micro.lineHeight),
                           compactCaption, inkMuted);
                look.drawText (g, item.sample, line, token, *item.colour);
                texts.push_back ({ item.sample, token, line });
            }
        }
    }

    void paintReadoutAndMeter (juce::Graphics& g, float top) const
    {
        const float height = 112.0f;
        const juce::Rectangle<float> bounds { tileRight - wideColumn, top, wideColumn, height };
        juce::Rectangle<float> content;
        drawBay (g, bounds, "readout bay", "READOUT + METER", content);

        const float width = 180.0f;
        const float rowTop = content.getY();
        const auto readout = [&] (float x, const juce::String& caption, bool presetPulse, bool activeDrag, const char* name)
        {
            placeText (g, caption, { x, rowTop, width, micro.lineHeight }, compactCaption, inkSecondary);
            const juce::Rectangle<float> well { x, rowTop + micro.lineHeight + space1, width, 48.0f };
            box (name, well);
            look.drawReadout (g, well, "CUTOFF", "1.80 kHz", presetPulse, activeDrag);

        };
        readout (content.getX(), "READOUT " + dot() + " DEFAULT", false, false, "readoutDefault");
        readout (content.getX() + 188.0f, "READOUT " + dot() + " ACTIVE DRAG", false, true, "readoutActiveDrag");
        readout (content.getX() + 376.0f, "READOUT " + dot() + " PRESET PULSE", true, false, "readoutPresetPulse");

        const float meterX = content.getX() + 580.0f;
        placeText (g, "METER " + dot() + " L 7 / R 11", { meterX, rowTop, 194.0f, micro.lineHeight },
                   compactCaption, inkSecondary);
        const juce::Rectangle<float> meter { meterX, rowTop + micro.lineHeight + space1, 194.0f, 48.0f };
        box ("meter", meter);
        look.drawMeter (g, meter, 7, 11, 8, 10, false, true);
    }
};
}

// Renders the stage-1 style tile without opening a plugin window or host.
//
//   EonMiniEEF_UIStyleTile [output.png] [--scale=1.5]
int main (int argc, char** argv)
{
    auto selfCheck = []
    {
        constexpr float eps = 0.002f;
        const juce::Rectangle<float> area { 0.0f, 0.0f, 200.0f, 90.0f };
        auto close = [] (float a, float b) { return std::abs (a - b) < eps; };
        if (! close (eon::displays::FilterCurvePainter::cutoffHzToX (area, 20.0f),
                     eon::displays::FilterCurvePainter::plot (area).getX())
            || ! close (eon::displays::FilterCurvePainter::cutoffHzToX (area, 20000.0f),
                        eon::displays::FilterCurvePainter::plot (area).getRight())
            || ! close (eon::displays::FilterCurvePainter::xToCutoffHz (
                            area, eon::displays::FilterCurvePainter::cutoffHzToX (area, 1000.0f)), 1000.0f)
            || ! close (eon::displays::FilterCurvePainter::resonanceToY (area, 0.0f),
                        eon::displays::FilterCurvePainter::plot (area).getBottom())
            || ! close (eon::displays::FilterCurvePainter::resonanceToY (area, 1.0f),
                        eon::displays::FilterCurvePainter::plot (area).getY())
            || ! close (eon::displays::FilterCurvePainter::yToResonance (area,
                            eon::displays::FilterCurvePainter::resonanceToY (area, 0.63f)), 0.63f))
            return 1;

        eon::displays::FilterCurveState state;
        state.mode = 0;
        state.cutoffHz = 1000.0f;
        state.resonance = 0.5f;
        if (! close (eon::displays::FilterCurvePainter::magnitudeForFrequency (state, 1000.0f), -0.34f)
            || ! close (eon::displays::FilterCurvePainter::magnitudeForFrequency (state, 20.0f), 0.0f))
            return 1;
        const float lpf24AtCutoff = eon::displays::FilterCurvePainter::magnitudeForFrequency (
            [] { auto s = eon::displays::FilterCurveState {}; s.mode = 3; s.cutoffHz = 1000.0f; s.resonance = 0.5f; return s; }(),
            1000.0f);
        if (! close (lpf24AtCutoff, -6.36f))
            return 1;
        const float gamma = eon::displays::EnvelopeCurvePainter::gammaForCurve (0.5f);
        if (! close (gamma, 2.5f)
            || ! close (eon::displays::EnvelopeCurvePainter::shapedAttack (0.5f, gamma), 1.0f - std::pow (0.5f, 2.5f))
            || ! close (eon::displays::EnvelopeCurvePainter::shapedDecay (0.25f, 0.4f, gamma),
                        0.4f + 0.6f * std::pow (0.75f, 2.5f))
            || ! close (eon::displays::EnvelopeCurvePainter::shapedRelease (0.2f, 0.4f, gamma), 0.4f * std::pow (0.8f, 2.5f)))
            return 1;
        const auto square = eon::displays::WaveformPreview::pathFor (area, 1, 5.0f);
        if (square.getBounds().getCentreX() > area.getCentreX())
            return 1;
        if (! close (eon::displays::WaveformPreview::pathFor (area, 1, 0.5f).getBounds().getRight(), 200.0f))
            return 1;
        eon::displays::FilterCurveState guard = state;
        guard.cutoffHz = 0.0f;
        if (! std::isfinite (eon::displays::FilterCurvePainter::magnitudeForFrequency (guard, 1000.0f)))
            return 1;
        return 0;
    };
    if (selfCheck() != 0)
    {
        std::cerr << "display painter self-check failed\n";
        return 1;
    }

    const auto usage = []
    {
        std::cerr << "usage: EonMiniEEF_UIStyleTile [output.png] [--scale=<f>]\n";
        return 3;
    };

    float scale = 1.0f;
    std::string outputPath = "docs/ui/style-tile-1200x600.png";
    bool hasOutput = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string arg (argv[i]);
        if (arg.starts_with ("--scale="))
        {
            const std::string scaleText = arg.substr (8);
            char* end = nullptr;
            const float parsed = scaleText.empty() ? 0.0f : std::strtof (scaleText.c_str(), &end);
            if (scaleText.empty() || end == scaleText.c_str() || *end != '\0' || ! std::isfinite (parsed) || parsed <= 0.0f)
            {
                std::cerr << "invalid scale: " << scaleText << "\n";
                return usage();
            }
            scale = parsed;
        }
        else if (arg.starts_with ("--") || hasOutput)
        {
            return usage();
        }
        else
        {
            outputPath = arg;
            hasOutput = true;
        }
    }

    const float scaledWidth = scale * 1200.0f;
    const float scaledHeight = scale * 600.0f;
    if (! std::isfinite (scaledWidth) || ! std::isfinite (scaledHeight)
        || scaledWidth < 0.5f || scaledHeight < 0.5f
        || scaledWidth > 16384.5f || scaledHeight > 16384.5f)
    {
        std::cerr << "invalid scale: resulting image must be 1..16384 px per side\n";
        return usage();
    }
    const int expectedWidth = juce::roundToInt (scaledWidth);
    const int expectedHeight = juce::roundToInt (scaledHeight);
    if (expectedWidth < 1 || expectedHeight < 1 || expectedWidth > 16384 || expectedHeight > 16384)
    {
        std::cerr << "invalid scale: resulting image must be 1..16384 px per side\n";
        return usage();
    }

    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    StyleTileComponent tile;
    tile.setSize (1200, 600);
    const auto snapshot = tile.createComponentSnapshot (tile.getLocalBounds(), true, scale);
    if (snapshot.getWidth() != expectedWidth || snapshot.getHeight() != expectedHeight)
    {
        std::cerr << "unexpected tile size: got " << snapshot.getWidth() << "x" << snapshot.getHeight()
                  << ", expected " << expectedWidth << "x" << expectedHeight << "\n";
        return 1;
    }

    const auto issues = tile.diagnostics();
    if (issues.isNotEmpty())
        std::cerr << issues;

    const auto output = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (outputPath));
    output.deleteFile();
    auto stream = output.createOutputStream();
    juce::PNGImageFormat png;
    const bool ok = stream != nullptr && png.writeImageToStream (snapshot, *stream);
    if (stream != nullptr)
        stream->flush();
    return ok && issues.isEmpty() ? 0 : 1;
}
