#include "LarasKeyboard.h"
#include "SadalarasPalette.h"

LarasKeyboardComponent::LarasKeyboardComponent(juce::MidiKeyboardState& state)
    : keyboardState(state)
{
    setWantsKeyboardFocus(true);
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
    grabKeyboardFocus();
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

bool LarasKeyboardComponent::keyPressed(const juce::KeyPress& key)
{
    if (currentBank == nullptr || currentBank->slots.empty())
        return false;

    const int count = static_cast<int>(currentBank->slots.size());

    if (key == juce::KeyPress::leftKey)
    {
        const int next = juce::jmax(0, selectedSlotIndex - 1);
        setSelectedSlotIndex(next);
        if (onSlotSelected != nullptr)
            onSlotSelected(next);
        return true;
    }

    if (key == juce::KeyPress::rightKey)
    {
        const int next = juce::jmin(count - 1, selectedSlotIndex + 1);
        setSelectedSlotIndex(next);
        if (onSlotSelected != nullptr)
            onSlotSelected(next);
        return true;
    }

    if (key == juce::KeyPress::spaceKey || key == juce::KeyPress::returnKey)
    {
        const int idx = juce::jlimit(0, count - 1, selectedSlotIndex);
        triggerSlot(idx);
        releaseCurrentSlot();
        return true;
    }

    return false;
}

void LarasKeyboardComponent::focusGained(FocusChangeType)
{
    repaint();
}

void LarasKeyboardComponent::focusLost(FocusChangeType)
{
    releaseCurrentSlot();
    repaint();
}

void LarasKeyboardComponent::paint(juce::Graphics& g)
{
    using namespace SadalarasPalette;

    auto bounds = getLocalBounds().toFloat();
    g.setColour(background);
    g.fillRoundedRectangle(bounds, 6.0f);

    if (hasKeyboardFocus(true))
    {
        g.setColour(focusRing);
        g.drawRoundedRectangle(bounds.reduced(0.75f), 6.0f, 1.5f);
    }

    if (currentBank == nullptr || currentBank->slots.empty())
        return;

    const auto area = getLocalBounds().reduced(3);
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

        g.setColour(isPressed ? accent
                              : (hasSamples ? knobBody : surfaceInner));
        g.fillRoundedRectangle(cell, 4.0f);

        const bool isSelected = (i == selectedSlotIndex);
        g.setColour(isSelected ? (hasKeyboardFocus(true) ? focusRing : accent) : border);
        g.drawRoundedRectangle(cell, 4.0f, isSelected ? 1.8f : 1.0f);

        if (usesLaras)
        {
            g.setColour(isPressed ? textDark : textMuted);
            g.setFont(juce::FontOptions(10.0f));
            g.drawText("O" + juce::String(slot.octave),
                       cell.withHeight(16.0f).toNearestInt(),
                       juce::Justification::centred);

            g.setColour(isPressed ? textDark
                                  : (hasSamples ? textPrimary : textMuted));
            g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
            g.drawText(slot.label, cell.toNearestInt(), juce::Justification::centred);
        }
        else
        {
            g.setColour(isPressed ? textDark
                                  : (hasSamples ? textPrimary : textMuted));
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.drawFittedText(slot.label, cell.reduced(4.0f).toNearestInt(),
                             juce::Justification::centred, 2);
        }

        if (hasSamples)
        {
            g.setColour(isPressed ? textDark : accent);
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText(juce::String(slot.variations.size()) + "v",
                       cell.removeFromBottom(15.0f).toNearestInt(),
                       juce::Justification::centred);
        }
    }
}
