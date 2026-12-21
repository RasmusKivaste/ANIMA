// ==================== Source/Presets/FactoryPresets.h ====================
#pragma once

#include <string_view>
#include <vector>
#include "../Core/AnimaParameters.h"

namespace anima
{

struct FactoryPreset
{
    std::string_view  name;
    std::string_view  category;
    std::string_view  description;
    ParameterSnapshot snapshot;
};

namespace detail
{
inline FactoryPreset makeFactoryPreset(std::string_view name,
                                       std::string_view category,
                                       std::string_view description,
                                       const ParameterSnapshot& snapshot)
{
    return FactoryPreset { name, category, description, snapshot };
}
} // namespace detail

inline std::vector<FactoryPreset> buildFactoryPresets()
{
    using detail::makeFactoryPreset;

    std::vector<FactoryPreset> list;
    list.reserve(28);

    // =========================================================================
    // LEAD VOCAL (6)
    // =========================================================================

    // 1. Init — Vocal Studio
    {
        ParameterSnapshot s;
        list.push_back(makeFactoryPreset(
            "Init — Vocal Studio", "Lead Vocal",
            "Balanced starting point with gentle tube warmth and vocal polish.", s));
    }

    // 2. Velvet Tube Lead
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Warm);
        s.cornerTR = static_cast<int>(CharacterId::Smooth);
        s.cornerBL = static_cast<int>(CharacterId::Intimate);
        s.cornerBR = static_cast<int>(CharacterId::Airy);
        s.morphX = 0.35f; s.morphY = 0.25f; s.characterIntensity = 0.70f;
        s.satMode = static_cast<int>(SaturationMode::Tube);
        s.satDrive = 0.34f; s.satWarmth = 0.58f; s.satDensity = 0.42f; s.satMix = 0.55f;
        s.toneWarmth = 0.28f; s.toneLowMidClean = 0.35f; s.toneResonanceCtrl = 0.40f; s.toneAir = 0.25f;
        s.dynAmount = 0.45f; s.dynDensity = 0.35f; s.dynSoftClip = 0.22f;
        s.widthMicro = 0.22f; s.widthRoom = 0.18f;
        list.push_back(makeFactoryPreset(
            "Velvet Tube Lead", "Lead Vocal",
            "Lush tube harmonics with controlled harshness and studio warmth.", s));
    }

    // 3. Modern Pop Air
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Bright);
        s.cornerTR = static_cast<int>(CharacterId::Airy);
        s.cornerBL = static_cast<int>(CharacterId::Smooth);
        s.cornerBR = static_cast<int>(CharacterId::Powerful);
        s.morphX = 0.62f; s.morphY = 0.18f; s.characterIntensity = 0.72f;
        s.satMode = static_cast<int>(SaturationMode::SoftClip);
        s.satDrive = 0.22f; s.satCharacter = 0.55f; s.satMix = 0.45f;
        s.toneTilt = 0.26f; s.toneLowMidClean = 0.48f; s.toneResonanceCtrl = 0.52f;
        s.tonePresence = 0.35f; s.toneAir = 0.55f;
        s.dynMode = static_cast<int>(DynamicsMode::Transparent);
        s.dynAmount = 0.52f; s.dynDensity = 0.40f; s.dynTransient = 0.18f; s.dynParallelMix = 0.90f;
        s.widthStereo = 0.24f; s.widthMicro = 0.32f; s.widthRoom = 0.14f;
        list.push_back(makeFactoryPreset(
            "Modern Pop Air", "Lead Vocal",
            "Forward, sparkling top end with tight low-mid cleanup and micro width.", s));
    }

    // 4. Intimate Studio Close
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Intimate);
        s.cornerTR = static_cast<int>(CharacterId::Warm);
        s.cornerBL = static_cast<int>(CharacterId::Smooth);
        s.cornerBR = static_cast<int>(CharacterId::Analog);
        s.morphX = 0.22f; s.morphY = 0.20f; s.characterIntensity = 0.68f;
        s.satMode = static_cast<int>(SaturationMode::Analog);
        s.satDrive = 0.20f; s.satWarmth = 0.52f; s.satMix = 0.42f;
        s.toneWarmth = 0.22f; s.toneLowMidClean = 0.30f; s.tonePresence = 0.18f; s.toneAir = 0.28f;
        s.formantBody = 0.16f;
        s.dynAmount = 0.38f; s.dynDensity = 0.45f; s.dynTransient = -0.15f;
        s.widthStereo = 0.08f; s.widthMicro = 0.15f; s.widthRoom = 0.10f;
        list.push_back(makeFactoryPreset(
            "Intimate Studio Close", "Lead Vocal",
            "Up-front whisper-close presence for acoustic and ballad vocals.", s));
    }

    // 5. Radio Ready Glue
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Powerful);
        s.cornerTR = static_cast<int>(CharacterId::Bright);
        s.cornerBL = static_cast<int>(CharacterId::Warm);
        s.cornerBR = static_cast<int>(CharacterId::Smooth);
        s.morphX = 0.30f; s.morphY = 0.28f; s.characterIntensity = 0.75f;
        s.satMode = static_cast<int>(SaturationMode::Transformer);
        s.satDrive = 0.38f; s.satDensity = 0.52f; s.satMix = 0.58f;
        s.toneLowMidClean = 0.42f; s.toneResonanceCtrl = 0.45f; s.tonePresence = 0.30f; s.toneAir = 0.32f;
        s.dynMode = static_cast<int>(DynamicsMode::Character);
        s.dynAmount = 0.62f; s.dynDensity = 0.55f; s.dynTransient = 0.22f; s.dynSoftClip = 0.38f;
        s.widthMicro = 0.20f; s.widthRoom = 0.16f;
        list.push_back(makeFactoryPreset(
            "Radio Ready Glue", "Lead Vocal",
            "Punchy transformer weight and glued dynamics that cut through dense mixes.", s));
    }

    // 6. Modern Rap Punch
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Powerful);
        s.cornerTR = static_cast<int>(CharacterId::Aggressive);
        s.cornerBL = static_cast<int>(CharacterId::Bright);
        s.cornerBR = static_cast<int>(CharacterId::Analog);
        s.morphX = 0.32f; s.morphY = 0.24f; s.characterIntensity = 0.76f;
        s.satMode = static_cast<int>(SaturationMode::Transformer);
        s.satDrive = 0.44f; s.satCharacter = 0.52f; s.satDensity = 0.58f; s.satMix = 0.60f;
        s.toneTilt = 0.14f; s.toneLowMidClean = 0.54f; s.toneResonanceCtrl = 0.42f;
        s.tonePresence = 0.38f; s.toneAir = 0.24f;
        s.dynMode = static_cast<int>(DynamicsMode::Character);
        s.dynAmount = 0.68f; s.dynDensity = 0.48f; s.dynTransient = 0.36f; s.dynSoftClip = 0.46f;
        s.widthStereo = 0.10f; s.widthMicro = 0.14f; s.widthRoom = 0.06f;
        list.push_back(makeFactoryPreset(
            "Modern Rap Punch", "Lead Vocal",
            "Dry, assertive consonant snap and dense low-mid control for hip-hop leads.", s));
    }

    // =========================================================================
    // CHARACTER (5)
    // =========================================================================

    // 7. Analog Console Warmth
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Analog);
        s.cornerTR = static_cast<int>(CharacterId::Warm);
        s.cornerBL = static_cast<int>(CharacterId::Vintage);
        s.cornerBR = static_cast<int>(CharacterId::Smooth);
        s.morphX = 0.40f; s.morphY = 0.30f; s.characterIntensity = 0.62f;
        s.satMode = static_cast<int>(SaturationMode::Analog);
        s.satDrive = 0.32f; s.satCharacter = 0.48f; s.satWarmth = 0.60f; s.satMultiband = true; s.satMix = 0.52f;
        s.toneTilt = -0.08f; s.toneWarmth = 0.32f; s.toneHarmonicBal = 0.22f;
        s.dynMode = static_cast<int>(DynamicsMode::Character);
        s.dynAmount = 0.36f; s.dynDensity = 0.38f;
        s.texOrganic = 0.18f; s.texMix = 0.35f;
        list.push_back(makeFactoryPreset(
            "Analog Console Warmth", "Character",
            "Rich desk harmonics and subtle organic drift without clouding clarity.", s));
    }

    // 8. Silky R&B Pocket
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Smooth);
        s.cornerTR = static_cast<int>(CharacterId::Dreamy);
        s.cornerBL = static_cast<int>(CharacterId::Intimate);
        s.cornerBR = static_cast<int>(CharacterId::Warm);
        s.morphX = 0.44f; s.morphY = 0.36f; s.characterIntensity = 0.74f;
        s.satMode = static_cast<int>(SaturationMode::Tube);
        s.satDrive = 0.28f; s.satWarmth = 0.62f; s.satMix = 0.48f;
        s.toneWarmth = 0.24f; s.toneResonanceCtrl = 0.50f; s.toneAir = 0.36f;
        s.formantBody = 0.20f; s.formantNasal = -0.18f;
        s.dynAmount = 0.48f; s.dynDensity = 0.50f; s.dynTransient = -0.20f;
        s.widthStereo = 0.26f; s.widthMicro = 0.34f; s.widthRoom = 0.28f; s.widthMod = 0.22f;
        list.push_back(makeFactoryPreset(
            "Silky R&B Pocket", "Character",
            "Creamy smoothed transients, warm chest body, and satin room bloom.", s));
    }

    // 9. Dark Neo-Soul
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Dark);
        s.cornerTR = static_cast<int>(CharacterId::Analog);
        s.cornerBL = static_cast<int>(CharacterId::Vintage);
        s.cornerBR = static_cast<int>(CharacterId::Intimate);
        s.morphX = 0.32f; s.morphY = 0.38f; s.characterIntensity = 0.78f;
        s.satMode = static_cast<int>(SaturationMode::Tape);
        s.satDrive = 0.42f; s.satWarmth = 0.72f; s.satDensity = 0.48f; s.satMix = 0.62f;
        s.toneTilt = -0.35f; s.toneWarmth = 0.45f; s.tonePresence = -0.15f; s.toneAir = -0.20f;
        s.formantShift = -0.12f; s.formantBody = 0.30f;
        s.texInstability = 0.24f; s.texOrganic = 0.28f; s.texFilter = -0.22f; s.texMix = 0.48f;
        list.push_back(makeFactoryPreset(
            "Dark Neo-Soul", "Character",
            "Smoky tape-soaked tone with relaxed highs and gentle pitch drift.", s));
    }

    // 10. Deep Baritone Shift
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Dark);
        s.cornerTR = static_cast<int>(CharacterId::Powerful);
        s.cornerBL = static_cast<int>(CharacterId::Warm);
        s.cornerBR = static_cast<int>(CharacterId::Cinematic);
        s.morphX = 0.45f; s.morphY = 0.25f; s.characterIntensity = 0.72f;
        s.satMode = static_cast<int>(SaturationMode::Transformer);
        s.satDrive = 0.36f; s.satWarmth = 0.68f; s.satMix = 0.55f;
        s.formantShift = -0.38f; s.formantBody = 0.55f; s.formantThroat = 0.28f; s.formantMix = 0.90f;
        s.toneWarmth = 0.36f; s.tonePresence = 0.20f;
        s.dynMode = static_cast<int>(DynamicsMode::Character);
        s.dynAmount = 0.50f; s.dynDensity = 0.45f;
        list.push_back(makeFactoryPreset(
            "Deep Baritone Shift", "Character",
            "Downward vocal tract shift with resonant chest authority.", s));
    }

    // 11. Broadcast Podcast Polish
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Intimate);
        s.cornerTR = static_cast<int>(CharacterId::Smooth);
        s.cornerBL = static_cast<int>(CharacterId::Warm);
        s.cornerBR = static_cast<int>(CharacterId::Powerful);
        s.morphX = 0.38f; s.morphY = 0.22f; s.characterIntensity = 0.58f;
        s.satMode = static_cast<int>(SaturationMode::Tube);
        s.satDrive = 0.16f; s.satWarmth = 0.45f; s.satMix = 0.35f;
        s.toneWarmth = 0.20f; s.toneLowMidClean = 0.48f; s.toneResonanceCtrl = 0.55f;
        s.tonePresence = 0.24f; s.toneAir = 0.16f;
        s.dynMode = static_cast<int>(DynamicsMode::Transparent);
        s.dynAmount = 0.56f; s.dynDensity = 0.50f; s.dynSoftClip = 0.26f; s.dynParallelMix = 0.95f;
        s.widthEnabled = false;
        s.texEnabled = false;
        list.push_back(makeFactoryPreset(
            "Broadcast Podcast Polish", "Character",
            "Clean mono spoken-word leveling with de-mudding and warm broadcast presence.", s));
    }

    // =========================================================================
    // VINTAGE & LO-FI (4)
    // =========================================================================

    // 12. Golden Tape 1974
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Vintage);
        s.cornerTR = static_cast<int>(CharacterId::Analog);
        s.cornerBL = static_cast<int>(CharacterId::Warm);
        s.cornerBR = static_cast<int>(CharacterId::LoFi);
        s.morphX = 0.28f; s.morphY = 0.34f; s.characterIntensity = 0.80f;
        s.satMode = static_cast<int>(SaturationMode::Tape);
        s.satDrive = 0.52f; s.satCharacter = 0.55f; s.satWarmth = 0.74f; s.satDensity = 0.56f; s.satMix = 0.68f;
        s.toneTilt = -0.22f; s.toneWarmth = 0.38f; s.toneAir = -0.18f;
        s.texInstability = 0.35f; s.texLoFi = 0.22f; s.texOrganic = 0.34f; s.texFilter = -0.18f; s.texMix = 0.58f;
        s.widthRoom = 0.24f;
        list.push_back(makeFactoryPreset(
            "Golden Tape 1974", "Vintage & Lo-Fi",
            "Reel-to-reel compression, warm tape saturation, and subtle flutter.", s));
    }

    // 13. Dusty Cassette Hook
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::LoFi);
        s.cornerTR = static_cast<int>(CharacterId::Vintage);
        s.cornerBL = static_cast<int>(CharacterId::Dark);
        s.cornerBR = static_cast<int>(CharacterId::Intimate);
        s.morphX = 0.24f; s.morphY = 0.22f; s.characterIntensity = 0.86f;
        s.satMode = static_cast<int>(SaturationMode::Tape);
        s.satDrive = 0.58f; s.satWarmth = 0.65f; s.satMix = 0.72f;
        s.toneTilt = -0.42f; s.toneLowMidClean = 0.20f; s.toneAir = -0.45f;
        s.texInstability = 0.55f; s.texLoFi = 0.58f; s.texOrganic = 0.42f; s.texFilter = -0.45f; s.texMix = 0.78f;
        s.widthStereo = 0.05f; s.widthMicro = 0.10f; s.widthRoom = 0.22f;
        list.push_back(makeFactoryPreset(
            "Dusty Cassette Hook", "Vintage & Lo-Fi",
            "Worn cassette wobble, soft top-end rolloff, and envelope-gated vinyl dust.", s));
    }

    // 14. AM Broadcast Vox
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Radio);
        s.cornerTR = static_cast<int>(CharacterId::Gritty);
        s.cornerBL = static_cast<int>(CharacterId::Vintage);
        s.cornerBR = static_cast<int>(CharacterId::LoFi);
        s.morphX = 0.25f; s.morphY = 0.20f; s.characterIntensity = 0.88f;
        s.satMode = static_cast<int>(SaturationMode::Asymmetric);
        s.satDrive = 0.48f; s.satMix = 0.65f;
        s.toneLowMidClean = 0.65f; s.tonePresence = 0.52f;
        s.dynMode = static_cast<int>(DynamicsMode::Character);
        s.dynAmount = 0.70f; s.dynSoftClip = 0.45f;
        s.fxEnabled = true;
        s.fxMode = static_cast<int>(CreativeMode::Radio);
        s.fxAmount = 0.68f; s.fxTone = 0.52f; s.fxMix = 0.82f;
        s.widthStereo = 0.0f; s.widthMicro = 0.0f; s.widthRoom = 0.08f;
        list.push_back(makeFactoryPreset(
            "AM Broadcast Vox", "Vintage & Lo-Fi",
            "Band-limited radio transmission grit with heavy broadcast leveling.", s));
    }

    // 15. Bedroom Indie Tape
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Vintage);
        s.cornerTR = static_cast<int>(CharacterId::Dreamy);
        s.cornerBL = static_cast<int>(CharacterId::LoFi);
        s.cornerBR = static_cast<int>(CharacterId::Intimate);
        s.morphX = 0.48f; s.morphY = 0.30f; s.characterIntensity = 0.74f;
        s.satMode = static_cast<int>(SaturationMode::Tape);
        s.satDrive = 0.38f; s.satWarmth = 0.62f; s.satMix = 0.54f;
        s.toneTilt = -0.18f; s.toneLowMidClean = 0.32f; s.toneAir = 0.12f;
        s.widthStereo = 0.38f; s.widthMicro = 0.42f; s.widthRoom = 0.38f; s.widthDoubler = 0.46f; s.widthMod = 0.34f;
        s.texInstability = 0.30f; s.texLoFi = 0.24f; s.texOrganic = 0.26f; s.texMix = 0.50f;
        list.push_back(makeFactoryPreset(
            "Bedroom Indie Tape", "Vintage & Lo-Fi",
            "Dreamy doubled indie vocals with gentle wow/flutter and soft room haze.", s));
    }

    // =========================================================================
    // WIDE & AIRY (5)
    // =========================================================================

    // 16. Cinematic Ethereal
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Cinematic);
        s.cornerTR = static_cast<int>(CharacterId::Dreamy);
        s.cornerBL = static_cast<int>(CharacterId::Airy);
        s.cornerBR = static_cast<int>(CharacterId::Hypnotic);
        s.morphX = 0.52f; s.morphY = 0.35f; s.characterIntensity = 0.82f;
        s.morphModDepth = 0.28f; s.morphModRateHz = 0.18f;
        s.satMode = static_cast<int>(SaturationMode::Tube);
        s.satDrive = 0.22f; s.satWarmth = 0.48f; s.satMix = 0.40f;
        s.toneAir = 0.58f; s.toneResonanceCtrl = 0.48f;
        s.widthStereo = 0.65f; s.widthMicro = 0.58f; s.widthRoom = 0.72f; s.widthDoubler = 0.36f; s.widthMod = 0.42f;
        list.push_back(makeFactoryPreset(
            "Cinematic Ethereal", "Wide & Airy",
            "Expansive widescreen bloom with slow morph movement and gossamer air.", s));
    }

    // 17. Hypnotic Drift
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Hypnotic);
        s.cornerTR = static_cast<int>(CharacterId::Dreamy);
        s.cornerBL = static_cast<int>(CharacterId::Dark);
        s.cornerBR = static_cast<int>(CharacterId::Futuristic);
        s.morphX = 0.40f; s.morphY = 0.32f; s.characterIntensity = 0.85f;
        s.morphModDepth = 0.45f; s.morphModRateHz = 0.28f;
        s.formantModDepth = 0.34f; s.formantModRateHz = 0.65f; s.formantMix = 0.75f;
        s.widthStereo = 0.58f; s.widthMicro = 0.50f; s.widthRoom = 0.54f; s.widthMod = 0.55f;
        s.texRhythm = 0.42f; s.texRhythmRate = 2.0f; s.texOrganic = 0.25f; s.texMix = 0.55f;
        list.push_back(makeFactoryPreset(
            "Hypnotic Drift", "Wide & Airy",
            "Evolving morph orbit paired with pulsing rhythmic texture and formant motion.", s));
    }

    // 18. Angelic Choir Layer
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Airy);
        s.cornerTR = static_cast<int>(CharacterId::Dreamy);
        s.cornerBL = static_cast<int>(CharacterId::Smooth);
        s.cornerBR = static_cast<int>(CharacterId::Cinematic);
        s.morphX = 0.48f; s.morphY = 0.24f; s.characterIntensity = 0.74f;
        s.toneAir = 0.62f; s.toneLowMidClean = 0.40f;
        s.widthStereo = 0.62f; s.widthMicro = 0.55f; s.widthRoom = 0.60f; s.widthDoubler = 0.48f; s.widthMod = 0.38f;
        s.fxEnabled = true;
        s.fxMode = static_cast<int>(CreativeMode::PitchLayer);
        s.fxAmount = 0.55f; s.fxTone = 0.68f; s.fxPitchSemi = 12.0f; s.fxMix = 0.32f;
        list.push_back(makeFactoryPreset(
            "Angelic Choir Layer", "Wide & Airy",
            "Shimmering octave-up pitch layer tucked into a wide choral halo.", s));
    }

    // 19. Wide Chorus Backing
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Smooth);
        s.cornerTR = static_cast<int>(CharacterId::Airy);
        s.cornerBL = static_cast<int>(CharacterId::Warm);
        s.cornerBR = static_cast<int>(CharacterId::Dreamy);
        s.morphX = 0.50f; s.morphY = 0.42f; s.characterIntensity = 0.65f;
        s.toneLowMidClean = 0.52f; s.tonePresence = -0.22f; s.toneAir = 0.30f;
        s.dynAmount = 0.50f; s.dynDensity = 0.45f;
        s.widthStereo = 0.72f; s.widthMicro = 0.65f; s.widthRoom = 0.42f; s.widthDoubler = 0.68f; s.widthMod = 0.52f;
        list.push_back(makeFactoryPreset(
            "Wide Chorus Backing", "Wide & Airy",
            "Tucked midrange with wide L/R doubling so stacks frame the lead vocal.", s));
    }

    // 20. Whisper Halo
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Airy);
        s.cornerTR = static_cast<int>(CharacterId::Intimate);
        s.cornerBL = static_cast<int>(CharacterId::Dreamy);
        s.cornerBR = static_cast<int>(CharacterId::Smooth);
        s.morphX = 0.36f; s.morphY = 0.34f; s.characterIntensity = 0.72f;
        s.satMode = static_cast<int>(SaturationMode::Tube);
        s.satDrive = 0.18f; s.satWarmth = 0.40f; s.satMix = 0.38f;
        s.toneTilt = 0.22f; s.toneLowMidClean = 0.58f; s.toneAir = 0.64f;
        s.dynAmount = 0.44f; s.dynDensity = 0.56f; s.dynTransient = -0.25f;
        s.widthStereo = 0.54f; s.widthMicro = 0.62f; s.widthRoom = 0.46f; s.widthDoubler = 0.42f; s.widthMod = 0.28f;
        list.push_back(makeFactoryPreset(
            "Whisper Halo", "Wide & Airy",
            "Intimate whispered doubles lifted with silky air and wide stereo spread.", s));
    }

    // =========================================================================
    // AGGRESSIVE & GRIT (3)
    // =========================================================================

    // 21. Punk Grit & Bite
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Aggressive);
        s.cornerTR = static_cast<int>(CharacterId::Gritty);
        s.cornerBL = static_cast<int>(CharacterId::Powerful);
        s.cornerBR = static_cast<int>(CharacterId::Metallic);
        s.morphX = 0.38f; s.morphY = 0.25f; s.characterIntensity = 0.88f;
        s.satMode = static_cast<int>(SaturationMode::HardClip);
        s.satDrive = 0.72f; s.satCharacter = 0.68f; s.satDensity = 0.62f; s.satMix = 0.72f;
        s.toneTilt = 0.24f; s.tonePresence = 0.55f; s.toneResonanceCtrl = 0.22f;
        s.formantThroat = 0.48f;
        s.dynMode = static_cast<int>(DynamicsMode::Character);
        s.dynAmount = 0.74f; s.dynTransient = 0.45f; s.dynSoftClip = 0.58f;
        list.push_back(makeFactoryPreset(
            "Punk Grit & Bite", "Aggressive & Grit",
            "Snarling clipped overdrive, throat growl, and aggressive transient snap.", s));
    }

    // 22. Shattered Distortion
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Aggressive);
        s.cornerTR = static_cast<int>(CharacterId::Metallic);
        s.cornerBL = static_cast<int>(CharacterId::Gritty);
        s.cornerBR = static_cast<int>(CharacterId::Futuristic);
        s.morphX = 0.45f; s.morphY = 0.38f; s.characterIntensity = 0.92f;
        s.satMode = static_cast<int>(SaturationMode::Asymmetric);
        s.satDrive = 0.80f; s.satCharacter = 0.78f; s.satMix = 0.78f;
        s.dynMode = static_cast<int>(DynamicsMode::Character);
        s.dynAmount = 0.78f; s.dynSoftClip = 0.65f;
        s.fxEnabled = true;
        s.fxMode = static_cast<int>(CreativeMode::Distortion);
        s.fxAmount = 0.72f; s.fxTone = 0.58f; s.fxMix = 0.62f;
        list.push_back(makeFactoryPreset(
            "Shattered Distortion", "Aggressive & Grit",
            "Parallel dual-stage distortion for industrial hooks and aggressive ad-libs.", s));
    }

    // 23. Parallel Rock Crunch
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Gritty);
        s.cornerTR = static_cast<int>(CharacterId::Powerful);
        s.cornerBL = static_cast<int>(CharacterId::Warm);
        s.cornerBR = static_cast<int>(CharacterId::Aggressive);
        s.morphX = 0.42f; s.morphY = 0.28f; s.characterIntensity = 0.78f;
        s.satMode = static_cast<int>(SaturationMode::SoftClip);
        s.satDrive = 0.58f; s.satCharacter = 0.54f; s.satWarmth = 0.46f; s.satDensity = 0.55f; s.satMix = 0.52f;
        s.toneLowMidClean = 0.38f; s.tonePresence = 0.34f; s.toneResonanceCtrl = 0.36f;
        s.formantThroat = 0.24f;
        s.dynMode = static_cast<int>(DynamicsMode::Character);
        s.dynAmount = 0.62f; s.dynDensity = 0.46f; s.dynTransient = 0.24f; s.dynParallelMix = 0.78f;
        list.push_back(makeFactoryPreset(
            "Parallel Rock Crunch", "Aggressive & Grit",
            "Blended grit and chest punch that preserves intelligibility over loud guitars.", s));
    }

    // =========================================================================
    // CREATIVE FX (5)
    // =========================================================================

    // 24. Telephone Booth
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Radio);
        s.cornerTR = static_cast<int>(CharacterId::Dark);
        s.cornerBL = static_cast<int>(CharacterId::LoFi);
        s.cornerBR = static_cast<int>(CharacterId::Gritty);
        s.morphX = 0.20f; s.morphY = 0.35f; s.characterIntensity = 0.84f;
        s.satMode = static_cast<int>(SaturationMode::SoftClip);
        s.satDrive = 0.44f; s.satMix = 0.60f;
        s.dynAmount = 0.66f; s.dynSoftClip = 0.42f;
        s.fxEnabled = true;
        s.fxMode = static_cast<int>(CreativeMode::Telephone);
        s.fxAmount = 0.78f; s.fxTone = 0.50f; s.fxMix = 0.92f;
        s.widthStereo = 0.0f; s.widthMicro = 0.0f; s.widthRoom = 0.05f;
        list.push_back(makeFactoryPreset(
            "Telephone Booth", "Creative FX",
            "Classic narrowband handset coloration with tight vocal compression.", s));
    }

    // 25. Sub-Octave Shadow
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Dark);
        s.cornerTR = static_cast<int>(CharacterId::Powerful);
        s.cornerBL = static_cast<int>(CharacterId::Cinematic);
        s.cornerBR = static_cast<int>(CharacterId::Gritty);
        s.morphX = 0.40f; s.morphY = 0.30f; s.characterIntensity = 0.80f;
        s.satMode = static_cast<int>(SaturationMode::Transformer);
        s.satDrive = 0.42f; s.satWarmth = 0.64f; s.satMix = 0.58f;
        s.formantShift = -0.22f; s.formantBody = 0.38f;
        s.fxEnabled = true;
        s.fxMode = static_cast<int>(CreativeMode::PitchLayer);
        s.fxAmount = 0.65f; s.fxTone = 0.35f; s.fxPitchSemi = -12.0f; s.fxMix = 0.46f;
        s.widthStereo = 0.30f; s.widthRoom = 0.32f;
        list.push_back(makeFactoryPreset(
            "Sub-Octave Shadow", "Creative FX",
            "Dark -12 semitone vocal sub-layer blended beneath a punchy lead.", s));
    }

    // 26. Hyperpop Formant
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Futuristic);
        s.cornerTR = static_cast<int>(CharacterId::Bright);
        s.cornerBL = static_cast<int>(CharacterId::Airy);
        s.cornerBR = static_cast<int>(CharacterId::Metallic);
        s.morphX = 0.36f; s.morphY = 0.22f; s.characterIntensity = 0.86f;
        s.satMode = static_cast<int>(SaturationMode::SoftClip);
        s.satDrive = 0.46f; s.satCharacter = 0.62f; s.satMix = 0.60f;
        s.toneTilt = 0.38f; s.tonePresence = 0.42f; s.toneAir = 0.58f;
        s.formantShift = 0.44f; s.formantSynthetic = 0.65f; s.formantMix = 0.92f;
        s.dynAmount = 0.68f; s.dynDensity = 0.55f; s.dynSoftClip = 0.45f;
        s.widthStereo = 0.42f; s.widthMicro = 0.48f; s.widthDoubler = 0.34f;
        list.push_back(makeFactoryPreset(
            "Hyperpop Formant", "Creative FX",
            "Upward vocal-tract shift, glossy synthetic sheen, and hyper-present snap.", s));
    }

    // 27. Cybernetic Resonator
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Metallic);
        s.cornerTR = static_cast<int>(CharacterId::Futuristic);
        s.cornerBL = static_cast<int>(CharacterId::Hypnotic);
        s.cornerBR = static_cast<int>(CharacterId::Dark);
        s.morphX = 0.48f; s.morphY = 0.26f; s.characterIntensity = 0.90f;
        s.formantSynthetic = 0.55f; s.formantModDepth = 0.25f; s.formantModRateHz = 1.4f;
        s.fxEnabled = true;
        s.fxMode = static_cast<int>(CreativeMode::Resonator);
        s.fxAmount = 0.74f; s.fxTone = 0.56f; s.fxMix = 0.58f;
        s.widthStereo = 0.48f; s.widthMicro = 0.44f; s.widthRoom = 0.38f;
        list.push_back(makeFactoryPreset(
            "Cybernetic Resonator", "Creative FX",
            "Tuned metallic body resonance with futuristic harmonic shimmer.", s));
    }

    // 28. Stutter Glitch Ad-Lib
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::Futuristic);
        s.cornerTR = static_cast<int>(CharacterId::Aggressive);
        s.cornerBL = static_cast<int>(CharacterId::Hypnotic);
        s.cornerBR = static_cast<int>(CharacterId::Bright);
        s.morphX = 0.35f; s.morphY = 0.35f; s.characterIntensity = 0.84f;
        s.morphModDepth = 0.35f; s.morphModRateHz = 1.2f;
        s.fxEnabled = true;
        s.fxMode = static_cast<int>(CreativeMode::Glitch);
        s.fxAmount = 0.62f; s.fxTone = 0.60f; s.fxGlitchRate = 4.0f; s.fxMix = 0.64f;
        s.widthStereo = 0.50f; s.widthMicro = 0.40f;
        list.push_back(makeFactoryPreset(
            "Stutter Glitch Ad-Lib", "Creative FX",
            "Beat-synced micro-stutter repeat engine for transitions and vocal chops.", s));
    }

    return list;
}

inline const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> cached = buildFactoryPresets();
    return cached;
}

inline int getNumFactoryPresets() noexcept
{
    return static_cast<int>(getFactoryPresets().size());
}

} // namespace anima
