#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "AudioDemoPlayer.h"
#include "InstrumentModel.h"
#include "MidiDemoPlayer.h"
#include "PresetManager.h"
#include "SampleBank.h"
#include "SamplerEngine.h"
#include "SessionTemplate.h"
#include <atomic>

class VLTSadalarasAudioProcessor final : public juce::AudioProcessor
{
public:
    VLTSadalarasAudioProcessor();
    ~VLTSadalarasAudioProcessor() override;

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

    // Folder sesi, rekaman, dan pengaturan milik pengguna (lintas Windows & macOS).
    static juce::File getUserSessionsDirectory();
    static juce::File getUserRecordingsDirectory();
    static juce::File getUserSettingsFile();
    bool shouldAutoShowTutorial() const;
    void setTutorialCompleted(bool completed);
    bool saveSessionAutosave();

    // Urutan pad yang digeser pengguna; dipakai juga sebagai urutan nomor MIDI.
    void moveSlot(int fromIndex, int toIndex);
    void resetPadOrder();

    // Alat tambahan ("Lainnya") dan CRUD pad dari jendela utama. Semua fungsi di bawah mengubah sesi,
    // menyimpan otomatis, dan memuat ulang bank. Hasil: teks kosong bila berhasil, atau pesan galat.
    static juce::File getUserAlatDirectory();
    juce::String getLainnyaAlat() const;
    void setLainnyaAlat(const juce::String& alatName);
    juce::StringArray getLainnyaAlatNames() const;
    juce::File getAlatImageFile(const juce::String& alatName) const;
    juce::String addRecordingsToSlot(int slotIndex, const juce::Array<juce::File>& files);
    juce::String addRecordingsAsNewPads(const juce::Array<juce::File>& files);
    juce::String removeVariationFromSlot(int slotIndex, int variationIndex);
    juce::String replaceVariationInSlot(int slotIndex, int variationIndex, const juce::File& newAudioFile);
    juce::String renameSlot(int slotIndex, const juce::String& newName);
    juce::String deleteSlot(int slotIndex);
    juce::String addAlat(const juce::String& alatName, const juce::StringArray& padNames, const juce::File& image);
    juce::String renameAlat(const juce::String& newName);
    juce::String deleteAlat();

    // Paket alat (.vltalat, berkas zip) & ekspor berkas rekaman.
    juce::String exportAlatPackage(const juce::File& packageFile);
    juce::String exportActiveInstrumentArchive(const juce::File& packageFile);
    juce::String exportRecordingFile(const juce::File& sourceFile, const juce::File& targetFile) const;
    juce::String importAlatPackage(const juce::File& packageFile);

    // Urungkan perubahan pad/alat (sampai 30 langkah terakhir).
    bool canUndoPadEdit() const;
    juce::String undoPadEdit();

    // Foto instrumen/alat buatan pengguna (menimpa foto bawaan; foto bawaan tidak dihapus).
    juce::String setInstrumentImage(const juce::File& image);
    void clearInstrumentImage();
    bool hasUserInstrumentImage() const;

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

    // Live Oscilloscope & Direct WAV Recorder
    void copyScopeSamples(float* dest, int numSamples) const;
    bool startRecordingWav(const juce::File& targetFile);
    juce::File stopRecordingWav();
    bool isRecordingWav() const noexcept { return recordingActive.load(); }
    juce::File getLastRecordedWavFile() const;
    juce::String getActiveSessionSummaryForInstrument(InstrumentId inst) const;

    // Unified Demo Player (Rekaman Audio Terpilih + Pratinjau Pad + Demo MIDI / .mid)
    enum class DemoSourceKind
    {
        AudioFile = 0,
        PadPreview = 1,
        AdaptiveMidi = 2,
        ExternalMidi = 3
    };

    struct DemoSourceItem
    {
        DemoSourceKind kind = DemoSourceKind::AudioFile;
        juce::String label;
        juce::String group;
        juce::File file;
        bool missing = false;
    };

