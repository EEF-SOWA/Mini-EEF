#include "PluginEditor.h"
#include "FactoryPresets.h"

#if JUCE_MAC
#include <objc/message.h>
#include <objc/runtime.h>
#endif

namespace
{
// Analogue-synth palette: walnut cheeks bolted to one black anodised face
// with cream silk-screening.  Hardware panels are a single sheet, so sections
// are etched into the face instead of stacked as cards.
using EonPalette::ink;
const juce::Colour bg     (0xff241c16);
const juce::Colour walnut (0xff33241a);

using Look = EonAnalogLookAndFeel;
// A wider margin than a digital panel would use, so the walnut cheeks and the
// top rail actually read as a cabinet around the instrument, not a border.
constexpr int contentMargin = 48;
constexpr int moduleGap = 8;
constexpr int inset = 12;
constexpr int contentTop = 88;
constexpr int bottomMargin = 16;
constexpr int sectionHeader = 40;
constexpr int controlHeight = 32;
constexpr int oscillatorHeight = 256;
constexpr int stripHeight = 116;
constexpr int lowerHeight = 188;
constexpr int fxHeight = 112;
constexpr int minimumEditorWidth = 1200;
constexpr int minimumEditorHeight = 800;
static_assert (contentTop + oscillatorHeight + stripHeight + lowerHeight + fxHeight
                   + 3 * moduleGap + bottomMargin == minimumEditorHeight,
               "minimum editor height drifted from the layout constants");

using Area = juce::Rectangle<int>;

// paint() and resized() both read these areas, so etched outlines and
// controls cannot drift apart.
struct EditorLayout
{
    Area readout, quality, patch, actions, meter;
    Area hero, strip, envelope, filter, modulation, fx;
    std::array<Area, 3> layers;

    EditorLayout (int width, int height)
    {
        auto header = Area (contentMargin, 28, width - 2 * contentMargin, controlHeight);
        meter = header.removeFromRight (160).withY (12).withHeight (60);
        header.removeFromRight (24);
        actions = header.removeFromRight (3 * 56 + 2 * 8);
        header.removeFromRight (16);
        patch = header.removeFromRight (168);
        header.removeFromRight (16);
        quality = header.removeFromRight (112);
        header.removeFromRight (24);
        readout = header.removeFromRight (176).withY (14).withHeight (46);

        // Height above the minimum goes mostly to the oscillators, so a taller
        // window opens up the hero instead of leaving one empty band.
        const int extra = height - minimumEditorHeight;
        auto body = Area (contentMargin, contentTop, width - 2 * contentMargin,
                          height - contentTop - bottomMargin);
        auto oscillators = body.removeFromTop (oscillatorHeight + extra / 2);
        body.removeFromTop (moduleGap);
        strip = body.removeFromTop (stripHeight);
        body.removeFromTop (moduleGap);
        auto lower = body.removeFromTop (lowerHeight + extra / 4);
        body.removeFromTop (moduleGap);
        fx = body;

        hero = oscillators.removeFromLeft (oscillators.getWidth() * 44 / 100);
        oscillators.removeFromLeft (moduleGap);
        const int layerHeight = (oscillators.getHeight() - 2 * moduleGap) / 3;
        for (auto& layer : layers)
        {
            layer = oscillators.removeFromTop (layerHeight);
            oscillators.removeFromTop (moduleGap);
        }

        const int lowerWidth = lower.getWidth() - 2 * moduleGap;
        envelope = lower.removeFromLeft (lowerWidth * 35 / 100);
        lower.removeFromLeft (moduleGap);
        filter = lower.removeFromLeft (lowerWidth * 32 / 100);
        lower.removeFromLeft (moduleGap);
        modulation = lower;
    }
};

Area contentOf (Area section)
{
    return section.withTrimmedTop (sectionHeader).withTrimmedBottom (4).reduced (inset, 0);
}

// Selectors that belong to a whole section sit at the right of its title row.
Area titleRowSlot (Area section, int width)
{
    return { section.getRight() - inset - width, section.getY() + 2, width, controlHeight };
}

void layOutRow (Area row, std::initializer_list<juce::Slider*> dials)
{
    const int count = (int) dials.size();
    int index = 0;
    for (auto* dial : dials)
    {
        const int left = row.getWidth() * index / count;
        dial->setBounds (row.getX() + left, row.getY(), row.getWidth() * (index + 1) / count - left, row.getHeight());
        ++index;
    }
}

Area takeRow (Area& area, Look::DialGrade grade) { return area.removeFromTop (Look::dialRowHeight (grade)); }

Area selectorBeside (Area& row, int width)
{
    const auto slot = row.removeFromLeft (width);
    row.removeFromLeft (8);
    return slot.withHeight ((int) Look::dialDiameter (Look::standard)).withSizeKeepingCentre (width, controlHeight);
}

constexpr int meterRowY[] { 44, 60 };
}

