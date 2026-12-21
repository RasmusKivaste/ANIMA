// ==================== Source/Character/HappyAccidents.h ====================
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include "../Core/AnimaParameters.h"
#include "CharacterProfiles.h"

namespace anima
{

// Constrained musical randomization engine ("Happy Accidents").
// Produces usable, gain-staged vocal character discoveries without blowing out
// levels, destroying intelligibility, or generating chaotic unmusical states.
class HappyAccidentsGenerator
{
public:
    HappyAccidentsGenerator()
        : rng(std::random_device{}())
    {
    }

    explicit HappyAccidentsGenerator(std::uint32_t seed)
        : rng(seed)
    {
    }

    void setSeed(std::uint32_t seed) noexcept
    {
        rng.seed(seed);
    }

    // Primary entry point used by PluginEditor ("Subtle", "Happy Accident", "Wild").
    // amount in [0.0, 1.0]:
    //   ~0.25 = subtle vocal polish variation around current state
    //   ~0.58 = balanced character discovery
    //   ~0.92 = bold experimental vocal transformation
    ParameterSnapshot generate(const ParameterSnapshot& current, float amount = 0.58f)
    {
        const float amt = std::clamp(amount, 0.05f, 1.0f);
        ParameterSnapshot out = current;

        // Preserve global safety & routing settings
        out.bypass       = false;
        out.inputGainDb  = current.inputGainDb;
        out.outputGainDb = current.outputGainDb;
        out.globalMix    = current.globalMix;
        out.hqMode       = current.hqMode;
        out.hostBpm      = current.hostBpm;
        out.hostPlaying  = current.hostPlaying;

        // 1. Pick a coherent 4-corner palette when amount is medium/wild
        if (amt >= 0.45f)
        {
            const auto& palette = kCuratedPalettes[randIndex(kCuratedPalettes.size())];
            lastArchetypeName = palette.name;

            if (amt >= 0.78f)
            {
                // Replace all 4 corners with a cohesive curated palette
                out.cornerTL = static_cast<int>(palette.corners[0]);
                out.cornerTR = static_cast<int>(palette.corners[1]);
                out.cornerBL = static_cast<int>(palette.corners[2]);
                out.cornerBR = static_cast<int>(palette.corners[3]);
            }
            else
            {
                // Swap 1 or 2 corners into the palette for fresh morph trajectories
                const int slotA = randInt(0, 3);
                const int slotB = (slotA + randInt(1, 3)) % 4;
                setCorner(out, slotA, static_cast<int>(palette.corners[static_cast<std::size_t>(slotA)]));
                if (randUnit() < 0.65f)
                    setCorner(out, slotB, static_cast<int>(palette.corners[static_cast<std::size_t>(slotB)]));
            }
        }
        else
        {
            lastArchetypeName = "Subtle Variation";
        }

        // 2. Morph position, intensity & optional subtle orbit modulation
        out.morphX             = nudge(out.morphX,             0.05f, 0.95f, amt * 0.80f);
        out.morphY             = nudge(out.morphY,             0.05f, 0.95f, amt * 0.80f);
        out.characterIntensity = nudge(out.characterIntensity, 0.30f, 0.92f, amt * 0.40f);

        if (amt > 0.50f && randUnit() < (amt * 0.55f))
        {
            out.morphModDepth  = randRange(0.08f, 0.25f + 0.40f * amt);
            out.morphModRateHz = randRange(0.10f, 0.85f + 1.15f * amt);
        }
        else if (amt < 0.40f)
        {
            out.morphModDepth = nudge(out.morphModDepth, 0.0f, 0.35f, amt * 0.25f);
        }

        // Determine dominant corner profile to anchor musical mode choices
        const auto weights = computeBilinearWeights(out.morphX, out.morphY);
        const auto& dominant = getCharacterProfile(dominantCorner(out, weights));

        // 3. Module A: Saturation (safe energy ceiling)
        out.satEnabled = true;
        if (amt >= 0.50f && randUnit() < (0.45f + 0.35f * amt))
            out.satMode = static_cast<int>(dominant.preferredSatMode);

        out.satDrive     = nudge(out.satDrive,     0.08f, 0.35f + 0.45f * amt, amt * 0.45f);
        out.satCharacter = nudge(out.satCharacter, 0.10f, 0.88f,               amt * 0.45f);
        out.satWarmth    = nudge(out.satWarmth,    0.10f, 0.88f,               amt * 0.45f);
        out.satDensity   = nudge(out.satDensity,   0.08f, 0.75f,               amt * 0.40f);
        out.satMix       = nudge(out.satMix,       0.25f, 0.82f,               amt * 0.35f);
        // Gentle inverse gain compensation so louder drive doesn't blast the output
        out.satOutputDb  = std::clamp(-out.satDrive * 2.4f, -3.0f, 1.0f);

        // 4. Module B: Vocal Tone (spectral balance guardrail)
        out.toneEnabled       = true;
        out.toneTilt          = nudge(out.toneTilt,          -0.55f * amt - 0.15f, 0.55f * amt + 0.15f, amt * 0.48f);
        out.toneWarmth        = nudge(out.toneWarmth,        -0.40f, 0.55f, amt * 0.42f);
        out.toneLowMidClean   = nudge(out.toneLowMidClean,    0.10f, 0.70f, amt * 0.38f);
        out.toneResonanceCtrl = nudge(out.toneResonanceCtrl,  0.18f, 0.72f, amt * 0.32f);
        out.tonePresence      = nudge(out.tonePresence,      -0.35f, 0.55f, amt * 0.42f);
        out.toneAir           = nudge(out.toneAir,           -0.35f, 0.65f, amt * 0.45f);
        out.toneHarmonicBal   = nudge(out.toneHarmonicBal,   -0.45f, 0.50f, amt * 0.40f);

        // Prevent harsh triple-boost in upper frequencies
        if (out.toneTilt > 0.25f && out.tonePresence > 0.30f && out.toneAir > 0.35f)
        {
            out.tonePresence *= 0.70f;
            out.toneResonanceCtrl = std::max(out.toneResonanceCtrl, 0.45f);
        }

        // 5. Module C: Formant (intelligibility-preserving bounds)
        out.formantEnabled = true;
        const float maxShift = (amt < 0.40f) ? 0.14f : ((amt < 0.75f) ? 0.32f : 0.58f);
        out.formantShift     = nudge(out.formantShift,     -maxShift, maxShift, amt * 0.42f);
        out.formantBody      = nudge(out.formantBody,      -0.35f, 0.50f, amt * 0.40f);
        out.formantNasal     = nudge(out.formantNasal,     -0.35f, 0.32f, amt * 0.35f);
        out.formantThroat    = nudge(out.formantThroat,     0.0f,  0.20f + 0.45f * amt, amt * 0.35f);
        out.formantSynthetic = nudge(out.formantSynthetic,  0.0f,  (amt > 0.55f) ? 0.60f : 0.15f, amt * 0.40f);
        out.formantMix       = std::clamp(0.70f + 0.30f * randUnit(), 0.65f, 1.0f);

        if (amt > 0.60f && randUnit() < 0.35f)
        {
            out.formantModDepth  = randRange(0.08f, 0.35f * amt);
            out.formantModRateHz = randRange(0.25f, 2.20f);
        }
        else if (amt < 0.40f)
        {
            out.formantModDepth = std::min(out.formantModDepth, 0.15f);
        }

        // 6. Module D: Dynamics (keep vocal solid & never over-crushed)
        out.dynEnabled = true;
        if (amt >= 0.50f && randUnit() < 0.5f)
            out.dynMode = static_cast<int>(dominant.preferredDynMode);

        out.dynAmount      = nudge(out.dynAmount,      0.20f, 0.75f, amt * 0.32f);
        out.dynDensity     = nudge(out.dynDensity,     0.12f, 0.68f, amt * 0.35f);
        out.dynTransient   = nudge(out.dynTransient,  -0.45f, 0.45f, amt * 0.40f);
        out.dynSoftClip    = nudge(out.dynSoftClip,    0.08f, 0.52f, amt * 0.30f);
        out.dynParallelMix = nudge(out.dynParallelMix, 0.55f, 1.00f, amt * 0.25f);

        // 7. Module E: Width & Space
        out.widthEnabled = true;
        out.widthStereo  = nudge(out.widthStereo,  0.0f, 0.78f, amt * 0.48f);
        out.widthMicro   = nudge(out.widthMicro,   0.0f, 0.72f, amt * 0.45f);
        out.widthRoom    = nudge(out.widthRoom,    0.0f, 0.68f, amt * 0.45f);
        out.widthDoubler = nudge(out.widthDoubler, 0.0f, (amt > 0.45f) ? 0.60f : 0.20f, amt * 0.45f);
        out.widthMod     = nudge(out.widthMod,     0.0f, 0.62f, amt * 0.42f);

        // 8. Module F: Texture
        out.texEnabled     = true;
        out.texInstability = nudge(out.texInstability, 0.0f, (amt > 0.50f) ? 0.52f : 0.16f, amt * 0.40f);
        out.texLoFi        = nudge(out.texLoFi,        0.0f, (amt > 0.55f) ? 0.48f : 0.14f, amt * 0.38f);
        out.texOrganic     = nudge(out.texOrganic,     0.04f, 0.52f, amt * 0.35f);
        out.texFilter      = nudge(out.texFilter,     -0.45f * amt, 0.35f * amt, amt * 0.40f);
        out.texMix         = nudge(out.texMix,         0.20f, 0.75f, amt * 0.35f);

        if (amt > 0.58f && randUnit() < 0.32f)
        {
            static constexpr std::array<float, 5> kMusicalRates = { 1.0f, 2.0f, 3.0f, 4.0f, 6.0f };
            out.texRhythm     = randRange(0.15f, 0.55f * amt);
            out.texRhythmRate = kMusicalRates[randIndex(kMusicalRates.size())];
        }
        else if (amt < 0.45f)
        {
            out.texRhythm = std::min(out.texRhythm, 0.18f);
        }

        // 9. Module G: Creative FX (probabilistically engaged on medium/wild rolls)
        const float fxChance = (amt < 0.40f) ? 0.08f : ((amt < 0.75f) ? 0.42f : 0.78f);
        if (randUnit() < fxChance)
        {
            out.fxEnabled = true;

            if (dominant.preferredFxMode != CreativeMode::Off && randUnit() < 0.65f)
            {
                out.fxMode = static_cast<int>(dominant.preferredFxMode);
            }
            else
            {
                // Pick any active creative mode (1 .. Count-1)
                out.fxMode = randInt(1, static_cast<int>(CreativeMode::Count) - 1);
            }

            out.fxAmount = randRange(0.22f, 0.45f + 0.38f * amt);
            out.fxTone   = randRange(0.25f, 0.80f);
            out.fxMix    = randRange(0.18f, 0.35f + 0.42f * amt);

            static constexpr std::array<float, 5> kMusicalSemis = { -12.0f, -7.0f, -5.0f, 7.0f, 12.0f };
            out.fxPitchSemi = kMusicalSemis[randIndex(kMusicalSemis.size())];

            static constexpr std::array<float, 4> kGlitchSubdivs = { 2.0f, 4.0f, 6.0f, 8.0f };
            out.fxGlitchRate = kGlitchSubdivs[randIndex(kGlitchSubdivs.size())];
        }
        else if (amt >= 0.45f)
        {
            out.fxEnabled = false;
        }

        return out;
    }

