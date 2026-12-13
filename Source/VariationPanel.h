#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SampleBank.h"
#include <functional>
#include <memory>
#include <vector>

class VariationPanel final : public juce::Component,
                             public juce::SettableTooltipClient
{
public:
    VariationPanel();

    std::function<void(int midiNote, int variationIndex)> onVariationClicked;
    std::function<void(int midiNote, int variationIndex)> onVariationContextMenu;
    std::function<void()> onAddPadClicked;
    std::function<void()> onMovePadLeft;
    std::function<void()> onMovePadRight;
    std::function<void(bool enabled)> onReorderModeToggled;
    std::function<void()> onResetPadOrder;

    void setSlot(const SampleSlot* slot, bool usesLarasScale, int activeVariationIndex);
    void setActiveVariationIndex(int activeVariationIndex);
    void setReorderModeState(bool enabled);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void rebuildButtons();

    int currentMidiNote = -1;
    bool reorderControlsVisible = false;
    juce::String headerText { "RUANG VARIASI BUNYI PER NADA" };
    juce::String subText { "Pilih nada di bawah untuk melihat variasi bunyi" };
    juce::StringArray variationNames;
    int activeVarIndex = -1;
    bool hasRealVariations = false;

    juce::TextButton addPadButton      { "+ Pad" };
    juce::TextButton moveLeftButton    { "< Geser" };
    juce::TextButton moveRightButton   { "Geser >" };
    juce::TextButton reorderModeButton { "Susun Pad" };
    juce::TextButton resetOrderButton  { "Reset" };

    std::vector<std::unique_ptr<juce::TextButton>> varButtons;
};
