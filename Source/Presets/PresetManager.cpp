// ==================== Source/Presets/PresetManager.cpp ====================
#include "PresetManager.h"
#include <algorithm>

namespace anima
{

namespace
{
constexpr const char* kPresetXmlTag      = "AnimaPreset";
constexpr const char* kPresetExtension   = ".animapreset";
constexpr int         kPresetXmlVersion  = 1;

Preset makePreset(const juce::String& name,
                  const juce::String& category,
                  const juce::String& description,
                  const ParameterSnapshot& snap)
{
    Preset p;
    p.name        = name;
    p.category    = category;
    p.description = description;
    p.snapshot    = snap;
    p.isFactory   = true;
    return p;
}
} // namespace

PresetManager::PresetManager()
{
    buildFactoryPresets();
    loadUserPresets();
}

int PresetManager::getNumPresets() const noexcept
{
    return static_cast<int>(presets.size());
}

void PresetManager::setCurrentIndex(int index) noexcept
{
    if (presets.empty())
    {
        currentIndex = 0;
        return;
    }

    currentIndex = std::clamp(index, 0, static_cast<int>(presets.size()) - 1);
}

const Preset& PresetManager::getPreset(int index) const
{
    const auto clamped = std::clamp(index, 0, static_cast<int>(presets.size()) - 1);
    return presets[static_cast<size_t>(clamped)];
}

const Preset& PresetManager::getCurrentPreset() const
{
    return getPreset(currentIndex);
}

juce::String PresetManager::getPresetName(int index) const
{
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return {};

    return presets[static_cast<size_t>(index)].name;
}

juce::StringArray PresetManager::getCategories() const
{
    juce::StringArray categories;
    for (const auto& preset : presets)
        categories.addIfNotAlreadyThere(preset.category);
    return categories;
}

int PresetManager::nextPreset() noexcept
{
    if (presets.empty())
        return 0;

    currentIndex = (currentIndex + 1) % static_cast<int>(presets.size());
    return currentIndex;
}

int PresetManager::previousPreset() noexcept
{
    if (presets.empty())
        return 0;

    const auto count = static_cast<int>(presets.size());
    currentIndex = (currentIndex - 1 + count) % count;
    return currentIndex;
}

juce::File PresetManager::getUserPresetDirectory() const
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Aether DSP")
        .getChildFile("ANIMA")
        .getChildFile("Presets");
}

bool PresetManager::saveUserPreset(const juce::String& name,
                                   const juce::String& category,
                                   const ParameterSnapshot& snapshot,
                                   const juce::String& description)
{
    const auto trimmedName = name.trim();
    if (trimmedName.isEmpty())
        return false;

    const auto trimmedCategory = category.trim().isEmpty() ? juce::String("User") : category.trim();

    const auto dir = getUserPresetDirectory();
    if (!dir.exists() && !dir.createDirectory())
        return false;

    const auto safeFilename = juce::File::createLegalFileName(trimmedName) + kPresetExtension;
    const auto targetFile   = dir.getChildFile(safeFilename);

    auto xml = snapshotToXml(snapshot, trimmedName, trimmedCategory, description);
    if (xml == nullptr || !xml->writeTo(targetFile))
        return false;

    for (size_t i = 0; i < presets.size(); ++i)
    {
        if (!presets[i].isFactory && presets[i].file == targetFile)
        {
            presets[i].name        = trimmedName;
            presets[i].category    = trimmedCategory;
            presets[i].description = description;
            presets[i].snapshot    = snapshot;
            currentIndex           = static_cast<int>(i);
            return true;
        }
    }

    Preset userPreset;
    userPreset.name        = trimmedName;
    userPreset.category    = trimmedCategory;
    userPreset.description = description;
    userPreset.snapshot    = snapshot;
    userPreset.isFactory   = false;
    userPreset.file        = targetFile;

    presets.push_back(std::move(userPreset));
    currentIndex = static_cast<int>(presets.size()) - 1;
    return true;
}

bool PresetManager::deleteUserPreset(int index)
{
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return false;

    const auto idx = static_cast<size_t>(index);
    if (presets[idx].isFactory)
        return false;

    if (presets[idx].file.existsAsFile())
        presets[idx].file.deleteFile();

    presets.erase(presets.begin() + static_cast<std::ptrdiff_t>(idx));
    setCurrentIndex(std::min(currentIndex, static_cast<int>(presets.size()) - 1));
    return true;
}

