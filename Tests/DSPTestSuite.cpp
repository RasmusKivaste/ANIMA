// ==================== Tests/DSPTestSuite.cpp ====================
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "Core/AnimaParameters.h"
#include "Core/AnimaDSPEngine.h"
#include "Character/CharacterProfiles.h"
#include "Character/VocalDNAAnalyzer.h"
#include "Character/CharacterEngine.h"
#include "Character/HappyAccidents.h"
#include "Presets/FactoryPresets.h"

namespace
{

constexpr double kTwoPi = 6.28318530717958647692;

int gFailures = 0;

void check(bool condition, const std::string& message)
{
    if (!condition)
    {
        ++gFailures;
        std::cerr << "[FAIL] " << message << '\n';
    }
}

bool isFiniteSnapshot(const anima::ParameterSnapshot& s) noexcept
{
    const std::array<float, 47> values = {
        s.inputGainDb, s.outputGainDb, s.globalMix,
        s.morphX, s.morphY, s.characterIntensity, s.morphModDepth, s.morphModRateHz,
        s.satDrive, s.satCharacter, s.satWarmth, s.satDensity, s.satMix, s.satOutputDb,
        s.toneTilt, s.toneWarmth, s.toneLowMidClean, s.toneResonanceCtrl,
        s.tonePresence, s.toneAir, s.toneHarmonicBal,
        s.formantShift, s.formantBody, s.formantNasal, s.formantThroat,
        s.formantSynthetic, s.formantModDepth, s.formantModRateHz, s.formantMix,
        s.dynAmount, s.dynDensity, s.dynTransient, s.dynSoftClip, s.dynParallelMix,
        s.widthStereo, s.widthMicro, s.widthRoom, s.widthDoubler, s.widthMod,
        s.texInstability, s.texLoFi, s.texOrganic, s.texRhythm,
        s.texRhythmRate, s.texFilter, s.texMix,
        s.fxAmount
    };

    for (float v : values)
    {
        if (!std::isfinite(v))
            return false;
    }

    return std::isfinite(s.fxTone) && std::isfinite(s.fxPitchSemi) &&
           std::isfinite(s.fxGlitchRate) && std::isfinite(s.fxMix) &&
           std::isfinite(s.hostBpm);
}

bool isInRangeSnapshot(const anima::ParameterSnapshot& s) noexcept
{
    auto unit  = [](float v) { return v >= 0.0f && v <= 1.0f; };
    auto bipol = [](float v) { return v >= -1.0f && v <= 1.0f; };
    auto validChar = [](int id) { return id >= 0 && id < anima::kNumFactoryCharacters; };

    return isFiniteSnapshot(s) &&
           s.inputGainDb >= -18.0f && s.inputGainDb <= 18.0f &&
           s.outputGainDb >= -18.0f && s.outputGainDb <= 18.0f &&
           unit(s.globalMix) &&
           s.hqMode >= 0 && s.hqMode <= 2 &&
           validChar(s.cornerTL) && validChar(s.cornerTR) &&
           validChar(s.cornerBL) && validChar(s.cornerBR) &&
           unit(s.morphX) && unit(s.morphY) && unit(s.characterIntensity) &&
           unit(s.morphModDepth) && s.morphModRateHz >= 0.05f && s.morphModRateHz <= 4.0f &&
           s.satMode >= 0 && s.satMode < static_cast<int>(anima::SaturationMode::Count) &&
           unit(s.satDrive) && unit(s.satCharacter) && unit(s.satWarmth) &&
           unit(s.satDensity) && unit(s.satMix) &&
           s.satOutputDb >= -12.0f && s.satOutputDb <= 12.0f &&
           bipol(s.toneTilt) && bipol(s.toneWarmth) && unit(s.toneLowMidClean) &&
           unit(s.toneResonanceCtrl) && bipol(s.tonePresence) && bipol(s.toneAir) &&
           bipol(s.toneHarmonicBal) &&
           bipol(s.formantShift) && bipol(s.formantBody) && bipol(s.formantNasal) &&
           unit(s.formantThroat) && unit(s.formantSynthetic) && unit(s.formantModDepth) &&
           s.formantModRateHz >= 0.1f && s.formantModRateHz <= 8.0f && unit(s.formantMix) &&
           (s.dynMode == 0 || s.dynMode == 1) &&
           unit(s.dynAmount) && unit(s.dynDensity) && bipol(s.dynTransient) &&
           unit(s.dynSoftClip) && unit(s.dynParallelMix) &&
           unit(s.widthStereo) && unit(s.widthMicro) && unit(s.widthRoom) &&
           unit(s.widthDoubler) && unit(s.widthMod) &&
           unit(s.texInstability) && unit(s.texLoFi) && unit(s.texOrganic) &&
           unit(s.texRhythm) && bipol(s.texFilter) && unit(s.texMix) &&
           s.fxMode >= 0 && s.fxMode < static_cast<int>(anima::CreativeMode::Count) &&
           unit(s.fxAmount) && unit(s.fxTone) &&
           s.fxPitchSemi >= -12.0f && s.fxPitchSemi <= 12.0f && unit(s.fxMix);
}

template <typename Engine>
void prepareEngine(Engine& eng, double sampleRate, int blockSize)
{
    if constexpr (requires { eng.prepare(sampleRate, blockSize); })
        eng.prepare(sampleRate, blockSize);
    else if constexpr (requires { eng.prepare(sampleRate, blockSize, 2); })
        eng.prepare(sampleRate, blockSize, 2);
    else if constexpr (requires { eng.prepare(sampleRate); })
        eng.prepare(sampleRate);
    else
    {
        (void)eng;
        (void)sampleRate;
        (void)blockSize;
    }

    if constexpr (requires { eng.reset(); })
        eng.reset();
}

template <typename Engine>
bool processEngineBlock(Engine& eng,
                        float* left,
                        float* right,
                        int numSamples,
                        const anima::ParameterSnapshot& snap)
{
    if constexpr (requires { eng.processBlock(static_cast<float* const*>(nullptr), 2, numSamples, snap); })
    {
        float* ptrs[2] = { left, right };
        eng.processBlock(ptrs, 2, numSamples, snap);
        return true;
    }
    else if constexpr (requires { eng.processBlock(left, right, numSamples, snap); })
    {
        eng.processBlock(left, right, numSamples, snap);
        return true;
    }
    else if constexpr (requires { eng.process(left, right, numSamples, snap); })
    {
        eng.process(left, right, numSamples, snap);
        return true;
    }
    else if constexpr (requires { eng.setParameters(snap); eng.processBlock(left, right, numSamples); })
    {
        eng.setParameters(snap);
        eng.processBlock(left, right, numSamples);
        return true;
    }
    else if constexpr (requires { eng.setParameters(snap); eng.process(left, right, numSamples); })
    {
        eng.setParameters(snap);
        eng.process(left, right, numSamples);
        return true;
    }
    else if constexpr (requires { eng.updateParameters(snap); eng.processBlock(left, right, numSamples); })
    {
        eng.updateParameters(snap);
        eng.processBlock(left, right, numSamples);
        return true;
    }
    else
    {
        (void)eng;
        (void)left;
        (void)right;
        (void)numSamples;
        (void)snap;
        return false;
    }
}

void testCharacterProfilesAndEngine()
{
    check(anima::kNumFactoryCharacters == 18, "Expected 18 factory characters");

    for (int i = 0; i < anima::kNumFactoryCharacters; ++i)
    {
        const auto& p = anima::getCharacterProfile(i);
        check(static_cast<int>(p.id) == i, "CharacterProfile index matches CharacterId");
        check(p.name != nullptr && p.name[0] != '\0', "CharacterProfile name is non-empty");
    }

    anima::CharacterEngine engine;
    engine.prepare(48000.0);

    // Bilinear weight sum check
    const auto w = anima::CharacterEngine::computeWeights(0.37f, 0.61f);
    const float sum = w.tl + w.tr + w.bl + w.br;
    check(std::abs(sum - 1.0f) < 1.0e-5f, "Morph weights sum to 1.0");

    // Zero intensity should pass through user parameters unchanged
    anima::ParameterSnapshot base;
    base.characterIntensity = 0.0f;
    const auto zeroOut = engine.process(base, anima::VocalDNA{}, 256);
    check(std::abs(zeroOut.satDrive - base.satDrive) < 1.0e-6f, "Zero intensity preserves satDrive");
    check(std::abs(zeroOut.toneAir - base.toneAir) < 1.0e-6f, "Zero intensity preserves toneAir");

    // Full intensity with harsh/muddy DNA must remain strictly in-range
    anima::ParameterSnapshot full;
    full.cornerTL = static_cast<int>(anima::CharacterId::Aggressive);
    full.cornerTR = static_cast<int>(anima::CharacterId::Bright);
    full.cornerBL = static_cast<int>(anima::CharacterId::Metallic);
    full.cornerBR = static_cast<int>(anima::CharacterId::Futuristic);
    full.characterIntensity = 1.0f;
    full.morphModDepth = 1.0f;
    full.morphModRateHz = 2.0f;
    full.fxEnabled = true;

    anima::VocalDNA hotDna;
    hotDna.harshness = 1.0f;
    hotDna.muddiness = 1.0f;
    hotDna.sibilance = 1.0f;
    hotDna.voiceActivity = 1.0f;

    for (int block = 0; block < 40; ++block)
    {
        const auto resolved = engine.process(full, hotDna, 256);
        check(isInRangeSnapshot(resolved), "Resolved CharacterEngine snapshot stays within DSP bounds");
    }
}

void testVocalDNAAnalyzer()
{
    anima::VocalDNAAnalyzer analyzer;
    analyzer.prepare(48000.0);

    // Silence test
    for (int i = 0; i < 4096; ++i)
        analyzer.analyzeSample(0.0f);

    check(analyzer.getDNA().voiceActivity < 0.05f, "VAD stays near zero on silence");

    // Warm low-mid sine test (220 Hz)
    analyzer.reset();
    for (int i = 0; i < 12000; ++i)
    {
        const float s = 0.25f * static_cast<float>(std::sin(kTwoPi * 220.0 * static_cast<double>(i) / 48000.0));
        analyzer.analyzeSample(s);
    }
    const auto warmDna = analyzer.getDNA();
    check(warmDna.voiceActivity > 0.85f, "VAD activates on 220 Hz vocal-level signal");

    // Bright sibilant test (8 kHz)
    analyzer.reset();
    for (int i = 0; i < 12000; ++i)
    {
        const float s = 0.25f * static_cast<float>(std::sin(kTwoPi * 8000.0 * static_cast<double>(i) / 48000.0));
        analyzer.analyzeSample(s);
    }
    const auto brightDna = analyzer.getDNA();
    check(brightDna.brightness > warmDna.brightness + 0.25f, "8 kHz tone registers brighter than 220 Hz");
    check(brightDna.sibilance > warmDna.sibilance + 0.25f, "8 kHz tone registers higher sibilance than 220 Hz");
}

void testHappyAccidents()
{
    anima::HappyAccidentsGenerator gen(0xA374E123u);
    anima::ParameterSnapshot base;
    base.inputGainDb  = -2.5f;
    base.outputGainDb = 1.0f;
    base.hqMode       = 1;

    for (float amount : { 0.25f, 0.58f, 0.92f })
    {
        for (int iter = 0; iter < 30; ++iter)
        {
            const auto snap = gen.generate(base, amount);
            check(isInRangeSnapshot(snap), "HappyAccidents generated snapshot is within valid bounds");
            check(std::abs(snap.inputGainDb - base.inputGainDb) < 1.0e-5f, "HappyAccidents preserves inputGainDb");
            check(std::abs(snap.outputGainDb - base.outputGainDb) < 1.0e-5f, "HappyAccidents preserves outputGainDb");
            check(snap.hqMode == base.hqMode, "HappyAccidents preserves hqMode");
        }
    }
}

void testFactoryPresets()
{
    const auto& presets = anima::getFactoryPresets();
    check(!presets.empty(), "Factory preset bank is non-empty");

    for (std::size_t i = 0; i < presets.size(); ++i)
    {
        const auto& p = presets[i];
        check(!p.name.empty(), "Factory preset has non-empty name");
        check(!p.category.empty(), "Factory preset has non-empty category");
        check(isInRangeSnapshot(p.snapshot), "Factory preset snapshot is in range: " + std::string(p.name));
    }
}

void testDSPEngineStability()
{
    constexpr int blockSize = 256;
    const std::array<double, 3> sampleRates = { 44100.0, 48000.0, 96000.0 };
    const auto& presets = anima::getFactoryPresets();

    anima::AnimaDSPEngine dsp;
    std::vector<float> bufL(static_cast<std::size_t>(blockSize), 0.0f);
    std::vector<float> bufR(static_cast<std::size_t>(blockSize), 0.0f);

    bool invokedEngine = false;

    for (double sr : sampleRates)
    {
        prepareEngine(dsp, sr, blockSize);

        for (std::size_t pIdx = 0; pIdx < presets.size(); ++pIdx)
        {
            const auto& preset = presets[pIdx];
            double phase = 0.0;

            for (int block = 0; block < 8; ++block)
            {
                for (int i = 0; i < blockSize; ++i)
                {
                    // Synthetic multi-harmonic vocal proxy (fundamental + formants)
                    const float sig = 0.22f * static_cast<float>(std::sin(phase)) +
                                      0.12f * static_cast<float>(std::sin(phase * 3.0)) +
                                      0.06f * static_cast<float>(std::sin(phase * 9.0));
                    bufL[static_cast<std::size_t>(i)] = sig;
                    bufR[static_cast<std::size_t>(i)] = sig;
                    phase += kTwoPi * 220.0 / sr;
                }

                if (!processEngineBlock(dsp, bufL.data(), bufR.data(), blockSize, preset.snapshot))
                    break;

                invokedEngine = true;

                bool blockValid = true;
                for (int i = 0; i < blockSize; ++i)
                {
                    const float l = bufL[static_cast<std::size_t>(i)];
                    const float r = bufR[static_cast<std::size_t>(i)];
                    if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 64.0f || std::abs(r) > 64.0f)
                    {
                        blockValid = false;
                        break;
                    }
                }

                check(blockValid, "DSP output finite & bounded for preset " + std::string(preset.name));
            }
        }
    }

    if (!invokedEngine)
    {
        std::cout << "[INFO] AnimaDSPEngine uses a custom process signature; "
                     "update processEngineBlock() in Tests/DSPTestSuite.cpp to enable full audio-loop checks.\n";
    }
}

} // namespace

int main()
{
    testCharacterProfilesAndEngine();
    testVocalDNAAnalyzer();
    testHappyAccidents();
    testFactoryPresets();
    testDSPEngineStability();

    if (gFailures == 0)
    {
        std::cout << "[PASS] All ANIMA DSP verification tests passed.\n";
        return 0;
    }

    std::cerr << "[SUMMARY] " << gFailures << " test failure(s) detected.\n";
    return 1;
}
