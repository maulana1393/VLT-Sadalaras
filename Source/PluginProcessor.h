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
#include "AlatPackageSpec.h"
#include <atomic>

class VLTSadalarasAudioProcessor final : public juce::AudioProcessor,
                                         private juce::AsyncUpdater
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
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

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
    // Terapkan offset Awal Sampel global seketika (dipakai slider di editor).
    void applySampleStartMs(float ms);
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
    // Hasil: teks kosong bila berhasil, atau pesan galat (mis. pad asal kosong).
    juce::String moveSlot(int fromIndex, int toIndex);
    void resetPadOrder();
    // Geser di tampilan piano: pindahkan rekaman dari nada asal ke nada tujuan.
    juce::String moveRecordings(int fromMidiNote, int toMidiNote);
    // Diset editor: true saat tampilan Piano 88 aktif (moveSlot memakai semantik piano).
    void setActivePianoLayout(bool pianoLayout) noexcept { activePianoLayout = pianoLayout; }
    bool isPianoLayoutActive() const noexcept { return activePianoLayout; }

    // Alat tambahan ("Lainnya") dan CRUD pad dari jendela utama. Semua fungsi di bawah mengubah sesi,
    // menyimpan otomatis, dan memuat ulang bank. Hasil: teks kosong bila berhasil, atau pesan galat.
    static juce::File getUserAlatDirectory();
    juce::String getLainnyaAlat() const;
    void setLainnyaAlat(const juce::String& alatName);
    juce::StringArray getLainnyaAlatNames() const;
    juce::File getAlatImageFile(const juce::String& alatName) const;
    juce::String addRecordingsToSlot(int slotIndex, const juce::Array<juce::File>& files);
    juce::String addRecordingsToMidiNote(int midiNote, const juce::Array<juce::File>& files);
    juce::String addRecordingsAsNewPads(const juce::Array<juce::File>& files);
    juce::String removeVariationFromSlot(int slotIndex, int variationIndex);
    juce::String replaceVariationInSlot(int slotIndex, int variationIndex, const juce::File& newAudioFile);
    juce::String renameSlot(int slotIndex, const juce::String& newName);
    juce::String deleteSlot(int slotIndex);

    // Berkas folder Samples yang dihapus/dikosongkan dari dalam app tidak dimuat ulang.
    void hideSampleFile(const juce::File& file);
    void hideSampleFiles(const juce::Array<juce::File>& files);
    juce::String addAlat(const juce::String& alatName, const juce::StringArray& padNames, const juce::File& image);
    juce::String renameAlat(const juce::String& newName);
    juce::String deleteAlat();

    // Paket alat (.vltalat, berkas zip) & ekspor berkas rekaman.
    // Format v2: manifest.xml + alat.csv + rekaman/* + foto (lihat AlatPackageSpec.h).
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

    // Setelan aplikasi di settings.xml (mis. layout keyboard, grup Demo Acak).
    juce::String getAppSetting(const juce::String& key, const juce::String& defaultValue = {}) const;
    void setAppSetting(const juce::String& key, const juce::String& value);

    // Sample Start & mode putar per pad. Nilai negatif berarti mengikuti default global.
    PadPlaybackMeta getPadPlaybackMetaForSlot(int slotIndex) const;
    juce::String setPadPlaybackForSlot(int slotIndex, float startMsOverride, int modeOverride,
                                       float sourceBpmOverride = -1.0f, int stretchModeOverride = -1);
    juce::String saveDemoMidiWithTempoMap(const juce::File& targetFile) const;

    std::shared_ptr<LoadedInstrumentBank> getActiveBankSnapshot() const;
    bool isLoadingBank() const noexcept { return loadingBank.load(); }
    juce::File getActiveInstrumentImageFile() const;
    juce::String getLastTriggeredInfo() const;
    int getLastTriggeredMidiNote() const;
    int getLastTriggeredVariationIndex() const;
    int getActiveVoiceCount() const;
    int getTriggerCount() const { return samplerEngine.getTriggerCount(); }

    // Pengujian headless: akses engine untuk memeriksa posisi baca voice.
    SadalarasSamplerEngine& getSamplerEngineForTest() noexcept { return samplerEngine; }
    std::shared_ptr<SampleVariation> getLastTriggeredVariation() const;

    // MIDI Learn: petakan CC dari controller ke kenop (disimpan di state plugin/proyek).
    static juce::StringArray midiLearnParamIds();
    void startMidiLearn(const juce::String& paramId);
    void cancelMidiLearn();
    void clearMidiLearn(const juce::String& paramId);
    int getMidiLearnCc(const juce::String& paramId) const;
    bool isMidiLearnArmed() const noexcept { return midiLearnArmed.load() >= 0; }
    juce::String getMidiLearnTargetId() const;
    int getMidiLearnVersion() const noexcept { return midiLearnVersion.load(); }
    juce::String getMidiLearnLastMessage() const;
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

    // Demo Acak: undi rekaman dari grup tercentang tanpa mengulang sampai semua sumber habis.
    // groupIndex: 0 = Sesi DEMO, 1 = Recordings, 2 = Pad Instrumen Aktif.
    juce::String playRandomDemoRecording(bool autoStart = true);
    void setDemoRandomGroupEnabled(int groupIndex, bool enabled);
    bool isDemoRandomGroupEnabled(int groupIndex) const;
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

    // Sinkronisasi tempo DAW: BPM & transport dibaca dari AudioPlayHead host (VST3/AU).
    bool isHostTempoAvailable() const noexcept { return hostTempoValid.load(); }
    double getHostTempoBpm() const noexcept { return hostTempoBpm.load(); }
    bool isHostTransportPlaying() const noexcept { return hostTransportPlaying.load(); }
    double getEffectiveTempoBpm() const noexcept
    {
        const double hb = hostTempoBpm.load();
        if (followHostTransport.load() && hostTempoValid.load() && hb > 0.0)
            return hb;
        return demoPlayer.getTempoBpm();
    }
    bool isTempoFollowingHost() const noexcept;
    void setFollowHostTransport(bool shouldFollow);
    bool getFollowHostTransport() const noexcept { return followHostTransport.load(); }
    bool isMidiDemoWaitingForTransport() const noexcept { return demoPlayer.isWaitingForHostTransport(); }

    // Pratinjau audio langsung untuk Sesi Excel (dry / post-FX)
    juce::String toggleSessionPreviewAudio(const juce::File& audioFile);
    void stopSessionPreviewAudio();
    bool isSessionPreviewPlaying() const noexcept { return sessionPreviewPlayer.isPlaying(); }
    juce::File getSessionPreviewFile() const { return sessionPreviewPlayer.getLoadedFile(); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    static juce::File detectDefaultLibraryRoot();

    // MIDI Learn
    static constexpr int kMidiLearnParamCount = 15;
    static constexpr int kMidiLearnNoCc = -1;
    void handleAsyncUpdate() override;
    void processMidiLearn(const juce::MidiBuffer& midiMessages);
    void loadMidiLearnFromState();
    std::array<std::atomic<int>, kMidiLearnParamCount> midiLearnCc;
    std::array<juce::RangedAudioParameter*, kMidiLearnParamCount> midiLearnParamPtrs {};
    std::array<std::atomic<int>, 128> midiLearnCcToParam;
    std::atomic<int> midiLearnArmed { -1 };
    std::atomic<int> midiLearnPendingParam { -1 };
    std::atomic<int> midiLearnPendingCc { -1 };
    std::atomic<int> midiLearnVersion { 0 };
    mutable juce::SpinLock midiLearnLock;
    juce::String midiLearnLastMessage;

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

    // Jam host: BPM, posisi beat (PPQ), transport, dan birama.
    std::atomic<double> hostTempoBpm { 0.0 };
    std::atomic<double> hostPpqBeats { 0.0 };
    std::atomic<int> hostBeatsPerBar { 4 };
    std::atomic<bool> hostTempoValid { false };
    std::atomic<bool> hostTransportPlaying { false };
    std::atomic<bool> followHostTransport { true };
    std::atomic<double> reportedTailSeconds { 0.0 };
    void updateHostTempoFromPlayhead();
    void updateReportedTailLength();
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

    mutable juce::CriticalSection settingsLock;
    std::map<juce::String, PadPlaybackMeta> padMeta;   // kunci: "<instrumen>/<keyId>"
    juce::StringArray hiddenSamplePaths;               // berkas folder Samples yang dihapus pengguna dari app
    juce::StringArray demoRandomHistory;               // riwayat undian Demo Acak
    bool demoRandomGroupEnabled[3] { true, true, true };

    struct SessionSnapshot
    {
        std::vector<SamplingSessionRow> rows;
        juce::StringArray padOrder[InstrumentModel::kInstrumentCount];
        juce::String alat;
        juce::StringArray hiddenSamplePaths;
    };
    std::vector<SessionSnapshot> undoStack;
    SessionSnapshot captureSnapshot() const;
    void commitPadEdit(SessionSnapshot&& before);
    juce::String activeImageKey() const;
    std::shared_ptr<LoadedInstrumentBank> activeBank;
    InstrumentId loadedInstrument = InstrumentId::Kendang;
    Laras loadedLaras = Laras::Slendro;
    bool activePianoLayout = true;   // tampilan Piano 88 aktif (semantik geser per nada)
    std::atomic<bool> loadingBank { false };
    std::atomic<bool> bankReloadNeeded { true };
    std::atomic<float> outputLevelL { 0.0f };
    std::atomic<float> outputLevelR { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VLTSadalarasAudioProcessor)
};
