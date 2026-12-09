#include "SessionEditorWindow.h"
#include "PluginProcessor.h"
#include "SampleBank.h"
#include <algorithm>

SessionEditorContent::SessionEditorContent(SamplingSession& sessionRef,
                                           const juce::File& libraryRootDir)
    : session(sessionRef),
      libraryRoot(libraryRootDir)
{
    using namespace SadalarasPalette;

    if (session.sourceFile.hasFileExtension(".csv"))
        activeCsvFile = session.sourceFile;

    titleLabel.setText("NAMA SESI:", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    sessionTitleEdit.setText(session.sessionTitle, false);
    sessionTitleEdit.onTextChange = [this]()
    {
        session.sessionTitle = sessionTitleEdit.getText();
        notifyChanged(false);
    };
    addAndMakeVisible(sessionTitleEdit);

    importButton.onClick    = [this]() { importSessionFile(); };
    quickSaveButton.onClick = [this]() { quickSaveSessionCsv(); };
    saveAsButton.onClick    = [this]() { exportSessionCsvAs(); };
    cleanTextButton.onClick = [this]() { normalizeLanguageAction(); };
    addRowButton.onClick    = [this]() { addNewRow(); };
    dupRowButton.onClick    = [this]() { duplicateSelectedRow(); };
    delRowButton.onClick    = [this]() { deleteSelectedRow(); };
    undoButton.onClick      = [this]() { undoDelete(); };
    addRecButton.onClick    = [this]() { addRecordings(); };
    addRecButton.setTooltip("Pilih beberapa file .wav sekaligus: tiap file menjadi satu baris (nama file jadi nama teknik)");
    undoButton.setEnabled(false);
    undoButton.setTooltip("Kembalikan baris yang baru dihapus");

    cleanTextButton.setTooltip("Merapikan spasi dan ejaan teknis (Dinamic -> Dynamic, shure -> Shure, milisecond -> ms)");
    quickSaveButton.setTooltip("Simpan cepat perubahan CRUD ke file sesi CSV aktif");

    addAndMakeVisible(importButton);
    addAndMakeVisible(quickSaveButton);
    addAndMakeVisible(saveAsButton);
    addAndMakeVisible(cleanTextButton);
    addAndMakeVisible(addRowButton);
    addAndMakeVisible(dupRowButton);
    addAndMakeVisible(delRowButton);
    addAndMakeVisible(undoButton);
    addAndMakeVisible(addRecButton);

    filterLabel.setText("FILTER:", juce::dontSendNotification);
    filterLabel.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    addAndMakeVisible(filterLabel);

    instrumentFilter.onChange = [this]() { rebuildFilterAndTable(); };
    addAndMakeVisible(instrumentFilter);

    searchBox.setTextToShowWhenEmpty("Cari teknik, deskripsi, pemain, atau mic...", textMuted);
    searchBox.setColour(juce::TextEditor::backgroundColourId, background);
    searchBox.setColour(juce::TextEditor::textColourId, textPrimary);
    searchBox.setColour(juce::TextEditor::outlineColourId, border);
    searchBox.onTextChange = [this]() { rebuildFilterAndTable(); };
    addAndMakeVisible(searchBox);

    statusLabel.setJustificationType(juce::Justification::centredRight);
    statusLabel.setFont(juce::FontOptions(10.5f));
    addAndMakeVisible(statusLabel);

    adviceLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    adviceLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(adviceLabel);

    auto& hdr = table.getHeader();
    hdr.addColumn("NO",                  1,  44,  36,  70);
    hdr.addColumn("INSTRUMEN",           2,  96,  70, 160);
    hdr.addColumn("LARAS / TUNING",      3,  86,  60, 140);
    hdr.addColumn("MOTIF / RAGAM",       4, 100,  70, 180);
    hdr.addColumn("TEKNIK / ARTIKULASI", 5, 145, 100, 240);
    hdr.addColumn("DESKRIPSI TEKNIK",    6, 235, 120, 460);
    hdr.addColumn("MIKROFON",            7, 130,  80, 220);
    hdr.addColumn("PEMAIN",              8,  95,  70, 160);
    hdr.addColumn("FILE AUDIO (.WAV)",   9, 130,  80, 240);
    table.setColour(juce::ListBox::backgroundColourId, background);
    table.setRowHeight(24);
    table.setMultipleSelectionEnabled(true);
    addAndMakeVisible(table);

    auto setupEditor = [this](juce::Label& lbl, juce::TextEditor& ed, const juce::String& name)
    {
        lbl.setText(name, juce::dontSendNotification);
        lbl.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        addAndMakeVisible(lbl);

        ed.setColour(juce::TextEditor::backgroundColourId, SadalarasPalette::background);
        ed.setColour(juce::TextEditor::textColourId, SadalarasPalette::textPrimary);
        ed.setColour(juce::TextEditor::outlineColourId, SadalarasPalette::border);
        ed.onTextChange = [this]() { applyEditorToSelectedRow(); };
        addAndMakeVisible(ed);
    };

    setupEditor(lblNo,     edNo,     "NO");
    setupEditor(lblInst,   edInst,   "INSTRUMEN");
    setupEditor(lblLaras,  edLaras,  "LARAS / TUNING");
    setupEditor(lblMotif,  edMotif,  "MOTIF / RAGAM");
    setupEditor(lblTeknik, edTeknik, "TEKNIK / ARTIKULASI");
    setupEditor(lblKet,    edKet,    "DESKRIPSI TEKNIK");
    setupEditor(lblMic,    edMic,    "MIKROFON");
    setupEditor(lblPlayer, edPlayer, "PEMAIN");
    setupEditor(lblWav,    edWav,    "FILE AUDIO (.WAV)");

    pickWavButton.onClick = [this]() { assignWavToSelectedRow(); };
    addAndMakeVisible(pickWavButton);

    rebuildFilterAndTable();
}

SessionEditorContent::~SessionEditorContent()
{
    flushPendingChanges();
}

void SessionEditorContent::reloadFromSession()
{
    rebuildFilterAndTable();
}

void SessionEditorContent::notifyChanged(bool immediately)
{
    wavFound.clear();
    changePending = true;
    if (immediately)
    {
        flushPendingChanges();
        return;
    }
    startTimer(700);
}

void SessionEditorContent::timerCallback()
{
    flushPendingChanges();
}

void SessionEditorContent::flushPendingChanges()
{
    stopTimer();
    if (!changePending)
        return;
    changePending = false;
    if (onSessionChanged != nullptr)
        onSessionChanged();
}

void SessionEditorContent::updateQualityBanner()
{
    const juce::String msg = SessionTemplateIO::buildQualityAdvice(session, sessionComplete);
    adviceLabel.setText(msg, juce::dontSendNotification);
    adviceLabel.setColour(juce::Label::textColourId,
                          sessionComplete ? juce::Colour(0xff52b788) : SadalarasPalette::accent);
}

void SessionEditorContent::rebuildFilterAndTable()
{
    wavFound.clear();
    wavNameIndex.clear();
    wavIndexBuilt = false;
    const juce::String previousFilter = instrumentFilter.getText();
    juce::StringArray uniqueInstruments;

    // Always provide all core instruments + DEMO in the filter dropdown
    static const char* kCoreFilterNames[] = {
        "ANGKLUNG", "BONANG", "DEMO", "GONG", "KENDANG", "KENONG", "KETIPUNG", "SENGGAK", "SLOMPRET"
    };
    for (const auto* name : kCoreFilterNames)
        uniqueInstruments.add(name);

    for (const auto& r : session.rows)
    {
        if (r.instrumen.isNotEmpty() && !uniqueInstruments.contains(r.instrumen, true))
            uniqueInstruments.add(r.instrumen);
    }
    uniqueInstruments.sort(true);

    instrumentFilter.clear(juce::dontSendNotification);
    instrumentFilter.addItem("Semua Instrumen", 1);
    int selectedId = 1;
    for (int i = 0; i < uniqueInstruments.size(); ++i)
    {
        instrumentFilter.addItem(uniqueInstruments[i], i + 2);
        if (uniqueInstruments[i].equalsIgnoreCase(previousFilter))
            selectedId = i + 2;
    }
    instrumentFilter.setSelectedId(selectedId, juce::dontSendNotification);

    const bool filterAll = (selectedId == 1);
    const juce::String chosenInst = instrumentFilter.getText();
    const juce::String query = searchBox.getText().trim();

    filteredIndices.clear();
    for (size_t i = 0; i < session.rows.size(); ++i)
    {
        const auto& r = session.rows[i];
        if (!filterAll && !r.instrumen.equalsIgnoreCase(chosenInst))
            continue;

        if (query.isNotEmpty())
        {
            const bool match = r.instrumen.containsIgnoreCase(query)
                            || r.laras.containsIgnoreCase(query)
                            || r.motifRagam.containsIgnoreCase(query)
                            || r.teknikArtikulasi.containsIgnoreCase(query)
                            || r.keterangan.containsIgnoreCase(query)
                            || r.mic.containsIgnoreCase(query)
                            || r.player.containsIgnoreCase(query)
                            || r.wavPath.containsIgnoreCase(query);
            if (!match)
                continue;
        }

        filteredIndices.push_back(i);
    }

    statusLabel.setText("Menampilkan " + juce::String(filteredIndices.size())
                        + " / " + juce::String(session.rows.size()) + " baris",
                        juce::dontSendNotification);
    updateQualityBanner();

    table.updateContent();
    if (!filteredIndices.empty())
    {
        const int sel = juce::jlimit(0, static_cast<int>(filteredIndices.size()) - 1,
                                     table.getSelectedRow());
        table.selectRow(sel);
        loadRowIntoEditors(sel);
    }
    else
    {
        loadRowIntoEditors(-1);
    }
}

int SessionEditorContent::getNumRows()
{
    return static_cast<int>(filteredIndices.size());
}

void SessionEditorContent::paintRowBackground(juce::Graphics& g, int rowNumber,
                                              int, int, bool rowIsSelected)
{
    using namespace SadalarasPalette;
    if (rowIsSelected)
        g.fillAll(accent.withAlpha(0.24f));
    else
        g.fillAll((rowNumber % 2 == 0) ? surfaceInner : background);
}

void SessionEditorContent::paintCell(juce::Graphics& g, int rowNumber, int columnId,
                                     int width, int height, bool)
{
    if (rowNumber < 0 || rowNumber >= static_cast<int>(filteredIndices.size()))
        return;

    const auto& r = session.rows[filteredIndices[static_cast<size_t>(rowNumber)]];
    juce::String text;
    bool missingWav = false;
    switch (columnId)
    {
        case 1: text = r.no; break;
        case 2: text = r.instrumen; break;
        case 3: text = r.laras; break;
        case 4: text = r.motifRagam; break;
        case 5: text = r.teknikArtikulasi; break;
        case 6: text = r.keterangan; break;
        case 7: text = r.mic; break;
        case 8: text = r.player; break;
        case 9:
        {
            if (r.wavPath.isEmpty())
            {
                text = "-";
                break;
            }
            auto it = wavFound.find(r.wavPath);
            if (it == wavFound.end())
                it = wavFound.emplace(r.wavPath, SampleBankLoader::resolveWavPath(r.wavPath, libraryRoot, &session,
                                                                                    wavNameIndex, wavIndexBuilt).existsAsFile()).first;
            missingWav = !it->second;
            text = (missingWav ? juce::String("! tidak ditemukan: ") : juce::String())
                   + r.wavPath.replaceCharacter('\\', '/').fromLastOccurrenceOf("/", false, false);
            break;
        }
        default: break;
    }

    g.setColour(missingWav ? juce::Colour(0xffe5484d)
                           : (columnId == 5 ? SadalarasPalette::accent : SadalarasPalette::textPrimary));
    g.setFont(juce::FontOptions(11.5f));
    g.drawText(text, 6, 0, width - 10, height, juce::Justification::centredLeft, true);
}

void SessionEditorContent::selectedRowsChanged(int lastRowSelected)
{
    loadRowIntoEditors(lastRowSelected);
}

void SessionEditorContent::loadRowIntoEditors(int filteredRowIndex)
{
    updatingEditors = true;
    if (filteredRowIndex >= 0 && filteredRowIndex < static_cast<int>(filteredIndices.size()))
    {
        const auto& r = session.rows[filteredIndices[static_cast<size_t>(filteredRowIndex)]];
        edNo.setText(r.no, false);
        edInst.setText(r.instrumen, false);
        edLaras.setText(r.laras, false);
        edMotif.setText(r.motifRagam, false);
        edTeknik.setText(r.teknikArtikulasi, false);
        edKet.setText(r.keterangan, false);
        edMic.setText(r.mic, false);
        edPlayer.setText(r.player, false);
        edWav.setText(r.wavPath, false);
    }
    else
    {
        edNo.clear(); edInst.clear(); edLaras.clear(); edMotif.clear();
        edTeknik.clear(); edKet.clear(); edMic.clear(); edPlayer.clear(); edWav.clear();
    }
    updatingEditors = false;
}

void SessionEditorContent::applyEditorToSelectedRow()
{
    if (updatingEditors)
        return;

    const int sel = table.getSelectedRow();
    if (sel < 0 || sel >= static_cast<int>(filteredIndices.size()))
        return;

    auto& r = session.rows[filteredIndices[static_cast<size_t>(sel)]];
    r.no               = edNo.getText();
    r.instrumen        = edInst.getText();
    r.laras            = edLaras.getText();
    r.motifRagam       = edMotif.getText();
    r.teknikArtikulasi = edTeknik.getText();
    r.keterangan       = edKet.getText();
    r.mic              = edMic.getText();
    r.player           = edPlayer.getText();
    r.wavPath          = edWav.getText();

    table.repaintRow(sel);
    updateQualityBanner();
    notifyChanged(false);
}

void SessionEditorContent::importSessionFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Import Template Sesi Sampling (.xlsx / .csv)",
        libraryRoot.getChildFile("Sessions"),
        "*.xlsx;*.csv");

    auto chooserFlags = juce::FileBrowserComponent::openMode
                      | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (!file.existsAsFile())
            return;

        SamplingSession loaded;
        juce::String err;
        const bool ok = file.hasFileExtension(".xlsx")
                            ? SessionTemplateIO::loadFromXlsx(file, loaded, err)
                            : SessionTemplateIO::loadFromCsv(file, loaded, err);

        if (ok)
        {
            session = std::move(loaded);
            activeCsvFile = file.hasFileExtension(".csv")
                                ? file
                                : VLTSadalarasAudioProcessor::getUserSessionsDirectory()
                                      .getChildFile(file.getFileNameWithoutExtension() + ".csv");
            sessionTitleEdit.setText(session.sessionTitle, false);
            instrumentFilter.setSelectedId(1, juce::dontSendNotification);
            searchBox.clear();
            rebuildFilterAndTable();
            notifyChanged(true);
        }
        else
        {
            statusLabel.setText("Error: " + err, juce::dontSendNotification);
        }
    });
}

