// ==================== Source/Plugin/PluginEditor.cpp ====================
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <concepts>
#include <random>

namespace
{
struct MeterReadings
{
    float inL  = 0.0f;
    float inR  = 0.0f;
    float outL = 0.0f;
    float outR = 0.0f;
    float grDb = 0.0f;
};

template <typename Engine>
MeterReadings extractMeterReadings(const Engine& eng) noexcept
{
    MeterReadings r;

    // Struct-based meter getters
    if constexpr (requires { eng.getMeters(); })
    {
        const auto m = eng.getMeters();
        if constexpr (requires { m.inL; })              r.inL  = static_cast<float>(m.inL);
        else if constexpr (requires { m.inputPeakL; })  r.inL  = static_cast<float>(m.inputPeakL);
        else if constexpr (requires { m.inputLevelL; }) r.inL  = static_cast<float>(m.inputLevelL);

        if constexpr (requires { m.inR; })              r.inR  = static_cast<float>(m.inR);
        else if constexpr (requires { m.inputPeakR; })  r.inR  = static_cast<float>(m.inputPeakR);
        else if constexpr (requires { m.inputLevelR; }) r.inR  = static_cast<float>(m.inputLevelR);
        else                                            r.inR  = r.inL;

        if constexpr (requires { m.outL; })              r.outL = static_cast<float>(m.outL);
        else if constexpr (requires { m.outputPeakL; })  r.outL = static_cast<float>(m.outputPeakL);
        else if constexpr (requires { m.outputLevelL; }) r.outL = static_cast<float>(m.outputLevelL);

        if constexpr (requires { m.outR; })              r.outR = static_cast<float>(m.outR);
        else if constexpr (requires { m.outputPeakR; })  r.outR = static_cast<float>(m.outputPeakR);
        else if constexpr (requires { m.outputLevelR; }) r.outR = static_cast<float>(m.outputLevelR);
        else                                             r.outR = r.outL;

        if constexpr (requires { m.grDb; })                 r.grDb = static_cast<float>(m.grDb);
        else if constexpr (requires { m.gainReductionDb; }) r.grDb = static_cast<float>(m.gainReductionDb);
        return r;
    }

    // Method-based or direct atomic meter accessors
    if constexpr (requires { eng.getInputPeakL(); })          r.inL = static_cast<float>(eng.getInputPeakL());
    else if constexpr (requires { eng.getInputLevelL(); })    r.inL = static_cast<float>(eng.getInputLevelL());
    else if constexpr (requires { eng.getInputPeak(); })      r.inL = static_cast<float>(eng.getInputPeak());
    else if constexpr (requires { eng.inputPeakL.load(); })   r.inL = eng.inputPeakL.load(std::memory_order_relaxed);
    else if constexpr (requires { eng.meterInL.load(); })     r.inL = eng.meterInL.load(std::memory_order_relaxed);

    if constexpr (requires { eng.getInputPeakR(); })          r.inR = static_cast<float>(eng.getInputPeakR());
    else if constexpr (requires { eng.getInputLevelR(); })    r.inR = static_cast<float>(eng.getInputLevelR());
    else if constexpr (requires { eng.inputPeakR.load(); })   r.inR = eng.inputPeakR.load(std::memory_order_relaxed);
    else if constexpr (requires { eng.meterInR.load(); })     r.inR = eng.meterInR.load(std::memory_order_relaxed);
    else                                                      r.inR = r.inL;

    if constexpr (requires { eng.getOutputPeakL(); })         r.outL = static_cast<float>(eng.getOutputPeakL());
    else if constexpr (requires { eng.getOutputLevelL(); })   r.outL = static_cast<float>(eng.getOutputLevelL());
    else if constexpr (requires { eng.getOutputPeak(); })     r.outL = static_cast<float>(eng.getOutputPeak());
    else if constexpr (requires { eng.outputPeakL.load(); })  r.outL = eng.outputPeakL.load(std::memory_order_relaxed);
    else if constexpr (requires { eng.meterOutL.load(); })    r.outL = eng.meterOutL.load(std::memory_order_relaxed);

    if constexpr (requires { eng.getOutputPeakR(); })         r.outR = static_cast<float>(eng.getOutputPeakR());
    else if constexpr (requires { eng.getOutputLevelR(); })   r.outR = static_cast<float>(eng.getOutputLevelR());
    else if constexpr (requires { eng.outputPeakR.load(); })  r.outR = eng.outputPeakR.load(std::memory_order_relaxed);
    else if constexpr (requires { eng.meterOutR.load(); })    r.outR = eng.meterOutR.load(std::memory_order_relaxed);
    else                                                      r.outR = r.outL;

    if constexpr (requires { eng.getGainReductionDb(); })        r.grDb = static_cast<float>(eng.getGainReductionDb());
    else if constexpr (requires { eng.getCompGainReduction(); }) r.grDb = static_cast<float>(eng.getCompGainReduction());
    else if constexpr (requires { eng.gainReductionDb.load(); }) r.grDb = eng.gainReductionDb.load(std::memory_order_relaxed);
    else if constexpr (requires { eng.meterGrDb.load(); })       r.grDb = eng.meterGrDb.load(std::memory_order_relaxed);

    return r;
}

template <typename Gen>
anima::ParameterSnapshot invokeHappyAccident(Gen& gen, const anima::ParameterSnapshot& current, float amount)
{
    if constexpr (requires { { gen.generate(current, amount) } -> std::convertible_to<anima::ParameterSnapshot>; })
        return gen.generate(current, amount);
    else if constexpr (requires { { gen.mutate(current, amount) } -> std::convertible_to<anima::ParameterSnapshot>; })
        return gen.mutate(current, amount);
    else if constexpr (requires { { gen.createVariation(current, amount) } -> std::convertible_to<anima::ParameterSnapshot>; })
        return gen.createVariation(current, amount);
    else if constexpr (requires { { gen.randomize(current, amount) } -> std::convertible_to<anima::ParameterSnapshot>; })
        return gen.randomize(current, amount);
    else if constexpr (requires { { gen.generate(amount) } -> std::convertible_to<anima::ParameterSnapshot>; })
        return gen.generate(amount);
    else if constexpr (requires { { gen.generate(current) } -> std::convertible_to<anima::ParameterSnapshot>; })
        return gen.generate(current);
    else if constexpr (requires { { gen.generate() } -> std::convertible_to<anima::ParameterSnapshot>; })
        return gen.generate();
    else if constexpr (requires { gen.mutate(const_cast<anima::ParameterSnapshot&>(current), amount); })
    {
        auto copy = current;
        gen.mutate(copy, amount);
        return copy;
    }
    else
    {
        // Constrained musical fallback mutation if HappyAccidentsGenerator uses a custom method name
        static thread_local std::mt19937 rng { std::random_device{}() };
        std::uniform_real_distribution<float> uni(-1.0f, 1.0f);
        std::uniform_int_distribution<int> charDist(0, anima::kNumFactoryCharacters - 1);

        auto s = current;
        auto nudge = [&](float v, float lo, float hi, float scale) -> float
        {
            return std::clamp(v + uni(rng) * amount * scale, lo, hi);
        };

        s.morphX             = nudge(s.morphX, 0.0f, 1.0f, 0.75f);
        s.morphY             = nudge(s.morphY, 0.0f, 1.0f, 0.75f);
        s.characterIntensity = nudge(s.characterIntensity, 0.25f, 0.95f, 0.35f);

        if (amount > 0.55f)
        {
            s.cornerTL = charDist(rng);
            s.cornerTR = charDist(rng);
            s.cornerBL = charDist(rng);
            s.cornerBR = charDist(rng);
        }

        s.satDrive          = nudge(s.satDrive, 0.05f, 0.85f, 0.45f);
        s.satWarmth         = nudge(s.satWarmth, 0.1f, 0.9f, 0.45f);
        s.toneTilt          = nudge(s.toneTilt, -0.6f, 0.6f, 0.50f);
        s.tonePresence      = nudge(s.tonePresence, -0.4f, 0.6f, 0.45f);
        s.toneAir           = nudge(s.toneAir, -0.3f, 0.7f, 0.45f);
        s.formantShift      = nudge(s.formantShift, -0.45f, 0.45f, 0.40f);
        s.formantBody       = nudge(s.formantBody, -0.4f, 0.5f, 0.40f);
        s.widthStereo       = nudge(s.widthStereo, 0.0f, 0.75f, 0.45f);
        s.widthRoom         = nudge(s.widthRoom, 0.0f, 0.65f, 0.40f);
        s.texOrganic        = nudge(s.texOrganic, 0.0f, 0.55f, 0.40f);
        return s;
    }
}

template <size_t N>
juce::StringArray toStringArray(const std::array<std::string_view, N>& arr)
{
    juce::StringArray out;
    for (const auto& sv : arr)
        out.add(juce::String(sv.data(), sv.size()));
    return out;
}
} // namespace