EonMiniEEFEditor::EonMiniEEFEditor(EonMiniEEFProcessor& p):AudioProcessorEditor(p),processor(p)
{
    setLookAndFeel (&analogLookAndFeel);
    presetMenu.addItemList (FactoryPresets::names(), 1);
    presetMenu.setSelectedItemIndex (0, juce::dontSendNotification);
    presetMenu.setColour(juce::ComboBox::textColourId, ink);
    presetMenu.onChange = [this] { applyPreset (presetMenu.getSelectedItemIndex()); };
    addAndMakeVisible (presetMenu);
    oversamplingMode.addItemList ({ "1x Eco", "2x Quality", "4x High", "8x Ultra" }, 1);
    oversamplingMode.setColour (juce::ComboBox::textColourId, ink);
    addAndMakeVisible (oversamplingMode);
    driveCurveMode.addItemList ({ "SYM", "ASYM", "TUBE" }, 1);
    driveCurveMode.setColour (juce::ComboBox::textColourId, ink);
    addAndMakeVisible (driveCurveMode);
    lfoShapeMode.addItemList ({"SINE","TRI","S&H"}, 1);
    lfoShapeMode.setColour (juce::ComboBox::textColourId, ink);
    addAndMakeVisible (lfoShapeMode);
    for (auto* button : { &initButton, &saveButton, &loadButton })
    {
        button->setColour (juce::TextButton::textColourOffId, ink);
        addAndMakeVisible (button);
    }
    initButton.onClick = [this] { applyPreset (0); presetMenu.setSelectedItemIndex (0, juce::dontSendNotification); };
    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPreset(); };
    osc1Wave.addItemList({"Saw","Square","Triangle","Sine","Analog"},1); osc2Wave.addItemList({"Saw","Square","Triangle","Sine","Analog"},1); osc3Wave.addItemList({"Saw","Square","Triangle","Sine","Analog"},1); osc4Wave.addItemList({"Saw","Square","Triangle","Sine","Analog"},1); voiceMode.addItemList({"Poly","Mono"},1); filterMode.addItemList({"LPF","HPF","BPF","LPF24"},1);
    for(auto* c:{&osc1Wave,&osc2Wave,&osc3Wave,&osc4Wave,&voiceMode,&filterMode}){c->setColour(juce::ComboBox::textColourId,ink);addAndMakeVisible(c);}
    osc1Attachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts,ParamIDs::osc1Wave,osc1Wave); osc2Attachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts,ParamIDs::osc2Wave,osc2Wave); osc3Attachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts,ParamIDs::osc3Wave,osc3Wave); osc4Attachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts,ParamIDs::osc4Wave,osc4Wave); modeAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts,ParamIDs::voiceMode,voiceMode); filterModeAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts,ParamIDs::filterMode,filterMode);
    oversamplingAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts,ParamIDs::oversampling,oversamplingMode);
    driveCurveAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts,ParamIDs::driveCurve,driveCurveMode); lfoShapeAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts,ParamIDs::lfoShape,lfoShapeMode);
    auto bind=[&](juce::Slider& s,const char* id,const juce::String& name,
                 EonAnalogLookAndFeel::DialGrade grade = EonAnalogLookAndFeel::standard)
    {
        knob(s,name,grade);
        auto attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts,id,s);
        // The attachment installs the raw parameter text, so this comes after it.
        s.textFromValueFunction = [parameter = juce::String (id)] (double value) { return editorValueText (parameter, value); };
        return attachment;
    };
    constexpr std::array<const char*, 4> levelIds { ParamIDs::osc1Level, ParamIDs::osc2Level, ParamIDs::osc3Level, ParamIDs::osc4Level };
    constexpr std::array<const char*, 4> coarseIds { ParamIDs::osc1Coarse, ParamIDs::osc2Coarse, ParamIDs::osc3Coarse, ParamIDs::osc4Coarse };
    constexpr std::array<const char*, 4> fineIds { ParamIDs::osc1Fine, ParamIDs::osc2Fine, ParamIDs::osc3Fine, ParamIDs::osc4Fine };
    constexpr std::array<const char*, 4> phaseIds { ParamIDs::osc1Phase, ParamIDs::osc2Phase, ParamIDs::osc3Phase, ParamIDs::osc4Phase };
    constexpr std::array<const char*, 4> panIds { ParamIDs::osc1Pan, ParamIDs::osc2Pan, ParamIDs::osc3Pan, ParamIDs::osc4Pan };
    constexpr std::array<const char*, 4> pulseWidthIds { ParamIDs::osc1PulseWidth, ParamIDs::osc2PulseWidth, ParamIDs::osc3PulseWidth, ParamIDs::osc4PulseWidth };
    for (size_t oscillator = 0; oscillator < 4; ++oscillator)
    {
        const auto large = oscillator == 0 ? Look::hero : Look::compact;
        const auto small = oscillator == 0 ? Look::primary : Look::compact;
        oscLevelAttachment[oscillator] = bind (oscLevel[oscillator], levelIds[oscillator], "LEVEL", large);
        oscCoarseAttachment[oscillator] = bind (oscCoarse[oscillator], coarseIds[oscillator], "COARSE", large);
        oscFineAttachment[oscillator] = bind (oscFine[oscillator], fineIds[oscillator], "FINE", large);
        oscPhaseAttachment[oscillator] = bind (oscPhase[oscillator], phaseIds[oscillator], "PHASE", small);
        oscPanAttachment[oscillator] = bind (oscPan[oscillator], panIds[oscillator], "PAN", small);
        oscPulseWidthAttachment[oscillator] = bind (oscPulseWidth[oscillator], pulseWidthIds[oscillator], "PULSE WIDTH", small);
        for (auto* dial : { &oscLevel[oscillator], &oscCoarse[oscillator], &oscFine[oscillator],
                            &oscPhase[oscillator], &oscPan[oscillator], &oscPulseWidth[oscillator] })
            dial->setTitle ("OSC " + juce::String (oscillator + 1) + " " + dial->getName());
    }
    // Short engraved labels keep all six filter/output knobs legible at the
    // 1200 px minimum width; the full names stay on the parameters themselves.
    noiseMixAttachment=bind(noiseMix,ParamIDs::noiseMix,"NOISE"); subOscLevelAttachment=bind(subOscLevel,ParamIDs::subOscLevel,"SUB"); oscSyncAttachment=bind(oscSync,ParamIDs::oscSync,"SYNC"); amDepthAttachment=bind(amDepth,ParamIDs::amDepth,"AM DEPTH"); unisonVoicesAttachment=bind(unisonVoices,ParamIDs::unisonVoices,"UNISON"); unisonDetuneAttachment=bind(unisonDetune,ParamIDs::unisonDetune,"DETUNE"); unisonSpreadAttachment=bind(unisonSpread,ParamIDs::unisonSpread,"SPREAD"); unisonPhaseAttachment=bind(unisonPhase,ParamIDs::unisonPhase,"UNI PHASE"); unisonDriftAttachment=bind(unisonDrift,ParamIDs::unisonDrift,"DRIFT"); voiceVarianceAttachment=bind(voiceVariance,ParamIDs::voiceVariance,"VOICE VAR"); attackAttachment=bind(attack,ParamIDs::attack,"ATTACK"); decayAttachment=bind(decay,ParamIDs::decay,"DECAY"); sustainAttachment=bind(sustain,ParamIDs::sustain,"SUSTAIN"); releaseAttachment=bind(release,ParamIDs::release,"RELEASE"); envCurveAttachment=bind(envCurve,ParamIDs::envCurve,"ENV CRV"); cutoffAttachment=bind(cutoff,ParamIDs::cutoff,"CUTOFF"); resonanceAttachment=bind(resonance,ParamIDs::resonance,"RESO"); filterDriveAttachment=bind(filterDrive,ParamIDs::filterDrive,"FLT DRV"); gainAttachment=bind(gain,ParamIDs::gain,"OUTPUT"); driveAttachment=bind(drive,ParamIDs::drive,"DRIVE"); ampSatAttachment=bind(ampSaturation,ParamIDs::ampSat,"SAT");
    lfoRateAttachment=bind(lfoRate,ParamIDs::lfoRate,"LFO RATE"); lfoDepthAttachment=bind(lfoDepth,ParamIDs::lfoDepth,"LFO CUTOFF"); lfoPitchAttachment=bind(lfoPitch,ParamIDs::lfoPitch,"LFO PITCH"); velocityAttachment=bind(velocityAmount,ParamIDs::velocityAmount,"VELOCITY");
    for (int slot = 0; slot < 4; ++slot)
    {
        modAmountAttachment[static_cast<size_t> (slot)] = bind (
            modAmount[static_cast<size_t> (slot)], ParamIDs::modAmount (slot),
            "AMT " + juce::String (slot + 1));
        modAmount[static_cast<size_t> (slot)].setTitle ("MOD AMOUNT " + juce::String (slot + 1));
    }
    filterAttackAttachment=bind(filterAttack,ParamIDs::filterAttack,"F ATK"); filterDecayAttachment=bind(filterDecay,ParamIDs::filterDecay,"F DEC"); filterSustainAttachment=bind(filterSustain,ParamIDs::filterSustain,"F SUS"); filterReleaseAttachment=bind(filterRelease,ParamIDs::filterRelease,"F REL"); filterEnvAmountAttachment=bind(filterEnvAmount,ParamIDs::filterEnvAmount,"F AMT");
    fxWetAttachment=bind(fxWet,ParamIDs::fxWet,"FX WET"); delayTimeAttachment=bind(delayTime,ParamIDs::delayTime,"DLY TIME"); delayFeedbackAttachment=bind(delayFeedback,ParamIDs::delayFeedback,"DLY FDBK"); delayStereoAttachment=bind(delayStereo,ParamIDs::delayStereo,"DLY WIDE"); chorusDepthAttachment=bind(chorusDepth,ParamIDs::chorusDepth,"CHO DEPTH"); chorusRateAttachment=bind(chorusRate,ParamIDs::chorusRate,"CHO RATE"); chorusMixAttachment=bind(chorusMix,ParamIDs::chorusMix,"CHO MIX"); reverbMixAttachment=bind(reverbMix,ParamIDs::reverbMix,"REVERB"); reverbModulationAttachment=bind(reverbModulation,ParamIDs::reverbModulation,"RVB MOD");
    // Keep every physical control visible, but never shrink the panel into the
    // former overlapping layout. Hosts can still scale beyond this minimum.
    setResizable (true, true);
    setResizeLimits (minimumEditorWidth, minimumEditorHeight, 1600, 1000);
    setSize (1320, 860);
    timerCallback();
    startTimerHz (30);
}
void EonMiniEEFEditor::timerCallback()
{
#if JUCE_MAC
    if (! windowSharingConfigured)
    {
        if (auto* peer = getPeer())
        {
            using ObjCId = void*;
            using SendId = ObjCId (*) (ObjCId, SEL);
            using SendSharing = void (*) (ObjCId, SEL, unsigned long);
            auto* view = static_cast<ObjCId> (peer->getNativeHandle());
            if (view != nullptr)
            {
                auto* window = reinterpret_cast<SendId> (objc_msgSend) (view, sel_registerName ("window"));
                if (window != nullptr)
                {
                    reinterpret_cast<SendSharing> (objc_msgSend) (window, sel_registerName ("setSharingType:"), 1UL);
                    windowSharingConfigured = true;
                }
            }
        }
    }
#endif
    const EditorLayout layout (getWidth(), getHeight());
    const bool leftChanged = meters[0].advance (processor.consumePeakLeft());
    const bool rightChanged = meters[1].advance (processor.consumePeakRight());
    if (leftChanged || rightChanged)
        repaint (layout.meter);
    refreshReadout();

    std::array<bool, 4> sounding {};
    for (size_t oscillator = 0; oscillator < sounding.size(); ++oscillator)
        sounding[oscillator] = oscLevel[oscillator].getValue() > 0.0;
    if (sounding != oscillatorSounding)
    {
        oscillatorSounding = sounding;
        repaint (layout.hero);
        for (const auto& layer : layout.layers)
            repaint (layer);
    }
}
void EonMiniEEFEditor::refreshReadout()
{
    const auto value = readoutSlider->getTextFromValue (readoutSlider->getValue());
    if (value == readoutValue && readoutSlider->getTitle() == readoutTitle)
        return;
    readoutValue = value;
    readoutTitle = readoutSlider->getTitle();
    repaint (EditorLayout (getWidth(), getHeight()).readout);
}
void EonMiniEEFEditor::applyPreset (int index)
{
    FactoryPresets::apply (processor, index);
}
void EonMiniEEFEditor::savePreset()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Save EON preset", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.eonpreset");
    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis = juce::Component::SafePointer<EonMiniEEFEditor> (this)] (const juce::FileChooser& chooser) {
            if (safeThis == nullptr) return;
            auto file = chooser.getResult();
            if (file != juce::File()) { juce::MemoryBlock state; safeThis->processor.getStateInformation (state); file.replaceWithData (state.getData(), state.getSize()); }
            safeThis->fileChooser.reset();
        });
}
void EonMiniEEFEditor::loadPreset()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Load EON preset", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.eonpreset");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis = juce::Component::SafePointer<EonMiniEEFEditor> (this)] (const juce::FileChooser& chooser) {
            if (safeThis == nullptr) return;
            auto file = chooser.getResult();
            if (file.existsAsFile()) { juce::MemoryBlock state; if (file.loadFileAsData (state)) safeThis->processor.setStateInformation (state.getData(), (int) state.getSize()); }
            safeThis->fileChooser.reset();
        });
}
void EonMiniEEFEditor::knob(juce::Slider& s, const juce::String& name,
                            EonAnalogLookAndFeel::DialGrade grade)
{
    s.setName (name);
    s.setTitle (name);
    // Declared here rather than inferred by the renderer, so the layout can
    // size each row from the same constant the renderer draws with.
    s.getProperties().set ("eon.dialGrade", (int) grade);
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    // The custom renderer engraves the parameter name at rest and swaps it
    // for the exact value only while a deliberate gesture is in progress.
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.onDragStart = [this, &s]
    {
        s.getProperties().set ("eon.dragging", true);
        s.repaint();
        readoutSlider = &s;
        refreshReadout();
    };
    s.onDragEnd = [&s] { s.getProperties().set ("eon.dragging", false); s.repaint(); };
    s.setRepaintsOnMouseActivity (true);
    s.addMouseListener (this, false);
    addAndMakeVisible (s);
}
// Walnut cheeks and the anodised plate never change between resizes, and the
// grain needs hundreds of strokes, so they are rasterised here, not in paint().
void EonMiniEEFEditor::rebuildWoodCache()
{
    const auto w = getWidth();
    const auto h = getHeight();
    if (w <= 0 || h <= 0)
        return;

    // The densest connected display, so the panel stays sharp when its window
    // moves between monitors without a resize.
    float scale = 1.0f;
    const auto& displays = juce::Desktop::getInstance().getDisplays().displays;
    for (const auto& display : displays)
        scale = juce::jmax (scale, (float) display.scale);
    if (displays.isEmpty())
        scale = 2.0f;

    woodCache = juce::Image (juce::Image::ARGB, juce::roundToInt ((float) w * scale),
                             juce::roundToInt ((float) h * scale), true);
    juce::Graphics wood (woodCache);
    wood.addTransform (juce::AffineTransform::scale (scale));
    wood.fillAll (bg);
    juce::ColourGradient cheek (juce::Colour (0xFF8A6440), 0.0f, 0.0f,
                                walnut, 0.0f, (float) h, false);
    wood.setGradientFill (cheek);
    wood.fillRect (0, 0, w, h);

    // Cathedral grain: nested arcs whose centre wanders down the board,
    // which is what gives flat-sawn walnut its arch pattern.
    wood.setColour (juce::Colours::black.withAlpha (0.16f));
    for (int arc = 0; arc < 26; ++arc)
    {
        const float t = (float) arc / 26.0f;
        const float centreY = (float) h * (0.08f + 0.92f * t);
        const float centreX = (float) w * (0.5f + 0.22f * std::sin (t * 5.1f));
        const float radius = (float) w * (0.16f + 0.40f * t);
        juce::Path band;
        band.addCentredArc (centreX, centreY, radius, radius * 2.4f,
                            0.0f, 1.05f, 2.10f, true);
        wood.strokePath (band, juce::PathStrokeType (0.7f + 0.5f * t,
                                                     juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
    }
    // Fine pore lines running with the grain.
    for (int line = 0; line < 46; ++line)
    {
        const float t = (float) line / 46.0f;
        const float y = (float) h * (0.02f + 0.96f * t);
        const float wobble = 5.0f * std::sin (t * 11.0f) + 2.5f * std::sin (t * 27.0f);
        wood.setColour (juce::Colours::black.withAlpha (0.045f + 0.045f
                                  * (0.5f + 0.5f * std::sin (t * 19.0f))));
        wood.drawLine (0.0f, y + wobble, (float) w, y - wobble, 0.8f);
        wood.setColour (juce::Colour (0xFFC9A273).withAlpha (0.035f));
        wood.drawLine (0.0f, y + wobble + 1.0f, (float) w, y - wobble + 1.0f, 0.6f);
    }
    // Speckle: the open pores that make a satin lacquer look like wood.
    for (int speck = 0; speck < 320; ++speck)
    {
        const float x = std::fmod ((float) speck * 97.13f, (float) w);
        const float y = std::fmod ((float) speck * 61.77f, (float) h);
        wood.setColour (juce::Colours::black.withAlpha (0.045f));
        wood.fillEllipse (x, y, 1.6f, 0.9f);
    }
    // One consistent light source: a soft sheen falling from the upper left.
    juce::ColourGradient sheen (juce::Colour (0x18FFE0B0), 0.0f, 0.0f,
                                juce::Colours::transparentBlack, (float) w * 0.7f,
                                (float) h, false);
    wood.setGradientFill (sheen);
    wood.fillRect (0, 0, w, h);

    // The cabinet face: one continuous anodised plate between the cheeks.
    // Etched sections are painted on it later; the plate itself and its
    // brushing never change after a resize, so they live in the cache.
    const auto plate = juce::Rectangle<float> ((float) contentMargin - 12.0f, 6.0f,
                                               (float) w - 2.0f * ((float) contentMargin - 12.0f),
                                               (float) h - 12.0f);
    wood.setColour (juce::Colours::black.withAlpha (0.62f));
    wood.fillRoundedRectangle (plate.expanded (3.0f).translated (0.0f, 2.0f), 9.0f);
    juce::ColourGradient anodised (juce::Colour (0xFF2C2822), plate.getX(), plate.getY(),
                                   juce::Colour (0xFF15130F), plate.getRight(), plate.getBottom(), false);
    wood.setGradientFill (anodised);
    wood.fillRoundedRectangle (plate, 6.0f);
    wood.saveState();
    juce::Path plateClip;
    plateClip.addRoundedRectangle (plate, 6.0f);
    wood.reduceClipRegion (plateClip.getBounds().toNearestInt());
    for (int brushY = (int) plate.getY(); brushY < (int) plate.getBottom(); brushY += 2)
    {
        const float phase = 0.5f + 0.5f * std::sin ((float) brushY * 0.9f);
        wood.setColour (juce::Colours::white.withAlpha (0.007f + 0.010f * phase));
        wood.fillRect ((int) plate.getX(), brushY, (int) plate.getWidth(), 1);
    }
    wood.restoreState();
    // Lit top edge, shaded bottom edge: a sheet of metal has thickness.
    wood.setColour (juce::Colour (0xFF8A7C66).withAlpha (0.55f));
    wood.drawRoundedRectangle (plate.reduced (0.5f), 6.0f, 1.0f);
    wood.setColour (juce::Colours::black.withAlpha (0.55f));
    wood.drawLine (plate.getX() + 6.0f, plate.getBottom() - 1.0f,
                   plate.getRight() - 6.0f, plate.getBottom() - 1.0f, 1.2f);

    // The cheeks are bolted on: one slotted screw per corner, on the wood
    // rather than the face.  Static geometry, so it lives in the cache.
    for (const float screwX : { (float) contentMargin * 0.5f,
                                (float) w - (float) contentMargin * 0.5f })
        for (const float screwY : { 22.0f, (float) h - 22.0f })
        {
            constexpr float head = 7.0f;
            wood.setColour (juce::Colours::black.withAlpha (0.45f));
            wood.fillEllipse (screwX - head, screwY - head + 1.4f, head * 2.0f, head * 2.0f);
            juce::ColourGradient steel (juce::Colour (0xFFB9A98C), screwX - head, screwY - head,
                                        juce::Colour (0xFF5A4C39), screwX + head, screwY + head, false);
            wood.setGradientFill (steel);
            wood.fillEllipse (screwX - head, screwY - head, head * 2.0f, head * 2.0f);
            wood.setColour (juce::Colours::black.withAlpha (0.62f));
            wood.drawLine (screwX - head * 0.62f, screwY, screwX + head * 0.62f, screwY, 1.6f);
            wood.setColour (juce::Colour (0xFFE6D8BD).withAlpha (0.22f));
            wood.drawLine (screwX - head * 0.62f, screwY - 1.1f,
                           screwX + head * 0.62f, screwY - 1.1f, 0.7f);
        }
}
void EonMiniEEFEditor::paint (juce::Graphics& g)
{
    const auto w = getWidth();
    const auto h = getHeight();
    g.drawImage (woodCache, getLocalBounds().toFloat());

    const EditorLayout layout (w, h);
    const auto engrave = [&g] (const juce::String& text, Area area, float height, float alpha,
                               juce::Justification justification = juce::Justification::centredLeft)
    {
        g.setColour (ink.withAlpha (alpha));
        g.setFont (Look::panelFont (height, true, 0.93f));
        g.drawText (text, area, justification);
    };

    // Header: no card, only a screened rule under the name plate.
    g.setColour (ink.withAlpha (0.22f));
    g.fillRect (contentMargin, contentTop - 8, w - 2 * contentMargin, 1);
    g.setColour (ink);
    g.setFont (Look::displayFont (Look::titleText));
    g.drawText ("EEF-JP8000", contentMargin, 16, 200, 28, juce::Justification::centredLeft);
    g.setColour (ink.withAlpha (0.70f));
    g.setFont (Look::signatureFont (Look::valueText));
    g.drawText ("aoi yume", contentMargin, 48, 200, 24, juce::Justification::centredLeft);
    const auto caption = [&engrave] (const juce::String& text, Area control)
    {
        engrave (text, control.withY (12).withHeight (14), Look::smallText, 0.80f);
    };
    caption ("QUALITY", layout.quality);
    caption ("PATCH", layout.patch);
    caption ("ACTIONS", layout.actions);
    caption ("OUTPUT", layout.meter.withTrimmedLeft (24));

    drawReadout (g);

    for (size_t channel = 0; channel < meters.size(); ++channel)
    {
        const auto& meter = meters[channel];
        auto row = Area (layout.meter.getX(), meterRowY[channel], layout.meter.getWidth(), 8);
        engrave (channel == 0 ? "L" : "R", row.removeFromLeft (24).expanded (0, 2), Look::smallText, 0.80f);
        const int pitch = row.getWidth() / PeakMeter::segments;
        for (int segment = 0; segment < PeakMeter::segments; ++segment)
        {
            const bool lit = segment < meter.litSegments() || segment == meter.heldSegment();
            // Green for level, amber near the top, red on the last lamps.
            const auto lamp = segment >= 10 ? juce::Colour (0xffd0553f)
                            : segment >= 8 ? EonPalette::accent : juce::Colour (0xff8aa46b);
            g.setColour (lit ? lamp : lamp.withAlpha (0.16f));
            g.fillRoundedRectangle (row.removeFromLeft (pitch).withTrimmedRight (2).toFloat(), 2.0f);
        }
    }

    // One section = one etched area: a hairline outline and a screened title.
    const auto etch = [&g] (Area area, bool raised)
    {
        g.setColour (raised ? ink.withAlpha (0.055f) : juce::Colours::black.withAlpha (0.20f));
        g.fillRoundedRectangle (area.toFloat(), 4.0f);
        g.setColour (ink.withAlpha (raised ? 0.34f : 0.14f));
        g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 4.0f, 1.0f);
    };
    const auto rule = [&g] (Area area)
    {
        g.setColour (ink.withAlpha (0.16f));
        g.fillRect (area.getX() + inset, area.getY() + 36, area.getWidth() - 2 * inset, 1);
    };
    const auto section = [&] (Area area, const juce::String& title)
    {
        etch (area, false);
        engrave (title.replace ("|", juce::String::charToString (0x00b7)),
                 area.reduced (inset, 0).withHeight (36), Look::bodyText, 0.88f);
        rule (area);
    };
    // A lamp shows which oscillators are in the mix.
    const auto lamp = [&] (juce::Point<int> centre, size_t oscillator)
    {
        const auto bounds = juce::Rectangle<float> (8.0f, 8.0f).withCentre (centre.toFloat());
        g.setColour (oscillatorSounding[oscillator] ? EonPalette::accent : EonPalette::well);
        g.fillEllipse (bounds);
        g.setColour (ink.withAlpha (0.35f));
        g.drawEllipse (bounds, 1.0f);
    };

    etch (layout.hero, true);
    rule (layout.hero);
    engrave ("OSCILLATOR 1", layout.hero.reduced (inset + 16, 0).withHeight (36), Look::valueText, 1.0f);
    lamp ({ layout.hero.getX() + inset + 4, layout.hero.getY() + 18 }, 0);
    for (size_t layer = 0; layer < layout.layers.size(); ++layer)
    {
        const auto area = layout.layers[layer];
        const int titleY = area.getCentreY() - 32;
        etch (area, false);
        engrave ("OSC " + juce::String (layer + 2),
                 { area.getX() + inset + 16, titleY, 96, 24 }, Look::bodyText,
                 oscillatorSounding[layer + 1] ? 0.88f : 0.62f);
        lamp ({ area.getX() + inset + 4, titleY + 12 }, layer + 1);
    }
    section (layout.strip, "VOICE  |  UNISON  |  MIX");
    section (layout.envelope, "AMP ENVELOPE  |  FILTER ENVELOPE");
    section (layout.filter, "FILTER  |  OUTPUT");
    section (layout.modulation, "MODULATION");
    section (layout.fx, "GLOBAL FX  |  DELAY  |  CHORUS  |  REVERB");
    engrave ("OSC 1-4  >  FILTER  >  AMP  >  FX  >  DRIVE  >  OUT",
             layout.fx.reduced (inset, 0).withHeight (36), Look::smallText, 0.62f,
             juce::Justification::centredRight);
}

void EonMiniEEFEditor::drawReadout (juce::Graphics& g) const
{
    auto area = EditorLayout (getWidth(), getHeight()).readout;
    g.setColour (EonPalette::well);
    g.fillRoundedRectangle (area.toFloat(), 4.0f);
    g.setColour (ink.withAlpha (0.28f));
    g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 4.0f, 1.0f);
    area = area.reduced (8, 4);
    g.setColour (ink.withAlpha (0.80f));
    g.setFont (Look::panelFont (Look::smallText, true, 0.93f));
    g.drawText (readoutTitle, area.removeFromTop (14), juce::Justification::centredLeft);
    g.setColour (EonPalette::accentHot);
    g.setFont (Look::readoutFont (Look::valueText));
    g.drawText (readoutValue, area, juce::Justification::centredLeft);
}

