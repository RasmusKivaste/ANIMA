// ==================== Source/Plugin/PluginProcessor.h ====================
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "../Core/AnimaDSPEngine.h"
#include "../Character/HappyAccidents.h"
#include "../Presets/PresetManager.h"

class AnimaAudioProcessor : public juce::AudioProcessor
{
public:
    AnimaAudioProcessor();
    ~AnimaAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ANIMA"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return presetManager.getCurrentIndex(); }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;
    juce::UndoManager undoManager;
    anima::AnimaDSPEngine dspEngine;
    anima::PresetManager presetManager;
    anima::HappyAccidentsGenerator happyAccidents;

    void applySnapshotToAPVTS(const anima::ParameterSnapshot& snap);
    anima::ParameterSnapshot readSnapshotFromAPVTS() const noexcept;

private:
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling2x;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling4x;
    std::vector<float> dryBufL, dryBufR;
    int lastReportedHqMode = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnimaAudioProcessor)
};