    std::vector<DemoSourceItem> getAvailableDemoSources() const;
    juce::String selectDemoAudioFile(const juce::File& file, bool autoStart = true);
    juce::String addDemoRecordingToSession(const juce::File& file);
    void selectDemoPadPreview(bool autoStart = true);
    void selectDemoAdaptiveMidi(bool autoStart = true);
    juce::String toggleDemoPlayback();
    void toggleMidiDemo();
    void stopMidiDemo();
    void stopAllDemoAndPreview();
    bool isMidiDemoPlaying() const noexcept { return isAnyDemoPlaying(); }
    bool isAnyDemoPlaying() const noexcept { return demoPlayer.isPlaying() || audioDemoPlayer.isPlaying(); }
    bool isAudioDemoPlaying() const noexcept { return audioDemoPlayer.isPlaying(); }
    bool loadExternalMidiDemo(const juce::File& midiFile);
    juce::String getDemoName() const { return getActiveDemoLabel(); }
    juce::String getActiveDemoLabel() const;
    juce::String getActiveDemoSourceKey() const;
    juce::File getSelectedDemoAudioFile() const;
    float getAudioDemoProgress() const noexcept { return audioDemoPlayer.getProgressNormalized(); }
    double getAudioDemoPositionSec() const noexcept { return audioDemoPlayer.getPositionSeconds(); }
    double getAudioDemoDurationSec() const noexcept { return audioDemoPlayer.getDurationSeconds(); }
    void setDemoLooping(bool shouldLoop);
    bool isDemoLooping() const noexcept { return demoLooping.load(); }
    void setDemoTempoBpm(double bpm);
    double getDemoTempoBpm() const noexcept { return demoPlayer.getTempoBpm(); }

    // Pratinjau audio langsung untuk Sesi Excel (dry / post-FX)
    juce::String toggleSessionPreviewAudio(const juce::File& audioFile);
    void stopSessionPreviewAudio();
    bool isSessionPreviewPlaying() const noexcept { return sessionPreviewPlayer.isPlaying(); }
    juce::File getSessionPreviewFile() const { return sessionPreviewPlayer.getLoadedFile(); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    static juce::File detectDefaultLibraryRoot();

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager;
    SamplingSession samplingSession;
    juce::MidiKeyboardState keyboardState;
    SampleBankLoader bankLoader;
    SadalarasSamplerEngine samplerEngine;
    juce::TimeSliceThread demoReadThread { "SadalarasDemoReader" };
    MidiDemoPlayer demoPlayer;
    AudioDemoPlayer audioDemoPlayer { demoReadThread };
    AudioDemoPlayer sessionPreviewPlayer { demoReadThread };
    DemoSourceKind selectedDemoKind = DemoSourceKind::AdaptiveMidi;
    bool userSelectedDemoSource = false;
    juce::File selectedDemoFile;
    std::atomic<bool> demoLooping { false };
    juce::File currentRecordingFile;
    juce::File lastRecordedWavFile;
    juce::IIRFilter toneFilterL, toneFilterR;
    juce::IIRFilter eqLowL, eqLowR;
    juce::IIRFilter eqMidL, eqMidR;
    juce::IIRFilter eqHighL, eqHighR;
    double currentSampleRate = 44100.0;
    float lastToneColor = -999.0f;
    float lastEqLow = -999.0f, lastEqMid = -999.0f, lastEqHigh = -999.0f;
    juce::Reverb reverb;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSmoothed;

    // Live Oscilloscope ring buffer (lock-free UI read)
    static constexpr int kScopeSize = 256;
    std::array<float, kScopeSize> scopeBuffer {};
    std::atomic<int> scopeWriteIndex { 0 };

    // Real-time safe WAV recorder
    juce::TimeSliceThread recorderThread { "SadalarasWavRecorder" };
    juce::CriticalSection recorderLock;
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> threadedWriter;
    juce::AudioBuffer<float> recStereoScratch { 2, 1024 };
    std::atomic<bool> recordingActive { false };

    mutable juce::CriticalSection bankLock;
    juce::File libraryRoot;
    juce::StringArray padOrder[InstrumentModel::kInstrumentCount];
    juce::String lainnyaAlat;   // alat tambahan yang sedang dipilih; kosong = semua

    struct SessionSnapshot
    {
        std::vector<SamplingSessionRow> rows;
        juce::StringArray padOrder[InstrumentModel::kInstrumentCount];
        juce::String alat;
    };
    std::vector<SessionSnapshot> undoStack;
    SessionSnapshot captureSnapshot() const;
    void commitPadEdit(SessionSnapshot&& before);
    juce::String activeImageKey() const;
    std::shared_ptr<LoadedInstrumentBank> activeBank;
    InstrumentId loadedInstrument = InstrumentId::Kendang;
    Laras loadedLaras = Laras::Slendro;
    std::atomic<bool> loadingBank { false };
    std::atomic<bool> bankReloadNeeded { true };
    std::atomic<float> outputLevelL { 0.0f };
    std::atomic<float> outputLevelR { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VLTSadalarasAudioProcessor)
};
