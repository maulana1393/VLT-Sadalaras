#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "SampleBank.h"
#include <array>
#include <atomic>
#include <memory>

class SadalarasSamplerEngine
{
public:
    static constexpr int kMaxVoices = 16;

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

    void renderBlock(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages);
    void allNotesOff();

    juce::String getLastTriggeredInfo() const;
    int getLastTriggeredMidiNote() const noexcept { return lastTriggeredMidiNote.load(); }
    int getLastTriggeredVariationIndex() const noexcept { return lastTriggeredVariationIndex.load(); }
    int getActiveVoiceCount() const noexcept { return activeVoiceCount.load(); }
    std::shared_ptr<SampleVariation> getLastTriggeredVariation() const;

private:
    struct Voice
    {
        bool active = false;
        bool pitetDamping = false;
        float pitetGain = 1.0f;
        int midiNote = -1;
        float velocity = 1.0f;
        double readPosLeft = 0.0;
        double readPosRight = 0.0;
        double sampleRateRatio = 1.0; // Compensates WAV vs host sample rate; never 12-TET pitch-shifted.
        std::shared_ptr<SampleVariation> variation;
        juce::ADSR adsr;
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

    mutable juce::SpinLock infoLock;
    juce::String lastTriggeredInfo { "Belum ada nada dimainkan" };
    std::shared_ptr<SampleVariation> lastTriggeredVariation;
    std::atomic<int> lastTriggeredMidiNote { -1 };
    std::atomic<int> lastTriggeredVariationIndex { -1 };
    std::atomic<int> activeVoiceCount { 0 };
};
