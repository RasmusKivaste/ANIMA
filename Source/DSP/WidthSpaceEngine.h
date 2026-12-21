// ==================== Source/DSP/WidthSpaceEngine.h ====================
#pragma once
#include "../Core/DSPUtils.h"
#include <array>

namespace anima::dsp
{
class WidthSpaceEngine
{
public:
    struct Settings
    {
        bool enabled = true;
        float stereoWidth = 0.15f, microWidth = 0.20f, room = 0.15f, doubler = 0.0f, modulation = 0.15f;
    };

    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(std::max(sampleRate, 8000.0));
        sideHPF.prepare(sampleRate);
        sideHPF.updateCoefficients(185.0f, 0.707f, 0.0f, TptSVF::Type::HighPass);

        constexpr std::array<float, 3> apLHz = { 410.0f, 1320.0f, 3450.0f };
        constexpr std::array<float, 3> apRHz = { 570.0f, 1890.0f, 4720.0f };
        for (int i = 0; i < 3; ++i)
        {
            apL[i].prepare(sampleRate); apR[i].prepare(sampleRate);
            apL[i].updateCoefficients(apLHz[i], 0.85f, 0.0f, TptSVF::Type::AllPass);
            apR[i].updateCoefficients(apRHz[i], 0.85f, 0.0f, TptSVF::Type::AllPass);
        }

        // 4-Channel Householder FDN Short Vocal Room
        constexpr std::array<float, 4> roomMs = { 13.7f, 19.3f, 25.1f, 31.7f };
        for (int i = 0; i < 4; ++i)
        {
            fdnDelay[i] = roomMs[i] * 0.001f * sr;
            fdnLines[i].prepare(static_cast<int>(fdnDelay[i]) + 64);
            fdnDamp[i].prepare(sampleRate);
            fdnDamp[i].updateCoefficients(6200.0f, 0.707f, 0.0f, TptSVF::Type::LowPass);
        }

        doublerL.prepare(static_cast<int>(0.050f * sr) + 16);
        doublerR.prepare(static_cast<int>(0.050f * sr) + 16);
        sStereo.prepare(sampleRate, 0.02f); sMicro.prepare(sampleRate, 0.02f);
        sRoom.prepare(sampleRate, 0.02f); sDoubler.prepare(sampleRate, 0.02f);
        sMod.prepare(sampleRate, 0.02f); sEnable.prepare(sampleRate, 0.01f);
        reset();
    }

    void reset() noexcept
    {
        sideHPF.reset(); doublerL.reset(); doublerR.reset(); lfoPhase = 0.0f;
        for (int i = 0; i < 3; ++i) { apL[i].reset(); apR[i].reset(); }
        for (int i = 0; i < 4; ++i) { fdnLines[i].reset(); fdnDamp[i].reset(); }
    }

    void setSettings(const Settings& s) noexcept
    {
        sStereo.setTarget(clampf(s.stereoWidth, 0.0f, 1.0f)); sMicro.setTarget(clampf(s.microWidth, 0.0f, 1.0f));
        sRoom.setTarget(clampf(s.room, 0.0f, 1.0f)); sDoubler.setTarget(clampf(s.doubler, 0.0f, 1.0f));
        sMod.setTarget(clampf(s.modulation, 0.0f, 1.0f)); sEnable.setTarget(s.enabled ? 1.0f : 0.0f);
    }

    inline void processFrame(float& left, float& right, int numChannels) noexcept
    {
        const float en = sEnable.getNext(), stW = sStereo.getNext(), micW = sMicro.getNext();
        const float rm = sRoom.getNext(), dbl = sDoubler.getNext(), mod = sMod.getNext();
        lfoPhase += lerpf(0.35f, 2.2f, mod) / sr;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        if (en < 1.0e-5f) return;

        const float dryL = left, dryR = (numChannels > 1) ? right : left;
        const float monoIn = 0.5f * (dryL + dryR);

        float roomL = 0.0f, roomR = 0.0f;
        if (rm > 0.002f)
        {
            std::array<float, 4> t;
            for (int i = 0; i < 4; ++i) t[i] = fdnDamp[i].process(fdnLines[i].read(fdnDelay[i]));
            const float sumHalf = 0.5f * (t[0] + t[1] + t[2] + t[3]);
            const float fb = lerpf(0.32f, 0.68f, rm);
            for (int i = 0; i < 4; ++i)
                fdnLines[i].push(flushDenormal(((i & 1) == 0 ? dryL : dryR) * 0.35f + (t[i] - sumHalf) * fb));
            roomL = 0.5f * (t[0] + t[2]); roomR = 0.5f * (t[1] + t[3]);
        }

        float dblL = 0.0f, dblR = 0.0f;
        doublerL.push(monoIn); doublerR.push(monoIn);
        if (dbl > 0.002f || micW > 0.002f)
        {
            const float depthMs = lerpf(0.6f, 2.8f, mod);
            dblL = doublerL.read((11.5f + std::sin(kTwoPi * lfoPhase) * depthMs) * 0.001f * sr);
            dblR = doublerR.read((17.2f + std::cos(kTwoPi * lfoPhase) * depthMs) * 0.001f * sr);
        }

        if (numChannels == 1)
        {
            left = lerpf(dryL, dryL + roomL * rm * 0.45f + 0.5f * (dblL + dblR) * dbl * 0.25f, en);
            return;
        }

        float wL = dryL, wR = dryR;
        if (micW > 0.002f)
        {
            float pL = dryL, pR = dryR;
            for (int i = 0; i < 3; ++i) { pL = apL[i].process(pL); pR = apR[i].process(pR); }
            const float microSide = sideHPF.process(0.5f * (pL - pR)) * micW * 0.55f;
            wL += microSide; wR -= microSide;
        }

        wL += dblL * dbl * 0.42f + roomL * rm * 0.52f;
        wR += dblR * dbl * 0.42f + roomR * rm * 0.52f;

        const float mid = 0.5f * (wL + wR), side = 0.5f * (wL - wR);
        const float sideHi = sideHPF.process(side), sideLo = side - sideHi;
        const float outSide = sideLo * 0.65f + sideHi * (1.0f + stW * 0.95f);

        left  = lerpf(dryL, mid + outSide, en);
        right = lerpf(dryR, mid - outSide, en);
    }

private:
    float sr = 48000.0f, lfoPhase = 0.0f;
    TptSVF sideHPF;
    std::array<TptSVF, 3> apL, apR;
    std::array<FractionalDelayLine, 4> fdnLines;
    std::array<TptSVF, 4> fdnDamp;
    std::array<float, 4> fdnDelay {};
    FractionalDelayLine doublerL, doublerR;
    SmoothedParam sStereo, sMicro, sRoom, sDoubler, sMod, sEnable;
};
} // namespace anima::dsp
