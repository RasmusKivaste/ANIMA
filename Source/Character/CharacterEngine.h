// ==================== Source/Character/CharacterEngine.h ====================
#pragma once

#include <algorithm>
#include <cmath>
#include "../Core/AnimaParameters.h"
#include "CharacterProfiles.h"
#include "VocalDNAAnalyzer.h"

namespace anima
{

struct MorphWeights
{
    float tl = 1.0f;
    float tr = 0.0f;
    float bl = 0.0f;
    float br = 0.0f;
};

// 4-Corner Character Morph & Vocal-DNA Adaptive Resolution Engine.
// Blends any 4 of the 18 factory Vocal Characters via the XY Morph Pad,
// drives smooth dual-axis morph modulation, and resolves the final clamped
// ParameterSnapshot fed into AnimaDSPEngine's 7 audio modules.
class CharacterEngine
{
public:
    void prepare(double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 8000.0) ? newSampleRate : 48000.0;
        reset();
    }

    void reset() noexcept
    {
        modPhaseX = 0.0;
        modPhaseY = 0.0;
        effectiveX = 0.25f;
        effectiveY = 0.20f;
        currentWeights = computeWeights(effectiveX, effectiveY);
        dominantCharacter = CharacterId::Warm;
        blendedProfile = getCharacterProfile(CharacterId::Warm);
    }

    static MorphWeights computeWeights(float x, float y) noexcept
    {
        const float cx = std::clamp(x, 0.0f, 1.0f);
        const float cy = std::clamp(y, 0.0f, 1.0f);

        MorphWeights w;
        w.tl = (1.0f - cx) * (1.0f - cy);
        w.tr = cx * (1.0f - cy);
        w.bl = (1.0f - cx) * cy;
        w.br = cx * cy;
        return w;
    }

