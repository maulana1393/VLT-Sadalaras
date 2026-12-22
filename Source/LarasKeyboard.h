#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SampleBank.h"
#include "PianoKeyboardGeometry.h"
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

class LarasKeyboardComponent final : public juce::Component,
                                       public juce::FileDragAndDropTarget,
                                       public juce::SettableTooltipClient
{
public:
    explicit LarasKeyboardComponent(juce::MidiKeyboardState& state);

    // Pad biasa (grid), tuts piano laras (satu tuts per pad), atau piano 88 tuts A0-C8.
    enum class LayoutMode { Pad, Tuts, Piano88 };

    std::function<void(int slotIndex)> onSlotSelected;
    std::function<void(int fromIndex, int toIndex)> onSlotMoved; // Shift+seret / Shift+panah
    std::function<void(int slotIndex, const juce::Array<juce::File>& files)> onFilesDropped; // slotIndex -1 = area kosong
    std::function<void(int midiNote, const juce::Array<juce::File>& files)> onPianoNoteFilesDropped;
    std::function<void(int slotIndex)> onSlotContextMenu;         // klik kanan; -1 = area kosong

    void setBank(std::shared_ptr<LoadedInstrumentBank> bank);
    void setSelectedSlotIndex(int slotIndex);
    int getSelectedSlotIndex() const noexcept { return selectedSlotIndex; }
    // Nada MIDI milik slot (untuk toast geser piano); -1 bila slot tidak valid.
    int midiNoteForSlot(int slotIndex) const;
    void setReorderMode(bool enabled);
    // Acuan nada A4 (Hz) untuk tampilan frekuensi profesional.
    void setTuningReference(double a4Hz) noexcept;
    double getTuningReference() const noexcept { return tuningA4; }
    bool isReorderMode() const noexcept { return reorderMode; }
    void setLayoutMode(LayoutMode mode);
    LayoutMode getLayoutMode() const noexcept { return layoutMode; }
    bool isTutsLayoutActive() const noexcept;
    bool isPiano88LayoutActive() const noexcept;
    int pianoRangeStartNote = PianoKeyboardGeometry::kLowestNote;
    void shiftPianoRange(int octaveDelta) noexcept;
    int getPianoRangeStartNote() const noexcept { return pianoRangeStartNote; }
    juce::String getPianoRangeLabel() const;
    bool canShiftPianoRange(int octaveDelta) const noexcept;
    bool handlePianoRangeClick(juce::Point<int> position);
    void releaseAllQwertyKeys();
    juce::uint64 computeActiveNoteMask() const noexcept;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragMove(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;
    bool keyStateChanged(bool isKeyDown) override;
    void focusGained(FocusChangeType) override;
    void focusLost(FocusChangeType) override;

private:
    int findSlotIndexAt(juce::Point<int> pos) const;
    juce::Rectangle<float> padRect(int slotIndex) const;
    juce::Rectangle<float> keyRect(int slotIndex) const;
    void computeGrid(int& numColsOut, int& totalRowsOut, float& cellWOut, float& cellHOut, float& maxScrollOut) const;
    void paintTutsLayout(juce::Graphics& g, juce::Rectangle<int> area) const;
    void paintPiano88Layout(juce::Graphics& g, juce::Rectangle<int> area) const;
    void paintTutsLegend(juce::Graphics& g, juce::Rectangle<int> area) const;
    int lowestSlotMidiNote() const noexcept;
    int findSlotIndexForMidiNote(int midiNote) const;
    void noteOnSlotForKey(int slotIndex);
    int qwertySlotIndexAt(int keyIndex) const;
    void shiftQwertyOctave(int direction);
    int octaveStepForBank() const noexcept;
    bool dropActive = false;
    std::vector<std::vector<float>> padPeaks;   // bentuk gelombang mini tiap pad (0..1)
    int dropHoverIndex = -1;
    float scrollOffsetY = 0.0f;
    void triggerSlot(int slotIndex);
    void releaseCurrentSlot();

    juce::MidiKeyboardState& keyboardState;
    std::shared_ptr<LoadedInstrumentBank> currentBank;
    bool canReorder() const;
    juce::Rectangle<int> padArea() const;
    bool reorderMode = false;
    double tuningA4 = 440.0;
    int dragFromIndex = -1;
    int dragHoverIndex = -1;
    int pressedSlotIndex = -1;
    int selectedSlotIndex = 0;

    static constexpr int kQwertyKeyCount = 21;
    LayoutMode layoutMode = LayoutMode::Pad;
    std::array<bool, kQwertyKeyCount> qwertyHeld {};
    std::array<int, kQwertyKeyCount> qwertyHeldMidi {}; // -1 = tidak ada nada tertahan
    int qwertyBaseSlot = 0;                             // oktaf dasar pemetaan QWERTY
};
