#pragma once
#include "../Core/DSPUtils.h"
#include <array>

namespace anima::dsp
{

class VocalToneEngine
{
public:
    struct Settings
    {
        bool enabled = true;
        float tilt = 0.0f, warmth = 0.0f, lowMidClean = 0.25f, resonanceCtrl = 0.30f;
        float presence = 0.15f, air = 0.20f, harmonicBal = 0.0f;
    };

    void prepare(double sampleRate) noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            warmthShelf[ch].prepare(sampleRate); lowMidBell[ch].prepare(sampleRate);
            presenceBell[ch].prepare(sampleRate); airShelf[ch].prepare(sampleRate);
            tiltLow[ch].prepare(sampleRate); tiltHigh[ch].prepare(sampleRate);
            harmBell[ch].prepare(sampleRate);
            resDet1[ch].prepare(sampleRate); resDet2[ch].prepare(sampleRate);
            resDet1[ch].updateCoefficients(2850.0f, 2.4f, 0.0f, TptSVF::Type::BandPass);
            resDet2[ch].updateCoefficients(5600.0f, 2.6f, 0.0f, TptSVF::Type::BandPass);
            resCut1[ch].prepare(sampleRate); resCut2[ch].prepare(sampleRate);
            resEnv1[ch].prepare(sampleRate, 6.0f, 65.0f);
            resEnv2[ch].prepare(sampleRate, 4.0f, 55.0f);
        }
        sTilt.prepare(sampleRate, 0.02f); sWarmth.prepare(sampleRate, 0.02f);
        sLowMid.prepare(sampleRate, 0.02f); sResCtrl.prepare(sampleRate, 0.02f);
        sPresence.prepare(sampleRate, 0.02f); sAir.prepare(sampleRate, 0.02f);
        sHarmBal.prepare(sampleRate, 0.02f); sEnable.prepare(sampleRate, 0.01f);
        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            warmthShelf[ch].reset(); lowMidBell[ch].reset(); presenceBell[ch].reset();
            airShelf[ch].reset(); tiltLow[ch].reset(); tiltHigh[ch].reset(); harmBell[ch].reset();
            resDet1[ch].reset(); resDet2[ch].reset(); resCut1[ch].reset(); resCut2[ch].reset();
            resEnv1[ch].reset(); resEnv2[ch].reset();
        }
        controlCounter = 0; dynamicReductionDb = 0.0f;
    }

    void setSettings(const Settings& s) noexcept
    {
        sTilt.setTarget(clampf(s.tilt, -1.0f, 1.0f));
        sWarmth.setTarget(clampf(s.warmth, -1.0f, 1.0f));
        sLowMid.setTarget(clampf(s.lowMidClean, 0.0f, 1.0f));
        sResCtrl.setTarget(clampf(s.resonanceCtrl, 0.0f, 1.0f));
        sPresence.setTarget(clampf(s.presence, -1.0f, 1.0f));
        sAir.setTarget(clampf(s.air, -1.0f, 1.0f));
        sHarmBal.setTarget(clampf(s.harmonicBal, -1.0f, 1.0f));
        sEnable.setTarget(s.enabled ? 1.0f : 0.0f);
    }

    inline void processFrame(float& left, float& right, int numChannels) noexcept
    {
        const float en = sEnable.getNext(), tilt = sTilt.getNext(), warm = sWarmth.getNext();
        const float lmc = sLowMid.getNext(), resC = sResCtrl.getNext();
        const float pres = sPresence.getNext(), air = sAir.getNext(), hbal = sHarmBal.getNext();
        if (en < 1.0e-5f) return;

        if ((controlCounter++ & 15) == 0)
        {
            const float e1 = 0.5f * (resEnv1[0].get() + resEnv1[numChannels > 1 ? 1 : 0].get());
            const float e2 = 0.5f * (resEnv2[0].get() + resEnv2[numChannels > 1 ? 1 : 0].get());
            const float cut1Db = -clampf((e1 - 0.045f) * 42.0f * resC, 0.0f, 7.5f * resC);
            const float cut2Db = -clampf((e2 - 0.035f) * 48.0f * resC, 0.0f, 7.5f * resC);
            dynamicReductionDb = 0.5f * (cut1Db + cut2Db);

            for (int ch = 0; ch < 2; ++ch)
            {
                warmthShelf[ch].updateCoefficients(175.0f, 0.707f, warm * 5.5f, TptSVF::Type::LowShelf);
                lowMidBell[ch].updateCoefficients(295.0f, 1.35f, -lmc * 6.5f, TptSVF::Type::PeakBell);
                harmBell[ch].updateCoefficients(980.0f, 0.90f, -hbal * 3.5f, TptSVF::Type::PeakBell);
                presenceBell[ch].updateCoefficients(3500.0f, 1.05f, pres * 6.0f, TptSVF::Type::PeakBell);
                airShelf[ch].updateCoefficients(11200.0f, 0.707f, air * 7.5f, TptSVF::Type::HighShelf);
                tiltLow[ch].updateCoefficients(680.0f, 0.55f, -tilt * 4.5f, TptSVF::Type::LowShelf);
                tiltHigh[ch].updateCoefficients(680.0f, 0.55f, tilt * 4.5f, TptSVF::Type::HighShelf);
                resCut1[ch].updateCoefficients(2850.0f, 2.2f, cut1Db, TptSVF::Type::PeakBell);
                resCut2[ch].updateCoefficients(5600.0f, 2.4f, cut2Db, TptSVF::Type::PeakBell);
            }
        }

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float& s = (ch == 0) ? left : right;
            const float dry = s;
            resEnv1[ch].process(resDet1[ch].process(dry));
            resEnv2[ch].process(resDet2[ch].process(dry));
            float x = tiltHigh[ch].process(tiltLow[ch].process(airShelf[ch].process(
                      presenceBell[ch].process(resCut2[ch].process(resCut1[ch].process(
                      harmBell[ch].process(lowMidBell[ch].process(warmthShelf[ch].process(dry)))))))));
            s = lerpf(dry, x, en);
        }
    }

    float getDynamicReductionDb() const noexcept { return dynamicReductionDb; }

private:
    uint32_t controlCounter = 0;
    float dynamicReductionDb = 0.0f;
    std::array<TptSVF, 2> warmthShelf, lowMidBell, presenceBell, airShelf, tiltLow, tiltHigh, harmBell;
    std::array<TptSVF, 2> resDet1, resDet2, resCut1, resCut2;
    std::array<EnvelopeFollower, 2> resEnv1, resEnv2;
    SmoothedParam sTilt, sWarmth, sLowMid, sResCtrl, sPresence, sAir, sHarmBal, sEnable;
};

} // namespace anima::dsp