void EonMiniEEFEditor::mouseEnter (const juce::MouseEvent& event)
{
    if (auto* slider = dynamic_cast<juce::Slider*> (event.eventComponent))
    {
        readoutSlider = slider;
        refreshReadout();
    }
}

void EonMiniEEFEditor::resized()
{
    // Below the minimum the fixed rows overlap by construction, and a resize
    // limit is only a request to the host, so grow back to the minimum.
    if (getHeight() < minimumEditorHeight || getWidth() < minimumEditorWidth)
    {
        setSize (juce::jmax (minimumEditorWidth, getWidth()),
                 juce::jmax (minimumEditorHeight, getHeight()));
        return;
    }

    rebuildWoodCache();
    const EditorLayout layout (getWidth(), getHeight());
    oversamplingMode.setBounds (layout.quality);
    presetMenu.setBounds (layout.patch);
    auto actions = layout.actions;
    for (auto* button : { &initButton, &saveButton, &loadButton })
    {
        button->setBounds (actions.removeFromLeft (56));
        actions.removeFromLeft (8);
    }

    osc1Wave.setBounds (titleRowSlot (layout.hero, 128));
    auto hero = contentOf (layout.hero);
    const int heroRows = Look::dialRowHeight (Look::hero) + Look::dialRowHeight (Look::primary);
    const int heroGap = (hero.getHeight() - heroRows) / 3;
    hero.removeFromTop (heroGap);
    layOutRow (takeRow (hero, Look::hero), { &oscLevel[0], &oscCoarse[0], &oscFine[0] });
    hero.removeFromTop (heroGap);
    layOutRow (takeRow (hero, Look::primary), { &oscPhase[0], &oscPan[0], &oscPulseWidth[0] });

    std::array<juce::ComboBox*, 3> layerWaves { &osc2Wave, &osc3Wave, &osc4Wave };
    for (size_t layer = 0; layer < layout.layers.size(); ++layer)
    {
        auto area = layout.layers[layer].reduced (inset, 0);
        layerWaves[layer]->setBounds (area.removeFromLeft (112).withY (area.getCentreY()).withHeight (controlHeight));
        area.removeFromLeft (8);
        const auto osc = layer + 1;
        layOutRow (area.withSizeKeepingCentre (area.getWidth(), Look::dialRowHeight (Look::compact)),
                   { &oscLevel[osc], &oscCoarse[osc], &oscFine[osc],
                     &oscPhase[osc], &oscPan[osc], &oscPulseWidth[osc] });
    }

    auto strip = contentOf (layout.strip);
    auto stripRow = takeRow (strip, Look::standard);
    voiceMode.setBounds (selectorBeside (stripRow, 112));
    layOutRow (stripRow, { &unisonVoices, &unisonDetune, &unisonSpread, &unisonPhase, &unisonDrift,
                           &voiceVariance, &noiseMix, &subOscLevel, &oscSync, &amDepth });

    // The three lower sections share the same two dial rows.
    const auto twoRows = [] (Area section)
    {
        auto area = contentOf (section);
        const int rowHeight = Look::dialRowHeight (Look::standard);
        const int gap = (area.getHeight() - 2 * rowHeight) / 3;
        area.removeFromTop (gap);
        const auto first = area.removeFromTop (rowHeight);
        area.removeFromTop (gap);
        return std::array<Area, 2> { first, area.removeFromTop (rowHeight) };
    };
    const auto envelope = twoRows (layout.envelope);
    layOutRow (envelope[0], { &attack, &decay, &sustain, &release, &envCurve });
    layOutRow (envelope[1], { &filterAttack, &filterDecay, &filterSustain, &filterRelease, &filterEnvAmount });
    auto filter = twoRows (layout.filter);
    filterMode.setBounds (selectorBeside (filter[0], 88));
    layOutRow (filter[0], { &cutoff, &resonance, &filterDrive });
    driveCurveMode.setBounds (selectorBeside (filter[1], 88));
    layOutRow (filter[1], { &drive, &ampSaturation, &gain });
    lfoShapeMode.setBounds (titleRowSlot (layout.modulation, 88));
    const auto modulation = twoRows (layout.modulation);
    layOutRow (modulation[0], { &lfoRate, &lfoDepth, &lfoPitch, &velocityAmount });
    layOutRow (modulation[1], { &modAmount[0], &modAmount[1], &modAmount[2], &modAmount[3] });

    const auto fx = contentOf (layout.fx);
    layOutRow (fx.withSizeKeepingCentre (fx.getWidth(), Look::dialRowHeight (Look::standard)),
               { &fxWet, &delayTime, &delayFeedback, &delayStereo, &chorusDepth, &chorusRate,
                 &chorusMix, &reverbMix, &reverbModulation });
}
