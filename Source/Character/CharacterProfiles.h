// ==================== Source/Character/CharacterProfiles.h ====================
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include "../Core/AnimaParameters.h"

namespace anima
{

struct CharacterProfile
{
    CharacterId id      = CharacterId::Warm;
    const char* name    = "Warm";
    const char* tagline = "Lush low-mid fullness and smooth harmonic sheen";

    SaturationMode preferredSatMode = SaturationMode::Tube;
    DynamicsMode   preferredDynMode = DynamicsMode::Transparent;
    CreativeMode   preferredFxMode  = CreativeMode::Off;

    // Module A: Saturation offsets
    float satDrive     = 0.0f;
    float satCharacter = 0.0f;
    float satWarmth    = 0.0f;
    float satDensity   = 0.0f;
    float satMix       = 0.0f;

    // Module B: Vocal Tone offsets
    float toneTilt          = 0.0f;
    float toneWarmth        = 0.0f;
    float toneLowMidClean   = 0.0f;
    float toneResonanceCtrl = 0.0f;
    float tonePresence      = 0.0f;
    float toneAir           = 0.0f;
    float toneHarmonicBal   = 0.0f;

    // Module C: Formant offsets
    float formantShift     = 0.0f;
    float formantBody      = 0.0f;
    float formantNasal     = 0.0f;
    float formantThroat    = 0.0f;
    float formantSynthetic = 0.0f;

    // Module D: Dynamics offsets
    float dynAmount    = 0.0f;
    float dynDensity   = 0.0f;
    float dynTransient = 0.0f;
    float dynSoftClip  = 0.0f;

    // Module E: Width & Space offsets
    float widthStereo  = 0.0f;
    float widthMicro   = 0.0f;
    float widthRoom    = 0.0f;
    float widthDoubler = 0.0f;
    float widthMod     = 0.0f;

    // Module F: Texture offsets
    float texInstability = 0.0f;
    float texLoFi        = 0.0f;
    float texOrganic     = 0.0f;
    float texRhythm      = 0.0f;
    float texFilter      = 0.0f;
    float texMix         = 0.0f;

    // Module G: Creative FX offsets
    float fxAmount = 0.0f;
    float fxTone   = 0.0f;
    float fxMix    = 0.0f;

