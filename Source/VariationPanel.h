#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SampleBank.h"
#include <functional>
#include <memory>
#include <vector>

class VariationPanel final : public juce::Component
{
public:
    VariationPanel() = default;

    std::function<void(int midiNote, int variationIndex)> onVariationClicked;

    void setSlot(const SampleSlot* slot, bool usesLarasScale, int activeVariationIndex);
    void setActiveVariationIndex(int activeVariationIndex);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void rebuildButtons();

    int currentMidiNote = -1;
    juce::String headerText { "RUANG VARIASI BUNYI PER NADA" };
    juce::String subText { "Pilih nada di bawah untuk melihat variasi bunyi" };
    juce::StringArray variationNames;
    int activeVarIndex = -1;
    bool hasRealVariations = false;

    std::vector<std::unique_ptr<juce::TextButton>> varButtons;
};