void PresetManager::loadUserPresets()
{
    presets.erase(std::remove_if(presets.begin(), presets.end(),
                                 [](const Preset& p) { return !p.isFactory; }),
                  presets.end());

    const auto dir = getUserPresetDirectory();
    if (!dir.isDirectory())
        return;

    auto files = dir.findChildFiles(juce::File::findFiles, false, juce::String("*") + kPresetExtension);
    files.sort();

    for (const auto& file : files)
    {
        auto xml = juce::XmlDocument::parse(file);
        if (xml == nullptr)
            continue;

        Preset loaded;
        loaded.isFactory = false;
        loaded.file      = file;

        if (xmlToSnapshot(*xml, loaded.snapshot, loaded.name, loaded.category, loaded.description))
        {
            if (loaded.name.isEmpty())
                loaded.name = file.getFileNameWithoutExtension();
            if (loaded.category.isEmpty())
                loaded.category = "User";

            presets.push_back(std::move(loaded));
        }
    }

    setCurrentIndex(currentIndex);
}

std::unique_ptr<juce::XmlElement> PresetManager::snapshotToXml(const ParameterSnapshot& snap,
                                                               const juce::String& name,
                                                               const juce::String& category,
                                                               const juce::String& description)
{
    auto xml = std::make_unique<juce::XmlElement>(kPresetXmlTag);
    xml->setAttribute("version", kPresetXmlVersion);
    xml->setAttribute("name", name);
    xml->setAttribute("category", category);
    xml->setAttribute("description", description);

    // Global
    xml->setAttribute(ParamIDs::bypass,             snap.bypass);
    xml->setAttribute(ParamIDs::inputGainDb,        static_cast<double>(snap.inputGainDb));
    xml->setAttribute(ParamIDs::outputGainDb,       static_cast<double>(snap.outputGainDb));
    xml->setAttribute(ParamIDs::globalMix,          static_cast<double>(snap.globalMix));
    xml->setAttribute(ParamIDs::hqMode,             snap.hqMode);

    // Character Morph Engine
    xml->setAttribute(ParamIDs::cornerTL,           snap.cornerTL);
    xml->setAttribute(ParamIDs::cornerTR,           snap.cornerTR);
    xml->setAttribute(ParamIDs::cornerBL,           snap.cornerBL);
    xml->setAttribute(ParamIDs::cornerBR,           snap.cornerBR);
    xml->setAttribute(ParamIDs::morphX,             static_cast<double>(snap.morphX));
    xml->setAttribute(ParamIDs::morphY,             static_cast<double>(snap.morphY));
    xml->setAttribute(ParamIDs::characterIntensity, static_cast<double>(snap.characterIntensity));
    xml->setAttribute(ParamIDs::morphModDepth,      static_cast<double>(snap.morphModDepth));
    xml->setAttribute(ParamIDs::morphModRateHz,     static_cast<double>(snap.morphModRateHz));

    // Module A: Saturation
    xml->setAttribute(ParamIDs::satEnabled,         snap.satEnabled);
    xml->setAttribute(ParamIDs::satMode,            snap.satMode);
    xml->setAttribute(ParamIDs::satDrive,           static_cast<double>(snap.satDrive));
    xml->setAttribute(ParamIDs::satCharacter,       static_cast<double>(snap.satCharacter));
    xml->setAttribute(ParamIDs::satWarmth,          static_cast<double>(snap.satWarmth));
    xml->setAttribute(ParamIDs::satDensity,         static_cast<double>(snap.satDensity));
    xml->setAttribute(ParamIDs::satMix,             static_cast<double>(snap.satMix));
    xml->setAttribute(ParamIDs::satOutputDb,        static_cast<double>(snap.satOutputDb));
    xml->setAttribute(ParamIDs::satMultiband,       snap.satMultiband);

    // Module B: Vocal Tone
    xml->setAttribute(ParamIDs::toneEnabled,        snap.toneEnabled);
    xml->setAttribute(ParamIDs::toneTilt,           static_cast<double>(snap.toneTilt));
    xml->setAttribute(ParamIDs::toneWarmth,         static_cast<double>(snap.toneWarmth));
    xml->setAttribute(ParamIDs::toneLowMidClean,    static_cast<double>(snap.toneLowMidClean));
    xml->setAttribute(ParamIDs::toneResonanceCtrl,  static_cast<double>(snap.toneResonanceCtrl));
    xml->setAttribute(ParamIDs::tonePresence,       static_cast<double>(snap.tonePresence));
    xml->setAttribute(ParamIDs::toneAir,            static_cast<double>(snap.toneAir));
    xml->setAttribute(ParamIDs::toneHarmonicBal,    static_cast<double>(snap.toneHarmonicBal));

    // Module C: Formant
    xml->setAttribute(ParamIDs::formantEnabled,     snap.formantEnabled);
    xml->setAttribute(ParamIDs::formantShift,       static_cast<double>(snap.formantShift));
    xml->setAttribute(ParamIDs::formantBody,        static_cast<double>(snap.formantBody));
    xml->setAttribute(ParamIDs::formantNasal,       static_cast<double>(snap.formantNasal));
    xml->setAttribute(ParamIDs::formantThroat,      static_cast<double>(snap.formantThroat));
    xml->setAttribute(ParamIDs::formantSynthetic,   static_cast<double>(snap.formantSynthetic));
    xml->setAttribute(ParamIDs::formantModDepth,    static_cast<double>(snap.formantModDepth));
    xml->setAttribute(ParamIDs::formantModRateHz,   static_cast<double>(snap.formantModRateHz));
    xml->setAttribute(ParamIDs::formantMix,         static_cast<double>(snap.formantMix));

    // Module D: Dynamics
    xml->setAttribute(ParamIDs::dynEnabled,         snap.dynEnabled);
    xml->setAttribute(ParamIDs::dynMode,            snap.dynMode);
    xml->setAttribute(ParamIDs::dynAmount,          static_cast<double>(snap.dynAmount));
    xml->setAttribute(ParamIDs::dynDensity,         static_cast<double>(snap.dynDensity));
    xml->setAttribute(ParamIDs::dynTransient,       static_cast<double>(snap.dynTransient));
    xml->setAttribute(ParamIDs::dynSoftClip,        static_cast<double>(snap.dynSoftClip));
    xml->setAttribute(ParamIDs::dynParallelMix,     static_cast<double>(snap.dynParallelMix));

    // Module E: Width & Space
    xml->setAttribute(ParamIDs::widthEnabled,       snap.widthEnabled);
    xml->setAttribute(ParamIDs::widthStereo,        static_cast<double>(snap.widthStereo));
    xml->setAttribute(ParamIDs::widthMicro,         static_cast<double>(snap.widthMicro));
    xml->setAttribute(ParamIDs::widthRoom,          static_cast<double>(snap.widthRoom));
    xml->setAttribute(ParamIDs::widthDoubler,       static_cast<double>(snap.widthDoubler));
    xml->setAttribute(ParamIDs::widthMod,           static_cast<double>(snap.widthMod));

    // Module F: Texture
    xml->setAttribute(ParamIDs::texEnabled,         snap.texEnabled);
    xml->setAttribute(ParamIDs::texInstability,     static_cast<double>(snap.texInstability));
    xml->setAttribute(ParamIDs::texLoFi,            static_cast<double>(snap.texLoFi));
    xml->setAttribute(ParamIDs::texOrganic,         static_cast<double>(snap.texOrganic));
    xml->setAttribute(ParamIDs::texRhythm,          static_cast<double>(snap.texRhythm));
    xml->setAttribute(ParamIDs::texRhythmRate,      static_cast<double>(snap.texRhythmRate));
    xml->setAttribute(ParamIDs::texFilter,          static_cast<double>(snap.texFilter));
    xml->setAttribute(ParamIDs::texMix,             static_cast<double>(snap.texMix));

    // Module G: Creative FX
    xml->setAttribute(ParamIDs::fxEnabled,          snap.fxEnabled);
    xml->setAttribute(ParamIDs::fxMode,             snap.fxMode);
    xml->setAttribute(ParamIDs::fxAmount,           static_cast<double>(snap.fxAmount));
    xml->setAttribute(ParamIDs::fxTone,             static_cast<double>(snap.fxTone));
    xml->setAttribute(ParamIDs::fxPitchSemi,        static_cast<double>(snap.fxPitchSemi));
    xml->setAttribute(ParamIDs::fxGlitchRate,       static_cast<double>(snap.fxGlitchRate));
    xml->setAttribute(ParamIDs::fxMix,              static_cast<double>(snap.fxMix));

    return xml;
}

