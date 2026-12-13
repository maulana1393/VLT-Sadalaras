#include "LarasKeyboard.h"
#include "SadalarasPalette.h"
#include <cmath>
#include <cstdint>

namespace
{
    // Computer keyboard shortcuts for direct playability without external MIDI controller
    constexpr const char* kQwertyKeys = "ASDFGHJKL;QWERTYUIOPZ";

    juce::String larasDegreeToJavanese(const juce::String& degree)
    {
        if (degree == "1") return "Ji";
        if (degree == "2") return "Ro";
        if (degree == "3") return "Lu";
        if (degree == "4") return "Pat";
        if (degree == "5") return "Ma";
        if (degree == "6") return "Nem";
        if (degree == "7") return "Pi";
        return {};
    }

    juce::Colour octaveAccentColour(int octave)
    {
        using namespace SadalarasPalette;
        if (octave == 1) return octave1;
        if (octave == 2) return octave2;
        return octave3;
    }

    int keyPressToSlotIndex(const juce::KeyPress& key)
    {
        const auto ch = juce::CharacterFunctions::toUpperCase(key.getTextCharacter());
        if (ch == 0)
            return -1;

        for (int i = 0; kQwertyKeys[i] != '\0'; ++i)
        {
            if (static_cast<juce::juce_wchar>(kQwertyKeys[i]) == ch)
                return i;
        }
        return -1;
    }
}

LarasKeyboardComponent::LarasKeyboardComponent(juce::MidiKeyboardState& state)
    : keyboardState(state)
{
    setWantsKeyboardFocus(true);
}

void LarasKeyboardComponent::setBank(std::shared_ptr<LoadedInstrumentBank> bank)
{
    releaseCurrentSlot();
    currentBank = std::move(bank);

    padPeaks.clear();
    if (currentBank != nullptr)
    {
        constexpr int kBuckets = 36;
        for (const auto& slot : currentBank->slots)
        {
            std::vector<float> peaks;
            if (!slot.variations.empty() && slot.variations.front() != nullptr
                && slot.variations.front()->buffer.getNumSamples() > kBuckets
                && slot.variations.front()->buffer.getNumChannels() > 0)
            {
                const auto& buf = slot.variations.front()->buffer;
                const auto* data = buf.getReadPointer(0);
                const int n = buf.getNumSamples();
                peaks.assign(kBuckets, 0.0f);
                float top = 0.0f;
                for (int b = 0; b < kBuckets; ++b)
                {
                    const int from = static_cast<int>(static_cast<int64_t>(n) * b / kBuckets);
                    const int to = static_cast<int>(static_cast<int64_t>(n) * (b + 1) / kBuckets);
                    float m = 0.0f;
                    for (int i = from; i < to; ++i)
                        m = juce::jmax(m, std::abs(data[i]));
                    peaks[static_cast<size_t>(b)] = m;
                    top = juce::jmax(top, m);
                }
                if (top > 0.0f)
                    for (auto& v : peaks)
                        v /= top;
            }
            padPeaks.push_back(std::move(peaks));
        }
    }
    selectedSlotIndex = (currentBank != nullptr && !currentBank->slots.empty()) ? 0 : -1;
    scrollOffsetY = 0.0f;
    repaint();
}

juce::uint64 LarasKeyboardComponent::computeActiveNoteMask() const noexcept
{
    if (currentBank == nullptr)
        return 0;
    juce::uint64 mask = 0;
    const size_t limit = juce::jmin<size_t>(currentBank->slots.size(), 64);
    for (size_t i = 0; i < limit; ++i)
    {
        if (keyboardState.isNoteOn(1, currentBank->slots[i].midiNote))
            mask |= (juce::uint64(1) << i);
    }
    return mask;
}