void SessionEditorContent::quickSaveSessionCsv()
{
    if (activeCsvFile == juce::File())
    {
        const juce::File sessionsDir = VLTSadalarasAudioProcessor::getUserSessionsDirectory();
        sessionsDir.createDirectory();
        const juce::String safeName = session.sessionTitle
                                          .replaceCharacters(" /\\:*?\"<>|", "___________")
                                          + ".csv";
        activeCsvFile = sessionsDir.getChildFile(safeName);
    }

    juce::String err;
    if (SessionTemplateIO::saveToCsv(activeCsvFile, session, err))
    {
        statusLabel.setText("Tersimpan & pad diperbarui: " + activeCsvFile.getFileName(),
                            juce::dontSendNotification);
        if (onSessionChanged != nullptr)
            onSessionChanged();
    }
    else
    {
        statusLabel.setText("Error: " + err, juce::dontSendNotification);
    }
}

void SessionEditorContent::exportSessionCsvAs()
{
    const juce::File sessionsDir = VLTSadalarasAudioProcessor::getUserSessionsDirectory();
    sessionsDir.createDirectory();
    const juce::String defaultName = session.sessionTitle
                                         .replaceCharacters(" /\\:*?\"<>|", "___________")
                                         + ".csv";

    fileChooser = std::make_unique<juce::FileChooser>(
        "Simpan Sesi Sampling (.csv atau .xlsx)",
        sessionsDir.getChildFile(defaultName),
        "*.csv;*.xlsx");

    auto chooserFlags = juce::FileBrowserComponent::saveMode
                      | juce::FileBrowserComponent::canSelectFiles
                      | juce::FileBrowserComponent::warnAboutOverwriting;

    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        auto target = fc.getResult();
        if (target == juce::File())
            return;
        const bool asXlsx = target.hasFileExtension(".xlsx");
        if (!asXlsx && !target.hasFileExtension(".csv"))
            target = target.withFileExtension(".csv");

        juce::String err;
        if (asXlsx ? SessionTemplateIO::saveToXlsx(target, session, err)
                   : SessionTemplateIO::saveToCsv(target, session, err))
        {
            if (!asXlsx)
                activeCsvFile = target;
            statusLabel.setText("Tersimpan & pad diperbarui: " + target.getFileName(),
                                juce::dontSendNotification);
            if (onSessionChanged != nullptr)
                onSessionChanged();
        }
        else
        {
            statusLabel.setText("Error: " + err, juce::dontSendNotification);
        }
    });
}