bool PresetManager::xmlToSnapshot(const juce::XmlElement& xml,
                                  ParameterSnapshot& outSnap,
                                  juce::String& outName,
                                  juce::String& outCategory,
                                  juce::String& outDescription)
{
    if (!xml.hasTagName(kPresetXmlTag))
        return false;

    ParameterSnapshot s;

    outName        = xml.getStringAttribute("name", "Untitled");
    outCategory    = xml.getStringAttribute("category", "User");
    outDescription = xml.getStringAttribute("description", {});

    auto getF = [&xml](const char* id, float def) -> float
    {
        return static_cast<float>(xml.getDoubleAttribute(id, static_cast<double>(def)));
    };

    // Global
    s.bypass             = xml.getBoolAttribute(ParamIDs::bypass, s.bypass);
    s.inputGainDb        = getF(ParamIDs::inputGainDb, s.inputGainDb);
    s.outputGainDb       = getF(ParamIDs::outputGainDb, s.outputGainDb);
    s.globalMix          = getF(ParamIDs::globalMix, s.globalMix);
    s.hqMode             = xml.getIntAttribute(ParamIDs::hqMode, s.hqMode);

    // Character Morph Engine
    s.cornerTL           = xml.getIntAttribute(ParamIDs::cornerTL, s.cornerTL);
    s.cornerTR           = xml.getIntAttribute(ParamIDs::cornerTR, s.cornerTR);
    s.cornerBL           = xml.getIntAttribute(ParamIDs::cornerBL, s.cornerBL);
    s.cornerBR           = xml.getIntAttribute(ParamIDs::cornerBR, s.cornerBR);
    s.morphX             = getF(ParamIDs::morphX, s.morphX);
    s.morphY             = getF(ParamIDs::morphY, s.morphY);
    s.characterIntensity = getF(ParamIDs::characterIntensity, s.characterIntensity);
    s.morphModDepth      = getF(ParamIDs::morphModDepth, s.morphModDepth);
    s.morphModRateHz     = getF(ParamIDs::morphModRateHz, s.morphModRateHz);

    // Module A: Saturation
    s.satEnabled         = xml.getBoolAttribute(ParamIDs::satEnabled, s.satEnabled);
    s.satMode            = xml.getIntAttribute(ParamIDs::satMode, s.satMode);
    s.satDrive           = getF(ParamIDs::satDrive, s.satDrive);
    s.satCharacter       = getF(ParamIDs::satCharacter, s.satCharacter);
    s.satWarmth          = getF(ParamIDs::satWarmth, s.satWarmth);
    s.satDensity         = getF(ParamIDs::satDensity, s.satDensity);
    s.satMix             = getF(ParamIDs::satMix, s.satMix);
    s.satOutputDb        = getF(ParamIDs::satOutputDb, s.satOutputDb);
    s.satMultiband       = xml.getBoolAttribute(ParamIDs::satMultiband, s.satMultiband);

    // Module B: Vocal Tone
    s.toneEnabled        = xml.getBoolAttribute(ParamIDs::toneEnabled, s.toneEnabled);
    s.toneTilt           = getF(ParamIDs::toneTilt, s.toneTilt);
    s.toneWarmth         = getF(ParamIDs::toneWarmth, s.toneWarmth);
    s.toneLowMidClean    = getF(ParamIDs::toneLowMidClean, s.toneLowMidClean);
    s.toneResonanceCtrl  = getF(ParamIDs::toneResonanceCtrl, s.toneResonanceCtrl);
    s.tonePresence       = getF(ParamIDs::tonePresence, s.tonePresence);
    s.toneAir            = getF(ParamIDs::toneAir, s.toneAir);
    s.toneHarmonicBal    = getF(ParamIDs::toneHarmonicBal, s.toneHarmonicBal);

    // Module C: Formant
    s.formantEnabled     = xml.getBoolAttribute(ParamIDs::formantEnabled, s.formantEnabled);
    s.formantShift       = getF(ParamIDs::formantShift, s.formantShift);
    s.formantBody        = getF(ParamIDs::formantBody, s.formantBody);
    s.formantNasal       = getF(ParamIDs::formantNasal, s.formantNasal);
    s.formantThroat      = getF(ParamIDs::formantThroat, s.formantThroat);
    s.formantSynthetic   = getF(ParamIDs::formantSynthetic, s.formantSynthetic);
    s.formantModDepth    = getF(ParamIDs::formantModDepth, s.formantModDepth);
    s.formantModRateHz   = getF(ParamIDs::formantModRateHz, s.formantModRateHz);
    s.formantMix         = getF(ParamIDs::formantMix, s.formantMix);

    // Module D: Dynamics
    s.dynEnabled         = xml.getBoolAttribute(ParamIDs::dynEnabled, s.dynEnabled);
    s.dynMode            = xml.getIntAttribute(ParamIDs::dynMode, s.dynMode);
    s.dynAmount          = getF(ParamIDs::dynAmount, s.dynAmount);
    s.dynDensity         = getF(ParamIDs::dynDensity, s.dynDensity);
    s.dynTransient       = getF(ParamIDs::dynTransient, s.dynTransient);
    s.dynSoftClip        = getF(ParamIDs::dynSoftClip, s.dynSoftClip);
    s.dynParallelMix     = getF(ParamIDs::dynParallelMix, s.dynParallelMix);

    // Module E: Width & Space
    s.widthEnabled       = xml.getBoolAttribute(ParamIDs::widthEnabled, s.widthEnabled);
    s.widthStereo        = getF(ParamIDs::widthStereo, s.widthStereo);
    s.widthMicro         = getF(ParamIDs::widthMicro, s.widthMicro);
    s.widthRoom          = getF(ParamIDs::widthRoom, s.widthRoom);
    s.widthDoubler       = getF(ParamIDs::widthDoubler, s.widthDoubler);
    s.widthMod           = getF(ParamIDs::widthMod, s.widthMod);

    // Module F: Texture
    s.texEnabled         = xml.getBoolAttribute(ParamIDs::texEnabled, s.texEnabled);
    s.texInstability     = getF(ParamIDs::texInstability, s.texInstability);
    s.texLoFi            = getF(ParamIDs::texLoFi, s.texLoFi);
    s.texOrganic         = getF(ParamIDs::texOrganic, s.texOrganic);
    s.texRhythm          = getF(ParamIDs::texRhythm, s.texRhythm);
    s.texRhythmRate      = getF(ParamIDs::texRhythmRate, s.texRhythmRate);
    s.texFilter          = getF(ParamIDs::texFilter, s.texFilter);
    s.texMix             = getF(ParamIDs::texMix, s.texMix);

    // Module G: Creative FX
    s.fxEnabled          = xml.getBoolAttribute(ParamIDs::fxEnabled, s.fxEnabled);
    s.fxMode             = xml.getIntAttribute(ParamIDs::fxMode, s.fxMode);
    s.fxAmount           = getF(ParamIDs::fxAmount, s.fxAmount);
    s.fxTone             = getF(ParamIDs::fxTone, s.fxTone);
    s.fxPitchSemi        = getF(ParamIDs::fxPitchSemi, s.fxPitchSemi);
    s.fxGlitchRate       = getF(ParamIDs::fxGlitchRate, s.fxGlitchRate);
    s.fxMix              = getF(ParamIDs::fxMix, s.fxMix);

    outSnap = s;
    return true;
}

