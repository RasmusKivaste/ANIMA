// ==================== Source/Plugin/PluginProcessor.cpp ====================
#include "PluginProcessor.h"
#include "PluginEditor.h"

AnimaAudioProcessor::AnimaAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, &undoManager, "ANIMA_STATE", createParameterLayout()),
      presetManager(apvts)
{
}

bool AnimaAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto inSet = layouts.getMainInputChannelSet();
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;
    // Support Mono->Mono, Mono->Stereo (FL Studio vocal tracks), and Stereo->Stereo
    return (inSet == outSet) || (inSet == juce::AudioChannelSet::mono() && outSet == juce::AudioChannelSet::stereo());
}

void AnimaAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const int numOut = std::max(getTotalNumOutputChannels(), 2);
    dspEngine.prepare(sampleRate, samplesPerBlock, numOut);

    // Optional IIR Halfband Polyphase Oversampling (minimum phase, ultra-low latency, only active in HQ mode)
    oversampling2x = std::make_unique<juce::dsp::Oversampling<float>>(
        static_cast<size_t>(numOut), 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampling4x = std::make_unique<juce::dsp::Oversampling<float>>(
        static_cast<size_t>(numOut), 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampling2x->initProcessing(static_cast<size_t>(samplesPerBlock));
    oversampling4x->initProcessing(static_cast<size_t>(samplesPerBlock));

    dryBufL.assign(static_cast<size_t>(samplesPerBlock * 2), 0.0f);
    dryBufR.assign(static_cast<size_t>(samplesPerBlock * 2), 0.0f);
    lastReportedHqMode = -1;
    setLatencySamples(0);
}

void AnimaAudioProcessor::releaseResources()
{
    dspEngine.reset();
}

void AnimaAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalIn = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    // Mono-to-stereo duplication if host feeds 1 channel into 2-channel bus
    if (totalIn == 1 && totalOut == 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);
    for (int ch = std::max(totalIn, 2); ch < totalOut; ++ch)
        buffer.clear(ch, 0, numSamples);

    auto snap = readSnapshotFromAPVTS();

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) snap.hostBpm = *bpm;
            snap.hostPlaying = pos->getIsPlaying();
        }
    }

    // Dynamically update DAW latency ONLY when HQ oversampling mode changes
    if (snap.hqMode != lastReportedHqMode)
    {
        lastReportedHqMode = snap.hqMode;
        if (snap.hqMode == 1 && oversampling2x)
            setLatencySamples(static_cast<int>(std::lround(oversampling2x->getLatencyInSamples())));
        else if (snap.hqMode == 2 && oversampling4x)
            setLatencySamples(static_cast<int>(std::lround(oversampling4x->getLatencyInSamples())));
        else
            setLatencySamples(anima::AnimaDSPEngine::getNativeLatencySamples()); // Strictly 0
    }

    const int activeCh = std::min(buffer.getNumChannels(), 2);
    float* ptrs[2] = { buffer.getWritePointer(0), activeCh > 1 ? buffer.getWritePointer(1) : buffer.getWritePointer(0) };

    if (snap.hqMode == 0 || snap.bypass || !snap.satEnabled || numSamples > static_cast<int>(dryBufL.size()))
    {
        // Strictly 0-sample latency native ADAA path
        dspEngine.processBlock(ptrs, activeCh, numSamples, snap);
    }
    else
    {
        // Optional 2x / 4x HQ Oversampling wrapping ONLY the nonlinear Saturation stage
        anima::ParameterSnapshot resolved;
        dspEngine.processPreNonlinear(ptrs, activeCh, numSamples, snap, resolved, dryBufL.data(), dryBufR.data());

        auto& os = (snap.hqMode == 2) ? *oversampling4x : *oversampling2x;
        juce::dsp::AudioBlock<float> block(buffer);
        auto osBlock = os.processSamplesUp(block);

        float* osPtrs[2] = { osBlock.getChannelPointer(0),
                             osBlock.getNumChannels() > 1 ? osBlock.getChannelPointer(1) : osBlock.getChannelPointer(0) };
        dspEngine.processNonlinearOnly(osPtrs, static_cast<int>(osBlock.getNumChannels()),
                                       static_cast<int>(osBlock.getNumSamples()), resolved);
        os.processSamplesDown(block);

        dspEngine.processPostNonlinear(ptrs, activeCh, numSamples, resolved, dryBufL.data(), dryBufR.data());
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout AnimaAudioProcessor::createParameterLayout()
{
    using namespace anima::ParamIDs;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto addBool  = [&](const char* id, const char* name, bool def) { p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, 1}, name, def)); };
    auto addFloat = [&](const char* id, const char* name, float lo, float hi, float def) {
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name, juce::NormalisableRange<float>(lo, hi, 0.001f), def));
    };
    auto addChoice = [&](const char* id, const char* name, juce::StringArray choices, int def) {
        p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{id, 1}, name, choices, def));
    };

    juce::StringArray charChoices;
    for (auto sv : anima::kCharacterNames) charChoices.add(juce::String(sv.data(), sv.size()));
    for (int i = 1; i <= anima::CharacterEngine::kMaxCustomCharacters; ++i) charChoices.add("Custom " + juce::String(i));

    juce::StringArray satChoices, fxChoices;
    for (auto sv : anima::kSaturationModeNames) satChoices.add(juce::String(sv.data(), sv.size()));
    for (auto sv : anima::kCreativeModeNames)   fxChoices.add(juce::String(sv.data(), sv.size()));

    // Global
    addBool(bypass, "Bypass", false);
    addFloat(inputGainDb, "Input Gain", -18.0f, 18.0f, 0.0f);
    addFloat(outputGainDb, "Output Gain", -18.0f, 18.0f, 0.0f);
    addFloat(globalMix, "Global Mix", 0.0f, 1.0f, 1.0f);
    addChoice(hqMode, "HQ Mode", { "0-Lat ADAA", "2x HQ IIR", "4x HQ IIR" }, 0);

    // Character Morph Engine
    addChoice(cornerTL, "Corner TL", charChoices, (int)anima::CharacterId::Warm);
    addChoice(cornerTR, "Corner TR", charChoices, (int)anima::CharacterId::Bright);
    addChoice(cornerBL, "Corner BL", charChoices, (int)anima::CharacterId::Gritty);
    addChoice(cornerBR, "Corner BR", charChoices, (int)anima::CharacterId::Dreamy);
    addFloat(morphX, "Morph X", 0.0f, 1.0f, 0.25f);
    addFloat(morphY, "Morph Y", 0.0f, 1.0f, 0.20f);
    addFloat(characterIntensity, "Character Intensity", 0.0f, 1.0f, 0.65f);
    addFloat(morphModDepth, "Morph Mod Depth", 0.0f, 1.0f, 0.0f);
    addFloat(morphModRateHz, "Morph Mod Rate", 0.05f, 4.0f, 0.35f);

    // Module A: Saturation
    addBool(satEnabled, "Sat On", true);
    addChoice(satMode, "Sat Mode", satChoices, 0);
    addFloat(satDrive, "Sat Drive", 0.0f, 1.0f, 0.25f);
    addFloat(satCharacter, "Sat Character", 0.0f, 1.0f, 0.35f);
    addFloat(satWarmth, "Sat Warmth", 0.0f, 1.0f, 0.40f);
    addFloat(satDensity, "Sat Density", 0.0f, 1.0f, 0.30f);
    addFloat(satMix, "Sat Mix", 0.0f, 1.0f, 0.50f);
    addFloat(satOutputDb, "Sat Output", -12.0f, 12.0f, 0.0f);
    addBool(satMultiband, "Sat Multiband", true);

    // Module B: Tone
    addBool(toneEnabled, "Tone On", true);
    addFloat(toneTilt, "Tone Tilt", -1.0f, 1.0f, 0.0f);
    addFloat(toneWarmth, "Tone Warmth", -1.0f, 1.0f, 0.0f);
    addFloat(toneLowMidClean, "Low-Mid Clean", 0.0f, 1.0f, 0.25f);
    addFloat(toneResonanceCtrl, "Resonance Ctrl", 0.0f, 1.0f, 0.30f);
    addFloat(tonePresence, "Presence", -1.0f, 1.0f, 0.15f);
    addFloat(toneAir, "Air", -1.0f, 1.0f, 0.20f);
    addFloat(toneHarmonicBal, "Harmonic Bal", -1.0f, 1.0f, 0.0f);

    // Module C: Formant
    addBool(formantEnabled, "Formant On", true);
    addFloat(formantShift, "Formant Shift", -1.0f, 1.0f, 0.0f);
    addFloat(formantBody, "Vocal Body", -1.0f, 1.0f, 0.0f);
    addFloat(formantNasal, "Nasal", -1.0f, 1.0f, 0.0f);
    addFloat(formantThroat, "Throat", 0.0f, 1.0f, 0.0f);
    addFloat(formantSynthetic, "Synthetic", 0.0f, 1.0f, 0.0f);
    addFloat(formantModDepth, "Formant Mod", 0.0f, 1.0f, 0.0f);
    addFloat(formantModRateHz, "Formant Mod Rate", 0.1f, 8.0f, 0.8f);
    addFloat(formantMix, "Formant Mix", 0.0f, 1.0f, 1.0f);

    // Module D: Dynamics
    addBool(dynEnabled, "Dynamics On", true);
    addChoice(dynMode, "Dynamics Mode", { "Transparent", "Character" }, 0);
    addFloat(dynAmount, "Comp Amount", 0.0f, 1.0f, 0.35f);
    addFloat(dynDensity, "Vocal Density", 0.0f, 1.0f, 0.25f);
    addFloat(dynTransient, "Transient", -1.0f, 1.0f, 0.0f);
    addFloat(dynSoftClip, "Soft Clip", 0.0f, 1.0f, 0.20f);
    addFloat(dynParallelMix, "Dynamics Mix", 0.0f, 1.0f, 0.85f);

    // Module E: Width & Space
    addBool(widthEnabled, "Width On", true);
    addFloat(widthStereo, "Stereo Width", 0.0f, 1.0f, 0.15f);
    addFloat(widthMicro, "Micro-Width", 0.0f, 1.0f, 0.20f);
    addFloat(widthRoom, "Short Room", 0.0f, 1.0f, 0.15f);
    addFloat(widthDoubler, "Doubler", 0.0f, 1.0f, 0.0f);
    addFloat(widthMod, "Width Mod", 0.0f, 1.0f, 0.15f);

    // Module F: Texture
    addBool(texEnabled, "Texture On", true);
    addFloat(texInstability, "Instability", 0.0f, 1.0f, 0.0f);
    addFloat(texLoFi, "Lo-Fi", 0.0f, 1.0f, 0.0f);
    addFloat(texOrganic, "Organic", 0.0f, 1.0f, 0.10f);
    addFloat(texRhythm, "Rhythm", 0.0f, 1.0f, 0.0f);
    addFloat(texRhythmRate, "Rhythm Rate", 0.5f, 16.0f, 2.0f);
    addFloat(texFilter, "Creative Filter", -1.0f, 1.0f, 0.0f);
    addFloat(texMix, "Texture Mix", 0.0f, 1.0f, 0.50f);

    // Module G: Creative FX
    addBool(fxEnabled, "Creative FX On", false);
    addChoice(fxMode, "FX Mode", fxChoices, (int)anima::CreativeMode::Radio);
    addFloat(fxAmount, "FX Amount", 0.0f, 1.0f, 0.35f);
    addFloat(fxTone, "FX Tone", 0.0f, 1.0f, 0.50f);
    addFloat(fxPitchSemi, "FX Pitch", -12.0f, 12.0f, -12.0f);
    addFloat(fxGlitchRate, "Glitch Rate", 1.0f, 16.0f, 4.0f);
    addFloat(fxMix, "FX Mix", 0.0f, 1.0f, 0.35f);

    return { p.begin(), p.end() };
}