    ParameterSnapshot mutate(const ParameterSnapshot& current, float amount = 0.58f)
    {
        return generate(current, amount);
    }

    ParameterSnapshot generateFresh(float boldness = 0.70f)
    {
        ParameterSnapshot base;
        return generate(base, std::clamp(boldness, 0.45f, 1.0f));
    }

    const char* getLastArchetypeName() const noexcept { return lastArchetypeName; }

private:
    struct CuratedPalette
    {
        const char* name;
        std::array<CharacterId, 4> corners;
    };

    static constexpr std::array<CuratedPalette, 8> kCuratedPalettes = {{
        { "Velvet Studio",      { CharacterId::Warm,       CharacterId::Smooth,     CharacterId::Intimate,   CharacterId::Airy       } },
        { "Modern Pop Gloss",   { CharacterId::Bright,     CharacterId::Airy,       CharacterId::Powerful,   CharacterId::Smooth     } },
        { "Analog Tape Vault",  { CharacterId::Vintage,    CharacterId::Analog,     CharacterId::Warm,       CharacterId::LoFi       } },
        { "Widescreen Dream",   { CharacterId::Cinematic,  CharacterId::Dreamy,     CharacterId::Airy,       CharacterId::Hypnotic   } },
        { "Neon Cyber Vox",     { CharacterId::Futuristic, CharacterId::Metallic,   CharacterId::Bright,     CharacterId::Hypnotic   } },
        { "Raw Punk Snarl",     { CharacterId::Aggressive, CharacterId::Gritty,     CharacterId::Powerful,   CharacterId::Metallic   } },
        { "Nocturnal Soul",     { CharacterId::Dark,       CharacterId::Intimate,   CharacterId::Analog,     CharacterId::Dreamy     } },
        { "Lo-Fi Transmission", { CharacterId::Radio,      CharacterId::LoFi,       CharacterId::Vintage,    CharacterId::Gritty     } }
    }};

