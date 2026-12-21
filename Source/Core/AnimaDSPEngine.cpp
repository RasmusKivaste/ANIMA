#include "AnimaDSPEngine.h"
#include <algorithm>
#include <cmath>

namespace anima
{

void AnimaDSPEngine::prepare(double sampleRate, int maxBlockSize, int /*numChannels*/)
{
    currentSampleRate = std::max(sampleRate, 8000.0);
    preparedMaxBlock = std::max(maxBlockSize, 64);

    characterEngine.prepare(currentSampleRate);
    vocalDNA.prepare(currentSampleRate);

    saturation.prepare(currentSampleRate);
    saturation2x.prepare(currentSampleRate * 2.0);
    saturation4x.prepare(currentSampleRate * 4.0);

    tone.prepare(currentSampleRate);
    formant.prepare(currentSampleRate);
    dynamics.prepare(currentSampleRate);
    widthSpace.prepare(currentSampleRate);
    texture.prepare(currentSampleRate);
    creativeFX.prepare(currentSampleRate);

    sInGain.prepare(currentSampleRate, 0.012f);
    sOutGain.prepare(currentSampleRate, 0.012f);
    sGlobalMix.prepare(currentSampleRate, 0.015f);
    sActive.prepare(currentSampleRate, 0.008f);

    sInGain.reset(1.0f);
    sOutGain.reset(1.0f);
    sGlobalMix.reset(1.0f);
    sActive.reset(1.0f);

    for (int ch = 0; ch < 2; ++ch)
        finalDC[ch].prepare(currentSampleRate);
}

void AnimaDSPEngine::reset() noexcept
{
    characterEngine.reset();
    saturation.reset();
    saturation2x.reset();
    saturation4x.reset();
    tone.reset();
    formant.reset();
    dynamics.reset();
    widthSpace.reset();
    texture.reset();
    creativeFX.reset();

    for (int ch = 0; ch < 2; ++ch)
        finalDC[ch].reset();
}

void AnimaDSPEngine::applyResolvedSettings(const ParameterSnapshot& p) noexcept
{
    sInGain.setTarget(dsp::dbToGain(dsp::clampf(p.inputGainDb, -18.0f, 18.0f)));
    sOutGain.setTarget(dsp::dbToGain(dsp::clampf(p.outputGainDb, -18.0f, 18.0f)));
    sGlobalMix.setTarget(dsp::clampf(p.globalMix, 0.0f, 1.0f));
    sActive.setTarget(p.bypass ? 0.0f : 1.0f);

    dsp::SaturationEngine::Settings satS;
    satS.enabled   = p.satEnabled;
    satS.mode      = static_cast<SaturationMode>(std::clamp(p.satMode, 0, static_cast<int>(SaturationMode::Count) - 1));
    satS.drive     = p.satDrive;
    satS.character = p.satCharacter;
    satS.warmth    = p.satWarmth;
    satS.density   = p.satDensity;
    satS.mix       = p.satMix;
    satS.outputDb  = p.satOutputDb;
    satS.multiband = p.satMultiband;

    if (p.hqMode == 1)
        saturation2x.setSettings(satS);
    else if (p.hqMode == 2)
        saturation4x.setSettings(satS);
    else
        saturation.setSettings(satS);

    dsp::VocalToneEngine::Settings toneS;
    toneS.enabled       = p.toneEnabled;
    toneS.tilt          = p.toneTilt;
    toneS.warmth        = p.toneWarmth;
    toneS.lowMidClean   = p.toneLowMidClean;
    toneS.resonanceCtrl = p.toneResonanceCtrl;
    toneS.presence      = p.tonePresence;
    toneS.air           = p.toneAir;
    toneS.harmonicBal   = p.toneHarmonicBal;
    tone.setSettings(toneS);

    dsp::FormantEngine::Settings formS;
    formS.enabled   = p.formantEnabled;
    formS.shift     = p.formantShift;
    formS.body      = p.formantBody;
    formS.nasal     = p.formantNasal;
    formS.throat    = p.formantThroat;
    formS.synthetic = p.formantSynthetic;
    formS.modDepth  = p.formantModDepth;
    formS.modRateHz = p.formantModRateHz;
    formS.mix       = p.formantMix;
    formant.setSettings(formS);

    dsp::DynamicsEngine::Settings dynS;
    dynS.enabled     = p.dynEnabled;
    dynS.mode        = static_cast<DynamicsMode>(std::clamp(p.dynMode, 0, 1));
    dynS.amount      = p.dynAmount;
    dynS.density     = p.dynDensity;
    dynS.transient   = p.dynTransient;
    dynS.softClip    = p.dynSoftClip;
    dynS.parallelMix = p.dynParallelMix;
    dynamics.setSettings(dynS);

    dsp::WidthSpaceEngine::Settings widS;
    widS.enabled     = p.widthEnabled;
    widS.stereoWidth = p.widthStereo;
    widS.microWidth  = p.widthMicro;
    widS.room        = p.widthRoom;
    widS.doubler     = p.widthDoubler;
    widS.modulation  = p.widthMod;
    widthSpace.setSettings(widS);

    dsp::TextureEngine::Settings texS;
    texS.enabled     = p.texEnabled;
    texS.instability = p.texInstability;
    texS.lofi        = p.texLoFi;
    texS.organic     = p.texOrganic;
    texS.rhythm      = p.texRhythm;
    texS.rhythmRate  = p.texRhythmRate;
    texS.filter      = p.texFilter;
    texS.mix         = p.texMix;
    texS.hostBpm     = p.hostBpm;
    texture.setSettings(texS);

    dsp::CreativeFXEngine::Settings fxS;
    fxS.enabled    = p.fxEnabled;
    fxS.mode       = static_cast<CreativeMode>(std::clamp(p.fxMode, 0, static_cast<int>(CreativeMode::Count) - 1));
    fxS.amount     = p.fxAmount;
    fxS.tone       = p.fxTone;
    fxS.pitchSemi  = p.fxPitchSemi;
    fxS.glitchRate = p.fxGlitchRate;
    fxS.mix        = p.fxMix;
    fxS.hostBpm    = p.hostBpm;
    creativeFX.setSettings(fxS);
}

void AnimaDSPEngine::processBlock(float* const* channels,
                                  int numChannels,
                                  int numSamples,
                                  const ParameterSnapshot& params) noexcept
{
    if (numChannels <= 0 || numSamples <= 0 || channels == nullptr)
        return;

    dsp::ScopedNoDenormals noDenormals;
    const int chCount = std::min(numChannels, 2);

    characterEngine.advanceModulation(numSamples, params.morphModRateHz);
    float effX = params.morphX;
    float effY = params.morphY;
    const ParameterSnapshot resolved = characterEngine.resolveParameters(params, effX, effY, vocalDNA.getDNA());
    applyResolvedSettings(resolved);

    float inPkL = 0.0f, inPkR = 0.0f;
    float outPkL = 0.0f, outPkR = 0.0f;

    float* chL = channels[0];
    float* chR = (chCount > 1) ? channels[1] : channels[0];

    for (int i = 0; i < numSamples; ++i)
    {
        const float inG = sInGain.getNext();
        const float outG = sOutGain.getNext();
        const float mix = sGlobalMix.getNext();
        const float active = sActive.getNext();

        const float rawL = dsp::sanitize(chL[i]);
        const float rawR = (chCount > 1) ? dsp::sanitize(chR[i]) : rawL;

        float L = rawL * inG;
        float R = rawR * inG;

        inPkL = std::max(inPkL, std::fabs(L));
        inPkR = std::max(inPkR, std::fabs(R));

        // Lock-free Vocal DNA analyzer tap on input signal
        vocalDNA.analyzeSample(chCount > 1 ? 0.5f * (L + R) : L);

        if (active > 1.0e-5f)
        {
            const float dryL = L;
            const float dryR = R;

            // Studio vocal signal chain (strictly 0-sample latency):
            // Tone -> Formant -> ADAA Saturation -> Dynamics -> Texture -> Creative FX -> Width & Space
            tone.processFrame(L, R, chCount);
            formant.processFrame(L, R, chCount);
            saturation.processFrame(L, R, chCount);
            dynamics.processFrame(L, R, chCount);
            texture.processFrame(L, R, chCount);
            creativeFX.processFrame(L, R, chCount);
            widthSpace.processFrame(L, R, chCount);

            L = finalDC[0].process(L) * outG;
            if (chCount > 1)
                R = finalDC[1].process(R) * outG;

            const float blend = mix * active;
            L = dsp::sanitize(dsp::lerpf(dryL, L, blend));
            R = (chCount > 1) ? dsp::sanitize(dsp::lerpf(dryR, R, blend)) : L;
        }
        else
        {
            L = rawL;
            R = rawR;
        }

        chL[i] = L;
        if (chCount > 1)
            chR[i] = R;

        outPkL = std::max(outPkL, std::fabs(L));
        outPkR = std::max(outPkR, std::fabs(R));
    }

    mInL.store(inPkL, std::memory_order_relaxed);
    mInR.store(inPkR, std::memory_order_relaxed);
    mOutL.store(outPkL, std::memory_order_relaxed);
    mOutR.store(outPkR, std::memory_order_relaxed);
    mGrDb.store(dynamics.getGainReductionDb(), std::memory_order_relaxed);
    mResDb.store(tone.getDynamicReductionDb(), std::memory_order_relaxed);
    mSatAct.store(saturation.getActivity(), std::memory_order_relaxed);
    mMorphX.store(effX, std::memory_order_relaxed);
    mMorphY.store(effY, std::memory_order_relaxed);
}

void AnimaDSPEngine::processPreNonlinear(float* const* channels,
                                         int numChannels,
                                         int numSamples,
                                         const ParameterSnapshot& userParams,
                                         ParameterSnapshot& outResolved,
                                         float* dryL,
                                         float* dryR) noexcept
{
    if (numChannels <= 0 || numSamples <= 0 || channels == nullptr)
        return;

    dsp::ScopedNoDenormals noDenormals;
    const int chCount = std::min(numChannels, 2);

    characterEngine.advanceModulation(numSamples, userParams.morphModRateHz);
    float effX = userParams.morphX;
    float effY = userParams.morphY;
    outResolved = characterEngine.resolveParameters(userParams, effX, effY, vocalDNA.getDNA());
    applyResolvedSettings(outResolved);

    float inPkL = 0.0f, inPkR = 0.0f;
    float* chL = channels[0];
    float* chR = (chCount > 1) ? channels[1] : channels[0];

    for (int i = 0; i < numSamples; ++i)
    {
        const float inG = sInGain.getNext();
        float L = dsp::sanitize(chL[i]) * inG;
        float R = (chCount > 1) ? (dsp::sanitize(chR[i]) * inG) : L;

        inPkL = std::max(inPkL, std::fabs(L));
        inPkR = std::max(inPkR, std::fabs(R));
        vocalDNA.analyzeSample(chCount > 1 ? 0.5f * (L + R) : L);

        if (dryL != nullptr) dryL[i] = L;
        if (dryR != nullptr) dryR[i] = R;

        tone.processFrame(L, R, chCount);
        formant.processFrame(L, R, chCount);

        chL[i] = L;
        if (chCount > 1)
            chR[i] = R;
    }

    mInL.store(inPkL, std::memory_order_relaxed);
    mInR.store(inPkR, std::memory_order_relaxed);
    mResDb.store(tone.getDynamicReductionDb(), std::memory_order_relaxed);
    mMorphX.store(effX, std::memory_order_relaxed);
    mMorphY.store(effY, std::memory_order_relaxed);
}

void AnimaDSPEngine::processNonlinearOnly(float* const* channels,
                                          int numChannels,
                                          int numSamples,
                                          const ParameterSnapshot& resolvedParams) noexcept
{
    if (numChannels <= 0 || numSamples <= 0 || channels == nullptr)
        return;

    dsp::ScopedNoDenormals noDenormals;
    const int chCount = std::min(numChannels, 2);
    float* chL = channels[0];
    float* chR = (chCount > 1) ? channels[1] : channels[0];

    auto& activeSat = (resolvedParams.hqMode == 2) ? saturation4x
                    : (resolvedParams.hqMode == 1) ? saturation2x
                                                   : saturation;

    for (int i = 0; i < numSamples; ++i)
    {
        float L = chL[i];
        float R = (chCount > 1) ? chR[i] : L;
        activeSat.processFrame(L, R, chCount);
        chL[i] = L;
        if (chCount > 1)
            chR[i] = R;
    }

    mSatAct.store(activeSat.getActivity(), std::memory_order_relaxed);
}

void AnimaDSPEngine::processPostNonlinear(float* const* channels,
                                          int numChannels,
                                          int numSamples,
                                          const ParameterSnapshot& /*resolvedParams*/,
                                          const float* dryL,
                                          const float* dryR) noexcept
{
    if (numChannels <= 0 || numSamples <= 0 || channels == nullptr)
        return;

    dsp::ScopedNoDenormals noDenormals;
    const int chCount = std::min(numChannels, 2);
    float* chL = channels[0];
    float* chR = (chCount > 1) ? channels[1] : channels[0];
    float outPkL = 0.0f, outPkR = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float outG = sOutGain.getNext();
        const float mix = sGlobalMix.getNext();
        const float active = sActive.getNext();

        float L = chL[i];
        float R = (chCount > 1) ? chR[i] : L;

        dynamics.processFrame(L, R, chCount);
        texture.processFrame(L, R, chCount);
        creativeFX.processFrame(L, R, chCount);
        widthSpace.processFrame(L, R, chCount);

        L = finalDC[0].process(L) * outG;
        if (chCount > 1)
            R = finalDC[1].process(R) * outG;

        const float blend = mix * active;
        const float dL = (dryL != nullptr) ? dryL[i] : L;
        const float dR = (dryR != nullptr) ? dryR[i] : R;

        L = dsp::sanitize(dsp::lerpf(dL, L, blend));
        R = (chCount > 1) ? dsp::sanitize(dsp::lerpf(dR, R, blend)) : L;

        chL[i] = L;
        if (chCount > 1)
            chR[i] = R;

        outPkL = std::max(outPkL, std::fabs(L));
        outPkR = std::max(outPkR, std::fabs(R));
    }

    mOutL.store(outPkL, std::memory_order_relaxed);
    mOutR.store(outPkR, std::memory_order_relaxed);
    mGrDb.store(dynamics.getGainReductionDb(), std::memory_order_relaxed);
}

} // namespace anima
