// ==================== Source/DSP/CreativeFXEngine.h ====================
#pragma once
#include "../Core/DSPUtils.h"
#include "../Core/AnimaParameters.h"
#include <array>
#include <vector>

namespace anima::dsp
{
class CreativeFXEngine
{
public:
    struct Settings
    {
        bool enabled = false;
        CreativeMode mode = CreativeMode::Radio;
        float amount = 0.35f, tone = 0.50f, pitchSemi = -12.0f, glitchRate = 4.0f, mix = 0.35f;
        double hostBpm = 120.0;
    };

    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(std::max(sampleRate, 8000.0));
        for (int ch = 0; ch < 2; ++ch)
        {
            radioHP1[ch].prepare(sampleRate); radioHP2[ch].prepare(sampleRate);
            radioLP1[ch].prepare(sampleRate); radioLP2[ch].prepare(sampleRate);
            toneFilter[ch].prepare(sampleRate); resDamp[ch].prepare(sampleRate);
            pitchLine[ch].prepare(static_cast<int>(0.090f * sr) + 16);
            resonatorLine[ch].prepare(static_cast<int>(0.040f * sr) + 16);
            glitchBuf[ch].assign(static_cast<size_t>(0.60f * sr) + 16, 0.0f);
        }
        sAmount.prepare(sampleRate, 0.015f); sTone.prepare(sampleRate, 0.015f);
        sMix.prepare(sampleRate, 0.015f); sEnable.prepare(sampleRate, 0.010f);
        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            radioHP1[ch].reset(); radioHP2[ch].reset(); radioLP1[ch].reset(); radioLP2[ch].reset();
            toneFilter[ch].reset(); resDamp[ch].reset(); adaaDist[ch].reset();
            pitchLine[ch].reset(); resonatorLine[ch].reset();
            std::fill(glitchBuf[ch].begin(), glitchBuf[ch].end(), 0.0f);
            heldSample[ch] = 0.0f; srPhase[ch] = 0.0f;
        }
        pitchPhase = 0.0f; glitchWrite = glitchRead = glitchStepCounter = glitchCycle = 0;
        glitchStuttering = false; controlCounter = 0;
    }

    void setSettings(const Settings& s) noexcept
    {
        mode = s.mode; pitchSemi = clampf(s.pitchSemi, -12.0f, 12.0f);
        glitchRate = clampf(s.glitchRate, 1.0f, 16.0f); hostBpm = std::clamp(s.hostBpm, 40.0, 240.0);
        sAmount.setTarget(clampf(s.amount, 0.0f, 1.0f)); sTone.setTarget(clampf(s.tone, 0.0f, 1.0f));
        sMix.setTarget(clampf(s.mix, 0.0f, 1.0f));
        sEnable.setTarget((s.enabled && s.mode != CreativeMode::Off) ? 1.0f : 0.0f);
    }

    inline void processFrame(float& left, float& right, int numChannels) noexcept
    {
        const float en = sEnable.getNext(), amt = sAmount.getNext(), tn = sTone.getNext(), mix = sMix.getNext();
        if (en < 1.0e-5f || mix < 1.0e-5f) return;

        if ((controlCounter++ & 15) == 0)
        {
            const bool tel = (mode == CreativeMode::Telephone);
            for (int ch = 0; ch < 2; ++ch)
            {
                toneFilter[ch].updateCoefficients(lerpf(1600.0f, 14000.0f, tn), 0.75f, 0.0f, TptSVF::Type::LowPass);
                radioHP1[ch].updateCoefficients(tel ? 560.0f : 380.0f, tel ? 0.85f : 0.75f, 0.0f, TptSVF::Type::HighPass);
                radioHP2[ch].updateCoefficients(tel ? 560.0f : 380.0f, tel ? 0.85f : 0.75f, 0.0f, TptSVF::Type::HighPass);
                radioLP1[ch].updateCoefficients(tel ? 2350.0f : 3300.0f, tel ? 1.05f : 0.90f, 0.0f, TptSVF::Type::LowPass);
                radioLP2[ch].updateCoefficients(tel ? 2350.0f : 3300.0f, tel ? 0.85f : 0.75f, 0.0f, TptSVF::Type::LowPass);
                resDamp[ch].updateCoefficients(lerpf(1200.0f, 9000.0f, tn), 0.707f, 0.0f, TptSVF::Type::LowPass);
            }
        }

        const float pitchWindow = 0.032f * sr;
        pitchPhase += (1.0f - std::pow(2.0f, pitchSemi / 12.0f)) / pitchWindow;
        if (pitchPhase >= 1.0f) pitchPhase -= 1.0f;
        if (pitchPhase < 0.0f)  pitchPhase += 1.0f;

        const int sliceLen = std::clamp(static_cast<int>((60.0 / hostBpm) / glitchRate * sr),
                                        static_cast<int>(0.018f * sr), static_cast<int>(glitchBuf[0].size()) - 8);
        const int xfadeLen = std::max(16, static_cast<int>(0.003f * sr));
        if (mode == CreativeMode::Glitch && ++glitchStepCounter >= sliceLen)
        {
            glitchStepCounter = 0; glitchCycle = (glitchCycle + 1) & 7;
            glitchStuttering = (glitchCycle >= (8 - (static_cast<int>(amt * 6.0f) + 1)));
            if (!glitchStuttering) glitchWrite = 0;
            glitchRead = 0;
        }

        const float effMix = en * mix;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float& s = (ch == 0) ? left : right;
            const float dry = s;
            float wet = dry;

            switch (mode)
            {
                case CreativeMode::Distortion: {
                    const float x = dry * (1.0f + amt * 16.0f);
                    wet = toneFilter[ch].process(lerpf(adaaDist[ch].process(x * 0.85f), std::sin(clampf(x, -6.0f, 6.0f)), amt * 0.45f)) * 0.72f;
                    break;
                }
                case CreativeMode::BitCrush: {
                    const float srF = lerpf(1.0f, 22.0f, amt * amt);
                    if ((srPhase[ch] += 1.0f) >= srF)
                    {
                        srPhase[ch] -= srF;
                        const float steps = std::pow(2.0f, lerpf(14.0f, 3.5f, amt));
                        heldSample[ch] = std::round(dry * steps) / steps;
                    }
                    wet = toneFilter[ch].process(heldSample[ch]);
                    break;
                }
                case CreativeMode::Radio:
                case CreativeMode::Telephone: {
                    float bp = radioLP2[ch].process(radioLP1[ch].process(radioHP2[ch].process(radioHP1[ch].process(dry))));
                    const float c = 1.0f + amt * 6.5f;
                    wet = adaaDist[ch].process(bp * c + 0.08f * amt) * (1.25f / std::pow(c, 0.45f));
                    break;
                }
                case CreativeMode::PitchLayer: {
                    pitchLine[ch].push(dry);
                    const float p1 = pitchPhase, p2 = (p1 >= 0.5f) ? (p1 - 0.5f) : (p1 + 0.5f);
                    const float w1 = 0.5f * (1.0f - std::cos(kTwoPi * p1)), w2 = 0.5f * (1.0f - std::cos(kTwoPi * p2));
                    wet = toneFilter[ch].process(pitchLine[ch].read(2.0f + p1 * pitchWindow) * w1
                                               + pitchLine[ch].read(2.0f + p2 * pitchWindow) * w2);
                    break;
                }
                case CreativeMode::Resonator: {
                    const float dSmp = clampf(sr / (80.0f * std::pow(9.0f, tn)), 8.0f, 0.038f * sr);
                    const float rOut = fastTanh(dry + resDamp[ch].process(resonatorLine[ch].read(dSmp)) * lerpf(0.25f, 0.86f, amt));
                    resonatorLine[ch].push(flushDenormal(rOut));
                    wet = rOut * 0.78f;
                    break;
                }
                case CreativeMode::Glitch: {
                    if (!glitchStuttering) { if (glitchWrite < sliceLen) glitchBuf[ch][glitchWrite] = dry; wet = dry; }
                    else {
                        const int idx = glitchRead % std::max(sliceLen, 1);
                        float env = 1.0f;
                        if (idx < xfadeLen) env = 0.5f * (1.0f - std::cos(kPi * idx / float(xfadeLen)));
                        else if (idx > sliceLen - xfadeLen) env = 0.5f * (1.0f - std::cos(kPi * (sliceLen - idx) / float(xfadeLen)));
                        wet = toneFilter[ch].process(glitchBuf[ch][idx] * env);
                    }
                    break;
                }
                default: break;
            }
            s = lerpf(dry, wet, effMix);
        }
        if (mode == CreativeMode::Glitch) { if (!glitchStuttering && glitchWrite < sliceLen) ++glitchWrite; if (glitchStuttering) ++glitchRead; }
    }

private:
    float sr = 48000.0f, pitchSemi = -12.0f, glitchRate = 4.0f, pitchPhase = 0.0f;
    double hostBpm = 120.0;
    CreativeMode mode = CreativeMode::Radio;
    uint32_t controlCounter = 0;
    int glitchWrite = 0, glitchRead = 0, glitchStepCounter = 0, glitchCycle = 0;
    bool glitchStuttering = false;
    std::array<TptSVF, 2> radioHP1, radioHP2, radioLP1, radioLP2, toneFilter, resDamp;
    std::array<ADAATanh, 2> adaaDist;
    std::array<FractionalDelayLine, 2> pitchLine, resonatorLine;
    std::array<std::vector<float>, 2> glitchBuf;
    std::array<float, 2> heldSample {}, srPhase {};
    SmoothedParam sAmount, sTone, sMix, sEnable;
};
} // namespace anima::dsp