    struct Weights { float tl, tr, bl, br; };

    static Weights computeBilinearWeights(float x, float y) noexcept
    {
        const float cx = std::clamp(x, 0.0f, 1.0f);
        const float cy = std::clamp(y, 0.0f, 1.0f);
        return { (1.0f - cx) * (1.0f - cy), cx * (1.0f - cy), (1.0f - cx) * cy, cx * cy };
    }

    static int dominantCorner(const ParameterSnapshot& s, const Weights& w) noexcept
    {
        float best = w.tl;
        int id = s.cornerTL;
        if (w.tr > best) { best = w.tr; id = s.cornerTR; }
        if (w.bl > best) { best = w.bl; id = s.cornerBL; }
        if (w.br > best) { id = s.cornerBR; }
        return id;
    }

    static void setCorner(ParameterSnapshot& s, int slot, int charId) noexcept
    {
        switch (slot)
        {
            case 0: s.cornerTL = charId; break;
            case 1: s.cornerTR = charId; break;
            case 2: s.cornerBL = charId; break;
            default: s.cornerBR = charId; break;
        }
    }

    float randUnit()
    {
        return unitDist(rng);
    }

    float randRange(float lo, float hi)
    {
        return lo + (hi - lo) * unitDist(rng);
    }

    int randInt(int lo, int hi)
    {
        std::uniform_int_distribution<int> dist(lo, hi);
        return dist(rng);
    }

    std::size_t randIndex(std::size_t count)
    {
        std::uniform_int_distribution<std::size_t> dist(0, count - 1);
        return dist(rng);
    }

    float nudge(float current, float lo, float hi, float maxDelta)
    {
        const float delta = (unitDist(rng) * 2.0f - 1.0f) * maxDelta;
        return std::clamp(current + delta, lo, hi);
    }

    std::mt19937 rng;
    std::uniform_real_distribution<float> unitDist { 0.0f, 1.0f };
    const char* lastArchetypeName = "Init";
};

} // namespace anima
