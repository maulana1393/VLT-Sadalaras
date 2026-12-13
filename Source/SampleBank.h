#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include "InstrumentModel.h"
#include "SessionTemplate.h"
#include <map>
#include <memory>
#include <vector>

struct SampleVariation
{
    juce::String fileName;
    juce::File sourceFile;
    int sessionRowIndex = -1; // >= 0 jika dimuat dari baris Sesi Excel, -1 jika dari folder Samples
    juce::AudioBuffer<float> buffer;
    double sampleRate = 44100.0;
    VelocityLayer velocityLayer = VelocityLayer::Any;
};

struct SampleSlot
{
    int midiNote = 48;
    juce::String keyId;
    juce::String label;
    int octave = 1;
    std::vector<std::shared_ptr<SampleVariation>> variations;
};

struct LoadedInstrumentBank
{
    InstrumentId instrument = InstrumentId::Kendang;
    Laras laras = Laras::Slendro;
    std::vector<SampleSlot> slots;
    std::map<int, size_t> midiToSlotIndex;
    int totalAudioFiles = 0;
    int failedAudioFiles = 0;
    juce::String lastErrorMessage;
};

class SampleBankLoader
{
public:
    SampleBankLoader();

    std::shared_ptr<LoadedInstrumentBank> loadBank(const juce::File& libraryRoot,
                                                   InstrumentId instrument,
                                                   Laras laras,
                                                   const SamplingSession* session = nullptr,
                                                   const juce::StringArray* padOrder = nullptr,
                                                   const juce::String* alatFilter = nullptr);

    static juce::File findInstrumentImage(const juce::File& libraryRoot,
                                          InstrumentId instrument);

    static bool isSupportedAudioFile(const juce::File& file);
    static juce::String getAudioWildcard();

    // Dipakai juga editor sesi untuk menandai berkas rekaman yang tidak ditemukan.
    static juce::File resolveWavPath(const juce::String& rawPath,
                                     const juce::File& libraryRoot,
                                     const SamplingSession* session,
                                     std::map<juce::String, juce::File>& nameIndex,
                                     bool& indexBuilt);

private:
    std::shared_ptr<SampleVariation> loadWavFile(const juce::File& file, int sessionRowIndex = -1);
    static juce::String stripVariationSuffix(const juce::String& stem);
    static VelocityLayer detectVelocityLayer(const juce::String& stem);

    juce::AudioFormatManager formatManager;
};
