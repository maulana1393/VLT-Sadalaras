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
    void updateQualityBanner();
    void loadRowIntoEditors(int filteredRowIndex);
    void applyEditorToSelectedRow();
    void importSessionFile();
    void quickSaveSessionCsv();
    void exportSessionCsvAs();
    void normalizeLanguageAction();
    void addNewRow();
    void duplicateSelectedRow();
    void deleteSelectedRow();
    void assignWavToSelectedRow();

    SamplingSession& session;
    juce::File libraryRoot;
    juce::File activeCsvFile;
    std::vector<size_t> filteredIndices;
    bool updatingEditors = false;
    bool sessionComplete = false;

    juce::Label titleLabel;
    juce::TextEditor sessionTitleEdit;
    juce::TextButton importButton    { "Import Excel" };
    juce::TextButton quickSaveButton { "Simpan" };
    juce::TextButton saveAsButton    { "Simpan Sbg..." };
    juce::TextButton cleanTextButton { "Rapikan Bahasa" };
    juce::TextButton addRowButton    { "+ Baris" };
    juce::TextButton dupRowButton    { "Duplikat" };
    juce::TextButton delRowButton    { "Hapus" };

    juce::Label filterLabel;
    juce::ComboBox instrumentFilter;
    juce::TextEditor searchBox;
    juce::Label statusLabel;
    juce::Label adviceLabel;

    juce::TableListBox table { "SessionTable", this };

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
