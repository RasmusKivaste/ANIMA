// ==================== Source/Plugin/PluginEditor.h ====================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include "PluginProcessor.h"
#include "../UI/AnimaLookAndFeel.h"
#include "../UI/MorphPadComponent.h"
#include "../UI/MeterComponent.h"
#include "../UI/ModuleCardComponent.h"

class AnimaAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit AnimaAudioProcessorEditor(AnimaAudioProcessor& processor);
    ~AnimaAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;

    void rebuildPresetMenu();
    void loadPresetByIndex(int index);
    void promptSaveUserPreset();
    void triggerHappyAccident(float amount, const juce::String& label);
    void revertHappyAccident();
    void toggleABState();
    void copyActiveToOtherAB();

    AnimaAudioProcessor& processorRef;
    anima::ui::AnimaLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltipWindow { this, 650 };

    // Top Header Controls
    juce::TextButton prevPresetBtn   { "<" };
    juce::ComboBox   presetCombo;
    juce::TextButton nextPresetBtn   { ">" };
    juce::TextButton savePresetBtn   { "Save" };

    juce::TextButton abToggleBtn     { "A" };
    juce::TextButton abCopyBtn       { "A>B" };
    juce::TextButton undoBtn         { "Undo" };
    juce::TextButton redoBtn         { "Redo" };

    juce::ComboBox   hqCombo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> hqAttachment;

    juce::TextButton bypassBtn       { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    // Left / Right I/O Strips
    anima::ui::StereoMeterComponent        inputMeter  { "IN" };
    anima::ui::StereoMeterComponent        outputMeter { "OUT" };
    anima::ui::GainReductionMeterComponent grMeter;

    std::unique_ptr<anima::ui::LabeledKnob> inputGainKnob;
    std::unique_ptr<anima::ui::LabeledKnob> outputGainKnob;
    std::unique_ptr<anima::ui::LabeledKnob> globalMixKnob;

    // Character Morph Hero Column
    anima::ui::MorphPadComponent morphPad;
    std::unique_ptr<anima::ui::ModuleCardComponent> morphMacrosCard;

    // Happy Accidents Strip
    juce::TextButton haSubtleBtn     { "Subtle" };
    juce::TextButton haInspireBtn    { "Happy Accident" };
    juce::TextButton haWildBtn       { "Wild" };
    juce::TextButton haRevertBtn     { "Revert" };
    juce::Label      haStatusLabel;

    // 7 DSP Module Cards
    std::unique_ptr<anima::ui::ModuleCardComponent> satCard;
    std::unique_ptr<anima::ui::ModuleCardComponent> toneCard;
    std::unique_ptr<anima::ui::ModuleCardComponent> formantCard;
    std::unique_ptr<anima::ui::ModuleCardComponent> dynCard;
    std::unique_ptr<anima::ui::ModuleCardComponent> widthCard;
    std::unique_ptr<anima::ui::ModuleCardComponent> texCard;
    std::unique_ptr<anima::ui::ModuleCardComponent> fxCard;

    // Cached layout regions for custom chrome drawing
    juce::Rectangle<int> headerBarBounds;
    juce::Rectangle<int> happyAccidentsBounds;
    juce::Rectangle<int> leftIoBounds;
    juce::Rectangle<int> rightIoBounds;

    // A/B & Happy Accidents undo state
    anima::ParameterSnapshot slotA;
    anima::ParameterSnapshot slotB;
    bool isSlotB = false;

    anima::ParameterSnapshot preHappyAccidentSnap;
    bool hasHappyAccidentBackup = false;

    int lastSyncedPresetIndex = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnimaAudioProcessorEditor)
};