    // Vocal DNA adaptability
    float dnaDeHarshSensitivity = 0.35f;
    float dnaDeMudSensitivity   = 0.30f;
    float dnaAirProtect         = 0.30f;
};

inline constexpr std::array<CharacterProfile, kNumFactoryCharacters> kFactoryCharacterProfiles = {{
    // 0: Warm
    {
        CharacterId::Warm, "Warm", "Rich even harmonics and comforting chest body",
        SaturationMode::Tube, DynamicsMode::Transparent, CreativeMode::Off,
        0.16f,  0.10f,  0.34f,  0.18f,  0.12f,
       -0.14f,  0.38f,  0.05f,  0.18f, -0.05f, -0.04f,  0.22f,
       -0.04f,  0.24f, -0.08f,  0.04f,  0.00f,
        0.08f,  0.18f, -0.08f,  0.06f,
        0.04f,  0.08f,  0.10f,  0.00f,  0.04f,
        0.04f,  0.00f,  0.12f,  0.00f, -0.08f,  0.06f,
        0.00f, -0.10f,  0.00f,
        0.45f,  0.20f,  0.35f
    },
    // 1: Dark
    {
        CharacterId::Dark, "Dark", "Velvet shadow, rolled highs, and weighted lows",
        SaturationMode::Tape, DynamicsMode::Character, CreativeMode::Off,
        0.20f, -0.15f,  0.42f,  0.24f,  0.16f,
       -0.46f,  0.36f, -0.08f,  0.28f, -0.26f, -0.40f, -0.18f,
       -0.14f,  0.32f, -0.12f,  0.12f,  0.00f,
        0.14f,  0.22f, -0.18f,  0.12f,
        0.06f,  0.08f,  0.18f,  0.00f,  0.06f,
        0.10f,  0.06f,  0.16f,  0.00f, -0.34f,  0.14f,
        0.08f, -0.25f,  0.04f,
        0.55f,  0.18f,  0.50f
    },
    // 2: Bright
    {
        CharacterId::Bright, "Bright", "Crisp forward articulation and glassy sheen",
        SaturationMode::SoftClip, DynamicsMode::Transparent, CreativeMode::Off,
        0.08f,  0.26f, -0.16f,  0.06f,  0.04f,
        0.36f, -0.12f,  0.26f,  0.24f,  0.36f,  0.38f,  0.28f,
        0.06f, -0.08f,  0.04f,  0.00f,  0.05f,
        0.14f,  0.10f,  0.16f,  0.06f,
        0.12f,  0.14f,  0.04f,  0.00f,  0.04f,
        0.00f,  0.00f, -0.04f,  0.00f,  0.16f, -0.08f,
        0.04f,  0.22f,  0.00f,
        0.55f,  0.45f,  0.60f
    },
    // 3: Airy
    {
        CharacterId::Airy, "Airy", "Featherlight top-end halo and open breath",
        SaturationMode::Tube, DynamicsMode::Transparent, CreativeMode::Off,
        0.04f,  0.18f, -0.08f, -0.04f, -0.06f,
        0.26f, -0.16f,  0.30f,  0.26f,  0.12f,  0.56f,  0.32f,
        0.08f, -0.14f, -0.06f,  0.00f,  0.06f,
        0.06f,  0.12f, -0.06f, -0.04f,
        0.28f,  0.32f,  0.26f,  0.12f,  0.18f,
        0.02f,  0.00f,  0.04f,  0.00f,  0.20f, -0.06f,
        0.00f,  0.28f,  0.00f,
        0.50f,  0.50f,  0.65f
    },
    // 4: Aggressive
    {
        CharacterId::Aggressive, "Aggressive", "Snarling midrange bite and hard-hitting punch",
        SaturationMode::HardClip, DynamicsMode::Character, CreativeMode::Distortion,
        0.48f,  0.38f, -0.08f,  0.36f,  0.28f,
        0.24f,  0.06f,  0.24f, -0.08f,  0.48f,  0.14f,  0.34f,
       -0.04f,  0.10f,  0.16f,  0.36f,  0.04f,
        0.38f,  0.28f,  0.40f,  0.42f,
        0.06f,  0.06f, -0.04f,  0.04f,  0.00f,
        0.04f,  0.06f,  0.14f,  0.00f,  0.12f,  0.08f,
        0.38f,  0.18f,  0.22f,
        0.20f,  0.40f,  0.25f
    },
    // 5: Smooth
    {
        CharacterId::Smooth, "Smooth", "Silky transient polish and controlled resonance",
        SaturationMode::Tube, DynamicsMode::Transparent, CreativeMode::Off,
        0.10f,  0.04f,  0.24f,  0.14f,  0.06f,
       -0.04f,  0.18f,  0.18f,  0.44f, -0.08f,  0.16f,  0.10f,
        0.00f,  0.12f, -0.18f,  0.00f,  0.00f,
        0.18f,  0.26f, -0.26f,  0.08f,
        0.14f,  0.18f,  0.16f,  0.04f,  0.12f,
        0.00f,  0.00f,  0.04f,  0.00f, -0.06f, -0.06f,
        0.00f,  0.00f,  0.00f,
        0.65f,  0.35f,  0.45f
    },
    // 6: Vintage
    {
        CharacterId::Vintage, "Vintage", "Classic tape saturation, focused mids, and soft drift",
        SaturationMode::Tape, DynamicsMode::Character, CreativeMode::Off,
        0.30f,  0.16f,  0.40f,  0.28f,  0.22f,
       -0.26f,  0.28f,  0.14f,  0.16f,  0.06f, -0.28f, -0.10f,
       -0.04f,  0.16f,  0.08f,  0.08f,  0.00f,
        0.22f,  0.28f, -0.14f,  0.20f,
       -0.08f, -0.04f,  0.18f,  0.00f,  0.08f,
        0.28f,  0.22f,  0.28f,  0.00f, -0.24f,  0.24f,
        0.12f, -0.12f,  0.08f,
        0.40f,  0.30f,  0.35f
    },
    // 7: Analog
    {
        CharacterId::Analog, "Analog", "Console transformer heft and organic micro-movement",
        SaturationMode::Analog, DynamicsMode::Character, CreativeMode::Off,
        0.24f,  0.22f,  0.32f,  0.30f,  0.18f,
       -0.08f,  0.26f,  0.12f,  0.22f,  0.08f,  0.04f,  0.18f,
       -0.02f,  0.14f, -0.04f,  0.06f,  0.00f,
        0.16f,  0.24f,  0.06f,  0.16f,
        0.08f,  0.10f,  0.10f,  0.00f,  0.06f,
        0.12f,  0.04f,  0.24f,  0.00f, -0.08f,  0.14f,
        0.04f, -0.04f,  0.00f,
        0.40f,  0.28f,  0.30f
    },
    // 8: Metallic
    {
        CharacterId::Metallic, "Metallic", "Cold harmonic edge, synthetic sheen, and tight ring",
        SaturationMode::Asymmetric, DynamicsMode::Character, CreativeMode::Resonator,
        0.32f,  0.44f, -0.24f,  0.22f,  0.20f,
        0.34f, -0.24f,  0.28f, -0.12f,  0.42f,  0.28f,  0.40f,
        0.14f, -0.20f,  0.26f,  0.18f,  0.42f,
        0.24f,  0.16f,  0.26f,  0.24f,
        0.22f,  0.24f,  0.14f,  0.10f,  0.18f,
        0.06f,  0.08f,  0.04f,  0.08f,  0.24f,  0.12f,
        0.42f,  0.24f,  0.24f,
        0.35f,  0.45f,  0.40f
    },
    // 9: Radio
    {
        CharacterId::Radio, "Radio", "Band-limited broadcast midrange and leveled presence",
        SaturationMode::Asymmetric, DynamicsMode::Character, CreativeMode::Radio,
        0.30f,  0.28f, -0.10f,  0.26f,  0.22f,
        0.08f, -0.34f,  0.54f,  0.04f,  0.48f, -0.46f, -0.22f,
        0.06f, -0.26f,  0.38f,  0.14f,  0.08f,
        0.38f,  0.34f,  0.12f,  0.30f,
       -0.18f, -0.18f, -0.06f, -0.08f, -0.06f,
        0.10f,  0.24f,  0.16f,  0.00f,  0.34f,  0.22f,
        0.46f,  0.06f,  0.36f,
        0.25f,  0.50f,  0.20f
    },
    // 10: Dreamy
    {
        CharacterId::Dreamy, "Dreamy", "Lush diffused room bloom, soft attacks, and drifting chorus",
        SaturationMode::Tube, DynamicsMode::Transparent, CreativeMode::PitchLayer,
        0.08f,  0.06f,  0.20f,  0.08f,  0.04f,
        0.06f,  0.12f,  0.16f,  0.34f, -0.14f,  0.42f,  0.16f,
        0.04f,  0.06f, -0.14f,  0.00f,  0.10f,
        0.10f,  0.20f, -0.30f,  0.00f,
        0.46f,  0.42f,  0.52f,  0.30f,  0.40f,
        0.16f,  0.04f,  0.14f,  0.06f, -0.10f,  0.12f,
        0.18f,  0.20f,  0.14f,
        0.55f,  0.35f,  0.45f
    },
    // 11: Intimate
    {
        CharacterId::Intimate, "Intimate", "Whisper-close studio proximity with gentle glue",
        SaturationMode::Analog, DynamicsMode::Transparent, CreativeMode::Off,
        0.10f,  0.06f,  0.24f,  0.12f,  0.06f,
       -0.04f,  0.22f,  0.18f,  0.30f,  0.14f,  0.26f,  0.12f,
       -0.02f,  0.18f, -0.12f,  0.04f,  0.00f,
        0.14f,  0.30f, -0.14f,  0.04f,
       -0.06f,  0.04f, -0.06f,  0.00f,  0.02f,
        0.02f,  0.00f,  0.08f,  0.00f, -0.04f,  0.02f,
        0.00f,  0.00f,  0.00f,
        0.50f,  0.35f,  0.40f
    },
    // 12: Powerful
    {
        CharacterId::Powerful, "Powerful", "Commanding transformer weight and dense front-row punch",
        SaturationMode::Transformer, DynamicsMode::Character, CreativeMode::Off,
        0.28f,  0.20f,  0.24f,  0.38f,  0.20f,
        0.10f,  0.24f,  0.26f,  0.22f,  0.30f,  0.18f,  0.22f,
       -0.08f,  0.28f, -0.06f,  0.18f,  0.00f,
        0.36f,  0.36f,  0.28f,  0.28f,
        0.14f,  0.16f,  0.08f,  0.06f,  0.04f,
        0.00f,  0.00f,  0.06f,  0.00f,  0.00f,  0.00f,
        0.10f,  0.00f,  0.06f,
        0.40f,  0.40f,  0.35f
    },
    // 13: Gritty
    {
        CharacterId::Gritty, "Gritty", "Textured harmonic teeth, raw throat growl, and edge",
        SaturationMode::Asymmetric, DynamicsMode::Character, CreativeMode::Distortion,
        0.42f,  0.34f,  0.12f,  0.32f,  0.26f,
        0.12f,  0.10f,  0.18f, -0.04f,  0.34f,  0.04f,  0.26f,
       -0.06f,  0.14f,  0.14f,  0.32f,  0.04f,
        0.28f,  0.24f,  0.24f,  0.34f,
        0.04f,  0.06f,  0.02f,  0.00f,  0.02f,
        0.12f,  0.18f,  0.28f,  0.00f,  0.04f,  0.18f,
        0.30f,  0.10f,  0.18f,
        0.25f,  0.35f,  0.25f
    },
    // 14: Lo-Fi
    {
        CharacterId::LoFi, "Lo-Fi", "Dusty cassette wobble, mellow top rolloff, and micro-grit",
        SaturationMode::Tape, DynamicsMode::Character, CreativeMode::BitCrush,
        0.32f,  0.12f,  0.30f,  0.20f,  0.22f,
       -0.38f,  0.18f,  0.12f,  0.10f, -0.10f, -0.46f, -0.22f,
       -0.04f,  0.08f,  0.14f,  0.06f,  0.06f,
        0.24f,  0.22f, -0.16f,  0.22f,
       -0.06f,  0.02f,  0.16f,  0.00f,  0.14f,
        0.46f,  0.50f,  0.34f,  0.06f, -0.40f,  0.36f,
        0.34f, -0.14f,  0.24f,
        0.35f,  0.30f,  0.25f
    },
    // 15: Cinematic
    {
        CharacterId::Cinematic, "Cinematic", "Widescreen depth, luminous air, and dramatic scale",
        SaturationMode::Transformer, DynamicsMode::Transparent, CreativeMode::PitchLayer,
        0.14f,  0.12f,  0.22f,  0.22f,  0.10f,
        0.08f,  0.20f,  0.22f,  0.32f,  0.12f,  0.40f,  0.20f,
       -0.06f,  0.22f, -0.14f,  0.06f,  0.04f,
        0.20f,  0.24f,  0.04f,  0.10f,
        0.48f,  0.44f,  0.56f,  0.24f,  0.26f,
        0.06f,  0.00f,  0.12f,  0.00f, -0.04f,  0.08f,
        0.20f,  0.10f,  0.14f,
        0.50f,  0.40f,  0.45f
    },
    // 16: Futuristic
    {
        CharacterId::Futuristic, "Futuristic", "Hyper-sculpted formant sheen and crisp digital gloss",
        SaturationMode::SoftClip, DynamicsMode::Character, CreativeMode::Glitch,
        0.22f,  0.36f, -0.18f,  0.18f,  0.16f,
        0.32f, -0.18f,  0.34f,  0.18f,  0.34f,  0.46f,  0.38f,
        0.24f, -0.16f,  0.10f,  0.06f,  0.52f,
        0.28f,  0.24f,  0.22f,  0.22f,
        0.34f,  0.36f,  0.18f,  0.22f,  0.28f,
        0.04f,  0.06f,  0.02f,  0.18f,  0.22f,  0.12f,
        0.36f,  0.22f,  0.24f,
        0.45f,  0.50f,  0.50f
    },
    // 17: Hypnotic
    {
        CharacterId::Hypnotic, "Hypnotic", "Evolving rhythmic pulse, swaying motion, and trance space",
        SaturationMode::Tube, DynamicsMode::Transparent, CreativeMode::Resonator,
        0.16f,  0.18f,  0.14f,  0.16f,  0.12f,
       -0.02f,  0.14f,  0.20f,  0.26f,  0.02f,  0.24f,  0.14f,
        0.06f,  0.08f, -0.04f,  0.06f,  0.24f,
        0.16f,  0.22f, -0.10f,  0.10f,
        0.40f,  0.38f,  0.42f,  0.26f,  0.46f,
        0.20f,  0.06f,  0.18f,  0.38f, -0.06f,  0.26f,
        0.26f,  0.12f,  0.18f,
        0.45f,  0.35f,  0.40f
    }
}};

inline const CharacterProfile& getCharacterProfile(int index) noexcept
{
    const auto safe = std::clamp(index, 0, kNumFactoryCharacters - 1);
    return kFactoryCharacterProfiles[static_cast<std::size_t>(safe)];
}

inline const CharacterProfile& getCharacterProfile(CharacterId id) noexcept
{
    return getCharacterProfile(static_cast<int>(id));
}

} // namespace anima