void SessionEditorContent::normalizeLanguageAction()
{
    const int fixed = SessionTemplateIO::normalizeProfessionalLanguage(session);
    sessionTitleEdit.setText(session.sessionTitle, false);
    rebuildFilterAndTable();
    statusLabel.setText(fixed > 0
                            ? ("Dirapikan: " + juce::String(fixed) + " kolom diperbarui")
                            : "Bahasa & ejaan sudah rapi",
                        juce::dontSendNotification);
}

void SessionEditorContent::addNewRow()
{
    SamplingSessionRow row;
    row.no = juce::String(session.rows.size() + 1);
    const bool hasSpecificFilter = (instrumentFilter.getSelectedId() > 1);
    if (hasSpecificFilter)
    {
        row.instrumen = instrumentFilter.getText();
        row.laras = (row.instrumen.equalsIgnoreCase("SLOMPRET")
                  || row.instrumen.equalsIgnoreCase("ANGKLUNG")
                  || row.instrumen.equalsIgnoreCase("BONANG")) ? "Slendro" : "Non-Laras";
        row.mic = "1x Shure SM58 (Dynamic)";
        row.player = "Nama Pemain";
    }
    else if (!session.rows.empty())
    {
        row.instrumen = session.rows.back().instrumen;
        row.laras     = session.rows.back().laras;
        row.mic       = session.rows.back().mic;
        row.player    = session.rows.back().player;
    }
    row.teknikArtikulasi = "Teknik Baru";
    session.rows.push_back(std::move(row));
    rebuildFilterAndTable();
    table.selectRow(getNumRows() - 1);
    notifyChanged(true);
}

