#pragma once

#include "AnimaParameters.h"
#include "DSPUtils.h"
#include "../DSP/SaturationEngine.h"
#include "../DSP/VocalToneEngine.h"
#include "../DSP/FormantEngine.h"
#include "../DSP/DynamicsEngine.h"
#include "../DSP/WidthSpaceEngine.h"
#include "../DSP/TextureEngine.h"
#include "../DSP/CreativeFXEngine.h"
#include "../Character/CharacterEngine.h"
#include "../Character/VocalDNAAnalyzer.h"

#include <array>
#include <atomic>
#include <vector>

namespace anima
{

struct MeterSnapshot
{
    float inputPeakL = 0.0f;
    float inputPeakR = 0.0f;
    float outputPeakL = 0.0f;
    float outputPeakR = 0.0f;
    float gainReductionDb = 0.0f;
    float dynamicResCutDb = 0.0f;
    float saturationActivity = 0.0f;
    float effectiveMorphX = 0.25f;
    float effectiveMorphY = 0.20f;
};

class AnimaDSPEngine
{
public:
    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset() noexcept;

    // Zero-allocation, lock-free, strictly 0-sample-latency native audio callback
    void processBlock(float* const* channels,
                      int numChannels,
                      int numSamples,
                      const ParameterSnapshot& params) noexcept;

    // Split processing entry points used by PluginProcessor when 2x/4x HQ oversampling is enabled
    void processPreNonlinear(float* const* channels,
                             int numChannels,
                             int numSamples,
                             const ParameterSnapshot& userParams,
                             ParameterSnapshot& outResolved,
                             float* dryL,
                             float* dryR) noexcept;

    void processNonlinearOnly(float* const* channels,
                              int numChannels,
                              int numSamples,
                              const ParameterSnapshot& resolvedParams) noexcept;

    void processPostNonlinear(float* const* channels,
                              int numChannels,
                              int numSamples,
                              const ParameterSnapshot& resolvedParams,
                              const float* dryL,
                              const float* dryR) noexcept;

    // Native DSP core latency is strictly 0 samples
    static constexpr int getNativeLatencySamples() noexcept { return 0; }

    CharacterEngine& getCharacterEngine() noexcept { return characterEngine; }
    const CharacterEngine& getCharacterEngine() const noexcept { return characterEngine; }

    VocalDNAAnalyzer& getVocalDNA() noexcept { return vocalDNA; }
    const VocalDNAAnalyzer& getVocalDNA() const noexcept { return vocalDNA; }

    MeterSnapshot getMeters() const noexcept
    {
        MeterSnapshot m;
        m.inputPeakL         = mInL.load(std::memory_order_relaxed);
        m.inputPeakR         = mInR.load(std::memory_order_relaxed);
        m.outputPeakL        = mOutL.load(std::memory_order_relaxed);
        m.outputPeakR        = mOutR.load(std::memory_order_relaxed);
        m.gainReductionDb    = mGrDb.load(std::memory_order_relaxed);
        m.dynamicResCutDb    = mResDb.load(std::memory_order_relaxed);
        m.saturationActivity = mSatAct.load(std::memory_order_relaxed);
        m.effectiveMorphX    = mMorphX.load(std::memory_order_relaxed);
        m.effectiveMorphY    = mMorphY.load(std::memory_order_relaxed);
        return m;
    }

private:
    void applyResolvedSettings(const ParameterSnapshot& p) noexcept;

    double currentSampleRate = 48000.0;
    int preparedMaxBlock = 512;

    CharacterEngine characterEngine;
    VocalDNAAnalyzer vocalDNA;

    // Native (1x) and rate-matched oversampled (2x / 4x) saturation instances
    dsp::SaturationEngine saturation;
    dsp::SaturationEngine saturation2x;
    dsp::SaturationEngine saturation4x;

    dsp::VocalToneEngine tone;
    dsp::FormantEngine formant;
    dsp::DynamicsEngine dynamics;
    dsp::WidthSpaceEngine widthSpace;
    dsp::TextureEngine texture;
    dsp::CreativeFXEngine creativeFX;

    dsp::SmoothedParam sInGain, sOutGain, sGlobalMix, sActive;
    std::array<dsp::DCBlocker, 2> finalDC;

    // Lock-free UI meter atomics
    std::atomic<float> mInL { 0.0f }, mInR { 0.0f };
    std::atomic<float> mOutL { 0.0f }, mOutR { 0.0f };
    std::atomic<float> mGrDb { 0.0f }, mResDb { 0.0f }, mSatAct { 0.0f };
    std::atomic<float> mMorphX { 0.25f }, mMorphY { 0.20f };
};

} // namespace anima
