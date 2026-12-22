#include "LarasKeyboard.h"
#include "PianoKeyboardGeometry.h"
#include "SadalarasPalette.h"
#include "TutsColourRule.h"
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

    // Warna penanda kategori pad pada tampilan tuts:
    // kuning = oktaf variasi (oktaf pertama yang terisi), putih = oktaf artikulasi (oktaf kedua),
    // netral = oktaf berikutnya. Pad teknik (octave 0) selalu putih.
    juce::Colour kategoriKeyColour(int slotOctave, int midiNote, int lowestNote)
    {
        using namespace SadalarasPalette;
        switch (TutsColourRule::kategoriFor(slotOctave, midiNote, lowestNote))
        {
            case TutsColourRule::Kategori::Variasi:    return kuningVariasi;
            case TutsColourRule::Kategori::Artikulasi: return putihArtikulasi;
            case TutsColourRule::Kategori::Netral:
            default:                                   return tutsNetral;
        }
    }

    // Frekuensi nada memakai acuan A4 yang dapat diatur (baku: 440 Hz).
    double noteFrequencyHz(int midiNote, double a4)
    {
        return TutsColourRule::noteFrequencyHz(midiNote, a4);
    }

    juce::String formatFrequency(double hz)
    {
        return TutsColourRule::formatFrequency(hz);
    }

    juce::String formatFrequencyCompact(double hz)
    {
        return TutsColourRule::formatFrequencyCompact(hz);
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
    qwertyHeldMidi.fill(-1);
}