void LarasKeyboardComponent::computeGrid(int& numColsOut, int& totalRowsOut,
                                         float& cellWOut, float& cellHOut,
                                         float& maxScrollOut) const
{
    const auto area = padArea();
    const int count = (currentBank != nullptr) ? static_cast<int>(currentBank->slots.size()) : 0;
    const bool usesLaras = (currentBank != nullptr) && InstrumentModel::getInfo(currentBank->instrument).usesLarasScale;

    if (count <= 0)
    {
        numColsOut = 1;
        totalRowsOut = 1;
        cellWOut = static_cast<float>(area.getWidth());
        cellHOut = static_cast<float>(area.getHeight());
        maxScrollOut = 0.0f;
        return;
    }

    const int maxRowsByHeight = juce::jmax(1, area.getHeight() / 48);
    int visibleRows = 1;
    if (!usesLaras)
    {
        if (count <= 8)       { visibleRows = 1; numColsOut = count; }
        else if (count <= 16) { visibleRows = juce::jmin(2, maxRowsByHeight); numColsOut = (count + 1) / 2; }
        else if (count <= 24) { visibleRows = juce::jmin(3, maxRowsByHeight); numColsOut = (count + 2) / 3; }
        else                  { visibleRows = juce::jmin(3, maxRowsByHeight); numColsOut = 8; }
    }
    else
    {
        if (count <= 24)
        {
            visibleRows = 1;
            numColsOut = count;
        }
        else
        {
            visibleRows = juce::jmin(2, maxRowsByHeight);
            numColsOut = 12;
        }
    }

    totalRowsOut = (count + numColsOut - 1) / numColsOut;
    const float usableW = static_cast<float>(area.getWidth() - (totalRowsOut > visibleRows ? 6 : 0));
    cellWOut = usableW / static_cast<float>(juce::jmax(1, numColsOut));
    cellHOut = static_cast<float>(area.getHeight()) / static_cast<float>(juce::jmax(1, visibleRows));
    maxScrollOut = juce::jmax(0.0f, static_cast<float>(totalRowsOut) * cellHOut - static_cast<float>(area.getHeight()));
}

void LarasKeyboardComponent::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    int cols = 1, rows = 1;
    float cellW = 1.0f, cellH = 1.0f, maxScroll = 0.0f;
    computeGrid(cols, rows, cellW, cellH, maxScroll);
    if (maxScroll <= 0.0f)
        return;

    scrollOffsetY = juce::jlimit(0.0f, maxScroll, scrollOffsetY - wheel.deltaY * 48.0f);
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

void LarasKeyboardComponent::setReorderMode(bool enabled)
{
    reorderMode = enabled;
    dragFromIndex = -1;
    dragHoverIndex = -1;
    repaint();
}

bool LarasKeyboardComponent::canReorder() const
{
    return currentBank != nullptr && currentBank->slots.size() > 1
        && !InstrumentModel::getInfo(currentBank->instrument).usesLarasScale;
}

// Pad perkusi diberi satu baris petunjuk di bawah supaya cara menggeser urutan terlihat.
juce::Rectangle<int> LarasKeyboardComponent::padArea() const
{
    auto area = getLocalBounds().reduced(3);
    if (canReorder())
        area.removeFromBottom(14);
    return area;
}

int LarasKeyboardComponent::findSlotIndexAt(juce::Point<int> pos) const
{
    if (currentBank == nullptr || currentBank->slots.empty())
        return -1;

    const auto area = padArea();
    if (!area.contains(pos))
        return -1;

    const int count = static_cast<int>(currentBank->slots.size());
    int numCols = 1, totalRows = 1;
    float cellW = 1.0f, cellH = 1.0f, maxScroll = 0.0f;
    computeGrid(numCols, totalRows, cellW, cellH, maxScroll);

    const float clampedScroll = juce::jlimit(0.0f, maxScroll, scrollOffsetY);
    const int col = juce::jlimit(0, numCols - 1, static_cast<int>((static_cast<float>(pos.x - area.getX())) / cellW));
    const int row = juce::jlimit(0, totalRows - 1, static_cast<int>((static_cast<float>(pos.y - area.getY()) + clampedScroll) / cellH));
    const int idx = row * numCols + col;
    return (idx >= 0 && idx < count) ? idx : -1;
}

juce::Rectangle<float> LarasKeyboardComponent::padRect(int slotIndex) const
{
    if (currentBank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(currentBank->slots.size()))
        return {};
    const auto area = padArea();
    int numCols = 1, totalRows = 1;
    float cellW = 1.0f, cellH = 1.0f, maxScroll = 0.0f;
    computeGrid(numCols, totalRows, cellW, cellH, maxScroll);
    const float clampedScroll = juce::jlimit(0.0f, maxScroll, scrollOffsetY);
    return { static_cast<float>(area.getX()) + static_cast<float>(slotIndex % numCols) * cellW + 1.5f,
             static_cast<float>(area.getY()) + static_cast<float>(slotIndex / numCols) * cellH - clampedScroll + 1.5f,
             cellW - 3.0f, cellH - 3.0f };
}

static bool isDroppableAudio(const juce::String& path)
{
    const juce::File f(path);
    return f.hasFileExtension("wav") || f.hasFileExtension("aif") || f.hasFileExtension("aiff") || f.hasFileExtension("flac");
}

bool LarasKeyboardComponent::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& f : files)
        if (isDroppableAudio(f))
            return true;
    return false;
}

