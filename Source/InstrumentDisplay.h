#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "InstrumentModel.h"

class InstrumentDisplay final : public juce::Component
{
public:
    InstrumentDisplay() = default;

    void setInstrument(InstrumentId newInstrument, Laras newLaras,
                       const juce::File& customImageFile,
                       int loadedFileCount, int totalSlotCount);
    void setLastTriggeredText(const juce::String& text);

    void paint(juce::Graphics& g) override;

private:
    void drawFallbackIllustration(juce::Graphics& g, juce::Rectangle<float> area) const;

    InstrumentId instrument = InstrumentId::Kendang;
    Laras laras = Laras::Slendro;
    juce::Image customImage;
    int fileCount = 0;
    int slotCount = 0;
    juce::String lastTriggered { "Belum ada nada dimainkan" };
};
