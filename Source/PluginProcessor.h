#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "InstrumentModel.h"
#include "PresetManager.h"
#include "SampleBank.h"
#include "SamplerEngine.h"
#include "SessionTemplate.h"
#include <atomic>

class VLTSadalarasAudioProcessor final : public juce::AudioProcessor
{
public:
    VLTSadalarasAudioProcessor();
    ~VLTSadalarasAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    juce::MidiKeyboardState& getKeyboardState() noexcept { return keyboardState; }

    void setLibraryRoot(const juce::File& newRoot);
    juce::File getLibraryRoot() const;
    juce::File getPresetsDirectory() const;
    juce::Array<juce::File> getAvailablePresets() const;
    bool savePresetToFile(const juce::File& presetFile) const;
    bool loadPresetFromFile(const juce::File& presetFile);
    SamplingSession& getSamplingSession() noexcept { return samplingSession; }
    void reloadActiveBank();

    std::shared_ptr<LoadedInstrumentBank> getActiveBankSnapshot() const;
    bool isLoadingBank() const noexcept { return loadingBank.load(); }
    juce::File getActiveInstrumentImageFile() const;
    juce::String getLastTriggeredInfo() const;
    int getLastTriggeredMidiNote() const;
    int getLastTriggeredVariationIndex() const;
    int getActiveVoiceCount() const;
    std::shared_ptr<SampleVariation> getLastTriggeredVariation() const;
    float getOutputLevelL() const noexcept { return outputLevelL.load(); }
    float getOutputLevelR() const noexcept { return outputLevelR.load(); }
    void selectAndPreviewVariation(int midiNote, int variationIndex);
    int getManualVariationForNote(int midiNote) const;
    void setVirtualPitchBend(double normalizedMinusOneToOne);

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    static juce::File detectDefaultLibraryRoot();

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager;
    SamplingSession samplingSession;
    juce::MidiKeyboardState keyboardState;
    SampleBankLoader bankLoader;
    SadalarasSamplerEngine samplerEngine;
    juce::IIRFilter toneFilterL;
    juce::IIRFilter toneFilterR;
    double currentSampleRate = 44100.0;
    float lastToneColor = 0.0f;
    juce::Reverb reverb;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSmoothed;

    mutable juce::CriticalSection bankLock;
    juce::File libraryRoot;
    std::shared_ptr<LoadedInstrumentBank> activeBank;
    InstrumentId loadedInstrument = InstrumentId::Kendang;
    Laras loadedLaras = Laras::Slendro;
    std::atomic<bool> loadingBank { false };
    std::atomic<bool> bankReloadNeeded { true };
    std::atomic<float> outputLevelL { 0.0f };
    std::atomic<float> outputLevelR { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VLTSadalarasAudioProcessor)
};