void LarasKeyboardComponent::setBank(std::shared_ptr<LoadedInstrumentBank> bank)
{
    releaseCurrentSlot();
    releaseAllQwertyKeys();
    currentBank = std::move(bank);
    qwertyBaseSlot = 0;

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
        if (keyboardState.isNoteOnForChannels(0xffff, currentBank->slots[i].midiNote))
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

void LarasKeyboardComponent::setTuningReference(double a4Hz) noexcept
{
    const double clamped = juce::jlimit(430.0, 450.0, a4Hz);
    if (std::abs(clamped - tuningA4) < 0.0001)
        return;
    tuningA4 = clamped;
    repaint();
}

bool LarasKeyboardComponent::canReorder() const
{
    // Semua instrumen (termasuk melodis) bisa disusun ulang pad-nya.
    return currentBank != nullptr && currentBank->slots.size() > 1;
}

void LarasKeyboardComponent::setLayoutMode(LayoutMode mode)
{
    if (layoutMode == mode)
        return;
    releaseAllQwertyKeys();
    layoutMode = mode;
    scrollOffsetY = 0.0f;
    repaint();
}

bool LarasKeyboardComponent::isPiano88LayoutActive() const noexcept
{
    return layoutMode == LayoutMode::Piano88 && currentBank != nullptr;
}

bool LarasKeyboardComponent::isTutsLayoutActive() const noexcept
{
    // Tampilan tuts piano tersedia untuk semua instrumen (melodis maupun ritmis).
    return layoutMode == LayoutMode::Tuts && currentBank != nullptr
        && !currentBank->slots.empty();
}

void LarasKeyboardComponent::shiftPianoRange(int octaveDelta) noexcept
{
    pianoRangeStartNote = PianoKeyboardGeometry::clampPianoRangeStart(
        pianoRangeStartNote + juce::jlimit(-1, 1, octaveDelta) * 12);
    repaint();
}

bool LarasKeyboardComponent::canShiftPianoRange(int octaveDelta) const noexcept
{
    if (octaveDelta == 0) return true;
    const int next = PianoKeyboardGeometry::clampPianoRangeStart(
        pianoRangeStartNote + (octaveDelta < 0 ? -12 : 12));
    return next != pianoRangeStartNote;
}

juce::String LarasKeyboardComponent::getPianoRangeLabel() const
{
    const int end = juce::jmin(PianoKeyboardGeometry::kHighestNote, pianoRangeStartNote + 35);
    return TutsColourRule::noteName(pianoRangeStartNote) + "–" + TutsColourRule::noteName(end);
}

bool LarasKeyboardComponent::handlePianoRangeClick(juce::Point<int> position)
{
    const auto area = padArea().withTrimmedBottom(22);
    if (!isPiano88LayoutActive() || position.y < area.getBottom() || position.y >= getHeight())
        return false;
    if (position.x < area.getCentreX()) shiftPianoRange(-1);
    else shiftPianoRange(1);
    return true;
}

int LarasKeyboardComponent::findSlotIndexForMidiNote(int midiNote) const
{
    if (currentBank == nullptr || midiNote < 0)
        return -1;
    const auto it = currentBank->midiToSlotIndex.find(midiNote);
    if (it == currentBank->midiToSlotIndex.end())
        return -1;
    const int idx = static_cast<int>(it->second);
    return (idx >= 0 && idx < static_cast<int>(currentBank->slots.size())) ? idx : -1;
}

int LarasKeyboardComponent::midiNoteForSlot(int slotIndex) const
{
    if (currentBank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(currentBank->slots.size()))
        return -1;
    return currentBank->slots[static_cast<size_t>(slotIndex)].midiNote;
}

int LarasKeyboardComponent::octaveStepForBank() const noexcept
{
    if (currentBank == nullptr)
        return 5;
    return currentBank->laras == Laras::Pelog ? 7 : 5;
}

int LarasKeyboardComponent::qwertySlotIndexAt(int keyIndex) const
{
    if (currentBank == nullptr || currentBank->slots.empty()
        || keyIndex < 0 || keyIndex >= kQwertyKeyCount)
        return -1;
    const int count = static_cast<int>(currentBank->slots.size());
    return (qwertyBaseSlot + keyIndex) % count;
}

void LarasKeyboardComponent::shiftQwertyOctave(int direction)
{
    if (currentBank == nullptr || currentBank->slots.empty())
        return;
    const int count = static_cast<int>(currentBank->slots.size());
    const int step = octaveStepForBank();
    qwertyBaseSlot = ((qwertyBaseSlot + direction * step) % count + count) % count;
    repaint();
}

void LarasKeyboardComponent::noteOnSlotForKey(int slotIndex)
{
    if (currentBank == nullptr || slotIndex < 0
        || slotIndex >= static_cast<int>(currentBank->slots.size()))
        return;
    selectedSlotIndex = slotIndex;
    keyboardState.noteOn(1, currentBank->slots[static_cast<size_t>(slotIndex)].midiNote, 0.9f);
    if (onSlotSelected != nullptr)
        onSlotSelected(slotIndex);
    repaint();
}

void LarasKeyboardComponent::releaseAllQwertyKeys()
{
    for (int i = 0; i < kQwertyKeyCount; ++i)
    {
        const auto idx = static_cast<size_t>(i);
        if (qwertyHeld[idx] && qwertyHeldMidi[idx] >= 0)
            keyboardState.noteOff(1, qwertyHeldMidi[idx], 0.0f);
        qwertyHeld[idx] = false;
        qwertyHeldMidi[idx] = -1;
    }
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

    if (isPiano88LayoutActive())
    {
        // Sama dengan paint: 22 px legenda di bawah, agar klik/seret tepat di tuts yang digambar.
        const int note = PianoKeyboardGeometry::pianoRangeMidiNoteAtPoint(
            area.withTrimmedBottom(22).toFloat(), pianoRangeStartNote, pos.toFloat());
        return findSlotIndexForMidiNote(note);
    }

    if (isTutsLayoutActive())
    {
        const float keyW = static_cast<float>(area.getWidth()) / static_cast<float>(count);
        if (keyW <= 0.0f)
            return -1;
        const int idx = static_cast<int>((static_cast<float>(pos.x - area.getX())) / keyW);
        return (idx >= 0 && idx < count) ? idx : -1;
    }

    int numCols = 1, totalRows = 1;
    float cellW = 1.0f, cellH = 1.0f, maxScroll = 0.0f;
    computeGrid(numCols, totalRows, cellW, cellH, maxScroll);

    const float clampedScroll = juce::jlimit(0.0f, maxScroll, scrollOffsetY);
    const int col = juce::jlimit(0, numCols - 1, static_cast<int>((static_cast<float>(pos.x - area.getX())) / cellW));
    const int row = juce::jlimit(0, totalRows - 1, static_cast<int>((static_cast<float>(pos.y - area.getY()) + clampedScroll) / cellH));
    const int idx = row * numCols + col;
    return (idx >= 0 && idx < count) ? idx : -1;
}

juce::Rectangle<float> LarasKeyboardComponent::keyRect(int slotIndex) const
{
    if (currentBank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(currentBank->slots.size()))
        return {};
    const auto area = padArea();
    if (isPiano88LayoutActive())
        return PianoKeyboardGeometry::pianoRangeKeyRect(
                   area.withTrimmedBottom(22).toFloat(), pianoRangeStartNote,
                   currentBank->slots[static_cast<size_t>(slotIndex)].midiNote);

    const int count = static_cast<int>(currentBank->slots.size());
    const float gap = 2.0f;
    const float keyW = static_cast<float>(area.getWidth()) / static_cast<float>(juce::jmax(1, count));
    return { static_cast<float>(area.getX()) + static_cast<float>(slotIndex) * keyW + gap * 0.5f,
             static_cast<float>(area.getY()) + 3.0f,
             keyW - gap,
             static_cast<float>(area.getHeight()) - 6.0f };
}

juce::Rectangle<float> LarasKeyboardComponent::padRect(int slotIndex) const
{
    if (currentBank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(currentBank->slots.size()))
        return {};
    if (isTutsLayoutActive() || isPiano88LayoutActive())
        return keyRect(slotIndex);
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
    const auto area = padArea().withTrimmedBottom(22);
    const int midiNote = isPiano88LayoutActive()
                             ? PianoKeyboardGeometry::pianoRangeMidiNoteAtPoint(area.toFloat(), pianoRangeStartNote,
                                                                               { static_cast<float>(x), static_cast<float>(y) })
                             : -1;
    dropActive = false;
    dropHoverIndex = -1;
    repaint();

    juce::Array<juce::File> audio;
    for (const auto& f : files)
        if (isDroppableAudio(f))
            audio.add(juce::File(f));
    if (!audio.isEmpty() && midiNote >= PianoKeyboardGeometry::kLowestNote
        && onPianoNoteFilesDropped != nullptr)
        onPianoNoteFilesDropped(midiNote, audio);
    else if (!audio.isEmpty() && onFilesDropped != nullptr)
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
    // Strip di bawah tuts piano (22 px legenda) berfungsi sebagai tombol geser oktaf.
    if (isPiano88LayoutActive() && !canReorder() && handlePianoRangeClick(e.getPosition()))
        return;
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

    if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey)
    {
        shiftQwertyOctave(key == juce::KeyPress::upKey ? 1 : -1);
        return true;
    }

    const int qwertyIdx = keyPressToSlotIndex(key);
    if (qwertyIdx >= 0 && qwertyIdx < kQwertyKeyCount)
    {
        const int slotIdx = qwertySlotIndexAt(qwertyIdx);
        if (slotIdx >= 0)
        {
            const auto idx = static_cast<size_t>(qwertyIdx);
            if (!qwertyHeld[idx])
            {
                qwertyHeld[idx] = true;
                qwertyHeldMidi[idx] = currentBank->slots[static_cast<size_t>(slotIdx)].midiNote;
                noteOnSlotForKey(slotIdx);
            }
            return true;
        }
    }

    return false;
}

