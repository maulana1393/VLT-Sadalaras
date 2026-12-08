#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SadalarasPalette.h"
#include "SessionTemplate.h"
#include <functional>
#include <memory>
#include <vector>

class SessionEditorContent final : public juce::Component,
                                   private juce::TableListBoxModel
{
public:
    SessionEditorContent(SamplingSession& sessionRef, const juce::File& libraryRootDir);

    std::function<void()> onSessionChanged;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    int getNumRows() override;
    void paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height,
                            bool rowIsSelected) override;
    void paintCell(juce::Graphics& g, int rowNumber, int columnId,
                   int width, int height, bool rowIsSelected) override;
    void selectedRowsChanged(int lastRowSelected) override;

    void rebuildFilterAndTable();
    void loadRowIntoEditors(int filteredRowIndex);
    void applyEditorToSelectedRow();
    void importSessionFile();
    void exportSessionCsv();
    void addNewRow();
    void deleteSelectedRow();
    void assignWavToSelectedRow();

    SamplingSession& session;
    juce::File libraryRoot;
    std::vector<size_t> filteredIndices;
    bool updatingEditors = false;

    juce::Label titleLabel;
    juce::TextEditor sessionTitleEdit;
    juce::TextButton importButton { "Import Excel (.xlsx/.csv)" };
    juce::TextButton saveButton   { "Simpan CSV" };
    juce::TextButton addRowButton { "+ Baris" };
    juce::TextButton delRowButton { "Hapus" };

    juce::Label filterLabel;
    juce::ComboBox instrumentFilter;
    juce::Label statusLabel;

    juce::TableListBox table { "SessionTable", this };

    // Inline row editor fields
    juce::Label lblNo, lblInst, lblLaras, lblMotif, lblTeknik, lblKet, lblMic, lblPlayer, lblWav;
    juce::TextEditor edNo, edInst, edLaras, edMotif, edTeknik, edKet, edMic, edPlayer, edWav;
    juce::TextButton pickWavButton { "Pilih .wav..." };

    std::unique_ptr<juce::FileChooser> fileChooser;
};

class SessionEditorWindow final : public juce::DocumentWindow
{
public:
    SessionEditorWindow(SamplingSession& sessionRef,
                        const juce::File& libraryRootDir,
                        std::function<void()> onChanged);

    void closeButtonPressed() override;
};
