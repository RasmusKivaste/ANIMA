#pragma once
#include "../Core/DSPUtils.h"
#include "../Core/AnimaParameters.h"
#include <array>

namespace anima::dsp
{

class SaturationEngine
{
public:
    struct Settings
    {
        bool enabled = true;
        SaturationMode mode = SaturationMode::Tube;
        float drive = 0.25f, character = 0.35f, warmth = 0.40f;
        float density = 0.30f, mix = 0.50f, outputDb = 0.0f;
        bool multiband = true;
    };

    void prepare(double sampleRate) noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            adaaTanh[ch].reset(); adaaSoft[ch].reset(); adaaHard[ch].reset();
            dcBlocker[ch].prepare(sampleRate);
            warmthPre[ch].prepare(sampleRate); warmthPost[ch].prepare(sampleRate);
            xoverLow1[ch].prepare(sampleRate); xoverLow2[ch].prepare(sampleRate);
            xoverHigh1[ch].prepare(sampleRate); xoverHigh2[ch].prepare(sampleRate);
            transformerLP[ch].prepare(sampleRate); harmonicHP[ch].prepare(sampleRate);

            xoverLow1[ch].updateCoefficients(240.0f, 0.70710678f, 0.0f, TptSVF::Type::LowPass);
            xoverLow2[ch].updateCoefficients(240.0f, 0.70710678f, 0.0f, TptSVF::Type::LowPass);
            xoverHigh1[ch].updateCoefficients(240.0f, 0.70710678f, 0.0f, TptSVF::Type::HighPass);
            xoverHigh2[ch].updateCoefficients(240.0f, 0.70710678f, 0.0f, TptSVF::Type::HighPass);
            transformerLP[ch].updateCoefficients(13500.0f, 0.707f, 0.0f, TptSVF::Type::LowPass);
            harmonicHP[ch].updateCoefficients(1600.0f, 0.707f, 0.0f, TptSVF::Type::HighPass);
        }
        sDrive.prepare(sampleRate, 0.015f); sChar.prepare(sampleRate, 0.015f);
        sWarmth.prepare(sampleRate, 0.020f); sDensity.prepare(sampleRate, 0.015f);
        sMix.prepare(sampleRate, 0.015f); sOutGain.prepare(sampleRate, 0.015f);
        sEnable.prepare(sampleRate, 0.010f);
        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            adaaTanh[ch].reset(); adaaSoft[ch].reset(); adaaHard[ch].reset();
            dcBlocker[ch].reset(); warmthPre[ch].reset(); warmthPost[ch].reset();
            xoverLow1[ch].reset(); xoverLow2[ch].reset();
            xoverHigh1[ch].reset(); xoverHigh2[ch].reset();
            transformerLP[ch].reset(); harmonicHP[ch].reset();
            tapeHyst[ch] = 0.0f;
        }
        lastWarmth = -1.0f;
    }

    void setSettings(const Settings& s) noexcept
    {
        mode = s.mode; multiband = s.multiband;
        sDrive.setTarget(clampf(s.drive, 0.0f, 1.0f));
        sChar.setTarget(clampf(s.character, 0.0f, 1.0f));
        sWarmth.setTarget(clampf(s.warmth, 0.0f, 1.0f));
        sDensity.setTarget(clampf(s.density, 0.0f, 1.0f));
        sMix.setTarget(clampf(s.mix, 0.0f, 1.0f));
        sOutGain.setTarget(dbToGain(clampf(s.outputDb, -12.0f, 12.0f)));
        sEnable.setTarget(s.enabled ? 1.0f : 0.0f);
    }

    inline void processFrame(float& left, float& right, int numChannels) noexcept
    {
        const float en = sEnable.getNext(), drv = sDrive.getNext(), chr = sChar.getNext();
        const float wrm = sWarmth.getNext(), den = sDensity.getNext();
        const float mix = sMix.getNext(), outG = sOutGain.getNext();
        if (en < 1.0e-5f || (mix < 1.0e-5f && std::fabs(outG - 1.0f) < 1.0e-4f)) return;

        if (std::fabs(wrm - lastWarmth) > 0.004f)
        {
            lastWarmth = wrm;
            for (int ch = 0; ch < 2; ++ch)
            {
                warmthPre[ch].updateCoefficients(260.0f, 0.707f, wrm * 3.8f, TptSVF::Type::LowShelf);
                warmthPost[ch].updateCoefficients(lerpf(18000.0f, 8200.0f, wrm * 0.7f),
                                                  0.65f, -wrm * 2.5f, TptSVF::Type::HighShelf);
            }
        }

        const float preGain = 1.0f + drv * drv * 11.0f + den * 2.5f;
        const float compGain = 1.0f / std::pow(preGain, 0.48f);
        const float effMix = mix * en;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float& sample = (ch == 0) ? left : right;
            const float dry = sample;
            float x = warmthPre[ch].process(dry);
            float wet = 0.0f;

            if (multiband)
            {
                const float lo = xoverLow2[ch].process(xoverLow1[ch].process(x));
                const float hi = xoverHigh2[ch].process(xoverHigh1[ch].process(x));
                const float loDrv = fastTanh(lo * (1.0f + drv * 1.4f + wrm * 0.8f)) / (1.0f + drv * 0.45f);
                const float hiDrv = shapeSignal(ch, hi * preGain, chr, drv) * compGain;
                const float exc = fastTanh(harmonicHP[ch].process(hi) * (1.0f + den * 5.0f)) * den * 0.18f;
                wet = loDrv + hiDrv + exc;
            }
            else
            {
                wet = shapeSignal(ch, x * preGain, chr, drv) * compGain
                    + fastTanh(harmonicHP[ch].process(x) * (1.0f + den * 4.0f)) * den * 0.14f;
            }

            wet = warmthPost[ch].process(dcBlocker[ch].process(wet)) * outG;
            sample = lerpf(dry, wet, effMix);
        }
    }

    float getActivity() const noexcept { return activityLevel; }