    // Advance internal Lissajous morph LFO by one audio block and return
    // the resolved, DNA-adapted ParameterSnapshot for the 7 DSP modules.
    ParameterSnapshot process(const ParameterSnapshot& userSnap,
                              const VocalDNA& dna,
                              int numSamples = 0) noexcept
    {
        // 1. Advance smooth dual-axis morph modulation LFO
        if (numSamples > 0 && userSnap.morphModDepth > 0.0005f)
        {
            constexpr double twoPi = 6.28318530717958647692;
            const double rate = static_cast<double>(std::clamp(userSnap.morphModRateHz, 0.05f, 4.0f));
            const double dt   = static_cast<double>(numSamples) / sampleRate;

            modPhaseX += twoPi * rate * dt;
            modPhaseY += twoPi * rate * 1.37 * dt; // irrational ratio avoids rigid circle loops

            if (modPhaseX >= twoPi * 1024.0) modPhaseX -= twoPi * 1024.0;
            if (modPhaseY >= twoPi * 1024.0) modPhaseY -= twoPi * 1024.0;
        }

        const float modRadius = std::clamp(userSnap.morphModDepth, 0.0f, 1.0f) * 0.22f;
        const float modOffsetX = (modRadius > 0.0001f) ? (static_cast<float>(std::cos(modPhaseX)) * modRadius) : 0.0f;
        const float modOffsetY = (modRadius > 0.0001f) ? (static_cast<float>(std::sin(modPhaseY)) * modRadius) : 0.0f;

        effectiveX = std::clamp(userSnap.morphX + modOffsetX, 0.0f, 1.0f);
        effectiveY = std::clamp(userSnap.morphY + modOffsetY, 0.0f, 1.0f);

        // 2. Bilinear blend of the 4 corner CharacterProfiles
        currentWeights = computeWeights(effectiveX, effectiveY);

        const auto& pTL = getCharacterProfile(userSnap.cornerTL);
        const auto& pTR = getCharacterProfile(userSnap.cornerTR);
        const auto& pBL = getCharacterProfile(userSnap.cornerBL);
        const auto& pBR = getCharacterProfile(userSnap.cornerBR);

        blendedProfile = blendProfiles(pTL, pTR, pBL, pBR, currentWeights);
        dominantCharacter = findDominantCharacter(userSnap, currentWeights);

        // 3. Apply character offsets scaled by characterIntensity
        const float intensity = std::clamp(userSnap.characterIntensity, 0.0f, 1.0f);
        if (intensity <= 0.0005f)
            return userSnap;

        // Smooth musical response curve (gentle low end, full authority at top)
        const float k = intensity * (0.65f + 0.35f * intensity);

        ParameterSnapshot out = userSnap;
        out.morphX = effectiveX;
        out.morphY = effectiveY;

        // Vocal DNA adaptive protection scalars
        const float harshAdapt = dna.harshness * blendedProfile.dnaDeHarshSensitivity * k;
        const float mudAdapt   = dna.muddiness * blendedProfile.dnaDeMudSensitivity * k;
        const float sibProtect = dna.sibilance * blendedProfile.dnaAirProtect * k;

        // Module A: Saturation
        out.satDrive     = std::clamp(out.satDrive     + blendedProfile.satDrive     * k - sibProtect * 0.08f, 0.0f, 1.0f);
        out.satCharacter = std::clamp(out.satCharacter + blendedProfile.satCharacter * k,                      0.0f, 1.0f);
        out.satWarmth    = std::clamp(out.satWarmth    + blendedProfile.satWarmth    * k,                      0.0f, 1.0f);
        out.satDensity   = std::clamp(out.satDensity   + blendedProfile.satDensity   * k,                      0.0f, 1.0f);
        out.satMix       = std::clamp(out.satMix       + blendedProfile.satMix       * k,                      0.0f, 1.0f);

        // Module B: Vocal Tone (with DNA harshness & mud protection)
        out.toneTilt          = std::clamp(out.toneTilt          + blendedProfile.toneTilt          * k,                        -1.0f, 1.0f);
        out.toneWarmth        = std::clamp(out.toneWarmth        + blendedProfile.toneWarmth        * k - mudAdapt * 0.14f,     -1.0f, 1.0f);
        out.toneLowMidClean   = std::clamp(out.toneLowMidClean   + blendedProfile.toneLowMidClean   * k + mudAdapt * 0.25f,      0.0f, 1.0f);
        out.toneResonanceCtrl = std::clamp(out.toneResonanceCtrl + blendedProfile.toneResonanceCtrl * k + harshAdapt * 0.30f,    0.0f, 1.0f);
        out.tonePresence      = std::clamp(out.tonePresence      + blendedProfile.tonePresence      * k - harshAdapt * 0.18f,   -1.0f, 1.0f);
        out.toneAir           = std::clamp(out.toneAir           + blendedProfile.toneAir           * k - sibProtect * 0.22f,   -1.0f, 1.0f);
        out.toneHarmonicBal   = std::clamp(out.toneHarmonicBal   + blendedProfile.toneHarmonicBal   * k,                        -1.0f, 1.0f);

        // Module C: Formant
        out.formantShift     = std::clamp(out.formantShift     + blendedProfile.formantShift     * k, -1.0f, 1.0f);
        out.formantBody      = std::clamp(out.formantBody      + blendedProfile.formantBody      * k, -1.0f, 1.0f);
        out.formantNasal     = std::clamp(out.formantNasal     + blendedProfile.formantNasal     * k, -1.0f, 1.0f);
        out.formantThroat    = std::clamp(out.formantThroat    + blendedProfile.formantThroat    * k,  0.0f, 1.0f);
        out.formantSynthetic = std::clamp(out.formantSynthetic + blendedProfile.formantSynthetic * k,  0.0f, 1.0f);

        // Module D: Dynamics
        out.dynAmount    = std::clamp(out.dynAmount    + blendedProfile.dynAmount    * k,  0.0f, 1.0f);
        out.dynDensity   = std::clamp(out.dynDensity   + blendedProfile.dynDensity   * k,  0.0f, 1.0f);
        out.dynTransient = std::clamp(out.dynTransient + blendedProfile.dynTransient * k, -1.0f, 1.0f);
        out.dynSoftClip  = std::clamp(out.dynSoftClip  + blendedProfile.dynSoftClip  * k,  0.0f, 1.0f);

        // Module E: Width & Space
        out.widthStereo  = std::clamp(out.widthStereo  + blendedProfile.widthStereo  * k, 0.0f, 1.0f);
        out.widthMicro   = std::clamp(out.widthMicro   + blendedProfile.widthMicro   * k, 0.0f, 1.0f);
        out.widthRoom    = std::clamp(out.widthRoom    + blendedProfile.widthRoom    * k, 0.0f, 1.0f);
        out.widthDoubler = std::clamp(out.widthDoubler + blendedProfile.widthDoubler * k, 0.0f, 1.0f);
        out.widthMod     = std::clamp(out.widthMod     + blendedProfile.widthMod     * k, 0.0f, 1.0f);

        // Module F: Texture
        out.texInstability = std::clamp(out.texInstability + blendedProfile.texInstability * k,  0.0f, 1.0f);
        out.texLoFi        = std::clamp(out.texLoFi        + blendedProfile.texLoFi        * k,  0.0f, 1.0f);
        out.texOrganic     = std::clamp(out.texOrganic     + blendedProfile.texOrganic     * k,  0.0f, 1.0f);
        out.texRhythm      = std::clamp(out.texRhythm      + blendedProfile.texRhythm      * k,  0.0f, 1.0f);
        out.texFilter      = std::clamp(out.texFilter      + blendedProfile.texFilter      * k, -1.0f, 1.0f);
        out.texMix         = std::clamp(out.texMix         + blendedProfile.texMix         * k,  0.0f, 1.0f);

        // Module G: Creative FX (only modulates when Creative FX is enabled)
        if (out.fxEnabled)
        {
            out.fxAmount = std::clamp(out.fxAmount + blendedProfile.fxAmount * k, 0.0f, 1.0f);
            out.fxTone   = std::clamp(out.fxTone   + blendedProfile.fxTone   * k, 0.0f, 1.0f);
            out.fxMix    = std::clamp(out.fxMix    + blendedProfile.fxMix    * k, 0.0f, 1.0f);
        }

        return out;
    }