bool LarasKeyboardComponent::keyStateChanged(bool)
{
    if (currentBank == nullptr || currentBank->slots.empty())
        return false;

    bool handled = false;
    for (int i = 0; i < kQwertyKeyCount; ++i)
    {
        const auto idx = static_cast<size_t>(i);
        const bool down = juce::KeyPress::isKeyCurrentlyDown(static_cast<int>(kQwertyKeys[i]));
        if (down == qwertyHeld[idx])
            continue;

        handled = true;
        if (down)
        {
            const int slotIdx = qwertySlotIndexAt(i);
            if (slotIdx >= 0 && slotIdx < static_cast<int>(currentBank->slots.size()))
            {
                qwertyHeld[idx] = true;
                qwertyHeldMidi[idx] = currentBank->slots[static_cast<size_t>(slotIdx)].midiNote;
                noteOnSlotForKey(slotIdx);
            }
        }
        else
        {
            qwertyHeld[idx] = false;
            const int midi = qwertyHeldMidi[idx];
            if (midi >= 0)
                keyboardState.noteOff(1, midi, 0.0f);
            qwertyHeldMidi[idx] = -1;
            repaint();
        }
    }
    return handled;
}

void LarasKeyboardComponent::focusGained(FocusChangeType)
{
    repaint();
}