anima::ParameterSnapshot AnimaAudioProcessor::readSnapshotFromAPVTS() const noexcept
{
    using namespace anima::ParamIDs;
    auto gf = [&](const char* id) { return apvts.getRawParameterValue(id)->load(std::memory_order_relaxed); };
    auto gb = [&](const char* id) { return gf(id) > 0.5f; };
    auto gi = [&](const char* id) { return static_cast<int>(std::lround(gf(id))); };

    anima::ParameterSnapshot s;
    s.bypass = gb(bypass); s.inputGainDb = gf(inputGainDb); s.outputGainDb = gf(outputGainDb);
    s.globalMix = gf(globalMix); s.hqMode = gi(hqMode);
    s.cornerTL = gi(cornerTL); s.cornerTR = gi(cornerTR); s.cornerBL = gi(cornerBL); s.cornerBR = gi(cornerBR);
    s.morphX = gf(morphX); s.morphY = gf(morphY); s.characterIntensity = gf(characterIntensity);
    s.morphModDepth = gf(morphModDepth); s.morphModRateHz = gf(morphModRateHz);

    s.satEnabled = gb(satEnabled); s.satMode = gi(satMode); s.satDrive = gf(satDrive);
    s.satCharacter = gf(satCharacter); s.satWarmth = gf(satWarmth); s.satDensity = gf(satDensity);
    s.satMix = gf(satMix); s.satOutputDb = gf(satOutputDb); s.satMultiband = gb(satMultiband);

    s.toneEnabled = gb(toneEnabled); s.toneTilt = gf(toneTilt); s.toneWarmth = gf(toneWarmth);
    s.toneLowMidClean = gf(toneLowMidClean); s.toneResonanceCtrl = gf(toneResonanceCtrl);
    s.tonePresence = gf(tonePresence); s.toneAir = gf(toneAir); s.toneHarmonicBal = gf(toneHarmonicBal);

    s.formantEnabled = gb(formantEnabled); s.formantShift = gf(formantShift); s.formantBody = gf(formantBody);
    s.formantNasal = gf(formantNasal); s.formantThroat = gf(formantThroat); s.formantSynthetic = gf(formantSynthetic);
    s.formantModDepth = gf(formantModDepth); s.formantModRateHz = gf(formantModRateHz); s.formantMix = gf(formantMix);

    s.dynEnabled = gb(dynEnabled); s.dynMode = gi(dynMode); s.dynAmount = gf(dynAmount);
    s.dynDensity = gf(dynDensity); s.dynTransient = gf(dynTransient); s.dynSoftClip = gf(dynSoftClip);
    s.dynParallelMix = gf(dynParallelMix);

    s.widthEnabled = gb(widthEnabled); s.widthStereo = gf(widthStereo); s.widthMicro = gf(widthMicro);
    s.widthRoom = gf(widthRoom); s.widthDoubler = gf(widthDoubler); s.widthMod = gf(widthMod);

    s.texEnabled = gb(texEnabled); s.texInstability = gf(texInstability); s.texLoFi = gf(texLoFi);
    s.texOrganic = gf(texOrganic); s.texRhythm = gf(texRhythm); s.texRhythmRate = gf(texRhythmRate);
    s.texFilter = gf(texFilter); s.texMix = gf(texMix);

    s.fxEnabled = gb(fxEnabled); s.fxMode = gi(fxMode); s.fxAmount = gf(fxAmount);
    s.fxTone = gf(fxTone); s.fxPitchSemi = gf(fxPitchSemi); s.fxGlitchRate = gf(fxGlitchRate); s.fxMix = gf(fxMix);
    return s;
}