AnimaAudioProcessorEditor::AnimaAudioProcessorEditor(AnimaAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      processorRef(processor),
      morphPad(processor.apvts)
{
    using namespace anima;
    using namespace anima::ui;

    setLookAndFeel(&lookAndFeel);

    // -------------------------------------------------------------------------
    // Top Header Controls
    // -------------------------------------------------------------------------
    prevPresetBtn.setTooltip("Previous Preset");
    prevPresetBtn.onClick = [this] { loadPresetByIndex(processorRef.presetManager.previousPreset()); };
    addAndMakeVisible(prevPresetBtn);

    presetCombo.setJustificationType(juce::Justification::centredLeft);
    presetCombo.onChange = [this]
    {
        const int selectedId = presetCombo.getSelectedId();
        if (selectedId >= 1)
            loadPresetByIndex(selectedId - 1);
    };
    addAndMakeVisible(presetCombo);
    rebuildPresetMenu();

    nextPresetBtn.setTooltip("Next Preset");
    nextPresetBtn.onClick = [this] { loadPresetByIndex(processorRef.presetManager.nextPreset()); };
    addAndMakeVisible(nextPresetBtn);

    savePresetBtn.setTooltip("Save current state as a User Preset");
    savePresetBtn.onClick = [this] { promptSaveUserPreset(); };
    addAndMakeVisible(savePresetBtn);

    abToggleBtn.setTooltip("Switch between A and B comparison slots");
    abToggleBtn.setClickingTogglesState(false);
    abToggleBtn.onClick = [this] { toggleABState(); };
    addAndMakeVisible(abToggleBtn);

    abCopyBtn.setTooltip("Copy active slot into the inactive A/B slot");
    abCopyBtn.onClick = [this] { copyActiveToOtherAB(); };
    addAndMakeVisible(abCopyBtn);

    undoBtn.setTooltip("Undo last change");
    undoBtn.onClick = [this] { processorRef.undoManager.undo(); };
    addAndMakeVisible(undoBtn);

    redoBtn.setTooltip("Redo last change");
    redoBtn.onClick = [this] { processorRef.undoManager.redo(); };
    addAndMakeVisible(redoBtn);

    hqCombo.addItem("0-Lat", 1);
    hqCombo.addItem("2x HQ", 2);
    hqCombo.addItem("4x HQ", 3);
    hqCombo.setTooltip("Oversampling & Anti-Aliasing Quality");
    addAndMakeVisible(hqCombo);
    hqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processorRef.apvts, ParamIDs::hqMode, hqCombo);

    bypassBtn.setClickingTogglesState(true);
    bypassBtn.setColour(juce::TextButton::buttonOnColourId, Palette::accentDanger.withAlpha(0.35f));
    bypassBtn.setColour(juce::TextButton::textColourOnId,   Palette::textPrimary);
    bypassBtn.setTooltip("Global Master Bypass");
    addAndMakeVisible(bypassBtn);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processorRef.apvts, ParamIDs::bypass, bypassBtn);

    // -------------------------------------------------------------------------
    // Left / Right I/O Strips
    // -------------------------------------------------------------------------
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);
    addAndMakeVisible(grMeter);

    inputGainKnob  = std::make_unique<LabeledKnob>(processorRef.apvts, ParamIDs::inputGainDb,  "IN",  Palette::accentPrimary, " dB");
    outputGainKnob = std::make_unique<LabeledKnob>(processorRef.apvts, ParamIDs::outputGainDb, "OUT", Palette::accentPrimary, " dB");
    globalMixKnob  = std::make_unique<LabeledKnob>(processorRef.apvts, ParamIDs::globalMix,    "MIX", Palette::accentViolet);

    addAndMakeVisible(*inputGainKnob);
    addAndMakeVisible(*outputGainKnob);
    addAndMakeVisible(*globalMixKnob);

    // -------------------------------------------------------------------------
    // Character Morph Hero Column
    // -------------------------------------------------------------------------
    addAndMakeVisible(morphPad);

    morphMacrosCard = std::make_unique<ModuleCardComponent>(
        processorRef.apvts, "Character Engine", Palette::accentViolet, nullptr, 3);
    morphMacrosCard->addKnob(ParamIDs::characterIntensity, "Intensity");
    morphMacrosCard->addKnob(ParamIDs::morphModDepth,      "Mod Depth");
    morphMacrosCard->addKnob(ParamIDs::morphModRateHz,     "Mod Rate", " Hz");
    addAndMakeVisible(*morphMacrosCard);

    // Happy Accidents Panel
    haSubtleBtn.setTooltip("Generate a subtle musical variation");
    haSubtleBtn.onClick = [this] { triggerHappyAccident(0.28f, "Subtle variation applied"); };
    addAndMakeVisible(haSubtleBtn);

    haInspireBtn.setColour(juce::TextButton::buttonColourId, Palette::accentViolet.withAlpha(0.26f));
    haInspireBtn.setColour(juce::TextButton::textColourOffId, Palette::textPrimary);
    haInspireBtn.setTooltip("Generate a balanced vocal character discovery");
    haInspireBtn.onClick = [this] { triggerHappyAccident(0.58f, "Happy Accident generated"); };
    addAndMakeVisible(haInspireBtn);

    haWildBtn.setTooltip("Generate a bold experimental transformation");
    haWildBtn.onClick = [this] { triggerHappyAccident(0.92f, "Wild mutation applied"); };
    addAndMakeVisible(haWildBtn);

    haRevertBtn.setTooltip("Revert to state before last Happy Accident");
    haRevertBtn.setEnabled(false);
    haRevertBtn.onClick = [this] { revertHappyAccident(); };
    addAndMakeVisible(haRevertBtn);

    haStatusLabel.setText("Constrained musical randomization", juce::dontSendNotification);
    haStatusLabel.setFont(AnimaLookAndFeel::makeFont(10.5f, false));
    haStatusLabel.setColour(juce::Label::textColourId, Palette::textMuted);
    haStatusLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(haStatusLabel);

    // -------------------------------------------------------------------------
    // 7 DSP Module Cards
    // -------------------------------------------------------------------------
    // Module A: Saturation
    satCard = std::make_unique<ModuleCardComponent>(
        processorRef.apvts, "Saturation", Palette::accentSat, ParamIDs::satEnabled, 3);
    satCard->addHeaderCombo(ParamIDs::satMode, toStringArray(kSaturationModeNames));
    satCard->addHeaderToggle(ParamIDs::satMultiband, "MB", "Multiband Vocal Saturation");
    satCard->addKnob(ParamIDs::satDrive,     "Drive");
    satCard->addKnob(ParamIDs::satCharacter, "Character");
    satCard->addKnob(ParamIDs::satWarmth,    "Warmth");
    satCard->addKnob(ParamIDs::satDensity,   "Density");
    satCard->addKnob(ParamIDs::satMix,       "Mix");
    satCard->addKnob(ParamIDs::satOutputDb,  "Output", " dB");
    addAndMakeVisible(*satCard);

    // Module B: Vocal Tone
    toneCard = std::make_unique<ModuleCardComponent>(
        processorRef.apvts, "Vocal Tone", Palette::accentTone, ParamIDs::toneEnabled, 4);
    toneCard->addKnob(ParamIDs::toneTilt,          "Tilt");
    toneCard->addKnob(ParamIDs::toneWarmth,        "Warmth");
    toneCard->addKnob(ParamIDs::toneLowMidClean,   "Low-Mid");
    toneCard->addKnob(ParamIDs::toneResonanceCtrl, "Res Ctrl");
    toneCard->addKnob(ParamIDs::tonePresence,      "Presence");
    toneCard->addKnob(ParamIDs::toneAir,           "Air");
    toneCard->addKnob(ParamIDs::toneHarmonicBal,   "Harm Bal");
    addAndMakeVisible(*toneCard);

    // Module C: Formant
    formantCard = std::make_unique<ModuleCardComponent>(
        processorRef.apvts, "Formant", Palette::accentFormant, ParamIDs::formantEnabled, 4);
    formantCard->addKnob(ParamIDs::formantShift,     "Shift");
    formantCard->addKnob(ParamIDs::formantBody,      "Body");
    formantCard->addKnob(ParamIDs::formantNasal,     "Nasal");
    formantCard->addKnob(ParamIDs::formantThroat,    "Throat");
    formantCard->addKnob(ParamIDs::formantSynthetic, "Synth");
    formantCard->addKnob(ParamIDs::formantModDepth,  "Mod Dep");
    formantCard->addKnob(ParamIDs::formantModRateHz, "Mod Rate", " Hz");
    formantCard->addKnob(ParamIDs::formantMix,       "Mix");
    addAndMakeVisible(*formantCard);

    // Module D: Dynamics
    dynCard = std::make_unique<ModuleCardComponent>(
        processorRef.apvts, "Dynamics", Palette::accentDyn, ParamIDs::dynEnabled, 3);
    dynCard->addHeaderCombo(ParamIDs::dynMode, juce::StringArray { "Transparent", "Character" });
    dynCard->addKnob(ParamIDs::dynAmount,      "Amount");
    dynCard->addKnob(ParamIDs::dynDensity,     "Density");
    dynCard->addKnob(ParamIDs::dynTransient,   "Transient");
    dynCard->addKnob(ParamIDs::dynSoftClip,    "Soft Clip");
    dynCard->addKnob(ParamIDs::dynParallelMix, "Parallel");
    addAndMakeVisible(*dynCard);

    // Module E: Width & Space
    widthCard = std::make_unique<ModuleCardComponent>(
        processorRef.apvts, "Width & Space", Palette::accentWidth, ParamIDs::widthEnabled, 3);
    widthCard->addKnob(ParamIDs::widthStereo,  "Stereo");
    widthCard->addKnob(ParamIDs::widthMicro,   "Micro");
    widthCard->addKnob(ParamIDs::widthRoom,    "Room");
    widthCard->addKnob(ParamIDs::widthDoubler, "Doubler");
    widthCard->addKnob(ParamIDs::widthMod,     "Motion");
    addAndMakeVisible(*widthCard);

    // Module F: Texture
    texCard = std::make_unique<ModuleCardComponent>(
        processorRef.apvts, "Texture", Palette::accentTexture, ParamIDs::texEnabled, 4);
    texCard->addKnob(ParamIDs::texInstability, "Instab");
    texCard->addKnob(ParamIDs::texLoFi,        "Lo-Fi");
    texCard->addKnob(ParamIDs::texOrganic,     "Organic");
    texCard->addKnob(ParamIDs::texRhythm,      "Rhythm");
    texCard->addKnob(ParamIDs::texRhythmRate,  "Rate");
    texCard->addKnob(ParamIDs::texFilter,      "Filter");
    texCard->addKnob(ParamIDs::texMix,         "Mix");
    addAndMakeVisible(*texCard);

    // Module G: Creative FX
    fxCard = std::make_unique<ModuleCardComponent>(
        processorRef.apvts, "Creative FX", Palette::accentFx, ParamIDs::fxEnabled, 3);
    fxCard->addHeaderCombo(ParamIDs::fxMode, toStringArray(kCreativeModeNames));
    fxCard->addKnob(ParamIDs::fxAmount,     "Amount");
    fxCard->addKnob(ParamIDs::fxTone,       "Tone");
    fxCard->addKnob(ParamIDs::fxPitchSemi,  "Pitch", " st");
    fxCard->addKnob(ParamIDs::fxGlitchRate, "Glitch");
    fxCard->addKnob(ParamIDs::fxMix,        "Mix");
    addAndMakeVisible(*fxCard);

    // Initialize A/B snapshots
    slotA = processorRef.readSnapshotFromAPVTS();
    slotB = slotA;

    setResizable(true, true);
    setResizeLimits(1060, 700, 1720, 1120);
    setSize(1280, 820);

    startTimerHz(30);
}

