#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "SampleBank.h"
#include <array>
#include <atomic>
#include <memory>

class SadalarasSamplerEngine
{
public:
    // 32 suara: pola tabuhan rapat dan pad bertumpuk tidak lagi cepat terpotong.
    static constexpr int kMaxVoices = 32;

    SadalarasSamplerEngine() = default;

    void prepareToPlay(double sampleRate);
    void setBank(std::shared_ptr<LoadedInstrumentBank> newBank);
    void updateParameters(float attack, float decay, float sustain, float release,
                          VariationMode mode, bool pitetEnabled, bool velocityLayeringEnabled,
                          float finePitchCents, float ombakCents, int velocityCurveMode = 1);

    void setManualVariationForNote(int midiNote, int variationIndex);
    int getManualVariationForNote(int midiNote) const;
    void queuePreviewVariation(int midiNote, int variationIndex);
    void setVirtualPitchBend(double normalizedMinusOneToOne);

    // BPM efektif (host DAW atau tempo internal). 0 = tanpa sinkron tempo.
    void setTempoBpm(double bpm) noexcept { tempoBpm.store(bpm > 0.0 ? juce::jlimit(20.0, 300.0, bpm) : 0.0); }
    // Offset awal baca global (ms) — dipakai langsung oleh editor agar perubahan
    // slider terdengar seketika, tanpa menunggu blok audio berikutnya.
    void setGlobalStartMs(float startMs) noexcept { globalStartMs.store(juce::jlimit(0.0f, 1000.0f, startMs)); }
    double getTempoBpm() const noexcept { return tempoBpm.load(); }

    // Default global Awal Sampel & One-Shot untuk pad yang tidak punya setelan per pad.
    void setGlobalPlaybackDefaults(float startMs, bool oneShot) noexcept;

    // Offset awal baca (sampel) untuk pengujian: posisi baca voice aktif saat ini.
    double getVoiceStartOffsetSamplesForTest(int voiceIndex) const noexcept;
    // Posisi awal frame WSOLA (Jaga Nada) untuk pengujian.
    double getVoiceFrameStartForTest(int voiceIndex) const noexcept;

    void renderBlock(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages);
    void allNotesOff();

    juce::String getLastTriggeredInfo() const;
    int getLastTriggeredMidiNote() const noexcept { return lastTriggeredMidiNote.load(); }
    int getLastTriggeredVariationIndex() const noexcept { return lastTriggeredVariationIndex.load(); }
    int getActiveVoiceCount() const noexcept { return activeVoiceCount.load(); }
    int getTriggerCount() const noexcept { return triggerCount.load(); }
    std::shared_ptr<SampleVariation> getLastTriggeredVariation() const;

private:
    struct Voice
    {
        bool active = false;
        bool oneShot = false; // abaikan note-off sampai sampel selesai
        bool pitetDamping = false;
        float pitetGain = 1.0f;
        int midiNote = -1;
        float velocity = 1.0f;
        double readPosLeft = 0.0;
        double readPosRight = 0.0;
        double sampleRateRatio = 1.0; // Compensates WAV vs host sample rate; never 12-TET pitch-shifted.
        std::shared_ptr<SampleVariation> variation;
        juce::ADSR adsr;

        // Sinkron tempo: Varispeed menskalakan step baca; JagaNada memakai WSOLA dua-frame.
        double tempoRatio = 1.0;
        bool wsolaActive = false;
        double wsolaOutCount = 0.0;
        double frameStartSrc[2] { 0.0, 0.0 };
        double framePosL[2] { 0.0, 0.0 };
        double framePosR[2] { 0.0, 0.0 };
        double frameStartOut[2] { 0.0, 0.0 };
        bool frameActive[2] { false, false };
        int latestFrame = 0;
    };

    static float readHermiteSample(const juce::AudioBuffer<float>& buf, int channel, double pos) noexcept;
    void handleMidiMessage(const juce::MidiMessage& msg);
    void startVoice(int midiNote, float velocity, int forcedVariationIndex = -1);
    void stopVoice(int midiNote);
    void dampActiveVoicesForPitet();
    static VelocityLayer velocityToLayer(float velocity) noexcept;
    static juce::String layerToLabel(VelocityLayer layer);

    double hostSampleRate = 44100.0;
    float pitetDecayPerSample = 0.0015f;
    juce::ADSR::Parameters adsrParams;
    VariationMode variationMode = VariationMode::RoundRobin;
    bool pitetMode = false;
    bool velocityLayering = true;
    int velocityCurve = 1; // 0 = Soft, 1 = Normal, 2 = Hard

    double finePitchCentsTarget = 0.0;
    double pitchBendCents = 0.0; // +/- 200 ct from MIDI pitch wheel
    std::atomic<double> virtualPitchBendNorm { 0.0 }; // +/- 1.0 from on-screen Pitch Wheel
    double ombakCentsTarget = 0.0;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Multiplicative> pitchRatioSmoothed;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> ombakRatioOffsetSmoothed;

    std::shared_ptr<LoadedInstrumentBank> activeBank;
    std::array<Voice, kMaxVoices> voices;
    std::array<int, 128> roundRobinCounters {};
    std::array<std::atomic<int>, 128> manualVariationPerNote {};
    juce::Random rng;

    std::atomic<int> pendingPreviewNote { -1 };
    std::atomic<int> pendingPreviewVariation { -1 };
    std::atomic<float> globalStartMs { 0.0f };
    std::atomic<bool> globalOneShot { false };
    std::atomic<double> tempoBpm { 0.0 };

    mutable juce::SpinLock infoLock;
    juce::String lastTriggeredInfo { "Belum ada nada dimainkan" };
    std::shared_ptr<SampleVariation> lastTriggeredVariation;
    std::atomic<int> lastTriggeredMidiNote { -1 };
    std::atomic<int> lastTriggeredVariationIndex { -1 };
    std::atomic<int> activeVoiceCount { 0 };
    std::atomic<int> triggerCount { 0 };
};
