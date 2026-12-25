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
    double detectedBpm = 0.0; // dari tag nama berkas, mis. "kendang_120bpm.wav"
};

// Klasik  : bunyi mengikuti pelepasan tuts/pad (release ADSR).
// OneShot : bunyi terus diputar sampai sampel habis, pelepasan tuts diabaikan.
enum class PlaybackMode
{
    Klasik = 0,
    OneShot = 1
};

// Cara rekaman mengikuti tempo:
// Varispeed : kecepatan ubah + nada ikut berubah (cocok untuk ritmis/perkusi).
// JagaNada  : durasi ikut tempo, nada tetap (WSOLA; cocok untuk melodi).
enum class TempoStretchMode
{
    Varispeed = 0,
    JagaNada = 1
};

// Setelan per pad yang tersimpan di settings.xml; nilai negatif berarti otomatis.
struct PadPlaybackMeta
{
    float startMs = -1.0f;
    int mode = -1;        // -1 = ikuti default global, 0 = Klasik, 1 = One-Shot
    float sourceBpm = -1.0f; // -1 = otomatis dari nama berkas, 0 = jangan ikut tempo, >0 = BPM manual
    int stretchMode = -1;    // -1 = otomatis (ritmis Varispeed / melodi JagaNada), 0 = Varispeed, 1 = JagaNada
};

struct SampleSlot
{
    int midiNote = 48;
    juce::String keyId;
    juce::String label;
    int octave = 1;
    float startMs = 0.0f;                          // Sample Start efektif (ms)
    PlaybackMode playbackMode = PlaybackMode::Klasik; // Mode putar efektif
    bool startOverridden = false;                  // true = startMs berasal dari setelan per pad
    bool modeOverridden = false;                   // true = playbackMode berasal dari setelan per pad
    double sourceBpm = 0.0;                        // BPM asli rekaman (0 = tanpa sinkron tempo)
    TempoStretchMode stretchMode = TempoStretchMode::Varispeed;
    bool sourceBpmOverridden = false;
    bool stretchModeOverridden = false;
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
                                                   const juce::String* alatFilter = nullptr,
                                                   const juce::StringArray* hiddenPaths = nullptr);

    static juce::File findInstrumentImage(const juce::File& libraryRoot,
                                          InstrumentId instrument);

    static bool isSupportedAudioFile(const juce::File& file);
    static juce::String getAudioWildcard();
    static juce::String customMidiKeyId(int midiNote);
    static int midiNoteFromCustomKeyId(const juce::String& keyId) noexcept;

    // Membaca tag tempo dari nama berkas, mis. "dung_120bpm.wav" -> 120. 0 = tidak ada tag valid.
    static double detectTempoBpmFromFileName(const juce::String& fileNameOrStem);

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