AnimaAudioProcessorEditor::~AnimaAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void AnimaAudioProcessorEditor::paint(juce::Graphics& g)
{
    using namespace anima::ui;

    g.fillAll(Palette::bgCanvas);

    // Top Header Bar
    g.setColour(Palette::bgHeader);
    g.fillRect(headerBarBounds);
    g.setColour(Palette::borderSubtle);
    g.drawHorizontalLine(headerBarBounds.getBottom() - 1, 0.0f, static_cast<float>(getWidth()));

    // Brand Title + Subtitle
    const auto brandArea = headerBarBounds.withWidth(210).reduced(14, 6);
    g.setFont(AnimaLookAndFeel::makeFont(20.0f, true));
    g.setColour(Palette::textPrimary);
    g.drawText("ANIMA", brandArea.getX(), brandArea.getY(), 86, 22, juce::Justification::centredLeft);

    g.setFont(AnimaLookAndFeel::makeFont(9.0f, true));
    g.setColour(Palette::accentViolet);
    g.drawText("VOCAL CHARACTER ENGINE", brandArea.getX(), brandArea.getY() + 22, 180, 13, juce::Justification::centredLeft);

    // I/O Strip Panels
    auto drawPanel = [&g](juce::Rectangle<int> rect)
    {
        const auto rf = rect.toFloat();
        g.setColour(Palette::bgCard);
        g.fillRoundedRectangle(rf, 7.0f);
        g.setColour(Palette::borderSubtle);
        g.drawRoundedRectangle(rf.reduced(0.5f), 7.0f, 1.0f);
    };

    drawPanel(leftIoBounds);
    drawPanel(rightIoBounds);

    // Happy Accidents Card
    {
        const auto rf = happyAccidentsBounds.toFloat();
        g.setColour(Palette::bgCard);
        g.fillRoundedRectangle(rf, 7.0f);

        g.saveState();
        juce::Path clip;
        clip.addRoundedRectangle(rf, 7.0f);
        g.reduceClipRegion(clip);
        g.setColour(Palette::bgCardHeader);
        g.fillRect(rf.withHeight(28.0f));
        g.setColour(Palette::accentViolet.withAlpha(0.8f));
        g.fillRect(rf.getX(), rf.getY(), rf.getWidth(), 2.0f);
        g.restoreState();

        g.setColour(Palette::borderSubtle);
        g.drawHorizontalLine(happyAccidentsBounds.getY() + 28, rf.getX() + 1.0f, rf.getRight() - 1.0f);
        g.drawRoundedRectangle(rf.reduced(0.5f), 7.0f, 1.0f);

        g.setFont(AnimaLookAndFeel::makeFont(11.0f, true));
        g.setColour(Palette::textPrimary);
        g.drawText("HAPPY ACCIDENTS",
                   happyAccidentsBounds.getX() + 10,
                   happyAccidentsBounds.getY() + 3,
                   happyAccidentsBounds.getWidth() - 20,
                   24,
                   juce::Justification::centredLeft);
    }
}

void AnimaAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    // -------------------------------------------------------------------------
    // Top Header Bar (50px)
    // -------------------------------------------------------------------------
    headerBarBounds = area.removeFromTop(50);
    {
        auto h = headerBarBounds.reduced(12, 11);
        h.removeFromLeft(190); // Reserve for ANIMA brand mark

        // Right utility cluster
        bypassBtn.setBounds(h.removeFromRight(68));
        h.removeFromRight(6);
        hqCombo.setBounds(h.removeFromRight(70));
        h.removeFromRight(10);
        redoBtn.setBounds(h.removeFromRight(46));
        h.removeFromRight(4);
        undoBtn.setBounds(h.removeFromRight(46));
        h.removeFromRight(10);
        abCopyBtn.setBounds(h.removeFromRight(42));
        h.removeFromRight(4);
        abToggleBtn.setBounds(h.removeFromRight(34));
        h.removeFromRight(14);

        // Centered Preset Browser Strip
        const int browserW = juce::jmin(360, h.getWidth());
        auto browser = h.withSizeKeepingCentre(browserW, h.getHeight());
        prevPresetBtn.setBounds(browser.removeFromLeft(26));
        browser.removeFromLeft(4);
        savePresetBtn.setBounds(browser.removeFromRight(48));
        browser.removeFromRight(4);
        nextPresetBtn.setBounds(browser.removeFromRight(26));
        browser.removeFromRight(4);
        presetCombo.setBounds(browser);
    }

    // -------------------------------------------------------------------------
    // Main Workspace
    // -------------------------------------------------------------------------
    auto body = area.reduced(10, 9);
    constexpr int gap = 8;

    // Left Input Strip
    leftIoBounds = body.removeFromLeft(66);
    {
        auto io = leftIoBounds.reduced(4, 6);
        inputGainKnob->setBounds(io.removeFromBottom(86));
        io.removeFromBottom(4);
        inputMeter.setBounds(io);
    }
    body.removeFromLeft(gap);

    // Right Output + GR Strip
    rightIoBounds = body.removeFromRight(92);
    {
        auto io = rightIoBounds.reduced(4, 6);
        globalMixKnob->setBounds(io.removeFromBottom(84));
        io.removeFromBottom(2);
        outputGainKnob->setBounds(io.removeFromBottom(84));
        io.removeFromBottom(4);

        auto grArea = io.removeFromLeft(28);
        grMeter.setBounds(grArea);
        io.removeFromLeft(2);
        outputMeter.setBounds(io);
    }
    body.removeFromRight(gap);

    // Character Morph Hero Column
    const int heroW = juce::jlimit(275, 345, static_cast<int>(static_cast<float>(body.getWidth()) * 0.285f));
    auto heroCol = body.removeFromLeft(heroW);
    body.removeFromLeft(gap);

    const int haHeight     = 112;
    const int macrosHeight = 132;
    happyAccidentsBounds   = heroCol.removeFromBottom(haHeight);
    heroCol.removeFromBottom(gap);
    morphMacrosCard->setBounds(heroCol.removeFromBottom(macrosHeight));
    heroCol.removeFromBottom(gap);
    morphPad.setBounds(heroCol);

    // Layout Happy Accidents internal controls
    {
        auto ha = happyAccidentsBounds.reduced(8, 6);
        ha.removeFromTop(26); // Card header
        haStatusLabel.setBounds(ha.removeFromBottom(16));
        ha.removeFromBottom(4);

        auto topBtns = ha.removeFromTop(26);
        haInspireBtn.setBounds(topBtns.removeFromLeft(static_cast<int>(topBtns.getWidth() * 0.66f)));
        topBtns.removeFromLeft(6);
        haRevertBtn.setBounds(topBtns);

        ha.removeFromTop(5);
        auto botBtns = ha.removeFromTop(24);
        const int halfW = (botBtns.getWidth() - 6) / 2;
        haSubtleBtn.setBounds(botBtns.removeFromLeft(halfW));
        botBtns.removeFromLeft(6);
        haWildBtn.setBounds(botBtns);
    }

    // -------------------------------------------------------------------------
    // 7 DSP Module Rack (3 Responsive Rows: 2 + 2 + 3 Cards)
    // -------------------------------------------------------------------------
    const int rowH = (body.getHeight() - gap * 2) / 3;

    // Row 1: Saturation | Vocal Tone
    auto row1 = body.removeFromTop(rowH);
    {
        const int half = (row1.getWidth() - gap) / 2;
        satCard->setBounds(row1.removeFromLeft(half));
        row1.removeFromLeft(gap);
        toneCard->setBounds(row1);
    }
    body.removeFromTop(gap);

    // Row 2: Formant | Dynamics
    auto row2 = body.removeFromTop(rowH);
    {
        const int formW = static_cast<int>(static_cast<float>(row2.getWidth() - gap) * 0.56f);
        formantCard->setBounds(row2.removeFromLeft(formW));
        row2.removeFromLeft(gap);
        dynCard->setBounds(row2);
    }
    body.removeFromTop(gap);

    // Row 3: Width & Space | Texture | Creative FX
    auto row3 = body;
    {
        const int usableW = row3.getWidth() - gap * 2;
        const int widthW  = static_cast<int>(static_cast<float>(usableW) * 0.31f);
        const int texW    = static_cast<int>(static_cast<float>(usableW) * 0.38f);

        widthCard->setBounds(row3.removeFromLeft(widthW));
        row3.removeFromLeft(gap);
        texCard->setBounds(row3.removeFromLeft(texW));
        row3.removeFromLeft(gap);
        fxCard->setBounds(row3);
    }
}