void LarasKeyboardComponent::fileDragEnter(const juce::StringArray&, int x, int y)
{
    dropActive = true;
    dropHoverIndex = findSlotIndexAt({ x, y });
    repaint();
}

void LarasKeyboardComponent::fileDragMove(const juce::StringArray&, int x, int y)
{
    const int idx = findSlotIndexAt({ x, y });
    if (idx != dropHoverIndex || !dropActive)
    {
        dropActive = true;
        dropHoverIndex = idx;
        repaint();
    }
}

void LarasKeyboardComponent::fileDragExit(const juce::StringArray&)
{
    dropActive = false;
    dropHoverIndex = -1;
    repaint();
}

void LarasKeyboardComponent::filesDropped(const juce::StringArray& files, int x, int y)
{
    const int idx = findSlotIndexAt({ x, y });
    dropActive = false;
    dropHoverIndex = -1;
    repaint();

    juce::Array<juce::File> audio;
    for (const auto& f : files)
        if (isDroppableAudio(f))
            audio.add(juce::File(f));
    if (!audio.isEmpty() && onFilesDropped != nullptr)
        onFilesDropped(idx, audio);
}

void LarasKeyboardComponent::paintOverChildren(juce::Graphics& g)
{
    if (!dropActive)
        return;
    g.setColour(SadalarasPalette::accent);
    if (dropHoverIndex >= 0)
    {
        const auto r = padRect(dropHoverIndex);
        g.setColour(SadalarasPalette::accent.withAlpha(0.22f));
        g.fillRoundedRectangle(r, 5.0f);
        g.setColour(SadalarasPalette::accent);
        g.drawRoundedRectangle(r.reduced(1.0f), 5.0f, 2.5f);
    }
    else
    {
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.5f), 6.0f, 2.5f);
        g.setFont(juce::FontOptions(12.0f));
        g.drawText("Lepas di sini untuk membuat pad baru", getLocalBounds(), juce::Justification::centred);
    }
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
    if (e.mods.isPopupMenu())
    {
        const int idx = findSlotIndexAt(e.getPosition());
        if (idx >= 0)
        {
            selectedSlotIndex = idx;
            if (onSlotSelected != nullptr)
                onSlotSelected(idx);
            repaint();
        }
        if (onSlotContextMenu != nullptr)
            onSlotContextMenu(idx);
        return;
    }
    if ((reorderMode || e.mods.isShiftDown()) && canReorder())
    {
        dragFromIndex = findSlotIndexAt(e.getPosition());
        dragHoverIndex = dragFromIndex;
        if (dragFromIndex >= 0)
        {
            selectedSlotIndex = dragFromIndex;
            if (onSlotSelected != nullptr)
                onSlotSelected(dragFromIndex);
            repaint();
        }
        return;
    }
    triggerSlot(findSlotIndexAt(e.getPosition()));
}

void LarasKeyboardComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (dragFromIndex >= 0)
    {
        const int hover = findSlotIndexAt(e.getPosition());
        if (hover != dragHoverIndex)
        {
            dragHoverIndex = hover;
            repaint();
        }
        return;
    }
    const int idx = findSlotIndexAt(e.getPosition());
    if (idx >= 0)
        triggerSlot(idx);
    else
        releaseCurrentSlot();
}

void LarasKeyboardComponent::mouseUp(const juce::MouseEvent& e)
{
    if (dragFromIndex >= 0)
    {
        const int from = dragFromIndex;
        dragFromIndex = -1;
        dragHoverIndex = -1;
        const int to = findSlotIndexAt(e.getPosition());
        if (to >= 0 && to != from && onSlotMoved != nullptr)
            onSlotMoved(from, to);
        repaint();
        return;
    }
    releaseCurrentSlot();
}

