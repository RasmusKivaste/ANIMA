// ==================== Source/Presets/PresetManager.h ====================
#pragma once

#include <juce_core/juce_core.h>
#include <memory>
#include <vector>
#include "../Core/AnimaParameters.h"

namespace anima
{

struct Preset
{
    juce::String      name;
    juce::String      category;
    juce::String      description;
    ParameterSnapshot snapshot;
    bool              isFactory = true;
    juce::File        file;
};

class PresetManager
{
public:
    PresetManager();

    int getNumPresets() const noexcept;
    int getCurrentIndex() const noexcept { return currentIndex; }
    void setCurrentIndex(int index) noexcept;

    const ParameterSnapshot& loadPresetByIndex(int index)
    {
        setCurrentIndex(index);
        return getCurrentPreset().snapshot;
    }

    const Preset& getPreset(int index) const;
    const Preset& getCurrentPreset() const;
    juce::String  getPresetName(int index) const;

    const std::vector<Preset>& getPresets() const noexcept { return presets; }
    juce::StringArray          getCategories() const;

    int nextPreset() noexcept;
    int previousPreset() noexcept;

    bool saveUserPreset(const juce::String& name,
                        const juce::String& category,
                        const ParameterSnapshot& snapshot,
                        const juce::String& description = {});
    bool deleteUserPreset(int index);
    void loadUserPresets();

    juce::File getUserPresetDirectory() const;

    static std::unique_ptr<juce::XmlElement> snapshotToXml(const ParameterSnapshot& snap,
                                                           const juce::String& name,
                                                           const juce::String& category,
                                                           const juce::String& description = {});

    static bool xmlToSnapshot(const juce::XmlElement& xml,
                              ParameterSnapshot& outSnap,
                              juce::String& outName,
                              juce::String& outCategory,
                              juce::String& outDescription);

private:
    void buildFactoryPresets();

    std::vector<Preset> presets;
    int currentIndex = 0;
};

} // namespace anima