void AnimaAudioProcessorEditor::timerCallback()
{
    constexpr float dt = 1.0f / 30.0f;

    // Update live meters from DSP engine
    const auto readings = extractMeterReadings(processorRef.dspEngine);
    inputMeter.setLevels(readings.inL, readings.inR, dt);
    outputMeter.setLevels(readings.outL, readings.outR, dt);
    grMeter.setGainReductionDb(readings.grDb, dt);

    // Sync host program changes to Preset ComboBox
    const int currentIdx = processorRef.presetManager.getCurrentIndex();
    if (currentIdx != lastSyncedPresetIndex)
    {
        lastSyncedPresetIndex = currentIdx;
        presetCombo.setSelectedId(currentIdx + 1, juce::dontSendNotification);
    }

    // Sync module card bypass dimming (handles host automation / preset loads)
    satCard->refreshBypassState();
    toneCard->refreshBypassState();
    formantCard->refreshBypassState();
    dynCard->refreshBypassState();
    widthCard->refreshBypassState();
    texCard->refreshBypassState();
    fxCard->refreshBypassState();

    // Update Undo / Redo button availability
    undoBtn.setEnabled(processorRef.undoManager.canUndo());
    redoBtn.setEnabled(processorRef.undoManager.canRedo());
}

void AnimaAudioProcessorEditor::rebuildPresetMenu()
{
    presetCombo.clear(juce::dontSendNotification);

    const auto& allPresets = processorRef.presetManager.getPresets();
    const auto categories  = processorRef.presetManager.getCategories();

    for (const auto& category : categories)
    {
        presetCombo.addSectionHeading(category);
        for (int i = 0; i < static_cast<int>(allPresets.size()); ++i)
        {
            if (allPresets[static_cast<size_t>(i)].category == category)
            {
                const auto label = allPresets[static_cast<size_t>(i)].isFactory
                    ? allPresets[static_cast<size_t>(i)].name
                    : ("* " + allPresets[static_cast<size_t>(i)].name);
                presetCombo.addItem(label, i + 1);
            }
        }
    }

    lastSyncedPresetIndex = processorRef.presetManager.getCurrentIndex();
    presetCombo.setSelectedId(lastSyncedPresetIndex + 1, juce::dontSendNotification);
}

