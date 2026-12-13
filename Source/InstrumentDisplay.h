#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "InstrumentModel.h"
#include "StudioMeters.h"

class InstrumentDisplay final : public juce::Component,
                                public juce::SettableTooltipClient
{
public:
    InstrumentDisplay();

    void setInstrument(InstrumentId newInstrument, Laras newLaras,
                       const juce::File& customImageFile,
                       int loadedFileCount, int totalSlotCount,
                       int failedFileCount, const juce::String& errorMsg);
    void setLoading(bool isLoadingNow);
    void setLastTriggeredText(const juce::String& text);
    void setSessionSummaryText(const juce::String& text);
    void setDemoPlaybackStatus(bool playing, const juce::String& demoTitle,
                               bool isAudioDemo, float progressNorm,
                               double posSec, double durSec);
    void setWaveformSample(std::shared_ptr<SampleVariation> var);
    void updateOscilloscope(const float* samples, int numSamples);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void drawFallbackIllustration(juce::Graphics& g, juce::Rectangle<float> area) const;

    InstrumentId instrument = InstrumentId::Kendang;
    Laras laras = Laras::Slendro;
    juce::Image customImage;
    int fileCount = 0;
    int slotCount = 0;
    int failedCount = 0;
    bool loading = false;
    juce::String errorMessage;
    juce::String lastTriggered { "Belum ada nada dimainkan" };
    juce::String sessionSummary;
    bool demoPlaying = false;
    bool demoIsAudio = false;
    juce::String demoTitleText;
    float demoProgress = 0.0f;
    double demoPosSec = 0.0;
    double demoDurSec = 0.0;
    MiniWaveformDisplay waveformDisplay;
    LiveOscilloscope oscilloscope;
};
