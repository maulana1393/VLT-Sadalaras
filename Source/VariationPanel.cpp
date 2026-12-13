#include "VariationPanel.h"
#include "SadalarasPalette.h"

namespace
{
    class VariationSlotButton final : public juce::TextButton
    {
    public:
        explicit VariationSlotButton(const juce::String& name) : juce::TextButton(name) {}
        std::function<void()> onRightClick;

        void mouseDown(const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu() && onRightClick != nullptr)
            {
                onRightClick();
                return;
            }
            juce::TextButton::mouseDown(e);
        }
    };
}

VariationPanel::VariationPanel()
{
    addPadButton.setTooltip("Tambahkan pad baru langsung dari satu atau beberapa berkas audio (.wav, .aif, .flac)");
    moveLeftButton.setTooltip("Geser pad terpilih 1 posisi ke kiri untuk menyesuaikan tata letak permainan");
    moveRightButton.setTooltip("Geser pad terpilih 1 posisi ke kanan untuk menyesuaikan tata letak permainan");
    reorderModeButton.setTooltip("Aktifkan mode susun untuk menyeret dan memindahkan urutan pad secara bebas");
    resetOrderButton.setTooltip("Kembalikan urutan pad instrumen ini ke susunan bawaan");

    addPadButton.onClick    = [this]() { if (onAddPadClicked != nullptr) onAddPadClicked(); };
    moveLeftButton.onClick  = [this]() { if (onMovePadLeft != nullptr) onMovePadLeft(); };
    moveRightButton.onClick = [this]() { if (onMovePadRight != nullptr) onMovePadRight(); };

    reorderModeButton.setClickingTogglesState(true);
    reorderModeButton.onClick = [this]()
    {
        if (onReorderModeToggled != nullptr)
            onReorderModeToggled(reorderModeButton.getToggleState());
    };

    resetOrderButton.onClick = [this]() { if (onResetPadOrder != nullptr) onResetPadOrder(); };

    addAndMakeVisible(addPadButton);
    addChildComponent(moveLeftButton);
    addChildComponent(moveRightButton);
    addChildComponent(reorderModeButton);
    addChildComponent(resetOrderButton);
}

void VariationPanel::setReorderModeState(bool enabled)
{
    reorderModeButton.setToggleState(enabled, juce::dontSendNotification);
}

void VariationPanel::setSlot(const SampleSlot* slot, bool usesLarasScale, int activeVariationIndex)
{
    variationNames.clear();
    activeVarIndex = activeVariationIndex;
    reorderControlsVisible = (slot != nullptr && !usesLarasScale);

    moveLeftButton.setVisible(reorderControlsVisible);
    moveRightButton.setVisible(reorderControlsVisible);
    reorderModeButton.setVisible(reorderControlsVisible);
    resetOrderButton.setVisible(reorderControlsVisible);

    if (slot == nullptr)
    {
        currentMidiNote = -1;
        headerText = "RUANG VARIASI BUNYI";
        subText = "Klik salah satu nada atau pad di bawah untuk melihat variasi bunyinya";
        hasRealVariations = false;
        rebuildButtons();
        repaint();
        return;
    }

    currentMidiNote = slot->midiNote;
    if (usesLarasScale && slot->octave > 0)
        headerText = "RUANG VARIASI: OKTAF " + juce::String(slot->octave) + " - NADA " + slot->label;
    else
        headerText = "RUANG VARIASI: " + slot->label.toUpperCase();

    if (slot->variations.empty())
    {
        hasRealVariations = false;
        subText = "Belum ada berkas audio untuk pad ini";
    }
    else
    {
        hasRealVariations = true;
        subText = juce::String(slot->variations.size()) + " variasi (klik: putar, klik kanan: kelola)";
        for (const auto& v : slot->variations)
            variationNames.add(v != nullptr ? v->fileName : "variasi.wav");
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
            auto btn = std::make_unique<VariationSlotButton>("V" + juce::String(i + 1));
            btn->setTooltip(variationNames[i] + " (klik kiri: putar, klik kanan: ganti, ekspor, atau hapus variasi)");
            btn->setClickingTogglesState(false);
            btn->setToggleState(i == activeVarIndex, juce::dontSendNotification);
            const int midi = currentMidiNote;
            btn->onClick = [this, midi, i]()
            {
                setActiveVariationIndex(i);
                if (onVariationClicked != nullptr && midi >= 0)
                    onVariationClicked(midi, i);
            };
            btn->onRightClick = [this, midi, i]()
            {
                if (onVariationContextMenu != nullptr && midi >= 0)
                    onVariationContextMenu(midi, i);
            };
            addAndMakeVisible(btn.get());
            varButtons.push_back(std::move(btn));
        }
    }
    else if (currentMidiNote >= 0)
    {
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
    using namespace SadalarasPalette;
    auto bounds = getLocalBounds().toFloat();
    g.setColour(surface);
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(border);
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    auto top = getLocalBounds().reduced(12, 6).removeFromTop(18);
    top.removeFromRight(reorderControlsVisible ? 350 : 62);

    g.setColour(accent);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText(headerText, top.removeFromLeft(220), juce::Justification::centredLeft, true);

    g.setColour(textMuted);
    g.setFont(juce::FontOptions(10.5f));
    g.drawText(subText, top, juce::Justification::centredRight, true);
}

void VariationPanel::resized()
{
    auto full = getLocalBounds().reduced(12, 5);
    auto topBar = full.removeFromTop(20);

    addPadButton.setBounds(topBar.removeFromRight(54));
    if (reorderControlsVisible)
    {
        topBar.removeFromRight(4);
        resetOrderButton.setBounds(topBar.removeFromRight(50));
        topBar.removeFromRight(4);
        reorderModeButton.setBounds(topBar.removeFromRight(76));
        topBar.removeFromRight(4);
        moveRightButton.setBounds(topBar.removeFromRight(66));
        topBar.removeFromRight(4);
        moveLeftButton.setBounds(topBar.removeFromRight(66));
    }

    if (varButtons.empty())
        return;

    full.removeFromTop(4);
    const int count = static_cast<int>(varButtons.size());
    const int gap = 6;
    const int btnW = juce::jmin(110, (full.getWidth() - gap * (count - 1)) / count);

    for (auto& btn : varButtons)
    {
        btn->setBounds(full.removeFromLeft(btnW));
        full.removeFromLeft(gap);
    }
}
