#pragma once
#include "../Core/DSPUtils.h"
#include <array>

namespace anima::dsp
{

class FormantEngine
{
public:
    struct Settings
    {
        bool enabled = true;
        float shift = 0.0f, body = 0.0f, nasal = 0.0f, throat = 0.0f;
        float synthetic = 0.0f, modDepth = 0.0f, modRateHz = 0.8f, mix = 1.0f;
    };

    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(std::max(sampleRate, 8000.0));
        for (int ch = 0; ch < 2; ++ch)
        {
            for (auto& f : formantBands[ch]) f.prepare(sampleRate);
            for (auto& c : formantInverse[ch]) c.prepare(sampleRate);
            bodyFilter[ch].prepare(sampleRate); nasalPeak[ch].prepare(sampleRate);
            nasalDip[ch].prepare(sampleRate); throatFilter[ch].prepare(sampleRate);
            synthComb1[ch].prepare(sampleRate); synthComb2[ch].prepare(sampleRate);
            tiltComp[ch].prepare(sampleRate);
        }
        sShift.prepare(sampleRate, 0.020f); sBody.prepare(sampleRate, 0.020f);
        sNasal.prepare(sampleRate, 0.020f); sThroat.prepare(sampleRate, 0.020f);
        sSynth.prepare(sampleRate, 0.020f); sModDepth.prepare(sampleRate, 0.025f);
        sModRate.prepare(sampleRate, 0.025f); sMix.prepare(sampleRate, 0.015f);
        sEnable.prepare(sampleRate, 0.010f);
        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            for (auto& f : formantBands[ch]) f.reset();
            for (auto& c : formantInverse[ch]) c.reset();
            bodyFilter[ch].reset(); nasalPeak[ch].reset(); nasalDip[ch].reset();
            throatFilter[ch].reset(); synthComb1[ch].reset(); synthComb2[ch].reset();
            tiltComp[ch].reset();
        }
        lfoPhase = 0.0f; controlCounter = 0;
    }

    void setSettings(const Settings& s) noexcept
    {
        sShift.setTarget(clampf(s.shift, -1.0f, 1.0f)); sBody.setTarget(clampf(s.body, -1.0f, 1.0f));
        sNasal.setTarget(clampf(s.nasal, -1.0f, 1.0f)); sThroat.setTarget(clampf(s.throat, 0.0f, 1.0f));
        sSynth.setTarget(clampf(s.synthetic, 0.0f, 1.0f)); sModDepth.setTarget(clampf(s.modDepth, 0.0f, 1.0f));
        sModRate.setTarget(clampf(s.modRateHz, 0.1f, 8.0f)); sMix.setTarget(clampf(s.mix, 0.0f, 1.0f));
        sEnable.setTarget(s.enabled ? 1.0f : 0.0f);
    }

    inline void processFrame(float& left, float& right, int numChannels) noexcept
    {
        const float en = sEnable.getNext(), baseShift = sShift.getNext(), body = sBody.getNext();
        const float nasal = sNasal.getNext(), throat = sThroat.getNext(), synth = sSynth.getNext();
        const float modD = sModDepth.getNext(), modR = sModRate.getNext(), mix = sMix.getNext();

        lfoPhase += (modR / sr);
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        if (en < 1.0e-5f || mix < 1.0e-5f) return;

        if ((controlCounter++ & 15) == 0)
        {
            const float effShift = clampf(baseShift + std::sin(kTwoPi * lfoPhase) * modD * 0.45f, -1.0f, 1.0f);
            const float ratio = std::pow(2.0f, (effShift * 6.0f) / 12.0f);
            const float mag = std::fabs(effShift);
            constexpr std::array<float, 4> kBaseF = { 540.0f, 1480.0f, 2550.0f, 3650.0f };
            constexpr std::array<float, 4> kQ     = { 2.1f,   2.6f,    3.0f,    3.2f };

            for (int ch = 0; ch < 2; ++ch)
            {
                for (int b = 0; b < 4; ++b)
                {
                    formantInverse[ch][b].updateCoefficients(kBaseF[b], kQ[b], -mag * 4.5f, TptSVF::Type::PeakBell);
                    formantBands[ch][b].updateCoefficients(clampf(kBaseF[b] * ratio, 140.0f, 9500.0f),
                                                           kQ[b] * lerpf(1.0f, 2.3f, synth),
                                                           mag * 6.5f, TptSVF::Type::PeakBell);
                }
                tiltComp[ch].updateCoefficients(1200.0f, 0.55f, effShift * 2.4f, TptSVF::Type::HighShelf);
                bodyFilter[ch].updateCoefficients(175.0f, 1.15f, body * 6.5f, TptSVF::Type::PeakBell);
                nasalPeak[ch].updateCoefficients(1120.0f, 2.3f, nasal * 7.0f, TptSVF::Type::PeakBell);
                nasalDip[ch].updateCoefficients(2150.0f, 1.8f, -nasal * 3.8f, TptSVF::Type::PeakBell);
                throatFilter[ch].updateCoefficients(790.0f, 2.8f, throat * 6.5f, TptSVF::Type::PeakBell);
                synthComb1[ch].updateCoefficients(clampf(720.0f * ratio, 200.0f, 3200.0f), 7.5f, synth * 9.0f, TptSVF::Type::PeakBell);
                synthComb2[ch].updateCoefficients(clampf(2280.0f * ratio, 600.0f, 7500.0f), 8.5f, synth * 8.0f, TptSVF::Type::PeakBell);
            }
        }

        const float effMix = en * mix;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float& s = (ch == 0) ? left : right;
            const float dry = s;
            float x = dry;
            for (int b = 0; b < 4; ++b) x = formantBands[ch][b].process(formantInverse[ch][b].process(x));
            x = throatFilter[ch].process(nasalDip[ch].process(nasalPeak[ch].process(
                bodyFilter[ch].process(tiltComp[ch].process(x)))));
            if (throat > 0.01f) x = lerpf(x, fastTanh(x * (1.0f + throat * 1.8f)) * 0.92f, throat * 0.35f);
            if (synth > 0.01f)  x = lerpf(x, synthComb2[ch].process(synthComb1[ch].process(x)) * 0.85f, synth * 0.75f);
            s = lerpf(dry, x, effMix);
        }
    }

private:
    float sr = 48000.0f, lfoPhase = 0.0f;
    uint32_t controlCounter = 0;
    std::array<std::array<TptSVF, 4>, 2> formantBands, formantInverse;
    std::array<TptSVF, 2> bodyFilter, nasalPeak, nasalDip, throatFilter, synthComb1, synthComb2, tiltComp;
    SmoothedParam sShift, sBody, sNasal, sThroat, sSynth, sModDepth, sModRate, sMix, sEnable;
};

} // namespace anima::dsp