bool LarasKeyboardComponent::keyPressed(const juce::KeyPress& key)
{
    if (currentBank == nullptr || currentBank->slots.empty())
        return false;

    const int count = static_cast<int>(currentBank->slots.size());

    if (canReorder() && key.getModifiers().isShiftDown()
        && (key.getKeyCode() == juce::KeyPress::leftKey || key.getKeyCode() == juce::KeyPress::rightKey)
        && selectedSlotIndex >= 0)
    {
        const int to = juce::jlimit(0, count - 1, selectedSlotIndex + (key.getKeyCode() == juce::KeyPress::leftKey ? -1 : 1));
        if (to != selectedSlotIndex && onSlotMoved != nullptr)
            onSlotMoved(selectedSlotIndex, to);
        return true;
    }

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

    const int qwertyIdx = keyPressToSlotIndex(key);
    if (qwertyIdx >= 0 && qwertyIdx < count)
    {
        triggerSlot(qwertyIdx);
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

    if (currentBank != nullptr && currentBank->slots.empty())
    {
        g.setColour(textMuted);
        g.setFont(juce::FontOptions(13.0f));
        g.drawFittedText(currentBank->instrument == InstrumentId::Lainnya
                             ? "Belum ada alat tambahan.\nKlik Rekaman... lalu Tambah Alat Musik, tombol + Pad, atau seret berkas audio ke sini."
                             : "Belum ada pad.\nKlik + Pad atau seret berkas audio (.wav, .aif, .flac) ke sini untuk membuat pad pertama.",
                         getLocalBounds().reduced(24, 8), juce::Justification::centred, 3);
        return;
    }
    if (currentBank == nullptr)
        return;

    const auto area = padArea();
    const int count = static_cast<int>(currentBank->slots.size());
    const bool usesLaras = InstrumentModel::getInfo(currentBank->instrument).usesLarasScale;

    if (canReorder())
    {
        g.setColour(textMuted.withAlpha(0.85f));
        g.setFont(juce::FontOptions(10.0f));
        g.drawText("Susun pad: tahan Shift lalu seret, atau Shift + panah kiri/kanan  |  Klik kanan pad untuk opsi",
                   getLocalBounds().removeFromBottom(15).reduced(6, 0),
                   juce::Justification::centredLeft, true);
    }

    int numCols = 1, totalRows = 1;
    float cellW = 1.0f, cellH = 1.0f, maxScroll = 0.0f;
    computeGrid(numCols, totalRows, cellW, cellH, maxScroll);
    const float clampedScroll = juce::jlimit(0.0f, maxScroll, scrollOffsetY);

    {
        juce::Graphics::ScopedSaveState clipState(g);
        g.reduceClipRegion(area);

        for (int i = 0; i < count; ++i)
        {
            const auto& slot = currentBank->slots[static_cast<size_t>(i)];
            const bool isPressed = (i == pressedSlotIndex) || keyboardState.isNoteOn(1, slot.midiNote);
            const bool hasSamples = !slot.variations.empty();
            const bool techniquePad = !usesLaras || slot.octave == 0;
            const juce::Colour keyAccent = !techniquePad ? octaveAccentColour(slot.octave) : octave2;

            const int row = i / numCols;
            const int col = i % numCols;

            juce::Rectangle<float> cell(
                static_cast<float>(area.getX()) + static_cast<float>(col) * cellW + 1.5f,
                static_cast<float>(area.getY()) + static_cast<float>(row) * cellH - clampedScroll + 1.5f,
                cellW - 3.0f,
                cellH - 3.0f);

            if (cell.getBottom() < static_cast<float>(area.getY()) || cell.getY() > static_cast<float>(area.getBottom()))
                continue;

            // 3D metallic gamelan bilah surface gradient
            if (isPressed)
            {
                juce::ColourGradient pressGrad(keyAccent.brighter(0.18f), cell.getTopLeft(),
                                               keyAccent.darker(0.18f), cell.getBottomLeft(), false);
                g.setGradientFill(pressGrad);
            }
            else if (hasSamples)
            {
                juce::ColourGradient bilahGrad(knobBody.brighter(0.16f), cell.getTopLeft(),
                                               knobBody.darker(0.24f), cell.getBottomLeft(), false);
                g.setGradientFill(bilahGrad);
            }
            else
            {
                juce::ColourGradient emptyGrad(surfaceInner.brighter(0.05f), cell.getTopLeft(),
                                               background, cell.getBottomLeft(), false);
                g.setGradientFill(emptyGrad);
            }
            g.fillRoundedRectangle(cell, 5.0f);

            // Top bevel highlight + octave color bar
            if (!isPressed)
            {
                g.setColour(hasSamples ? keyAccent : keyAccent.withAlpha(0.45f));
                g.fillRoundedRectangle(cell.withHeight(4.0f), 2.0f);
                g.setColour(textPrimary.withAlpha(hasSamples ? 0.12f : 0.04f));
                g.drawHorizontalLine(static_cast<int>(cell.getY() + 5.0f), cell.getX() + 3.0f, cell.getRight() - 3.0f);
            }

            const bool isSelected = (i == selectedSlotIndex);
            const bool isDragTarget = (dragFromIndex >= 0 && i == dragHoverIndex);
            g.setColour(isDragTarget ? okGreen : (isSelected ? (hasKeyboardFocus(true) ? focusRing : keyAccent) : border));
            g.drawRoundedRectangle(cell, 5.0f, (isSelected || isDragTarget) ? 1.8f : 1.0f);

            // Top-right QWERTY shortcut hint
            if (i < 21)
            {
                g.setColour(isPressed ? textDark.withAlpha(0.75f) : textMuted.withAlpha(0.7f));
                g.setFont(juce::FontOptions(8.5f));
                g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>(kQwertyKeys[i])),
                           cell.reduced(3.0f, 4.0f).withHeight(12.0f).toNearestInt(),
                           juce::Justification::centredRight);
            }

            if (hasSamples && static_cast<size_t>(i) < padPeaks.size() && !padPeaks[static_cast<size_t>(i)].empty()
                && cell.getHeight() > 70.0f)
            {
                const auto& pk = padPeaks[static_cast<size_t>(i)];
                const auto wave = cell.reduced(10.0f, 0.0f).withTop(cell.getCentreY() + 14.0f).withBottom(cell.getBottom() - 20.0f);
                if (wave.getHeight() > 8.0f)
                {
                    g.setColour((isPressed ? textDark : keyAccent).withAlpha(isPressed ? 0.7f : 0.6f));
                    const float step = wave.getWidth() / static_cast<float>(pk.size());
                    for (size_t b = 0; b < pk.size(); ++b)
                    {
                        const float h = juce::jmax(1.5f, pk[b] * wave.getHeight());
                        g.fillRect(wave.getX() + static_cast<float>(b) * step + 0.5f, wave.getCentreY() - h * 0.5f,
                                   juce::jmax(1.0f, step - 1.0f), h);
                    }
                }
            }

            if (!hasSamples && !isPressed && cell.getHeight() > 44.0f)
            {
                g.setColour(textMuted.withAlpha(0.6f));
                g.setFont(juce::FontOptions(9.0f));
                g.drawText("seret audio", cell.reduced(4.0f, 6.0f).removeFromBottom(12.0f).toNearestInt(), juce::Justification::centred);
            }

            if (!techniquePad)
            {
                g.setColour(isPressed ? textDark : keyAccent);
                g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
                g.drawText("O" + juce::String(slot.octave),
                           cell.reduced(3.0f, 4.0f).withHeight(12.0f).toNearestInt(),
                           juce::Justification::centredLeft);

                auto centerArea = cell.reduced(2.0f, 16.0f);
                g.setColour(isPressed ? textDark
                                      : (hasSamples ? textPrimary : textMuted));
                g.setFont(juce::FontOptions(15.5f, juce::Font::bold));
                g.drawText(slot.label, centerArea.removeFromTop(centerArea.getHeight() * 0.62f).toNearestInt(),
                           juce::Justification::centred);

                g.setColour(isPressed ? textDark.withAlpha(0.85f) : textMuted);
                g.setFont(juce::FontOptions(9.5f));
                g.drawText(larasDegreeToJavanese(slot.label), centerArea.toNearestInt(),
                           juce::Justification::centred);
            }
            else
            {
                const bool compact = cell.getHeight() < 56.0f;
                const auto labelArea = compact
                                           ? cell.reduced(4.0f, 5.0f).withTrimmedBottom(hasSamples ? 10.0f : 0.0f)
                                           : cell.reduced(4.0f, 12.0f).withTrimmedBottom(hasSamples ? 6.0f : 0.0f);
                g.setColour(isPressed ? textDark
                                      : (hasSamples ? textPrimary : textMuted));
                g.setFont(juce::FontOptions(compact ? 10.5f : 11.5f, juce::Font::bold));
                g.drawFittedText(slot.label, labelArea.toNearestInt(),
                                 juce::Justification::centred, 2);
            }

            if (hasSamples)
            {
                g.setColour(isPressed ? textDark : keyAccent);
                g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
                g.drawText(juce::String(slot.variations.size()) + "v",
                           cell.removeFromBottom(12.0f).toNearestInt(),
                           juce::Justification::centred);
            }
        }
    }

    // Indikator gulir vertikal halus bila pad lebih dari 24
    if (maxScroll > 0.0f)
    {
        const float trackH = static_cast<float>(area.getHeight()) - 6.0f;
        const float ratio = static_cast<float>(area.getHeight()) / (static_cast<float>(area.getHeight()) + maxScroll);
        const float thumbH = juce::jmax(18.0f, trackH * ratio);
        const float thumbY = static_cast<float>(area.getY()) + 3.0f + (trackH - thumbH) * (clampedScroll / maxScroll);
        g.setColour(accent.withAlpha(0.65f));
        g.fillRoundedRectangle(static_cast<float>(area.getRight() - 4), thumbY, 3.0f, thumbH, 1.5f);
    }
}
