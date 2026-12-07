#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SampleBank.h"
#include <memory>

class LarasKeyboardComponent final : public juce::Component
{
public:
    explicit LarasKeyboardComponent(juce::MidiKeyboardState& state);

    void setBank(std::shared_ptr<LoadedInstrumentBank> bank);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    int findSlotIndexAt(juce::Point<int> pos) const;
    void triggerSlot(int slotIndex);
    void releaseCurrentSlot();

    juce::MidiKeyboardState& keyboardState;
    std::shared_ptr<LoadedInstrumentBank> currentBank;
    int pressedSlotIndex = -1;
};
