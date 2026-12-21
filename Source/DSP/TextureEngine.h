// ==================== Source/DSP/TextureEngine.h ====================
#pragma once
#include "../Core/DSPUtils.h"
#include <array>

namespace anima::dsp
{
class TextureEngine
{
public:
    struct Settings
    {
        bool enabled = true;
        float instability = 0.0f, lofi = 0.0f, organic = 0.10f;
        float rhythm = 0.0f, rhythmRate = 2.0f, filter = 0.0f, mix = 0.50f;
        double hostBpm = 120.0;
    };

    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(std::max(sampleRate, 8000.0));
        for (int ch = 0; ch < 2; ++ch)
        {
            wowDelay[ch].prepare(static_cast<int>(0.025f * sr) + 16);
            creativeFilter[ch].prepare(sampleRate);
            noiseFilter[ch].prepare(sampleRate);
            noiseFilter[ch].updateCoefficients(2800.0f, 0.7f, 0.0f, TptSVF::Type::BandPass);
        }
        vocalGateEnv.prepare(sampleRate, 12.0f, 180.0f);
        noiseGen.seed(0xA7E71C3Bu);
        sInstab.prepare(sampleRate, 0.02f); sLoFi.prepare(sampleRate, 0.02f);
        sOrganic.prepare(sampleRate, 0.02f); sRhythm.prepare(sampleRate, 0.02f);
        sFilter.prepare(sampleRate, 0.02f); sMix.prepare(sampleRate, 0.015f);
        sEnable.prepare(sampleRate, 0.01f);
        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch) { wowDelay[ch].reset(); creativeFilter[ch].reset(); noiseFilter[ch].reset(); }
        vocalGateEnv.reset(); wowPhase = flutterPhase = rhythmPhase = driftVal = 0.0f; controlCounter = 0;
    }

    void setSettings(const Settings& s) noexcept
    {
        rhythmSubdiv = clampf(s.rhythmRate, 0.5f, 16.0f);
        hostBpm = std::clamp(s.hostBpm, 40.0, 240.0);
        sInstab.setTarget(clampf(s.instability, 0.0f, 1.0f)); sLoFi.setTarget(clampf(s.lofi, 0.0f, 1.0f));
        sOrganic.setTarget(clampf(s.organic, 0.0f, 1.0f)); sRhythm.setTarget(clampf(s.rhythm, 0.0f, 1.0f));
        sFilter.setTarget(clampf(s.filter, -1.0f, 1.0f)); sMix.setTarget(clampf(s.mix, 0.0f, 1.0f));
        sEnable.setTarget(s.enabled ? 1.0f : 0.0f);
    }

    inline void processFrame(float& left, float& right, int numChannels) noexcept
    {
        const float en = sEnable.getNext(), instab = sInstab.getNext(), lofi = sLoFi.getNext();
        const float org = sOrganic.getNext(), rhy = sRhythm.getNext(), flt = sFilter.getNext(), mix = sMix.getNext();

        wowPhase += 0.62f / sr; if (wowPhase >= 1.0f) wowPhase -= 1.0f;
        flutterPhase += 5.4f / sr; if (flutterPhase >= 1.0f) flutterPhase -= 1.0f;
        rhythmPhase += (static_cast<float>(hostBpm / 60.0) * (rhythmSubdiv * 0.5f)) / sr;
        if (rhythmPhase >= 1.0f) rhythmPhase -= 1.0f;
        if (en < 1.0e-5f || mix < 1.0e-5f) return;

        const float det = (numChannels > 1) ? 0.5f * (std::fabs(left) + std::fabs(right)) : std::fabs(left);
        const float gate = clampf(vocalGateEnv.process(det) * 9.0f, 0.0f, 1.0f);
        driftVal = flushDenormal(driftVal * 0.9992f + noiseGen.nextWhite() * 0.0008f);
        const float rhyLfo = 0.5f + 0.5f * std::cos(kTwoPi * rhythmPhase);
        const float rhyGain = lerpf(1.0f, 0.30f + 0.70f * rhyLfo, rhy);

        if ((controlCounter++ & 15) == 0)
        {
            const float modFlt = clampf(flt + (rhyLfo - 0.5f) * rhy * 0.28f, -1.0f, 1.0f);
            for (int ch = 0; ch < 2; ++ch)
            {
                if (modFlt < -0.02f)
                    creativeFilter[ch].updateCoefficients(18000.0f * std::pow(750.0f / 18000.0f, -modFlt), 0.95f - modFlt * 0.9f, 0.0f, TptSVF::Type::LowPass);
                else if (modFlt > 0.02f)
                    creativeFilter[ch].updateCoefficients(45.0f * std::pow(2400.0f / 45.0f, modFlt), 0.95f + modFlt * 0.8f, 0.0f, TptSVF::Type::HighPass);
            }
        }

        const float delaySmp = (3.5f + (std::sin(kTwoPi * wowPhase) * 2.2f + std::sin(kTwoPi * flutterPhase) * 0.42f + driftVal * 4.0f) * (instab + org * 0.25f)) * 0.001f * sr;
        const float effMix = en * mix;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float& s = (ch == 0) ? left : right;
            const float dry = s;
            wowDelay[ch].push(dry);
            float x = (instab > 0.005f) ? lerpf(dry, wowDelay[ch].read(delaySmp), clampf(instab * 1.25f, 0.0f, 1.0f)) : dry;
            if (org > 0.005f)
            {
                const float md = 1.0f + org * (0.45f + std::fabs(driftVal) * 2.0f);
                x = lerpf(x, fastTanh(x * md) / (0.85f + 0.15f * md), org * 0.55f);
            }
            if (lofi > 0.005f && gate > 0.001f)
            {
                const float pink = noiseFilter[ch].process(noiseGen.nextPink());
                const float r = noiseGen.nextWhite();
                const float crackle = (r > 0.9965f) ? (r * 0.18f) : 0.0f;
                x = fastTanh((x + (pink * 0.045f + crackle) * lofi * gate) * (1.0f + lofi * 0.5f));
            }
            if (std::fabs(flt) > 0.02f) x = creativeFilter[ch].process(x);
            s = lerpf(dry, x * rhyGain, effMix);
        }
    }

private:
    float sr = 48000.0f, wowPhase = 0.0f, flutterPhase = 0.0f, rhythmPhase = 0.0f, rhythmSubdiv = 2.0f, driftVal = 0.0f;
    double hostBpm = 120.0;
    uint32_t controlCounter = 0;
    std::array<FractionalDelayLine, 2> wowDelay;
    std::array<TptSVF, 2> creativeFilter, noiseFilter;
    EnvelopeFollower vocalGateEnv;
    FastNoise noiseGen;
    SmoothedParam sInstab, sLoFi, sOrganic, sRhythm, sFilter, sMix, sEnable;
};
} // namespace anima::dsp
