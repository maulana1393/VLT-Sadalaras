#include "LarasKeyboard.h"

namespace KeyPalette
{
    const juce::Colour background  { 0xff16181d };
    const juce::Colour keyLoaded   { 0xff282e39 };
    const juce::Colour keyEmpty    { 0xff1c2028 };
    const juce::Colour keyPressed  { 0xffe59a3c };
    const juce::Colour border      { 0xff343c4a };
    const juce::Colour textPrimary { 0xffeceff4 };
    const juce::Colour textMuted   { 0xff7f8a99 };
    const juce::Colour textDark    { 0xff16181d };
}

LarasKeyboardComponent::LarasKeyboardComponent(juce::MidiKeyboardState& state)
    : keyboardState(state)
{
}

void LarasKeyboardComponent::setBank(std::shared_ptr<LoadedInstrumentBank> bank)
{
    releaseCurrentSlot();
    currentBank = std::move(bank);
    selectedSlotIndex = (currentBank != nullptr && !currentBank->slots.empty()) ? 0 : -1;
    repaint();
}

void LarasKeyboardComponent::setSelectedSlotIndex(int slotIndex)
{
    if (selectedSlotIndex != slotIndex)
    {
        selectedSlotIndex = slotIndex;
        repaint();
    }
}

int LarasKeyboardComponent::findSlotIndexAt(juce::Point<int> pos) const
{
    if (currentBank == nullptr || currentBank->slots.empty())
        return -1;

    const auto area = getLocalBounds().reduced(2);
    if (!area.contains(pos))
        return -1;

    const int count = static_cast<int>(currentBank->slots.size());
    const float cellW = static_cast<float>(area.getWidth()) / static_cast<float>(count);
    const int idx = static_cast<int>((pos.x - area.getX()) / cellW);
    return juce::jlimit(0, count - 1, idx);
}

void LarasKeyboardComponent::triggerSlot(int slotIndex)
{
    if (currentBank == nullptr || slotIndex < 0
        || slotIndex >= static_cast<int>(currentBank->slots.size()))
        return;

    if (pressedSlotIndex == slotIndex)
        return;

    releaseCurrentSlot();
    pressedSlotIndex = slotIndex;
    selectedSlotIndex = slotIndex;
    const int midiNote = currentBank->slots[static_cast<size_t>(slotIndex)].midiNote;
    keyboardState.noteOn(1, midiNote, 0.9f);
    if (onSlotSelected != nullptr)
        onSlotSelected(slotIndex);
    repaint();
}

void LarasKeyboardComponent::releaseCurrentSlot()
{
    if (currentBank != nullptr && pressedSlotIndex >= 0
        && pressedSlotIndex < static_cast<int>(currentBank->slots.size()))
    {
        const int midiNote = currentBank->slots[static_cast<size_t>(pressedSlotIndex)].midiNote;
        keyboardState.noteOff(1, midiNote, 0.0f);
    }
    pressedSlotIndex = -1;
    repaint();
}

void LarasKeyboardComponent::mouseDown(const juce::MouseEvent& e)
{
    triggerSlot(findSlotIndexAt(e.getPosition()));
}

void LarasKeyboardComponent::mouseDrag(const juce::MouseEvent& e)
{
    const int idx = findSlotIndexAt(e.getPosition());
    if (idx >= 0)
        triggerSlot(idx);
    else
        releaseCurrentSlot();
}

void LarasKeyboardComponent::mouseUp(const juce::MouseEvent&)
{
    releaseCurrentSlot();
}

void LarasKeyboardComponent::paint(juce::Graphics& g)
{
    g.setColour(KeyPalette::background);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 6.0f);

    if (currentBank == nullptr || currentBank->slots.empty())
        return;

    const auto area = getLocalBounds().reduced(2);
    const int count = static_cast<int>(currentBank->slots.size());
    const float cellW = static_cast<float>(area.getWidth()) / static_cast<float>(count);
    const bool usesLaras = InstrumentModel::getInfo(currentBank->instrument).usesLarasScale;

    for (int i = 0; i < count; ++i)
    {
        const auto& slot = currentBank->slots[static_cast<size_t>(i)];
        const bool isPressed = (i == pressedSlotIndex);
        const bool hasSamples = !slot.variations.empty();

        juce::Rectangle<float> cell(
            static_cast<float>(area.getX()) + static_cast<float>(i) * cellW + 1.5f,
            static_cast<float>(area.getY()) + 2.0f,
            cellW - 3.0f,
            static_cast<float>(area.getHeight()) - 4.0f);

        g.setColour(isPressed ? KeyPalette::keyPressed
                              : (hasSamples ? KeyPalette::keyLoaded : KeyPalette::keyEmpty));
        g.fillRoundedRectangle(cell, 4.0f);

        const bool isSelected = (i == selectedSlotIndex);
        g.setColour(isSelected ? KeyPalette::keyPressed : KeyPalette::border);
        g.drawRoundedRectangle(cell, 4.0f, isSelected ? 1.8f : 1.0f);

        if (usesLaras)
        {
            // Top octave tag
            g.setColour(isPressed ? KeyPalette::textDark : KeyPalette::textMuted);
            g.setFont(juce::FontOptions(9.5f));
            g.drawText("O" + juce::String(slot.octave),
                       cell.withHeight(16.0f).toNearestInt(),
                       juce::Justification::centred);

            // Center Laras degree number (1..6 or 1..7)
            g.setColour(isPressed ? KeyPalette::textDark
                                  : (hasSamples ? KeyPalette::textPrimary : KeyPalette::textMuted));
            g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
            g.drawText(slot.label, cell.toNearestInt(), juce::Justification::centred);
        }
        else
        {
            g.setColour(isPressed ? KeyPalette::textDark
                                  : (hasSamples ? KeyPalette::textPrimary : KeyPalette::textMuted));
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.drawFittedText(slot.label, cell.reduced(4.0f).toNearestInt(),
                             juce::Justification::centred, 2);
        }

        // Bottom variation count indicator
        if (hasSamples)
        {
            g.setColour(isPressed ? KeyPalette::textDark : KeyPalette::keyPressed);
            g.setFont(juce::FontOptions(9.0f));
            g.drawText(juce::String(slot.variations.size()) + "v",
                       cell.removeFromBottom(15.0f).toNearestInt(),
                       juce::Justification::centred);
        }
    }
}