void SessionEditorContent::duplicateSelectedRow()
{
    const int sel = table.getSelectedRow();
    if (sel < 0 || sel >= static_cast<int>(filteredIndices.size()))
    {
        addNewRow();
        return;
    }

    const size_t realIdx = filteredIndices[static_cast<size_t>(sel)];
    SamplingSessionRow copy = session.rows[realIdx];
    copy.teknikArtikulasi = copy.teknikArtikulasi + " (Variasi)";
    session.rows.insert(session.rows.begin() + static_cast<ptrdiff_t>(realIdx + 1), std::move(copy));
    rebuildFilterAndTable();
    table.selectRow(juce::jmin(getNumRows() - 1, sel + 1));
    notifyChanged(true);
}

void SessionEditorContent::deleteSelectedRow()
{
    std::vector<size_t> doomed;
    const auto selected = table.getSelectedRows();
    for (int i = 0; i < selected.size(); ++i)
    {
        const int row = selected[i];
        if (row >= 0 && row < static_cast<int>(filteredIndices.size()))
            doomed.push_back(filteredIndices[static_cast<size_t>(row)]);
    }
    if (doomed.empty())
        return;
    std::sort(doomed.begin(), doomed.end());

    const juce::String what = doomed.size() == 1
        ? "baris \"" + session.rows[doomed.front()].teknikArtikulasi + "\""
        : juce::String(static_cast<int>(doomed.size())) + " baris terpilih";

    juce::Component::SafePointer<SessionEditorContent> safe(this);
    juce::AlertWindow::showAsync(
        juce::MessageBoxOptions()
            .withIconType(juce::MessageBoxIconType::QuestionIcon)
            .withTitle("Hapus data sesi")
            .withMessage("Hapus " + what + "? Bisa dikembalikan lewat tombol Urungkan.")
            .withButton("Hapus")
            .withButton("Batal")
            .withAssociatedComponent(this),
        [safe, doomed](int result)
        {
            if (safe == nullptr || result != 1)
                return;

            auto& rows = safe->session.rows;
            safe->lastDeleted.clear();
            for (auto it = doomed.rbegin(); it != doomed.rend(); ++it)
            {
                if (*it >= rows.size())
                    continue;
                safe->lastDeleted.emplace_back(*it, rows[*it]);
                rows.erase(rows.begin() + static_cast<ptrdiff_t>(*it));
            }
            std::reverse(safe->lastDeleted.begin(), safe->lastDeleted.end());
            safe->undoButton.setEnabled(!safe->lastDeleted.empty());
            safe->rebuildFilterAndTable();
            safe->notifyChanged(true);
            safe->statusLabel.setText("Dihapus: " + juce::String(static_cast<int>(safe->lastDeleted.size()))
                                          + " baris (Urungkan untuk mengembalikan)",
                                      juce::dontSendNotification);
        });
}