private:
    inline float shapeSignal(int ch, float x, float chr, float drv) noexcept
    {
        float y = x;
        switch (mode)
        {
            case SaturationMode::Tube: {
                const float bias = 0.12f + chr * 0.30f;
                y = adaaTanh[ch].process(x + bias) - std::tanh(bias);
                y += (0.08f + chr * 0.12f) * (y * y);
                break;
            }
            case SaturationMode::Tape: {
                tapeHyst[ch] = flushDenormal(tapeHyst[ch] * 0.78f + x * 0.22f);
                y = transformerLP[ch].process(adaaSoft[ch].process((x + tapeHyst[ch] * (0.12f + chr * 0.22f)) * 1.15f));
                break;
            }
            case SaturationMode::Analog: {
                const float sh = adaaTanh[ch].process(x * 0.9f);
                y = sh + 0.06f * (1.0f + chr) * sh * std::fabs(sh);
                break;
            }
            case SaturationMode::Transformer:
                y = transformerLP[ch].process(adaaSoft[ch].process(x + 0.18f * chr * fastTanh(x * 1.6f)));
                break;
            case SaturationMode::SoftClip:
                y = adaaSoft[ch].process(x * (1.0f + chr * 0.6f));
                break;
            case SaturationMode::HardClip: {
                const float th = lerpf(0.95f, 0.55f, chr * 0.6f);
                y = adaaHard[ch].process(x / th) * th;
                break;
            }
            case SaturationMode::Asymmetric: {
                const float a = 0.35f + chr * 0.55f;
                y = adaaTanh[ch].process((x >= 0.0f) ? x * (1.0f + a) : x * (1.0f - a * 0.35f));
                break;
            }
            default: y = adaaTanh[ch].process(x); break;
        }
        activityLevel = 0.995f * activityLevel + 0.005f * clampf(std::fabs(y) * drv, 0.0f, 1.0f);
        return y;
    }

    SaturationMode mode = SaturationMode::Tube;
    bool multiband = true;
    float lastWarmth = -1.0f, activityLevel = 0.0f;
    std::array<ADAATanh, 2> adaaTanh;
    std::array<ADAASoftClip, 2> adaaSoft;
    std::array<ADAAHardClip, 2> adaaHard;
    std::array<DCBlocker, 2> dcBlocker;
    std::array<TptSVF, 2> warmthPre, warmthPost, xoverLow1, xoverLow2, xoverHigh1, xoverHigh2, transformerLP, harmonicHP;
    std::array<float, 2> tapeHyst { 0.0f, 0.0f };
    SmoothedParam sDrive, sChar, sWarmth, sDensity, sMix, sOutGain, sEnable;
};

} // namespace anima::dsp