void AnimaAudioProcessorEditor::loadPresetByIndex(int index)
{
    if (index < 0 || index >= processorRef.presetManager.getNumPresets())
        return;

    processorRef.undoManager.beginNewTransaction("Load Preset");
    processorRef.presetManager.setCurrentIndex(index);
    processorRef.applySnapshotToAPVTS(processorRef.presetManager.getPreset(index).snapshot);

    lastSyncedPresetIndex = index;
    presetCombo.setSelectedId(index + 1, juce::dontSendNotification);
}

void AnimaAudioProcessorEditor::promptSaveUserPreset()
{
    auto* window = new juce::AlertWindow("Save User Preset",
                                         "Enter a name and category for your ANIMA preset:",
                                         juce::MessageBoxIconType::NoIcon,
                                         this);
    window->addTextEditor("presetName", "My Vocal Preset", "Preset Name:");
    window->addTextEditor("presetCategory", "User", "Category:");
    window->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    window->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    juce::Component::SafePointer<AnimaAudioProcessorEditor> safeThis(this);
    window->enterModalState(true,
        juce::ModalCallbackFunction::create([safeThis, window](int result)
        {
            if (result == 1 && safeThis != nullptr)
            {
                const auto name = window->getTextEditorContents("presetName").trim();
                const auto cat  = window->getTextEditorContents("presetCategory").trim();
                if (name.isNotEmpty())
                {
                    const auto snap = safeThis->processorRef.readSnapshotFromAPVTS();
                    if (safeThis->processorRef.presetManager.saveUserPreset(name, cat, snap))
                        safeThis->rebuildPresetMenu();
                }
            }
        }),
        true);
}