void SessionEditorContent::undoDelete()
{
    for (auto& entry : lastDeleted)
    {
        const size_t pos = juce::jmin(entry.first, session.rows.size());
        session.rows.insert(session.rows.begin() + static_cast<ptrdiff_t>(pos), std::move(entry.second));
    }
    const int restored = static_cast<int>(lastDeleted.size());
    lastDeleted.clear();
    undoButton.setEnabled(false);
    rebuildFilterAndTable();
    notifyChanged(true);
    statusLabel.setText("Dikembalikan: " + juce::String(restored) + " baris", juce::dontSendNotification);
}

void SessionEditorContent::addRecordings()
{
    juce::String instrumen = instrumentFilter.getSelectedId() > 1 ? instrumentFilter.getText() : juce::String();
    const int sel = table.getSelectedRow();
    if (instrumen.isEmpty() && sel >= 0 && sel < static_cast<int>(filteredIndices.size()))
        instrumen = session.rows[filteredIndices[static_cast<size_t>(sel)]].instrumen;
    if (instrumen.isEmpty() || instrumen.equalsIgnoreCase("DEMO"))
        instrumen = "LAINNYA";

    fileChooser = std::make_unique<juce::FileChooser>("Pilih rekaman .wav (boleh banyak sekaligus)",
                                                      libraryRoot.getChildFile("Samples"), "*.wav");
    juce::Component::SafePointer<SessionEditorContent> safe(this);
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                 | juce::FileBrowserComponent::canSelectMultipleItems,
                             [safe, instrumen](const juce::FileChooser& fc)
    {
        if (safe == nullptr)
            return;
        const auto files = fc.getResults();
        if (files.isEmpty())
            return;

        const auto* tmpl = safe->session.rows.empty() ? nullptr : &safe->session.rows.back();
        for (const auto& f : files)
        {
            SamplingSessionRow row;
            row.no = juce::String(safe->session.rows.size() + 1);
            row.instrumen = instrumen;
            row.laras = (instrumen.equalsIgnoreCase("SLOMPRET") || instrumen.equalsIgnoreCase("ANGKLUNG")
                         || instrumen.equalsIgnoreCase("BONANG")) ? "Slendro" : "Non-Laras";
            row.teknikArtikulasi = f.getFileNameWithoutExtension();
            row.wavPath = f.getFullPathName();
            if (tmpl != nullptr) { row.mic = tmpl->mic; row.player = tmpl->player; }
            safe->session.rows.push_back(std::move(row));
            tmpl = &safe->session.rows.back();
        }
        safe->rebuildFilterAndTable();
        safe->table.selectRow(safe->getNumRows() - 1);
        safe->notifyChanged(true);
        safe->statusLabel.setText("Ditambahkan: " + juce::String(files.size()) + " rekaman", juce::dontSendNotification);
    });
}

