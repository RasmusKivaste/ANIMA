// ==================== Source/Presets/PresetManager.cpp ====================
#include "PresetManager.h"
#include "FactoryPresets.h"
#include <algorithm>

namespace anima
{

namespace
{
constexpr const char* kPresetXmlTag     = "AnimaPreset";
constexpr const char* kPresetExtension  = ".animapreset";
constexpr int         kPresetXmlVersion = 1;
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

    const auto& factory = getFactoryPresets();
    presets.reserve(factory.size());

    for (const auto& fp : factory)
    {
        Preset p;
        p.name        = juce::String(fp.name.data(), fp.name.size());
        p.category    = juce::String(fp.category.data(), fp.category.size());
        p.description = juce::String(fp.description.data(), fp.description.size());
        p.snapshot    = fp.snapshot;
        p.isFactory   = true;
        presets.push_back(std::move(p));
    }
}

} // namespace anima