void AnimaAudioProcessor::applySnapshotToAPVTS(const anima::ParameterSnapshot& s)
{
    undoManager.beginNewTransaction("Apply Preset / Character");
    auto setP = [&](const char* id, float raw) {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(raw));
    };
    using namespace anima::ParamIDs;
    setP(bypass, s.bypass ? 1.f : 0.f); setP(inputGainDb, s.inputGainDb); setP(outputGainDb, s.outputGainDb);
    setP(globalMix, s.globalMix); setP(cornerTL, (float)s.cornerTL); setP(cornerTR, (float)s.cornerTR);
    setP(cornerBL, (float)s.cornerBL); setP(cornerBR, (float)s.cornerBR);
    setP(morphX, s.morphX); setP(morphY, s.morphY); setP(characterIntensity, s.characterIntensity);
    setP(morphModDepth, s.morphModDepth); setP(morphModRateHz, s.morphModRateHz);

    setP(satEnabled, s.satEnabled ? 1.f : 0.f); setP(satMode, (float)s.satMode); setP(satDrive, s.satDrive);
    setP(satCharacter, s.satCharacter); setP(satWarmth, s.satWarmth); setP(satDensity, s.satDensity);
    setP(satMix, s.satMix); setP(satOutputDb, s.satOutputDb); setP(satMultiband, s.satMultiband ? 1.f : 0.f);

    setP(toneEnabled, s.toneEnabled ? 1.f : 0.f); setP(toneTilt, s.toneTilt); setP(toneWarmth, s.toneWarmth);
    setP(toneLowMidClean, s.toneLowMidClean); setP(toneResonanceCtrl, s.toneResonanceCtrl);
    setP(tonePresence, s.tonePresence); setP(toneAir, s.toneAir); setP(toneHarmonicBal, s.toneHarmonicBal);

    setP(formantEnabled, s.formantEnabled ? 1.f : 0.f); setP(formantShift, s.formantShift); setP(formantBody, s.formantBody);
    setP(formantNasal, s.formantNasal); setP(formantThroat, s.formantThroat); setP(formantSynthetic, s.formantSynthetic);
    setP(formantModDepth, s.formantModDepth); setP(formantModRateHz, s.formantModRateHz); setP(formantMix, s.formantMix);

    setP(dynEnabled, s.dynEnabled ? 1.f : 0.f); setP(dynMode, (float)s.dynMode); setP(dynAmount, s.dynAmount);
    setP(dynDensity, s.dynDensity); setP(dynTransient, s.dynTransient); setP(dynSoftClip, s.dynSoftClip);
    setP(dynParallelMix, s.dynParallelMix);

    setP(widthEnabled, s.widthEnabled ? 1.f : 0.f); setP(widthStereo, s.widthStereo); setP(widthMicro, s.widthMicro);
    setP(widthRoom, s.widthRoom); setP(widthDoubler, s.widthDoubler); setP(widthMod, s.widthMod);

    setP(texEnabled, s.texEnabled ? 1.f : 0.f); setP(texInstability, s.texInstability); setP(texLoFi, s.texLoFi);
    setP(texOrganic, s.texOrganic); setP(texRhythm, s.texRhythm); setP(texRhythmRate, s.texRhythmRate);
    setP(texFilter, s.texFilter); setP(texMix, s.texMix);

    setP(fxEnabled, s.fxEnabled ? 1.f : 0.f); setP(fxMode, (float)s.fxMode); setP(fxAmount, s.fxAmount);
    setP(fxTone, s.fxTone); setP(fxPitchSemi, s.fxPitchSemi); setP(fxGlitchRate, s.fxGlitchRate); setP(fxMix, s.fxMix);
}

void AnimaAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, destData);
}

void AnimaAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

int AnimaAudioProcessor::getNumPrograms() { return presetManager.getNumPresets(); }
void AnimaAudioProcessor::setCurrentProgram(int index) { applySnapshotToAPVTS(presetManager.loadPresetByIndex(index)); }
const juce::String AnimaAudioProcessor::getProgramName(int index) { return presetManager.getPresetName(index); }
juce::AudioProcessorEditor* AnimaAudioProcessor::createEditor() { return new AnimaAudioProcessorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AnimaAudioProcessor(); }
