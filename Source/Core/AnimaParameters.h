#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace anima
{

// All 18 core Vocal Characters
enum class CharacterId : int
{
    Warm = 0,
    Dark,
    Bright,
    Airy,
    Aggressive,
    Smooth,
    Vintage,
    Analog,
    Metallic,
    Radio,
    Dreamy,
    Intimate,
    Powerful,
    Gritty,
    LoFi,
    Cinematic,
    Futuristic,
    Hypnotic,
    Count
};

constexpr int kNumFactoryCharacters = static_cast<int>(CharacterId::Count);

inline constexpr std::array<std::string_view, kNumFactoryCharacters> kCharacterNames = {
    "Warm", "Dark", "Bright", "Airy", "Aggressive", "Smooth",
    "Vintage", "Analog", "Metallic", "Radio", "Dreamy", "Intimate",
    "Powerful", "Gritty", "Lo-Fi", "Cinematic", "Futuristic", "Hypnotic"
};

enum class SaturationMode : int
{
    Tube = 0,
    Tape,
    Analog,
    Transformer,
    SoftClip,
    HardClip,
    Asymmetric,
    Count
};

inline constexpr std::array<std::string_view, 7> kSaturationModeNames = {
    "Tube", "Tape", "Analog", "Transformer", "Soft Clip", "Hard Clip", "Asymmetric"
};

enum class DynamicsMode : int
{
    Transparent = 0,
    Character = 1
};

enum class CreativeMode : int
{
    Off = 0,
    Distortion,
    BitCrush,
    Radio,
    Telephone,
    PitchLayer,
    Resonator,
    Glitch,
    Count
};

inline constexpr std::array<std::string_view, 8> kCreativeModeNames = {
    "Clean", "Distortion", "Bit Crush", "Radio", "Telephone", "Pitch Layer", "Resonator", "Glitch"
};

// Complete flat snapshot of all DSP parameters passed cleanly into AnimaDSPEngine
struct ParameterSnapshot
{
    // Global
    bool  bypass = false;
    float inputGainDb = 0.0f;        // -18 .. +18 dB
    float outputGainDb = 0.0f;       // -18 .. +18 dB
    float globalMix = 1.0f;          // 0 .. 1
    int   hqMode = 0;                // 0 = 0-Latency (ADAA), 1 = 2x HQ IIR, 2 = 4x HQ IIR

    // Character Morph Engine
    int   cornerTL = static_cast<int>(CharacterId::Warm);
    int   cornerTR = static_cast<int>(CharacterId::Bright);
    int   cornerBL = static_cast<int>(CharacterId::Gritty);
    int   cornerBR = static_cast<int>(CharacterId::Dreamy);
    float morphX = 0.25f;            // 0 .. 1
    float morphY = 0.20f;            // 0 .. 1
    float characterIntensity = 0.65f;// 0 .. 1
    float morphModDepth = 0.0f;      // 0 .. 1
    float morphModRateHz = 0.35f;    // 0.05 .. 4.0 Hz

    // Module A: Saturation Engine
    bool  satEnabled = true;
    int   satMode = static_cast<int>(SaturationMode::Tube);
    float satDrive = 0.25f;          // 0 .. 1
    float satCharacter = 0.35f;      // 0 .. 1 (bias/harmonic tilt)
    float satWarmth = 0.40f;         // 0 .. 1
    float satDensity = 0.30f;        // 0 .. 1 (multiband + harmonic fullness)
    float satMix = 0.50f;            // 0 .. 1 (parallel saturation)
    float satOutputDb = 0.0f;        // -12 .. +12 dB
    bool  satMultiband = true;

    // Module B: Vocal Tone Engine
    bool  toneEnabled = true;
    float toneTilt = 0.0f;           // -1 (Dark) .. +1 (Bright)
    float toneWarmth = 0.0f;         // -1 .. +1
    float toneLowMidClean = 0.25f;   // 0 .. 1
    float toneResonanceCtrl = 0.30f; // 0 .. 1 (dynamic harshness taming)
    float tonePresence = 0.15f;      // -1 .. +1
    float toneAir = 0.20f;           // -1 .. +1
    float toneHarmonicBal = 0.0f;    // -1 .. +1

    // Module C: Formant Engine
    bool  formantEnabled = true;
    float formantShift = 0.0f;       // -1 .. +1 (maps to -6 .. +6 semitones vocal tract shift)
    float formantBody = 0.0f;        // -1 .. +1
    float formantNasal = 0.0f;       // -1 .. +1
    float formantThroat = 0.0f;      // 0 .. 1
    float formantSynthetic = 0.0f;   // 0 .. 1
    float formantModDepth = 0.0f;    // 0 .. 1
    float formantModRateHz = 0.8f;   // 0.1 .. 8.0 Hz
    float formantMix = 1.0f;         // 0 .. 1

    // Module D: Dynamics Engine
    bool  dynEnabled = true;
    int   dynMode = static_cast<int>(DynamicsMode::Transparent);
    float dynAmount = 0.35f;         // 0 .. 1 (threshold + ratio macro)
    float dynDensity = 0.25f;        // 0 .. 1 (upward glue / soft knee)
    float dynTransient = 0.0f;       // -1 (soften) .. +1 (punch)
    float dynSoftClip = 0.20f;       // 0 .. 1
    float dynParallelMix = 0.85f;    // 0 .. 1

    // Module E: Width & Space
    bool  widthEnabled = true;
    float widthStereo = 0.15f;       // 0 .. 1 (mono-compatible M/S width)
    float widthMicro = 0.20f;        // 0 .. 1 (phase-safe micro-width)
    float widthRoom = 0.15f;         // 0 .. 1 (short studio vocal room)
    float widthDoubler = 0.0f;       // 0 .. 1 (creative L/R vocal doubler)
    float widthMod = 0.15f;          // 0 .. 1 (subtle chorus motion)

    // Module F: Texture Engine
    bool  texEnabled = true;
    float texInstability = 0.0f;     // 0 .. 1 (analog wow/flutter)
    float texLoFi = 0.0f;            // 0 .. 1 (envelope-gated dust/vinyl/tape)
    float texOrganic = 0.10f;        // 0 .. 1 (subtle drift/micro-grit)
    float texRhythm = 0.0f;          // 0 .. 1 (tempo-synced rhythmic pulse)
    float texRhythmRate = 2.0f;      // Hz or beat subdivision
    float texFilter = 0.0f;          // -1 (LPF dark) .. 0 (open) .. +1 (HPF thin)
    float texMix = 0.50f;            // 0 .. 1

    // Module G: Creative FX
    bool  fxEnabled = false;
    int   fxMode = static_cast<int>(CreativeMode::Radio);
    float fxAmount = 0.35f;          // 0 .. 1
    float fxTone = 0.50f;            // 0 .. 1 (resonator tune / filter / pitch ratio)
    float fxPitchSemi = -12.0f;      // -12 .. +12 semitones (for PitchLayer mode)
    float fxGlitchRate = 4.0f;       // subdivisions per beat
    float fxMix = 0.35f;             // 0 .. 1

    // Host transport info
    double hostBpm = 120.0;
    bool   hostPlaying = false;
};

// APVTS Parameter IDs (single source of truth shared across Processor, Editor, Presets)
namespace ParamIDs
{
    inline constexpr const char* bypass             = "bypass";
    inline constexpr const char* inputGainDb        = "inputGainDb";
    inline constexpr const char* outputGainDb       = "outputGainDb";
    inline constexpr const char* globalMix          = "globalMix";
    inline constexpr const char* hqMode             = "hqMode";

    inline constexpr const char* cornerTL           = "cornerTL";
    inline constexpr const char* cornerTR           = "cornerTR";
    inline constexpr const char* cornerBL           = "cornerBL";
    inline constexpr const char* cornerBR           = "cornerBR";
    inline constexpr const char* morphX             = "morphX";
    inline constexpr const char* morphY             = "morphY";
    inline constexpr const char* characterIntensity = "characterIntensity";
    inline constexpr const char* morphModDepth      = "morphModDepth";
    inline constexpr const char* morphModRateHz     = "morphModRateHz";

    inline constexpr const char* satEnabled         = "satEnabled";
    inline constexpr const char* satMode            = "satMode";
    inline constexpr const char* satDrive           = "satDrive";
    inline constexpr const char* satCharacter       = "satCharacter";
    inline constexpr const char* satWarmth          = "satWarmth";
    inline constexpr const char* satDensity         = "satDensity";
    inline constexpr const char* satMix             = "satMix";
    inline constexpr const char* satOutputDb        = "satOutputDb";
    inline constexpr const char* satMultiband       = "satMultiband";

    inline constexpr const char* toneEnabled        = "toneEnabled";
    inline constexpr const char* toneTilt           = "toneTilt";
    inline constexpr const char* toneWarmth         = "toneWarmth";
    inline constexpr const char* toneLowMidClean    = "toneLowMidClean";
    inline constexpr const char* toneResonanceCtrl  = "toneResonanceCtrl";
    inline constexpr const char* tonePresence       = "tonePresence";
    inline constexpr const char* toneAir            = "toneAir";
    inline constexpr const char* toneHarmonicBal    = "toneHarmonicBal";

    inline constexpr const char* formantEnabled     = "formantEnabled";
    inline constexpr const char* formantShift       = "formantShift";
    inline constexpr const char* formantBody        = "formantBody";
    inline constexpr const char* formantNasal       = "formantNasal";
    inline constexpr const char* formantThroat      = "formantThroat";
    inline constexpr const char* formantSynthetic   = "formantSynthetic";
    inline constexpr const char* formantModDepth    = "formantModDepth";
    inline constexpr const char* formantModRateHz   = "formantModRateHz";
    inline constexpr const char* formantMix         = "formantMix";

    inline constexpr const char* dynEnabled         = "dynEnabled";
    inline constexpr const char* dynMode            = "dynMode";
    inline constexpr const char* dynAmount          = "dynAmount";
    inline constexpr const char* dynDensity         = "dynDensity";
    inline constexpr const char* dynTransient       = "dynTransient";
    inline constexpr const char* dynSoftClip        = "dynSoftClip";
    inline constexpr const char* dynParallelMix     = "dynParallelMix";

    inline constexpr const char* widthEnabled       = "widthEnabled";
    inline constexpr const char* widthStereo        = "widthStereo";
    inline constexpr const char* widthMicro         = "widthMicro";
    inline constexpr const char* widthRoom          = "widthRoom";
    inline constexpr const char* widthDoubler       = "widthDoubler";
    inline constexpr const char* widthMod           = "widthMod";

    inline constexpr const char* texEnabled         = "texEnabled";
    inline constexpr const char* texInstability     = "texInstability";
    inline constexpr const char* texLoFi            = "texLoFi";
    inline constexpr const char* texOrganic         = "texOrganic";
    inline constexpr const char* texRhythm          = "texRhythm";
    inline constexpr const char* texRhythmRate      = "texRhythmRate";
    inline constexpr const char* texFilter          = "texFilter";
    inline constexpr const char* texMix             = "texMix";

    inline constexpr const char* fxEnabled          = "fxEnabled";
    inline constexpr const char* fxMode             = "fxMode";
    inline constexpr const char* fxAmount           = "fxAmount";
    inline constexpr const char* fxTone             = "fxTone";
    inline constexpr const char* fxPitchSemi        = "fxPitchSemi";
    inline constexpr const char* fxGlitchRate       = "fxGlitchRate";
    inline constexpr const char* fxMix              = "fxMix";
}

} // namespace anima