void LarasKeyboardComponent::focusLost(FocusChangeType)
{
    releaseCurrentSlot();
    releaseAllQwertyKeys();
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
    const int lowestNote = lowestSlotMidiNote();

    if (canReorder())
    {
        g.setColour(textMuted.withAlpha(0.85f));
        g.setFont(juce::FontOptions(10.0f));
        g.drawText("Susun pad: aktifkan Susun Pad atau tahan Shift lalu seret, atau Shift + panah kiri/kanan  |  Klik kanan pad untuk opsi",
                   getLocalBounds().removeFromBottom(15).reduced(6, 0),
                   juce::Justification::centredLeft, true);
    }

    int numCols = 1, totalRows = 1;
    float cellW = 1.0f, cellH = 1.0f, maxScroll = 0.0f;
    if (isTutsLayoutActive())
    {
        paintTutsLayout(g, area.withTrimmedBottom(16));
        paintTutsLegend(g, area);
        return;
    }
    if (isPiano88LayoutActive())
    {
        paintPiano88Layout(g, area.withTrimmedBottom(22));
        paintTutsLegend(g, area);
        return;
    }

    computeGrid(numCols, totalRows, cellW, cellH, maxScroll);
    const float clampedScroll = juce::jlimit(0.0f, maxScroll, scrollOffsetY);

    {
        juce::Graphics::ScopedSaveState clipState(g);
        g.reduceClipRegion(area);

        for (int i = 0; i < count; ++i)
        {
            const auto& slot = currentBank->slots[static_cast<size_t>(i)];
            const bool isPressed = (i == pressedSlotIndex) || keyboardState.isNoteOnForChannels(0xffff, slot.midiNote);
            const bool hasSamples = !slot.variations.empty();
            const bool techniquePad = !usesLaras || slot.octave == 0;
            const juce::Colour keyAccent = kategoriKeyColour(slot.octave, slot.midiNote, lowestNote);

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

            // Top-right QWERTY shortcut hint (mengikuti oktaf dasar pemetaan)
            const int qwertyHintIdx = ((i - qwertyBaseSlot) % count + count) % count;
            if (qwertyHintIdx >= 0 && qwertyHintIdx < kQwertyKeyCount)
            {
                g.setColour(isPressed ? textDark.withAlpha(0.75f) : textMuted.withAlpha(0.7f));
                g.setFont(juce::FontOptions(8.5f));
                g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>(kQwertyKeys[qwertyHintIdx])),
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

// Tampilan tumpuk tuts piano laras: satu tuts per nada, dipisah garis tiap oktaf.
// Hanya dipakai untuk instrumen melodis (15 nada Slendro / 21 nada Pelog).
int LarasKeyboardComponent::lowestSlotMidiNote() const noexcept
{
    int lowest = -1;
    if (currentBank != nullptr)
        for (const auto& slot : currentBank->slots)
            if (slot.midiNote >= 0 && (lowest < 0 || slot.midiNote < lowest))
                lowest = slot.midiNote;
    return lowest;
}

void LarasKeyboardComponent::paintTutsLegend(juce::Graphics& g, juce::Rectangle<int> area) const
{
    using namespace SadalarasPalette;
    if (area.getWidth() <= 0)
        return;

    auto row = area.withTop(area.getBottom() - 16).reduced(6, 0);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));

    auto drawChip = [&](juce::Colour colour, const juce::String& text)
    {
        if (row.getWidth() <= 0)
            return;
        const int w = juce::jmin(row.getWidth(), 8 + text.length() * 6);
        auto chip = row.removeFromLeft(w);
        g.setColour(colour);
        g.fillRoundedRectangle(chip.removeFromLeft(7).withSizeKeepingCentre(7, 7).toFloat(), 1.5f);
        g.setColour(textMuted);
        g.drawText(text, chip, juce::Justification::centredLeft, false);
        row.removeFromLeft(8);
    };

    drawChip(kuningVariasi, "Oktaf 1: variasi");
    drawChip(putihArtikulasi, "Oktaf 2: artikulasi");
    drawChip(surfaceInner.brighter(0.25f), "Abu: kosong");

    if (reorderMode)
    {
        g.setColour(accent);
        g.drawText("Mode Susun Pad: seret tuts", row, juce::Justification::centredRight, false);
    }
    else
    {
        g.setColour(textMuted);
        juce::String readout = "Acuan nada A4 = " + formatFrequency(tuningA4);
        if (currentBank != nullptr && selectedSlotIndex >= 0
            && selectedSlotIndex < static_cast<int>(currentBank->slots.size()))
        {
            const int note = currentBank->slots[static_cast<size_t>(selectedSlotIndex)].midiNote;
            readout << juce::String(juce::CharPointer_UTF8(" \xc2\xb7 ")) << "Pad ini " << TutsColourRule::noteName(note) << " = "
                    << formatFrequency(noteFrequencyHz(note, tuningA4));
        }
        g.drawText(readout, row, juce::Justification::centredRight, false);
    }
}

void LarasKeyboardComponent::paintTutsLayout(juce::Graphics& g, juce::Rectangle<int> area) const
{
    using namespace SadalarasPalette;
    if (currentBank == nullptr)
        return;

    const int count = static_cast<int>(currentBank->slots.size());
    if (count <= 0)
        return;

    juce::Graphics::ScopedSaveState clipState(g);
    g.reduceClipRegion(area);

    const float gap = 2.0f;
    const float keyW = static_cast<float>(area.getWidth()) / static_cast<float>(count);
    const int lowestNote = lowestSlotMidiNote();

    for (int i = 0; i < count; ++i)
    {
        const auto& slot = currentBank->slots[static_cast<size_t>(i)];

        const auto rect = keyRect(i);
        if (rect.isEmpty() || rect.getWidth() <= 0.0f || rect.getHeight() <= 0.0f)
            continue;
        const juce::Rectangle<float> key = rect;

        const bool hasSamples = !slot.variations.empty();
        const bool isPressed = (i == pressedSlotIndex) || keyboardState.isNoteOnForChannels(0xffff, slot.midiNote);
        const bool isSelected = (i == selectedSlotIndex);
        const juce::Colour keyAccent = kategoriKeyColour(slot.octave, slot.midiNote, lowestNote);

        // Badan tuts: ivory bernuansa warna kategori bila ada rekaman, gelap bila kosong.
        juce::Colour topCol, bottomCol;
        if (isPressed)      { topCol = keyAccent.brighter(0.20f); bottomCol = keyAccent.darker(0.18f); }
        else if (hasSamples){ topCol = keyAccent.interpolatedWith(juce::Colour(0xfff4efe4), 0.72f);
                              bottomCol = keyAccent.interpolatedWith(juce::Colour(0xffd6cdba), 0.66f); }
        else                { topCol = surfaceInner.brighter(0.06f); bottomCol = background; }

        g.setGradientFill(juce::ColourGradient(topCol, key.getX(), key.getY(),
                                               bottomCol, key.getX(), key.getBottom(), false));
        g.fillRoundedRectangle(key, 6.0f);

        // Bilah warna oktaf di bagian atas + bibir tuts di bagian bawah.
        g.setColour(isPressed ? textDark.withAlpha(0.55f) : keyAccent);
        g.fillRoundedRectangle(key.withHeight(5.0f), 2.5f);
        g.setColour(isPressed ? textDark.withAlpha(0.35f) : (hasSamples ? juce::Colour(0xffb9ad93) : border));
        g.fillRoundedRectangle(key.withTop(key.getBottom() - 7.0f), 3.0f);

        if (i > 0 && currentBank->slots[static_cast<size_t>(i - 1)].octave != slot.octave)
        {
            g.setColour(background.withAlpha(0.9f));
            g.fillRect(key.getX() - gap * 0.5f - 1.0f, key.getY(), 2.0f, key.getHeight());
        }

        g.setColour(isPressed ? focusRing : (isSelected ? accent : (hasSamples ? brassBorder.withAlpha(0.55f) : border)));
        g.drawRoundedRectangle(key, 6.0f, (isPressed || isSelected) ? 2.0f : 1.0f);

        const juce::Colour ink = isPressed ? textDark : (hasSamples ? textDark.withAlpha(0.88f) : textMuted.withAlpha(0.75f));

        const int qIdx = ((i - qwertyBaseSlot) % count + count) % count;
        if (qIdx < kQwertyKeyCount)
        {
            g.setColour(isPressed ? textDark.withAlpha(0.7f)
                                  : (hasSamples ? textDark.withAlpha(0.42f) : textMuted.withAlpha(0.55f)));
            g.setFont(juce::FontOptions(9.0f));
            g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>(kQwertyKeys[qIdx])),
                       key.reduced(4.0f, 8.0f).withHeight(12.0f), juce::Justification::centredRight);
        }

        auto labelArea = key.reduced(2.0f, 14.0f).withTrimmedBottom(12.0f);
        g.setColour(ink);
        g.setFont(juce::FontOptions(juce::jlimit(10.0f, 20.0f, keyW * 0.42f), juce::Font::bold));
        g.drawFittedText(slot.label, labelArea.removeFromTop(labelArea.getHeight() * 0.58f).toNearestInt(),
                         juce::Justification::centred, 1, 0.6f);
        g.setColour(isPressed ? textDark.withAlpha(0.8f)
                              : (hasSamples ? textDark.withAlpha(0.55f) : textMuted.withAlpha(0.7f)));
        g.setFont(juce::FontOptions(9.5f));
        const juce::String noteName = juce::MidiMessage::getMidiNoteName(slot.midiNote, true, true, 3);
        juce::String subLabel;
        if (InstrumentModel::getInfo(currentBank->instrument).usesLarasScale)
        {
            const auto jv = larasDegreeToJavanese(slot.label);
            subLabel = jv.isNotEmpty() ? jv + juce::String(juce::CharPointer_UTF8(" \xc2\xb7 ")) + noteName : noteName;
        }
        else
        {
            subLabel = noteName;
        }
        subLabel += juce::String(juce::CharPointer_UTF8(" \xc2\xb7 ")) + formatFrequencyCompact(noteFrequencyHz(slot.midiNote, tuningA4));
        g.drawFittedText(subLabel, labelArea.toNearestInt(),
                         juce::Justification::centred, 1, 0.6f);

        if (hasSamples)
        {
            g.setColour(isPressed ? textDark : keyAccent.darker(0.25f));
            g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
            g.drawText(juce::String(slot.variations.size()) + "v",
                       key.withTrimmedTop(key.getHeight() - 17.0f).reduced(2.0f, 0.0f), juce::Justification::centred);
        }
    }
}

