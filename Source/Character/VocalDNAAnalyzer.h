// ==================== Source/Character/VocalDNAAnalyzer.h ====================
#pragma once

#include <algorithm>
#include <cmath>

namespace anima
{

// Real-time perceptual traits extracted from the incoming vocal signal.
struct VocalDNA
{
    float rmsLevel         = 0.0f;   // 0..1 smoothed linear RMS
    float rmsDb            = -60.0f; // -60..+6 dB
    float peakLevel        = 0.0f;   // 0..1 fast peak follower
    float crestFactor      = 1.0f;   // peak / rms (>= 1.0)

    // Normalized 5-band spectral energy ratios (sum ~= 1.0 when active)
    float lowEnergy        = 0.15f;  // < 240 Hz   (chest / rumble)
    float lowMidEnergy     = 0.25f;  // 240..650 Hz (mud / warmth)
    float midEnergy        = 0.30f;  // 650..2400 Hz (core vowel body)
    float presenceEnergy   = 0.20f;  // 2.4..6.5 kHz (presence / harshness)
    float airEnergy        = 0.10f;  // > 6.5 kHz  (sibilance / air)

    // High-level perceptual traits (0..1)
    float brightness       = 0.45f;  // Spectral tilt proxy
    float sibilance        = 0.0f;   // High-band energy + zero-crossing ratio
    float muddiness        = 0.0f;   // Excess low-mid buildup
    float harshness        = 0.0f;   // Excess 2.4..6.5 kHz energy
    float transientDensity = 0.0f;   // Consonant / attack punch
    float voiceActivity    = 0.0f;   // Smooth 0..1 VAD confidence
};

// Lock-free, allocation-free, pure C++20 real-time vocal feature analyzer.
class VocalDNAAnalyzer
{
public:
    void prepare(double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 8000.0) ? newSampleRate : 48000.0;

        // One-pole crossover coefficients for 5-band split
        cLow    = calcOnePoleCoeff(240.0);
        cLowMid = calcOnePoleCoeff(650.0);
        cMid    = calcOnePoleCoeff(2400.0);
        cPres   = calcOnePoleCoeff(6500.0);

        // Envelope time constants
        fastAtk = calcTimeCoeff(0.004);  // 4 ms
        fastRel = calcTimeCoeff(0.045);  // 45 ms
        slowEnv = calcTimeCoeff(0.140);  // 140 ms
        bandEnv = calcTimeCoeff(0.085);  // 85 ms
        vadAtk  = calcTimeCoeff(0.012);  // 12 ms
        vadRel  = calcTimeCoeff(0.180);  // 180 ms

        reset();
    }

    void reset() noexcept
    {
        lpLow = lpLowMid = lpMid = lpPres = 0.0f;
        envLow = envLowMid = envMid = envPres = envAir = 0.0f;
        rmsSq = 0.0f;
        fastPeak = 0.0f;
        slowRms = 0.0f;
        zcrSmooth = 0.0f;
        prevSample = 0.0f;
        vadSmooth = 0.0f;
        dna = VocalDNA{};
    }

