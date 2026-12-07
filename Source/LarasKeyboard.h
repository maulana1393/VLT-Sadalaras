#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SampleBank.h"
#include <functional>
#include <memory>

class LarasKeyboardComponent final : public juce::Component
{
public:
    explicit LarasKeyboardComponent(juce::MidiKeyboardState& state);

    std::function<void(int slotIndex)> onSlotSelected;

    void setBank(std::shared_ptr<LoadedInstrumentBank> bank);
    void setSelectedSlotIndex(int slotIndex);
    int getSelectedSlotIndex() const noexcept { return selectedSlotIndex; }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void focusGained(FocusChangeType) override;
    void focusLost(FocusChangeType) override;

private:
    int findSlotIndexAt(juce::Point<int> pos) const;
    void triggerSlot(int slotIndex);
    void releaseCurrentSlot();

    juce::MidiKeyboardState& keyboardState;
    std::shared_ptr<LoadedInstrumentBank> currentBank;
    int pressedSlotIndex = -1;
    int selectedSlotIndex = 0;
};
