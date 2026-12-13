#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SadalarasPalette.h"
#include "SessionTemplate.h"
#include <functional>
#include <map>
#include <memory>
#include <vector>

class SessionEditorContent final : public juce::Component,
                                   private juce::TableListBoxModel,
                                   private juce::Timer
{
public:
    SessionEditorContent(SamplingSession& sessionRef, const juce::File& libraryRootDir);
    ~SessionEditorContent() override;

    // Kirim perubahan yang masih menunggu (dipanggil saat jendela ditutup).
    void flushPendingChanges();

    std::function<void()> onSessionChanged;
    std::function<juce::String(const juce::File&)> onTogglePreviewAudio;
    std::function<void()> onStopPreviewAudio;
    std::function<bool()> isPreviewAudioPlaying;
    std::function<juce::File()> getPreviewAudioFile;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Dipanggil bila sesi diubah dari luar editor (mis. seret audio ke pad di jendela utama).
    void reloadFromSession();
    void stopPreviewIfRunning();

private:
    int getNumRows() override;
    void paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height,
                            bool rowIsSelected) override;
    void paintCell(juce::Graphics& g, int rowNumber, int columnId,
                   int width, int height, bool rowIsSelected) override;
    void selectedRowsChanged(int lastRowSelected) override;
    void timerCallback() override;

    // Ketikan di kolom isian ditunda sebentar: memuat ulang semua sample di setiap huruf membuat aplikasi berat.
    void notifyChanged(bool immediately);
    void pushUndoSnapshot();
    void undoLastAction();
    void toggleSelectedRowAudioPreview();
    void updatePreviewButtonState();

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
    void addRecordings();
    void deleteSelectedRow();
    void assignWavToSelectedRow();

    SamplingSession& session;
    juce::File libraryRoot;
    juce::File activeCsvFile;
    std::vector<size_t> filteredIndices;
    bool updatingEditors = false;
    bool sessionComplete = false;
    bool changePending = false;
    int pendingFlushTicks = 0;

    struct UndoSnapshot
    {
        juce::String title;
        std::vector<SamplingSessionRow> rows;
    };
    std::vector<UndoSnapshot> undoHistory;
    std::map<juce::String, juce::File> wavNameIndex;
    bool wavIndexBuilt = false;
    std::map<juce::String, bool> wavFound;

    juce::TooltipWindow tooltipWindow { this, 450 };

    juce::Label titleLabel;
    juce::TextEditor sessionTitleEdit;
    juce::TextButton importButton    { "Impor Excel" };
    juce::TextButton quickSaveButton { "Simpan" };
    juce::TextButton saveAsButton    { "Simpan Sebagai..." };
    juce::TextButton cleanTextButton { "Rapikan Bahasa" };
    juce::TextButton addRowButton    { "+ Baris" };
    juce::TextButton addRecButton    { "+ Rekaman" };
    juce::TextButton dupRowButton    { "Duplikat" };
    juce::TextButton delRowButton    { "Hapus" };
    juce::TextButton undoButton      { "Urungkan" };

    juce::Label filterLabel;
    juce::ComboBox instrumentFilter;
    juce::TextEditor searchBox;
    juce::Label statusLabel;
    juce::Label adviceLabel;

    juce::TableListBox table { "SessionTable", this };

    juce::Label lblNo, lblInst, lblLaras, lblMotif, lblTeknik, lblKet, lblMic, lblPlayer, lblWav;
    juce::TextEditor edNo, edInst, edLaras, edMotif, edTeknik, edKet, edMic, edPlayer, edWav;
    juce::TextButton pickWavButton    { "Pilih Audio..." };
    juce::TextButton previewWavButton { "Putar" };

    std::unique_ptr<juce::FileChooser> fileChooser;
};

class SessionEditorWindow final : public juce::DocumentWindow
{
public:
    SessionEditorWindow(SamplingSession& sessionRef,
                        const juce::File& libraryRootDir,
                        std::function<void()> onChanged,
                        std::function<juce::String(const juce::File&)> onTogglePreview = {},
                        std::function<void()> onStopPreview = {},
                        std::function<bool()> isPreviewPlaying = {},
                        std::function<juce::File()> getPreviewFile = {});

    void closeButtonPressed() override;
    void refreshFromSession();
};