    void analyzeSample(float sampleMono) noexcept
    {
        // Flush denormals
        const float x = (std::abs(sampleMono) < 1.0e-18f) ? 0.0f : sampleMono;
        const float absX = std::abs(x);

        // 1. Fast peak & smoothed RMS
        const float peakCoeff = (absX > fastPeak) ? fastAtk : fastRel;
        fastPeak += peakCoeff * (absX - fastPeak);

        rmsSq += slowEnv * (x * x - rmsSq);
        const float rms = std::sqrt(std::max(0.0f, rmsSq));
        slowRms += slowEnv * (rms - slowRms);

        // 2. Smooth Voice Activity Detection (-48 dB threshold)
        const float vadTarget = (rms > 0.004f) ? 1.0f : 0.0f;
        const float vadCoeff  = (vadTarget > vadSmooth) ? vadAtk : vadRel;
        vadSmooth += vadCoeff * (vadTarget - vadSmooth);

        // 3. Cascaded 1-pole crossover into 5 vocal bands
        lpLow    += cLow    * (x - lpLow);
        lpLowMid += cLowMid * (x - lpLowMid);
        lpMid    += cMid    * (x - lpMid);
        lpPres   += cPres   * (x - lpPres);

        const float bLow    = lpLow;
        const float bLowMid = lpLowMid - lpLow;
        const float bMid    = lpMid    - lpLowMid;
        const float bPres   = lpPres   - lpMid;
        const float bAir    = x        - lpPres;

        envLow    += bandEnv * (bLow    * bLow    - envLow);
        envLowMid += bandEnv * (bLowMid * bLowMid - envLowMid);
        envMid    += bandEnv * (bMid    * bMid    - envMid);
        envPres   += bandEnv * (bPres   * bPres   - envPres);
        envAir    += bandEnv * (bAir    * bAir    - envAir);

        // 4. Zero-crossing rate proxy for fricatives / sibilance
        const float crossed = ((x >= 0.0f && prevSample < 0.0f) || (x < 0.0f && prevSample >= 0.0f)) ? 1.0f : 0.0f;
        prevSample = x;
        zcrSmooth += bandEnv * (crossed - zcrSmooth);

        // 5. Update perceptual feature snapshot (decimated slightly via cheap math)
        const float totalBand = envLow + envLowMid + envMid + envPres + envAir + 1.0e-12f;
        const float rLow    = envLow    / totalBand;
        const float rLowMid = envLowMid / totalBand;
        const float rMid    = envMid    / totalBand;
        const float rPres   = envPres   / totalBand;
        const float rAir    = envAir    / totalBand;

        dna.rmsLevel      = std::clamp(rms, 0.0f, 4.0f);
        dna.rmsDb         = (rms > 1.0e-5f) ? std::clamp(20.0f * std::log10(rms), -60.0f, 6.0f) : -60.0f;
        dna.peakLevel     = std::clamp(fastPeak, 0.0f, 4.0f);
        dna.crestFactor   = std::clamp(fastPeak / (slowRms + 1.0e-4f), 1.0f, 12.0f);
        dna.voiceActivity = std::clamp(vadSmooth, 0.0f, 1.0f);

        // Blend toward neutral spectral ratios during silence so DSP does not drift on noise
        const float v = dna.voiceActivity;
        dna.lowEnergy      = lerp(0.15f, rLow,    v);
        dna.lowMidEnergy   = lerp(0.25f, rLowMid, v);
        dna.midEnergy      = lerp(0.30f, rMid,    v);
        dna.presenceEnergy = lerp(0.20f, rPres,   v);
        dna.airEnergy      = lerp(0.10f, rAir,    v);

        const float rawBright = std::clamp(0.15f * dna.midEnergy + 0.85f * dna.presenceEnergy + 1.60f * dna.airEnergy, 0.0f, 1.0f);
        dna.brightness = rawBright;

        // Sibilance: combination of >6.5 kHz ratio and elevated ZCR (normalized to 48 kHz)
        const float zcrNorm = std::clamp(zcrSmooth * static_cast<float>(sampleRate / 48000.0) * 3.2f, 0.0f, 1.0f);
        dna.sibilance = std::clamp(v * (dna.airEnergy * 2.2f + zcrNorm * 0.45f), 0.0f, 1.0f);

        // Muddiness: excess low-mid buildup relative to vocal core
        dna.muddiness = std::clamp(v * std::max(0.0f, (dna.lowMidEnergy - 0.24f) * 2.8f), 0.0f, 1.0f);

        // Harshness: concentrated 2.4..6.5 kHz spike
        dna.harshness = std::clamp(v * std::max(0.0f, (dna.presenceEnergy - 0.22f) * 3.0f), 0.0f, 1.0f);

        // Transient density from peak-to-RMS delta
        dna.transientDensity = std::clamp(v * (dna.crestFactor - 1.4f) * 0.22f, 0.0f, 1.0f);
    }

    void analyzeSample(float sampleL, float sampleR) noexcept
    {
        analyzeSample(0.5f * (sampleL + sampleR));
    }

    void analyzeBlock(const float* left, const float* right, int numSamples) noexcept
    {
        if (left == nullptr || numSamples <= 0)
            return;

        if (right != nullptr)
        {
            for (int i = 0; i < numSamples; ++i)
                analyzeSample(0.5f * (left[i] + right[i]));
        }
        else
        {
            for (int i = 0; i < numSamples; ++i)
                analyzeSample(left[i]);
        }
    }

    const VocalDNA& getDNA() const noexcept { return dna; }

private:
    float calcOnePoleCoeff(double cutoffHz) const noexcept
    {
        constexpr double twoPi = 6.28318530717958647692;
        const double clamped = std::clamp(cutoffHz, 10.0, sampleRate * 0.45);
        return static_cast<float>(1.0 - std::exp(-twoPi * clamped / sampleRate));
    }

    float calcTimeCoeff(double timeSeconds) const noexcept
    {
        const double safeTime = std::max(0.0005, timeSeconds);
        return static_cast<float>(1.0 - std::exp(-1.0 / (safeTime * sampleRate)));
    }

    static float lerp(float a, float b, float t) noexcept
    {
        return a + (b - a) * t;
    }

    double sampleRate = 48000.0;

    float cLow    = 0.03f;
    float cLowMid = 0.08f;
    float cMid    = 0.27f;
    float cPres   = 0.57f;

    float fastAtk = 0.01f;
    float fastRel = 0.001f;
    float slowEnv = 0.0002f;
    float bandEnv = 0.0003f;
    float vadAtk  = 0.002f;
    float vadRel  = 0.0001f;

    float lpLow    = 0.0f;
    float lpLowMid = 0.0f;
    float lpMid    = 0.0f;
    float lpPres   = 0.0f;

    float envLow    = 0.0f;
    float envLowMid = 0.0f;
    float envMid    = 0.0f;
    float envPres   = 0.0f;
    float envAir    = 0.0f;

    float rmsSq      = 0.0f;
    float fastPeak   = 0.0f;
    float slowRms    = 0.0f;
    float zcrSmooth  = 0.0f;
    float prevSample = 0.0f;
    float vadSmooth  = 0.0f;

    VocalDNA dna;
};

} // namespace anima
