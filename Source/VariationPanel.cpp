#include "VariationPanel.h"

namespace VarPalette
{
    const juce::Colour surface     { 0xff20242c };
    const juce::Colour border      { 0xff2e3440 };
    const juce::Colour textPrimary { 0xffeceff4 };
    const juce::Colour textMuted   { 0xff9aa4b2 };
    const juce::Colour accent      { 0xffe59a3c };
}

void VariationPanel::setSlot(const SampleSlot* slot, bool usesLarasScale, int activeVariationIndex)
{
    variationNames.clear();
    activeVarIndex = activeVariationIndex;

    if (slot == nullptr)
    {
        currentMidiNote = -1;
        headerText = "RUANG VARIASI BUNYI PER NADA";
        subText = "Klik salah satu nada/pad di bawah untuk melihat variasi bunyinya";
        hasRealVariations = false;
        rebuildButtons();
        repaint();
        return;
    }

    currentMidiNote = slot->midiNote;
    if (usesLarasScale)
        headerText = "RUANG VARIASI: OKTAF " + juce::String(slot->octave) + " - NADA " + slot->label;
    else
        headerText = "RUANG VARIASI: " + slot->label.toUpperCase();

    if (slot->variations.empty())
    {
        hasRealVariations = false;
        subText = "Belum ada .wav di folder " + slot->keyId + "/ (ruang siap diisi variasi V1, V2, V3, ...)";
    }
    else
    {
        hasRealVariations = true;
        subText = juce::String(slot->variations.size()) + " variasi bunyi (klik untuk tes / pilih)";
        for (const auto& v : slot->variations)
            variationNames.add(v != nullptr ? v->fileName : "variation.wav");
    }

    rebuildButtons();
    repaint();
}

void VariationPanel::setActiveVariationIndex(int activeVariationIndex)
{
    if (activeVarIndex == activeVariationIndex)
        return;

    activeVarIndex = activeVariationIndex;
    for (size_t i = 0; i < varButtons.size(); ++i)
    {
        const bool isActive = hasRealVariations && (static_cast<int>(i) == activeVarIndex);
        varButtons[i]->setToggleState(isActive, juce::dontSendNotification);
    }
}

void VariationPanel::rebuildButtons()
{
    for (auto& btn : varButtons)
        removeChildComponent(btn.get());
    varButtons.clear();

    if (hasRealVariations)
    {
        const int count = juce::jmin(variationNames.size(), 10);
        for (int i = 0; i < count; ++i)
        {
            auto btn = std::make_unique<juce::TextButton>("V" + juce::String(i + 1));
            btn->setTooltip(variationNames[i]);
            btn->setClickingTogglesState(false);
            btn->setToggleState(i == activeVarIndex, juce::dontSendNotification);
            const int midi = currentMidiNote;
            btn->onClick = [this, midi, i]()
            {
                setActiveVariationIndex(i);
                if (onVariationClicked != nullptr && midi >= 0)
                    onVariationClicked(midi, i);
            };
            addAndMakeVisible(btn.get());
            varButtons.push_back(std::move(btn));
        }
    }
    else if (currentMidiNote >= 0)
    {
        // Show 4 clear empty variation slots so the user sees the dedicated space per note.
        for (int i = 0; i < 4; ++i)
        {
            auto btn = std::make_unique<juce::TextButton>("V" + juce::String(i + 1) + " (kosong)");
            btn->setEnabled(false);
            addAndMakeVisible(btn.get());
            varButtons.push_back(std::move(btn));
        }
    }

    resized();
}

void VariationPanel::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(VarPalette::surface);
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(VarPalette::border);
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    auto top = getLocalBounds().reduced(12, 6).removeFromTop(18);
    g.setColour(VarPalette::accent);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText(headerText, top.removeFromLeft(280), juce::Justification::centredLeft);

    g.setColour(VarPalette::textMuted);
    g.setFont(juce::FontOptions(10.5f));
    g.drawText(subText, top, juce::Justification::centredRight, true);
}

void VariationPanel::resized()
{
    if (varButtons.empty())
        return;

    auto area = getLocalBounds().reduced(12, 6);
    area.removeFromTop(22);

    const int count = static_cast<int>(varButtons.size());
    const int gap = 6;
    const int btnW = juce::jmin(110, (area.getWidth() - gap * (count - 1)) / count);

    for (auto& btn : varButtons)
    {
        btn->setBounds(area.removeFromLeft(btnW));
        area.removeFromLeft(gap);
    }
}