// Tampilan piano 88 tuts (A0-C8): 52 tuts putih + 36 tuts hitam.
// Tuts yang punya rekaman berwarna terang; tuts tanpa rekaman abu-abu dan tidak berbunyi.
void LarasKeyboardComponent::paintPiano88Layout(juce::Graphics& g, juce::Rectangle<int> areaInt) const
{
    using namespace SadalarasPalette;
    using namespace PianoKeyboardGeometry;

    if (currentBank == nullptr)
        return;

    const auto area = areaInt.toFloat();
    if (area.getWidth() <= 0.0f || area.getHeight() <= 0.0f)
        return;

    juce::Graphics::ScopedSaveState clipState(g);
    g.reduceClipRegion(areaInt);

    const int count = static_cast<int>(currentBank->slots.size());
    const int rangeStart = PianoKeyboardGeometry::clampPianoRangeStart(pianoRangeStartNote);
    const int rangeEnd = juce::jmin(PianoKeyboardGeometry::kHighestNote, rangeStart + 35);
    int visibleWhites = 0;
    for (int n = rangeStart; n <= rangeEnd; ++n) if (isWhiteKey(n)) ++visibleWhites;
    const float ww = area.getWidth() / static_cast<float>(juce::jmax(1, visibleWhites));
    const int lowestNote = lowestSlotMidiNote();

    auto isSlotPressed = [this](int idx, int midiNote)
    {
        return idx >= 0 && (idx == pressedSlotIndex || keyboardState.isNoteOnForChannels(0xffff, midiNote));
    };

    // Teks tuts dikumpulkan dulu, lalu digambar setelah tuts hitam supaya tidak tertutup.
    struct KeyLabel
    {
        juce::Rectangle<float> rect;
        juce::String label;
        juce::String noteName;
        juce::Colour ink;
        bool hasSamples = false;
        int slotIdx = -1;
        int midiNote = 0;
    };
    std::vector<KeyLabel> keyLabels;
    keyLabels.reserve(static_cast<size_t>(visibleWhites));

    // ---- Tuts putih ----
    int whiteIndex = 0;
    for (int note = rangeStart; note <= rangeEnd; ++note)
    {
        if (!isWhiteKey(note)) continue;
        const int slotIdx = findSlotIndexForMidiNote(note);
        const SampleSlot* slot = slotIdx >= 0 ? &currentBank->slots[static_cast<size_t>(slotIdx)] : nullptr;
        const bool hasSamples = slot != nullptr && !slot->variations.empty();
        const bool isPressed = isSlotPressed(slotIdx, note);
        const bool isSelected = slot != nullptr && slotIdx == selectedSlotIndex;
        const auto r = juce::Rectangle<float>(area.getX() + static_cast<float>(whiteIndex++) * ww,
                                               area.getY(), ww, area.getHeight());
        const auto kategori = slot != nullptr
                                  ? TutsColourRule::kategoriFor(slot->octave, note, lowestNote)
                                  : TutsColourRule::Kategori::Netral;
        const juce::Colour keyAccent = slot != nullptr
                                           ? kategoriKeyColour(slot->octave, note, lowestNote)
                                           : tutsNetral;

        // Warna variasi dibuat lebih pekat agar jelas berbeda dari warna artikulasi.
        const float mixTop    = kategori == TutsColourRule::Kategori::Variasi ? 0.44f : 0.78f;
        const float mixBottom = kategori == TutsColourRule::Kategori::Variasi ? 0.36f : 0.66f;

        juce::Colour topCol, bottomCol;
        if (isPressed)       { topCol = keyAccent.brighter(0.18f); bottomCol = keyAccent.darker(0.22f); }
        else if (hasSamples) { topCol = keyAccent.interpolatedWith(juce::Colour(0xfff6f1e6), mixTop);
                               bottomCol = keyAccent.interpolatedWith(juce::Colour(0xffd6ccb7), mixBottom); }
        else                 { topCol = surfaceInner.brighter(0.14f); bottomCol = surfaceInner.darker(0.30f); }

        g.setGradientFill(juce::ColourGradient(topCol, r.getX(), r.getY(),
                                               bottomCol, r.getX(), r.getBottom(), false));
        g.fillRect(r.reduced(0.5f, 0.0f));

        g.setColour(background.withAlpha(0.9f));
        g.fillRect(r.getRight() - 0.6f, r.getY(), 1.2f, r.getHeight());

        g.setColour(isPressed ? keyAccent.darker(0.3f)
                              : (hasSamples ? keyAccent.darker(0.22f) : border.withAlpha(0.7f)));
        g.fillRect(r.withTop(r.getBottom() - 4.0f).reduced(0.6f, 0.0f));

        if (isSelected)
        {
            g.setColour(focusRing);
            g.drawRect(r.reduced(0.75f, 0.5f), 1.5f);
        }

        // Label oktaf pada setiap nada C (C1 .. C8).
        if (note % 12 == 0)
        {
            g.setColour(isPressed ? textDark.withAlpha(0.75f)
                                  : (hasSamples ? textDark.withAlpha(0.62f) : textMuted.withAlpha(0.7f)));
            g.setFont(juce::FontOptions(juce::jlimit(7.0f, 11.0f, ww * 0.58f), juce::Font::bold));
            g.drawText("C" + juce::String(note / 12 - 1),
                       r.withTrimmedTop(r.getHeight() - 15.0f).reduced(0.5f, 0.0f).toNearestInt(),
                       juce::Justification::centred);
        }

        const juce::Colour ink = isPressed ? textDark
                                           : (hasSamples ? textDark.withAlpha(0.9f) : textMuted.withAlpha(0.6f));

        if (slot != nullptr && slot->label.isNotEmpty())
        {
            KeyLabel kl;
            kl.rect = r;
            kl.label = slot->label;
            kl.noteName = ww >= 11.0f ? TutsColourRule::noteName(note) : juce::String();
            kl.ink = ink;
            kl.hasSamples = hasSamples;
            kl.slotIdx = slotIdx;
            kl.midiNote = note;
            keyLabels.push_back(std::move(kl));
        }
        else if (slotIdx >= 0)
        {
            KeyLabel kl;
            kl.rect = r;
            kl.ink = ink;
            kl.hasSamples = hasSamples;
            kl.slotIdx = slotIdx;
            kl.midiNote = note;
            keyLabels.push_back(std::move(kl));
        }
    }

    // ---- Tuts hitam (menumpuk di atas tuts putih) ----
    for (int n = rangeStart; n <= rangeEnd; ++n)
    {
        if (!isBlackKey(n))
            continue;

        const int slotIdx = findSlotIndexForMidiNote(n);
        const SampleSlot* slot = slotIdx >= 0 ? &currentBank->slots[static_cast<size_t>(slotIdx)] : nullptr;
        const bool hasSamples = slot != nullptr && !slot->variations.empty();
        const bool isPressed = isSlotPressed(slotIdx, n);
        const bool isSelected = slot != nullptr && slotIdx == selectedSlotIndex;
        const auto r = pianoRangeKeyRect(area, rangeStart, n);
        const juce::Colour keyAccent = slot != nullptr
                                           ? kategoriKeyColour(slot->octave, n, lowestNote)
                                           : tutsNetral;

        juce::Colour topCol, bottomCol;
        if (isPressed)       { topCol = keyAccent.brighter(0.10f); bottomCol = keyAccent.darker(0.35f); }
        else if (hasSamples) { topCol = keyAccent.interpolatedWith(knobBody.brighter(0.22f), 0.55f);
                               bottomCol = juce::Colour(0xff0d0c0e); }
        else                 { topCol = juce::Colour(0xff2b2a2f); bottomCol = juce::Colour(0xff141317); }

        g.setGradientFill(juce::ColourGradient(topCol, r.getX(), r.getY(),
                                               bottomCol, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, 2.2f);

        if (hasSamples)
        {
            g.setColour(isPressed ? textDark.withAlpha(0.6f) : keyAccent);
            g.fillRoundedRectangle(r.withHeight(3.0f).reduced(0.6f, 0.0f), 1.2f);
        }

        g.setColour(isSelected ? focusRing : (isPressed ? focusRing : border.withAlpha(0.9f)));
        g.drawRoundedRectangle(r.reduced(0.4f), 2.2f, (isSelected || isPressed) ? 1.4f : 0.8f);

        if (slot != nullptr && hasSamples && slot->label.isNotEmpty() && r.getWidth() >= 8.0f)
        {
            g.setColour(isPressed ? textDark : textPrimary.withAlpha(0.85f));
            g.setFont(juce::FontOptions(juce::jlimit(6.0f, 8.0f, r.getWidth() * 0.62f)));
            g.drawFittedText(slot->label,
                             r.withTrimmedTop(6.0f).withTrimmedBottom(4.0f).toNearestInt(),
                             juce::Justification::centred, 2, 0.5f);
        }
    }

    // ---- Teks tuts putih digambar paling akhir, di bawah ujung tuts hitam (62% tinggi) ----
    for (const auto& kl : keyLabels)
    {
        const auto textArea = kl.rect.reduced(0.5f, 0.0f);

        // Tumpukan teks tepat di bawah ujung tuts hitam; label oktaf tetap di dasar tuts.
        const float base = textArea.getBottom() - 20.0f;
        const float qwertyTop = base - 50.0f;
        const float labelTop  = base - 42.0f;
        const float noteTop   = base - 27.0f;
        const float hzTop     = base - 19.0f;

        // Huruf QWERTY kecil di baris paling atas.
        if (kl.slotIdx >= 0)
        {
            const int qIdx = ((kl.slotIdx - qwertyBaseSlot) % count + count) % count;
            if (qIdx >= 0 && qIdx < kQwertyKeyCount)
            {
                g.setColour(kl.ink.withAlpha(0.45f));
                g.setFont(juce::FontOptions(juce::jlimit(6.0f, 8.0f, ww * 0.44f)));
                g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>(kQwertyKeys[qIdx])),
                           juce::Rectangle<float>(textArea.getX(), qwertyTop, textArea.getWidth(), 8.0f)
                               .toNearestInt(),
                           juce::Justification::centred);
            }
        }

        // Nama pad, lalu nada dan frekuensinya.
        if (kl.label.isNotEmpty())
        {
            const auto labelRect = juce::Rectangle<float>(textArea.getX() + 1.0f, labelTop,
                                                          textArea.getWidth() - 2.0f, 15.0f).toNearestInt();
            g.setColour(kl.ink.withAlpha(0.28f));
            g.setFont(juce::FontOptions(juce::jlimit(6.5f, 8.0f, ww * 0.30f), juce::Font::bold));
            g.drawFittedText(kl.label, labelRect.translated(0, 1), juce::Justification::centred, 1, 0.5f);
            g.setColour(kl.ink);
            g.drawFittedText(kl.label, labelRect, juce::Justification::centred, 1, 0.5f);
        }

        if (kl.noteName.isNotEmpty())
        {
            const auto noteRect = juce::Rectangle<float>(textArea.getX(), noteTop, textArea.getWidth(), 8.0f)
                                      .toNearestInt();
            const auto hzRect = juce::Rectangle<float>(textArea.getX(), hzTop, textArea.getWidth(), 8.0f)
                                    .toNearestInt();

            g.setColour(kl.ink.withAlpha(0.55f));
            g.setFont(juce::FontOptions(juce::jlimit(5.5f, 7.5f, ww * 0.36f), juce::Font::bold));
            g.drawFittedText(kl.noteName, noteRect, juce::Justification::centred, 1, 0.5f);

            g.setColour(kl.ink.withAlpha(0.45f));
            g.setFont(juce::FontOptions(juce::jlimit(5.0f, 6.5f, ww * 0.30f)));
            g.drawFittedText(formatFrequencyCompact(noteFrequencyHz(kl.midiNote, tuningA4)), hzRect,
                             juce::Justification::centred, 1, 0.45f);
        }
    }
}
