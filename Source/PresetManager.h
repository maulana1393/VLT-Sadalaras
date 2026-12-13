#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

class PresetManager
{
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState& apvtsRef);

    void ensureFactoryPresets(const juce::File& presetsDir);
    juce::Array<juce::File> listPresets(const juce::File& presetsDir) const;
    bool savePreset(const juce::File& presetFile,
                    const juce::StringArray* activePadOrder = nullptr,
                    const juce::String& lainnyaAlat = {}) const;
    bool loadPreset(const juce::File& presetFile,
                    juce::StringArray* outPadOrder = nullptr,
                    bool* outHasPadOrder = nullptr,
                    juce::String* outLainnyaAlat = nullptr,
                    bool* outHasLainnyaAlat = nullptr);

private:
    void writeFactoryPresetIfMissing(const juce::File& presetsDir,
                                     const juce::String& fileName,
                                     int instrumentIdx, int larasIdx, int varModeIdx,
                                     bool pitet, bool velLayer,
                                     float attack, float decay, float sustain, float release,
                                     float reverbRoom, float reverbMix, float gain);

    juce::AudioProcessorValueTreeState& apvts;
};