void SessionEditorContent::assignWavToSelectedRow()
{
    const int sel = table.getSelectedRow();
    if (sel < 0 || sel >= static_cast<int>(filteredIndices.size()))
        return;

    fileChooser = std::make_unique<juce::FileChooser>(
        "Pilih File Rekaman .wav untuk Teknik / Artikulasi Ini",
        libraryRoot.getChildFile("Samples"),
        "*.wav");

    auto chooserFlags = juce::FileBrowserComponent::openMode
                      | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file.existsAsFile())
            edWav.setText(file.getFullPathName(), true);
    });
}

void SessionEditorContent::paint(juce::Graphics& g)
{
    using namespace SadalarasPalette;
    g.fillAll(surface);

    // Subtle advisor bar backdrop
    auto adviceBg = adviceLabel.getBounds().expanded(6, 2).toFloat();
    g.setColour(background);
    g.fillRoundedRectangle(adviceBg, 5.0f);
    g.setColour(border);
    g.drawRoundedRectangle(adviceBg, 5.0f, 1.0f);
}

void SessionEditorContent::resized()
{
    auto area = getLocalBounds().reduced(12);

    // Top bar: Session title + CRUD/IO actions
    auto topBar = area.removeFromTop(28);
    titleLabel.setBounds(topBar.removeFromLeft(78));
    delRowButton.setBounds(topBar.removeFromRight(58));
    topBar.removeFromRight(4);
    undoButton.setBounds(topBar.removeFromRight(72));
    topBar.removeFromRight(4);
    addRecButton.setBounds(topBar.removeFromRight(84));
    topBar.removeFromRight(4);
    dupRowButton.setBounds(topBar.removeFromRight(68));
    topBar.removeFromRight(4);
    addRowButton.setBounds(topBar.removeFromRight(64));
    topBar.removeFromRight(6);
    cleanTextButton.setBounds(topBar.removeFromRight(106));
    topBar.removeFromRight(6);
    saveAsButton.setBounds(topBar.removeFromRight(92));
    topBar.removeFromRight(4);
    quickSaveButton.setBounds(topBar.removeFromRight(64));
    topBar.removeFromRight(4);
    importButton.setBounds(topBar.removeFromRight(94));
    topBar.removeFromRight(8);
    sessionTitleEdit.setBounds(topBar);

    area.removeFromTop(8);

    // Filter + Search bar
    auto filterBar = area.removeFromTop(26);
    filterLabel.setBounds(filterBar.removeFromLeft(54));
    instrumentFilter.setBounds(filterBar.removeFromLeft(175));
    filterBar.removeFromLeft(8);
    searchBox.setBounds(filterBar.removeFromLeft(280));
    statusLabel.setBounds(filterBar);

    area.removeFromTop(8);

    // Quality advisor bar
    adviceLabel.setBounds(area.removeFromTop(22).reduced(6, 0));
    area.removeFromTop(8);

    // Bottom inline editor panel (148 px)
    auto editorBox = area.removeFromBottom(148);
    area.removeFromBottom(8);

    table.setBounds(area);

    auto placeField = [](juce::Rectangle<int>& row, int w, juce::Label& lbl, juce::TextEditor& ed)
    {
        auto cell = row.removeFromLeft(w).reduced(3, 0);
        lbl.setBounds(cell.removeFromTop(15));
        ed.setBounds(cell.removeFromTop(24));
    };

    auto r1 = editorBox.removeFromTop(44);
    const int totalW = r1.getWidth();
    placeField(r1, 56, lblNo, edNo);
    placeField(r1, static_cast<int>(totalW * 0.16f), lblInst, edInst);
    placeField(r1, static_cast<int>(totalW * 0.13f), lblLaras, edLaras);
    placeField(r1, static_cast<int>(totalW * 0.22f), lblMotif, edMotif);
    placeField(r1, r1.getWidth(), lblTeknik, edTeknik);

    editorBox.removeFromTop(4);

    auto r2 = editorBox.removeFromTop(44);
    placeField(r2, r2.getWidth(), lblKet, edKet);

    editorBox.removeFromTop(4);

    auto r3 = editorBox.removeFromTop(44);
    const int w3 = r3.getWidth();
    placeField(r3, static_cast<int>(w3 * 0.28f), lblMic, edMic);
    placeField(r3, static_cast<int>(w3 * 0.22f), lblPlayer, edPlayer);

    auto wavCell = r3.reduced(3, 0);
    lblWav.setBounds(wavCell.removeFromTop(15));
    auto wavRow = wavCell.removeFromTop(24);
    pickWavButton.setBounds(wavRow.removeFromRight(92));
    wavRow.removeFromRight(6);
    edWav.setBounds(wavRow);
}

SessionEditorWindow::SessionEditorWindow(SamplingSession& sessionRef,
                                         const juce::File& libraryRootDir,
                                         std::function<void()> onChanged)
    : DocumentWindow("VLT Sadalaras - Template & Editor Sesi Sampling (CRUD Excel)",
                     SadalarasPalette::surface,
                     DocumentWindow::closeButton | DocumentWindow::minimiseButton)
{
    auto* content = new SessionEditorContent(sessionRef, libraryRootDir);
    content->onSessionChanged = std::move(onChanged);
    setContentOwned(content, true);
    setUsingNativeTitleBar(true);
    setResizable(true, true);
    setResizeLimits(860, 520, 1480, 940);
    centreWithSize(1080, 640);
    setVisible(true);
}

void SessionEditorWindow::refreshFromSession()
{
    if (auto* c = dynamic_cast<SessionEditorContent*>(getContentComponent()))
        c->reloadFromSession();
}

void SessionEditorWindow::closeButtonPressed()
{
    if (auto* c = dynamic_cast<SessionEditorContent*>(getContentComponent()))
        c->flushPendingChanges();
    setVisible(false);
}
