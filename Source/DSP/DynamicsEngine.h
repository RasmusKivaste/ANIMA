// ==================== Source/DSP/DynamicsEngine.h ====================
#pragma once
#include "../Core/DSPUtils.h"
#include "../Core/AnimaParameters.h"
#include <array>

namespace anima::dsp
{
class DynamicsEngine
{
public:
    struct Settings
    {
        bool enabled = true;
        DynamicsMode mode = DynamicsMode::Transparent;
        float amount = 0.35f, density = 0.25f, transient = 0.0f, softClip = 0.20f, parallelMix = 0.85f;
    };

    void prepare(double sr) noexcept
    {
        envComp.prepare(sr, 8.0f, 85.0f); envSlowRelease.prepare(sr, 25.0f, 260.0f);
        transFast.prepare(sr, 2.0f, 28.0f); transSlow.prepare(sr, 24.0f, 110.0f);
        sAmount.prepare(sr, 0.015f); sDensity.prepare(sr, 0.015f); sTransient.prepare(sr, 0.015f);
        sSoftClip.prepare(sr, 0.015f); sMix.prepare(sr, 0.015f); sEnable.prepare(sr, 0.010f);
        reset();
    }

    void reset() noexcept
    {
        envComp.reset(); envSlowRelease.reset(); transFast.reset(); transSlow.reset();
        softClipper[0].reset(); softClipper[1].reset(); currentGrDb = 0.0f;
    }

    void setSettings(const Settings& s) noexcept
    {
        mode = s.mode;
        envComp.setTimes(mode == DynamicsMode::Transparent ? 10.0f : 3.5f,
                         mode == DynamicsMode::Transparent ? 80.0f : 125.0f);
        sAmount.setTarget(clampf(s.amount, 0.0f, 1.0f));
        sDensity.setTarget(clampf(s.density, 0.0f, 1.0f));
        sTransient.setTarget(clampf(s.transient, -1.0f, 1.0f));
        sSoftClip.setTarget(clampf(s.softClip, 0.0f, 1.0f));
        sMix.setTarget(clampf(s.parallelMix, 0.0f, 1.0f));
        sEnable.setTarget(s.enabled ? 1.0f : 0.0f);
    }

    inline void processFrame(float& left, float& right, int numChannels) noexcept
    {
        const float en = sEnable.getNext(), amt = sAmount.getNext(), den = sDensity.getNext();
        const float trn = sTransient.getNext(), clipAmt = sSoftClip.getNext(), mix = sMix.getNext();
        if (en < 1.0e-5f) { currentGrDb = 0.0f; return; }

        const float detIn = (numChannels > 1) ? std::max(std::fabs(left), std::fabs(right)) : std::fabs(left);
        const float diff = std::max(0.0f, transFast.process(detIn) - transSlow.process(detIn));
        const float transGain = dbToGain(clampf(trn * diff * 28.0f, -9.0f, 9.0f));

        const float fastLvl = envComp.process(detIn * transGain);
        const float slowLvl = envSlowRelease.process(detIn * transGain);
        const float detLvl = (mode == DynamicsMode::Character) ? lerpf(fastLvl, slowLvl, 0.35f) : fastLvl;

        const float lvlDb = gainToDb(detLvl + 1.0e-5f);
        const float threshDb = lerpf(-6.0f, -30.0f, amt);
        const float ratio = (mode == DynamicsMode::Transparent) ? lerpf(1.5f, 5.5f, amt) : lerpf(2.2f, 9.5f, amt);
        const float kneeDb = (mode == DynamicsMode::Transparent) ? 6.0f : 3.5f;

        float grDb = 0.0f;
        const float overDb = lvlDb - threshDb;
        if (overDb > -0.5f * kneeDb)
        {
            float effOver = overDb;
            if (overDb < 0.5f * kneeDb) { const float x = overDb + 0.5f * kneeDb; effOver = (x * x) / (2.0f * kneeDb); }
            grDb = effOver * (1.0f / ratio - 1.0f);
        }

        float densityDb = 0.0f;
        if (den > 0.001f && lvlDb > -52.0f && lvlDb < -14.0f)
            densityDb = clampf((-14.0f - lvlDb) / 38.0f, 0.0f, 1.0f) * den * 5.5f;

        const float makeupDb = amt * (mode == DynamicsMode::Character ? 5.2f : 3.8f);
        const float totalGain = transGain * dbToGain(grDb + densityDb + makeupDb);
        currentGrDb = grDb;

        const float effMix = en * mix;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float& s = (ch == 0) ? left : right;
            const float dry = s;
            float wet = dry * totalGain;
            if (mode == DynamicsMode::Character)
                wet = lerpf(wet, fastTanh(wet * 1.15f) * 0.92f, 0.25f * amt);
            float out = lerpf(dry, wet, effMix);
            if (clipAmt > 0.005f)
            {
                const float drv = 1.0f + clipAmt * 2.2f;
                out = lerpf(out, softClipper[ch].process(out * drv) / std::pow(drv, 0.72f), clipAmt * en);
            }
            s = out;
        }
    }

    float getGainReductionDb() const noexcept { return currentGrDb; }

private:
    DynamicsMode mode = DynamicsMode::Transparent;
    float currentGrDb = 0.0f;
    EnvelopeFollower envComp, envSlowRelease, transFast, transSlow;
    std::array<ADAASoftClip, 2> softClipper;
    SmoothedParam sAmount, sDensity, sTransient, sSoftClip, sMix, sEnable;
};
} // namespace anima::dsp