void PresetManager::buildFactoryPresets()
{
    presets.clear();
    presets.reserve(24);

    // 1. Default Init
    {
        ParameterSnapshot s;
        presets.push_back(makePreset("Init — Vocal Studio", "Lead Vocal",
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
        presets.push_back(makePreset("Velvet Tube Lead", "Lead Vocal",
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
        presets.push_back(makePreset("Modern Pop Air", "Lead Vocal",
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
        presets.push_back(makePreset("Intimate Studio Close", "Lead Vocal",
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
        presets.push_back(makePreset("Radio Ready Glue", "Lead Vocal",
                                     "Punchy transformer weight and glued dynamics that sit on top of dense mixes.", s));
    }

    // 6. Analog Console Warmth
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
        presets.push_back(makePreset("Analog Console Warmth", "Lead Vocal",
                                     "Rich desk harmonics and subtle organic drift without clouding clarity.", s));
    }

    // 7. Silky R&B Pocket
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
        presets.push_back(makePreset("Silky R&B Pocket", "Character",
                                     "Creamy smoothed transients, warm chest body, and satin room bloom.", s));
    }

    // 8. Dark Neo-Soul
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
        presets.push_back(makePreset("Dark Neo-Soul", "Character",
                                     "Smoky tape-soaked tone with relaxed highs and gentle pitch drift.", s));
    }

    // 9. Deep Baritone Shift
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
        presets.push_back(makePreset("Deep Baritone Shift", "Character",
                                     "Downward vocal tract shift with resonant chest authority.", s));
    }

    // 10. Golden Tape 1974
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
        presets.push_back(makePreset("Golden Tape 1974", "Vintage & Lo-Fi",
                                     "Reel-to-reel compression, warm tape saturation, and subtle flutter.", s));
    }

    // 11. Dusty Cassette Hook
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
        presets.push_back(makePreset("Dusty Cassette Hook", "Vintage & Lo-Fi",
                                     "Worn cassette wobble, soft top-end rolloff, and envelope-gated vinyl dust.", s));
    }

    // 12. AM Broadcast Vox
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
        presets.push_back(makePreset("AM Broadcast Vox", "Vintage & Lo-Fi",
                                     "Band-limited radio transmission grit with heavy broadcast leveling.", s));
    }

    // 13. Cinematic Ethereal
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
        presets.push_back(makePreset("Cinematic Ethereal", "Wide & Airy",
                                     "Expansive widescreen bloom with slow morph movement and gossamer air.", s));
    }

    // 14. Hypnotic Drift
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
        presets.push_back(makePreset("Hypnotic Drift", "Wide & Airy",
                                     "Evolving morph orbit paired with pulsing rhythmic texture and formant motion.", s));
    }

    // 15. Angelic Choir Layer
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
        presets.push_back(makePreset("Angelic Choir Layer", "Wide & Airy",
                                     "Shimmering octave-up pitch layer tucked into a wide choral halo.", s));
    }

    // 16. Wide Chorus Backing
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
        presets.push_back(makePreset("Wide Chorus Backing", "Wide & Airy",
                                     "Tucked midrange with wide L/R doubling so stacks frame the lead vocal.", s));
    }

    // 17. Punk Grit & Bite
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
        presets.push_back(makePreset("Punk Grit & Bite", "Aggressive & Grit",
                                     "Snarling clipped overdrive, throat growl, and aggressive transient snap.", s));
    }

    // 18. Shattered Distortion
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
        presets.push_back(makePreset("Shattered Distortion", "Aggressive & Grit",
                                     "Parallel dual-stage distortion for industrial hooks and aggressive ad-libs.", s));
    }

    // 19. Telephone Booth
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
        presets.push_back(makePreset("Telephone Booth", "Creative FX",
                                     "Classic narrowband handset coloration with tight vocal compression.", s));
    }

    // 20. Sub-Octave Shadow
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
        presets.push_back(makePreset("Sub-Octave Shadow", "Creative FX",
                                     "Dark -12 semitone vocal sub-layer blended beneath a punchy lead.", s));
    }

    // 21. Hyperpop Formant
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
        presets.push_back(makePreset("Hyperpop Formant", "Creative FX",
                                     "Upward vocal-tract shift, glossy synthetic sheen, and hyper-present snap.", s));
    }

    // 22. Cybernetic Resonator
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
        presets.push_back(makePreset("Cybernetic Resonator", "Creative FX",
                                     "Tuned metallic body resonance with futuristic harmonic shimmer.", s));
    }

    // 23. 8-Bit Vocal Crush
    {
        ParameterSnapshot s;
        s.cornerTL = static_cast<int>(CharacterId::LoFi);
        s.cornerTR = static_cast<int>(CharacterId::Metallic);
        s.cornerBL = static_cast<int>(CharacterId::Futuristic);
        s.cornerBR = static_cast<int>(CharacterId::Gritty);
        s.morphX = 0.42f; s.morphY = 0.30f; s.characterIntensity = 0.85f;
        s.texLoFi = 0.35f; s.texRhythm = 0.25f; s.texRhythmRate = 4.0f; s.texMix = 0.45f;
        s.fxEnabled = true;
        s.fxMode = static_cast<int>(CreativeMode::BitCrush);
        s.fxAmount = 0.64f; s.fxTone = 0.48f; s.fxMix = 0.68f;
        presets.push_back(makePreset("8-Bit Vocal Crush", "Creative FX",
                                     "Crisp sample-rate and bit-depth decimation for lo-fi electronic chops.", s));
    }

    // 24. Stutter Glitch Ad-Lib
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
        presets.push_back(makePreset("Stutter Glitch Ad-Lib", "Creative FX",
                                     "Beat-synced micro-stutter repeat engine for transitions and vocal chops.", s));
    }
}

} // namespace anima