void AnimaAudioProcessorEditor::triggerHappyAccident(float amount, const juce::String& label)
{
    const auto current = processorRef.readSnapshotFromAPVTS();
    preHappyAccidentSnap   = current;
    hasHappyAccidentBackup = true;
    haRevertBtn.setEnabled(true);

    processorRef.undoManager.beginNewTransaction("Happy Accident");
    const auto mutated = invokeHappyAccident(processorRef.happyAccidents, current, amount);
    processorRef.applySnapshotToAPVTS(mutated);

    haStatusLabel.setText(label, juce::dontSendNotification);
}

void AnimaAudioProcessorEditor::revertHappyAccident()
{
    if (!hasHappyAccidentBackup)
        return;

    processorRef.undoManager.beginNewTransaction("Revert Happy Accident");
    processorRef.applySnapshotToAPVTS(preHappyAccidentSnap);
    haStatusLabel.setText("Reverted to previous vocal state", juce::dontSendNotification);
}

void AnimaAudioProcessorEditor::toggleABState()
{
    const auto current = processorRef.readSnapshotFromAPVTS();
    if (isSlotB)
        slotB = current;
    else
        slotA = current;

    isSlotB = !isSlotB;

    processorRef.undoManager.beginNewTransaction(isSlotB ? "Switch to Slot B" : "Switch to Slot A");
    processorRef.applySnapshotToAPVTS(isSlotB ? slotB : slotA);

    abToggleBtn.setButtonText(isSlotB ? "B" : "A");
    abCopyBtn.setButtonText(isSlotB ? "B>A" : "A>B");
}

void AnimaAudioProcessorEditor::copyActiveToOtherAB()
{
    const auto current = processorRef.readSnapshotFromAPVTS();
    if (isSlotB)
        slotA = current;
    else
        slotB = current;

    haStatusLabel.setText(isSlotB ? "Copied B to A" : "Copied A to B", juce::dontSendNotification);
}
