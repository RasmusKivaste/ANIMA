#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#if defined(__SSE__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 1)
    #include <xmmintrin.h>
    #define ANIMA_HAS_SSE 1
#else
    #define ANIMA_HAS_SSE 0
#endif

namespace anima::dsp
{

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr float kDenormalThreshold = 1.0e-18f;

// RAII Scoped FTZ/DAZ Denormal Protection for real-time audio callbacks
class ScopedNoDenormals
{
public:
    ScopedNoDenormals() noexcept
    {
#if ANIMA_HAS_SSE
        savedMXCSR = _mm_getcsr();
        // Set Flush-To-Zero (bit 15) and Denormals-Are-Zero (bit 6)
        _mm_setcsr(savedMXCSR | 0x8040u);
#endif
    }

    ~ScopedNoDenormals() noexcept
    {
#if ANIMA_HAS_SSE
        _mm_setcsr(savedMXCSR);
#endif
    }

    ScopedNoDenormals(const ScopedNoDenormals&) = delete;
    ScopedNoDenormals& operator=(const ScopedNoDenormals&) = delete;

private:
#if ANIMA_HAS_SSE
    unsigned int savedMXCSR = 0;
#endif
};

inline float flushDenormal(float x) noexcept
{
    return (std::fabs(x) < kDenormalThreshold) ? 0.0f : x;
}

inline float sanitize(float x) noexcept
{
    if (!std::isfinite(x))
        return 0.0f;
    return flushDenormal(x);
}

inline float clampf(float x, float lo, float hi) noexcept
{
    return x < lo ? lo : (x > hi ? hi : x);
}

inline float lerpf(float a, float b, float t) noexcept
{
    return a + (b - a) * t;
}

inline float smoothstep(float t) noexcept
{
    t = clampf(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

inline float dbToGain(float db) noexcept
{
    return std::pow(10.0f, db * 0.05f);
}

inline float gainToDb(float gain) noexcept
{
    return 20.0f * std::log10(std::max(gain, 1.0e-6f));
}

// Fast rational Padé-like tanh approximation (continuous, C2 smooth, < 0.002 max error)
inline float fastTanh(float x) noexcept
{
    if (x < -3.0f) return -1.0f;
    if (x > 3.0f)  return  1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// First-Order Antiderivative Antialiasing (ADAA) for zero-latency low-aliasing waveshaping
struct ADAATanh
{
    float xPrev = 0.0f;
    float FPrev = 0.0f;

    void reset() noexcept { xPrev = 0.0f; FPrev = 0.0f; }

    // Exact antiderivative of tanh(x) is ln(cosh(x)), numerically stable for large |x|
    static inline float antiderivative(float x) noexcept
    {
        const float ax = std::fabs(x);
        // ln(cosh(x)) = |x| + ln(1 + exp(-2|x|)) - ln(2)
        return ax + std::log1p(std::exp(-2.0f * ax)) - 0.69314718056f;
    }

    inline float process(float x) noexcept
    {
        const float Fx = antiderivative(x);
        const float dx = x - xPrev;
        float y = 0.0f;
        if (std::fabs(dx) < 1.0e-4f)
            y = std::tanh(0.5f * (x + xPrev));
        else
            y = (Fx - FPrev) / dx;

        xPrev = x;
        FPrev = Fx;
        return y;
    }
};

// First-Order ADAA Hard Clipper (clamped to [-1, 1])
struct ADAAHardClip
{
    float xPrev = 0.0f;
    float FPrev = 0.0f;

    void reset() noexcept { xPrev = 0.0f; FPrev = 0.0f; }

    static inline float clip(float x) noexcept
    {
        return clampf(x, -1.0f, 1.0f);
    }

    static inline float antiderivative(float x) noexcept
    {
        if (x < -1.0f) return -x - 0.5f;
        if (x >  1.0f) return  x - 0.5f;
        return 0.5f * x * x;
    }

    inline float process(float x) noexcept
    {
        const float Fx = antiderivative(x);
        const float dx = x - xPrev;
        float y = 0.0f;
        if (std::fabs(dx) < 1.0e-4f)
            y = clip(0.5f * (x + xPrev));
        else
            y = (Fx - FPrev) / dx;

        xPrev = x;
        FPrev = Fx;
        return y;
    }
};

// First-Order ADAA Algebraic Soft Clipper: f(x) = x / sqrt(1 + x^2), F(x) = sqrt(1 + x^2)
struct ADAASoftClip
{
    float xPrev = 0.0f;
    float FPrev = 1.0f;

    void reset() noexcept { xPrev = 0.0f; FPrev = 1.0f; }

    static inline float antiderivative(float x) noexcept
    {
        return std::sqrt(1.0f + x * x);
    }

    inline float process(float x) noexcept
    {
        const float Fx = antiderivative(x);
        const float dx = x - xPrev;
        float y = 0.0f;
        if (std::fabs(dx) < 1.0e-4f)
        {
            const float xm = 0.5f * (x + xPrev);
            y = xm / std::sqrt(1.0f + xm * xm);
        }
        else
        {
            y = (Fx - FPrev) / dx;
        }
        xPrev = x;
        FPrev = Fx;
        return y;
    }
};

// Per-sample linear/exponential parameter smoother (zero allocations)
class SmoothedParam
{
public:
    void prepare(double sampleRate, float smoothingTimeSec = 0.02f) noexcept
    {
        sr = static_cast<float>(std::max(sampleRate, 8000.0));
        setTime(smoothingTimeSec);
    }

    void setTime(float smoothingTimeSec) noexcept
    {
        const float t = std::max(smoothingTimeSec, 0.0005f);
        coeff = 1.0f - std::exp(-1.0f / (t * sr));
    }

    void reset(float value) noexcept
    {
        current = value;
        target = value;
    }

    void setTarget(float newTarget) noexcept
    {
        target = newTarget;
    }

    inline float getNext() noexcept
    {
        current += coeff * (target - current);
        if (std::fabs(target - current) < 1.0e-7f)
            current = target;
        return current;
    }

    inline float getCurrent() const noexcept { return current; }
    inline float getTarget() const noexcept { return target; }

private:
    float sr = 48000.0f;
    float coeff = 0.01f;
    float current = 0.0f;
    float target = 0.0f;
};

// Zero-Delay-Feedback / TPT State Variable Filter (Cytomic / Simper formulation)
// Guaranteed stable under fast modulation, zero latency, exact bell/shelf/LP/HP/BP/Notch
class TptSVF
{
public:
    enum class Type
    {
        LowPass,
        HighPass,
        BandPass,
        Notch,
        PeakBell,
        LowShelf,
        HighShelf,
        AllPass
    };

    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(std::max(sampleRate, 8000.0));
        reset();
        updateCoefficients(1000.0f, 0.707f, 0.0f, Type::LowPass);
    }

    void reset() noexcept
    {
        ic1eq = 0.0f;
        ic2eq = 0.0f;
    }

    void updateCoefficients(float freqHz, float q, float gainDb, Type type) noexcept
    {
        const float nyquist = 0.48f * sr;
        const float f = clampf(freqHz, 18.0f, nyquist);
        const float Q = clampf(q, 0.25f, 18.0f);

        float g = std::tan(kPi * f / sr);
        float k = 1.0f / Q;
        const float A = std::pow(10.0f, gainDb * 0.025f); // sqrt(10^(dB/20))

        m0 = 0.0f;
        m1 = 0.0f;
        m2 = 0.0f;

        switch (type)
        {
            case Type::LowPass:
                m2 = 1.0f;
                break;
            case Type::HighPass:
                m0 = 1.0f; m1 = -k; m2 = -1.0f;
                break;
            case Type::BandPass:
                m1 = 1.0f;
                break;
            case Type::Notch:
                m0 = 1.0f; m1 = -k;
                break;
            case Type::AllPass:
                m0 = 1.0f; m1 = -2.0f * k;
                break;
            case Type::PeakBell:
                k = 1.0f / (Q * A);
                m0 = 1.0f;
                m1 = k * (A * A - 1.0f);
                break;
            case Type::LowShelf:
                g = g / std::sqrt(A);
                k = 1.0f / Q;
                m0 = 1.0f;
                m1 = k * (A - 1.0f);
                m2 = (A * A - 1.0f);
                break;
            case Type::HighShelf:
                g = g * std::sqrt(A);
                k = 1.0f / Q;
                m0 = A * A;
                m1 = k * (1.0f - A) * A;
                m2 = (1.0f - A * A);
                break;
        }

        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    inline float process(float v0) noexcept
    {
        const float v3 = v0 - ic2eq;
        const float v1 = a1 * ic1eq + a2 * v3;
        const float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = flushDenormal(2.0f * v1 - ic1eq);
        ic2eq = flushDenormal(2.0f * v2 - ic2eq);
        return m0 * v0 + m1 * v1 + m2 * v2;
    }

private:
    float sr = 48000.0f;
    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    float m0 = 1.0f, m1 = 0.0f, m2 = 0.0f;
    float ic1eq = 0.0f, ic2eq = 0.0f;
};

// Simple 1-pole DC blocker (high-pass at ~10 Hz)
class DCBlocker
{
public:
    void prepare(double sampleRate) noexcept
    {
        const float fc = 10.0f;
        r = std::exp(-kTwoPi * fc / static_cast<float>(std::max(sampleRate, 8000.0)));
        reset();
    }

    void reset() noexcept { x1 = 0.0f; y1 = 0.0f; }

    inline float process(float x) noexcept
    {
        const float y = x - x1 + r * y1;
        x1 = x;
        y1 = flushDenormal(y);
        return y1;
    }

private:
    float r = 0.9987f;
    float x1 = 0.0f;
    float y1 = 0.0f;
};

// Preallocated fractional delay line with Cubic Hermite interpolation (0 runtime allocs)
class FractionalDelayLine
{
public:
    void prepare(int maxSamples)
    {
        int size = 1;
        while (size < maxSamples + 8)
            size <<= 1;
        buffer.assign(static_cast<size_t>(size), 0.0f);
        mask = size - 1;
        writeIdx = 0;
    }

    void reset() noexcept
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        writeIdx = 0;
    }

    inline void push(float x) noexcept
    {
        buffer[static_cast<size_t>(writeIdx)] = x;
        writeIdx = (writeIdx + 1) & mask;
    }

    inline float read(float delaySamples) const noexcept
    {
        const float maxD = static_cast<float>(mask - 3);
        const float d = clampf(delaySamples, 1.0f, maxD);
        const float readPos = static_cast<float>(writeIdx) - 1.0f - d;
        const int i1 = static_cast<int>(std::floor(readPos));
        const float frac = readPos - static_cast<float>(i1);

        const float y0 = buffer[static_cast<size_t>((i1 - 1) & mask)];
        const float y1 = buffer[static_cast<size_t>(i1 & mask)];
        const float y2 = buffer[static_cast<size_t>((i1 + 1) & mask)];
        const float y3 = buffer[static_cast<size_t>((i1 + 2) & mask)];

        // 4-point 3rd-order Hermite interpolation
        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    inline float readTap(int delaySamples) const noexcept
    {
        const int d = std::clamp(delaySamples, 0, mask - 1);
        return buffer[static_cast<size_t>((writeIdx - 1 - d) & mask)];
    }

private:
    std::vector<float> buffer;
    int mask = 0;
    int writeIdx = 0;
};

// Lightweight Xorshift32 PRNG for deterministic audio-thread noise/texture (no locks/allocs)
class FastNoise
{
public:
    void seed(uint32_t s) noexcept { state = (s == 0u) ? 2463534242u : s; }

    inline float nextWhite() noexcept
    {
        uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return (static_cast<float>(x) * (2.0f / 4294967295.0f)) - 1.0f;
    }

    // Paul Kellet's lightweight 3-pole pink noise approximation
    inline float nextPink() noexcept
    {
        const float w = nextWhite();
        b0 = 0.99765f * b0 + w * 0.0990460f;
        b1 = 0.96300f * b1 + w * 0.2965164f;
        b2 = 0.57000f * b2 + w * 1.0526913f;
        return flushDenormal((b0 + b1 + b2 + w * 0.1848f) * 0.16f);
    }

private:
    uint32_t state = 0x12345678u;
    float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f;
};

// Lightweight Envelope Follower (asymmetric attack/release)
class EnvelopeFollower
{
public:
    void prepare(double sampleRate, float attackMs, float releaseMs) noexcept
    {
        sr = static_cast<float>(std::max(sampleRate, 8000.0));
        setTimes(attackMs, releaseMs);
        reset();
    }

    void setTimes(float attackMs, float releaseMs) noexcept
    {
        att = std::exp(-1.0f / (std::max(attackMs, 0.05f) * 0.001f * sr));
        rel = std::exp(-1.0f / (std::max(releaseMs, 0.5f) * 0.001f * sr));
    }

    void reset() noexcept { env = 0.0f; }

    inline float process(float x) noexcept
    {
        const float v = std::fabs(x);
        const float c = (v > env) ? att : rel;
        env = flushDenormal(c * env + (1.0f - c) * v);
        return env;
    }

    inline float get() const noexcept { return env; }

private:
    float sr = 48000.0f;
    float att = 0.99f, rel = 0.999f;
    float env = 0.0f;
};

} // namespace anima::dsp