    ParameterSnapshot process(const ParameterSnapshot& userSnap, int numSamples = 0) noexcept
    {
        return process(userSnap, VocalDNA{}, numSamples);
    }

    float                   getEffectiveMorphX()    const noexcept { return effectiveX; }
    float                   getEffectiveMorphY()    const noexcept { return effectiveY; }
    MorphWeights            getCurrentWeights()     const noexcept { return currentWeights; }
    CharacterId             getDominantCharacter()  const noexcept { return dominantCharacter; }
    const CharacterProfile& getBlendedProfile()     const noexcept { return blendedProfile; }

private:
    static CharacterProfile blendProfiles(const CharacterProfile& tl,
                                          const CharacterProfile& tr,
                                          const CharacterProfile& bl,
                                          const CharacterProfile& br,
                                          const MorphWeights& w) noexcept
    {
        auto b = [&](float vTL, float vTR, float vBL, float vBR) noexcept -> float
        {
            return vTL * w.tl + vTR * w.tr + vBL * w.bl + vBR * w.br;
        };

        CharacterProfile p;
        p.satDrive          = b(tl.satDrive,          tr.satDrive,          bl.satDrive,          br.satDrive);
        p.satCharacter      = b(tl.satCharacter,      tr.satCharacter,      bl.satCharacter,      br.satCharacter);
        p.satWarmth         = b(tl.satWarmth,         tr.satWarmth,         bl.satWarmth,         br.satWarmth);
        p.satDensity        = b(tl.satDensity,        tr.satDensity,        bl.satDensity,        br.satDensity);
        p.satMix            = b(tl.satMix,            tr.satMix,            bl.satMix,            br.satMix);

        p.toneTilt          = b(tl.toneTilt,          tr.toneTilt,          bl.toneTilt,          br.toneTilt);
        p.toneWarmth        = b(tl.toneWarmth,        tr.toneWarmth,        bl.toneWarmth,        br.toneWarmth);
        p.toneLowMidClean   = b(tl.toneLowMidClean,   tr.toneLowMidClean,   bl.toneLowMidClean,   br.toneLowMidClean);
        p.toneResonanceCtrl = b(tl.toneResonanceCtrl, tr.toneResonanceCtrl, bl.toneResonanceCtrl, br.toneResonanceCtrl);
        p.tonePresence      = b(tl.tonePresence,      tr.tonePresence,      bl.tonePresence,      br.tonePresence);
        p.toneAir           = b(tl.toneAir,           tr.toneAir,           bl.toneAir,           br.toneAir);
        p.toneHarmonicBal   = b(tl.toneHarmonicBal,   tr.toneHarmonicBal,   bl.toneHarmonicBal,   br.toneHarmonicBal);

        p.formantShift      = b(tl.formantShift,      tr.formantShift,      bl.formantShift,      br.formantShift);
        p.formantBody       = b(tl.formantBody,       tr.formantBody,       bl.formantBody,       br.formantBody);
        p.formantNasal      = b(tl.formantNasal,      tr.formantNasal,      bl.formantNasal,      br.formantNasal);
        p.formantThroat     = b(tl.formantThroat,     tr.formantThroat,     bl.formantThroat,     br.formantThroat);
        p.formantSynthetic  = b(tl.formantSynthetic,  tr.formantSynthetic,  bl.formantSynthetic,  br.formantSynthetic);

        p.dynAmount         = b(tl.dynAmount,         tr.dynAmount,         bl.dynAmount,         br.dynAmount);
        p.dynDensity        = b(tl.dynDensity,        tr.dynDensity,        bl.dynDensity,        br.dynDensity);
        p.dynTransient      = b(tl.dynTransient,      tr.dynTransient,      bl.dynTransient,      br.dynTransient);
        p.dynSoftClip       = b(tl.dynSoftClip,       tr.dynSoftClip,       bl.dynSoftClip,       br.dynSoftClip);

        p.widthStereo       = b(tl.widthStereo,       tr.widthStereo,       bl.widthStereo,       br.widthStereo);
        p.widthMicro        = b(tl.widthMicro,        tr.widthMicro,        bl.widthMicro,        br.widthMicro);
        p.widthRoom         = b(tl.widthRoom,         tr.widthRoom,         bl.widthRoom,         br.widthRoom);
        p.widthDoubler      = b(tl.widthDoubler,      tr.widthDoubler,      bl.widthDoubler,      br.widthDoubler);
        p.widthMod          = b(tl.widthMod,          tr.widthMod,          bl.widthMod,          br.widthMod);

        p.texInstability    = b(tl.texInstability,    tr.texInstability,    bl.texInstability,    br.texInstability);
        p.texLoFi           = b(tl.texLoFi,           tr.texLoFi,           bl.texLoFi,           br.texLoFi);
        p.texOrganic        = b(tl.texOrganic,        tr.texOrganic,        bl.texOrganic,        br.texOrganic);
        p.texRhythm         = b(tl.texRhythm,         tr.texRhythm,         bl.texRhythm,         br.texRhythm);
        p.texFilter         = b(tl.texFilter,         tr.texFilter,         bl.texFilter,         br.texFilter);
        p.texMix            = b(tl.texMix,            tr.texMix,            bl.texMix,            br.texMix);

        p.fxAmount          = b(tl.fxAmount,          tr.fxAmount,          bl.fxAmount,          br.fxAmount);
        p.fxTone            = b(tl.fxTone,            tr.fxTone,            bl.fxTone,            br.fxTone);
        p.fxMix             = b(tl.fxMix,             tr.fxMix,             bl.fxMix,             br.fxMix);

        p.dnaDeHarshSensitivity = b(tl.dnaDeHarshSensitivity, tr.dnaDeHarshSensitivity, bl.dnaDeHarshSensitivity, br.dnaDeHarshSensitivity);
        p.dnaDeMudSensitivity   = b(tl.dnaDeMudSensitivity,   tr.dnaDeMudSensitivity,   bl.dnaDeMudSensitivity,   br.dnaDeMudSensitivity);
        p.dnaAirProtect         = b(tl.dnaAirProtect,         tr.dnaAirProtect,         bl.dnaAirProtect,         br.dnaAirProtect);

        return p;
    }

    static CharacterId findDominantCharacter(const ParameterSnapshot& snap, const MorphWeights& w) noexcept
    {
        float bestW = w.tl;
        int bestId  = snap.cornerTL;

        if (w.tr > bestW) { bestW = w.tr; bestId = snap.cornerTR; }
        if (w.bl > bestW) { bestW = w.bl; bestId = snap.cornerBL; }
        if (w.br > bestW) { bestId = snap.cornerBR; }

        return static_cast<CharacterId>(std::clamp(bestId, 0, kNumFactoryCharacters - 1));
    }

    double sampleRate = 48000.0;
    double modPhaseX  = 0.0;
    double modPhaseY  = 0.0;

    float effectiveX = 0.25f;
    float effectiveY = 0.20f;
    MorphWeights currentWeights;
    CharacterId dominantCharacter = CharacterId::Warm;
    CharacterProfile blendedProfile;
};

} // namespace anima
