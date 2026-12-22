#include "PluginEditor.h"
#include "SadalarasPalette.h"
#include <cmath>
#include <cstdlib>

namespace
{
    juce::String cmdKeyLabel()
    {
       #if JUCE_MAC
        return "Cmd";
       #else
        return "Ctrl";
       #endif
    }

    juce::String instrumentTooltipFor(InstrumentId id)
    {
        switch (id)
        {
            case InstrumentId::Kendang:  return "Kendang (Perkusi Kulit): pilih untuk memainkan atau mengisi rekaman pukulan kendang.";
            case InstrumentId::Slompret: return "Slompret (Tiup Melodis): pilih untuk nada melodis 3 oktaf laras Slendro atau Pelog.";
            case InstrumentId::Gong:     return "Gong dan Kempul (Kolotomis): pilih untuk memainkan atau mengisi rekaman gong ageng, suwukan, dan kempul.";
            case InstrumentId::Kethuk:   return "Kenong dan Kethuk (Kolotomis): pilih untuk memainkan atau mengisi rekaman kenong serta kethuk.";
            case InstrumentId::Angklung: return "Angklung (Bambu Melodis): pilih untuk nada melodis bambu 3 oktaf Slendro atau Pelog.";
            case InstrumentId::Bonang:   return "Bonang (Pencon Melodis): pilih untuk nada melodis pencon 3 oktaf Slendro atau Pelog.";
            case InstrumentId::Ketipung: return "Ketipung (Perkusi Kulit): pilih untuk memainkan atau mengisi rekaman pukulan ketipung.";
            case InstrumentId::Senggak:  return "Senggak (Vokal Tradisi): pilih untuk memainkan atau mengisi rekaman seruan vokal tradisi.";
            case InstrumentId::Lainnya:  return "Alat Tambahan: menampilkan alat musik kustom yang Anda tambahkan melalui menu Rekaman... atau Sesi Excel.";
            default:                     return "Pilih instrumen aktif.";
        }
    }
}

SadalarasLookAndFeel::SadalarasLookAndFeel()
{
    using namespace SadalarasPalette;
    setColour(juce::Slider::textBoxTextColourId, textPrimary);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, background);
    setColour(juce::Label::textColourId, textMuted);
    setColour(juce::TextButton::buttonColourId, knobBody);
    setColour(juce::TextButton::buttonOnColourId, accent);
    setColour(juce::TextButton::textColourOffId, textPrimary);
    setColour(juce::TextButton::textColourOnId, textDark);
    setColour(juce::ComboBox::backgroundColourId, knobBody);
    setColour(juce::ComboBox::outlineColourId, border);
    setColour(juce::ComboBox::textColourId, textPrimary);
}

void SadalarasLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider&)
{
    using namespace SadalarasPalette;
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height))
                            .reduced(4.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float tickOuter = radius - 1.0f;
    const float tickInner = radius - 4.0f;
    const float arcRadius = radius - 6.5f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    g.setColour(border.brighter(0.28f));
    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float sinA = std::sin(a);
        const float cosA = -std::cos(a);
        g.drawLine(centre.x + sinA * tickInner, centre.y + cosA * tickInner,
                   centre.x + sinA * tickOuter, centre.y + cosA * tickOuter, 1.0f);
    }

    juce::Path bgArc;
    bgArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                        rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(trackOff);
    g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                           rotaryStartAngle, angle, true);
    g.setColour(accent);
    g.strokePath(valueArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    const float dialRadius = juce::jmax(8.0f, arcRadius - 5.0f);
    juce::ColourGradient capGrad(knobBody.brighter(0.20f), centre.x, centre.y - dialRadius,
                                 knobBody.darker(0.25f), centre.x, centre.y + dialRadius, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(centre.x - dialRadius, centre.y - dialRadius,
                  dialRadius * 2.0f, dialRadius * 2.0f);
    g.setColour(brassBorder);
    g.drawEllipse(centre.x - dialRadius, centre.y - dialRadius,
                  dialRadius * 2.0f, dialRadius * 2.0f, 1.1f);

    juce::Path pointer;
    const float pointerLength = dialRadius * 0.65f;
    pointer.addRoundedRectangle(-1.4f, -dialRadius + 3.0f, 2.8f, pointerLength, 1.4f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(textPrimary);
    g.fillPath(pointer);
}

void SadalarasLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                const juce::Colour& backgroundColour,
                                                bool shouldDrawButtonAsHighlighted,
                                                bool shouldDrawButtonAsDown)
{
    using namespace SadalarasPalette;
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    auto fill = backgroundColour;

    if (shouldDrawButtonAsDown)
        fill = fill.darker(0.15f);
    else if (shouldDrawButtonAsHighlighted && !button.getToggleState())
        fill = fill.brighter(0.08f);

    juce::ColourGradient btnGrad(fill.brighter(0.08f), bounds.getTopLeft(),
                                 fill.darker(0.10f), bounds.getBottomLeft(), false);
    g.setGradientFill(btnGrad);
    g.fillRoundedRectangle(bounds, 5.0f);

    const bool focused = button.hasKeyboardFocus(true);
    g.setColour(focused ? focusRing : (button.getToggleState() ? accent : border));
    g.drawRoundedRectangle(bounds, 5.0f, focused ? 1.8f : 1.0f);

    // Tombol pemilih daftar (mis. demoMenuButton) digambar panah bawah vektor, bukan huruf "v".
    if (button.getProperties().contains("vltDrawChevron"))
    {
        juce::Path chevron;
        const auto c = bounds.getCentre();
        const float w = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.26f;
        chevron.startNewSubPath(c.x - w, c.y - w * 0.5f);
        chevron.lineTo(c.x, c.y + w * 0.55f);
        chevron.lineTo(c.x + w, c.y - w * 0.5f);
        g.setColour(button.findColour(juce::TextButton::textColourOffId));
        g.strokePath(chevron, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }
}

VLTSadalarasAudioProcessorEditor::VLTSadalarasAudioProcessorEditor(VLTSadalarasAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      larasKeyboard(p.getKeyboardState())
{
    setLookAndFeel(&lookAndFeel);
    setWantsKeyboardFocus(true);

    // Preset selector + save button
    presetBox.setTextWhenNothingSelected("Pilih Preset...");
    presetBox.setTooltip("Memuat preset suara, efek, dan pengaturan instrumen tersimpan (.xml).");
    presetBox.onChange = [this]()
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx < presetFiles.size())
        {
            const juce::String name = presetBox.getText();
            if (audioProcessor.loadPresetFromFile(presetFiles[idx]))
            {
                presetKey = presetKeyNow();
                refreshInstrumentView();
                if (!suppressActionPopups)
                    showToast("Preset dimuat: " + name + " (pengaturan suara dan efek diterapkan).");
            }
        }
    };
    addAndMakeVisible(presetBox);

    savePresetButton.setTooltip("Simpan seluruh pengaturan suara, efek, dan urutan pad aktif menjadi preset (.xml).");
    savePresetButton.onClick = [this]()
    {
        showToast("Simpan Preset: simpan pengaturan suara, efek, dan urutan pad aktif ke berkas .xml.");
        saveCurrentPreset();
    };
    addAndMakeVisible(savePresetButton);

    // Laras + Demo + Session + Reload + Folder + Guide
    slendroButton.setClickingTogglesState(false);
    pelogButton.setClickingTogglesState(false);
    slendroButton.setTooltip("Aktifkan Laras Slendro (3 oktaf: nada 1, 2, 3, 5, 6 berbasis rekaman asli).");
    pelogButton.setTooltip("Aktifkan Laras Pelog (3 oktaf: nada 1 sampai 7 berbasis rekaman asli).");
    slendroButton.onClick = [this]()
    {
        if (larasAttachment != nullptr)
            larasAttachment->setValueAsCompleteGesture(0.0f);
        showToast("Laras Slendro aktif: 3 oktaf nada 1, 2, 3, 5, 6 (tanpa konversi 12-TET).");
    };
    pelogButton.onClick = [this]()
    {
        if (larasAttachment != nullptr)
            larasAttachment->setValueAsCompleteGesture(1.0f);
        showToast("Laras Pelog aktif: 3 oktaf nada 1 sampai 7 (tanpa konversi 12-TET).");
    };
    addAndMakeVisible(slendroButton);
    addAndMakeVisible(pelogButton);

    demoButton.setTooltip("Putar atau hentikan Demo terpilih (rekaman audio Sesi DEMO, Recordings, pad aktif, atau pola MIDI).");
    demoButton.onClick = [this]()
    {
        const bool wasPlaying = audioProcessor.isAnyDemoPlaying();
        const juce::String err = audioProcessor.toggleDemoPlayback();
        if (err.isNotEmpty())
            showToast(err);
        else if (wasPlaying)
            showToast("Pemutaran Demo dihentikan.");
        else
            showToast("Memutar Demo: " + audioProcessor.getActiveDemoLabel() + ".");
    };
    addAndMakeVisible(demoButton);

    demoMenuButton.setTooltip("Pilih sumber rekaman Demo (Sesi DEMO, Recordings, Pad Aktif, Pratinjau Pad, Tempo MIDI, atau Ekspor Demo).");
    demoMenuButton.getProperties().set("vltDrawChevron", true);
    demoMenuButton.onClick = [this]()
    {
        showToast("Daftar Demo: pilih rekaman audio, pratinjau semua pad, atau pola MIDI.");
        showDemoMenu();
    };
    addAndMakeVisible(demoMenuButton);

    sessionButton.setTooltip("Buka Editor Sesi Sampling (Excel .xlsx / .csv) untuk pendataan, pratinjau audio, dan pengarsipan.");
    sessionButton.onClick = [this]()
    {
        showToast("Sesi Excel dibuka: kelola metadata, dengar pratinjau audio, dan perbarui pad secara langsung.");
        openSessionEditor();
    };
    addAndMakeVisible(sessionButton);

    reloadButton.setTooltip("Muat ulang seketika seluruh berkas audio, gambar, preset, dan daftar Demo tanpa menutup aplikasi.");
    reloadButton.onClick = [this]()
    {
        audioProcessor.reloadActiveBank();
        refreshPresetList();
        refreshInstrumentView();
        showToast("Bank rekaman, daftar Demo, dan preset dimuat ulang seketika.");
    };
    addAndMakeVisible(reloadButton);

    folderButton.onClick = [this]()
    {
        showToast("Menu Rekaman: tambah alat, tambah pad, ekspor arsip rekaman, atau ganti foto instrumen.");
        showRecordingMenu();
    };
    folderButton.setTooltip("Kelola alat musik tambahan, tambah rekaman/pad, ekspor arsip, ganti foto, dan buka folder pustaka.");
    addAndMakeVisible(folderButton);

    guideButton.setTooltip("Buka sambutan awal, tur panduan interaktif 14 langkah, atau ringkasan pintasan papan ketik.");
    guideButton.onClick = [this]()
    {
        showToast("Panduan VLT Sadalaras: pilih tur interaktif atau ringkasan pintasan.");
        showGuideMenu();
    };
    addAndMakeVisible(guideButton);

    // 9 Instrument selector buttons
    const auto& allInstruments = InstrumentModel::getAllInstruments();
    for (int i = 0; i < InstrumentModel::kInstrumentCount; ++i)
    {
        auto& btn = instrumentButtons[static_cast<size_t>(i)];
        const auto& info = allInstruments[static_cast<size_t>(i)];
        btn.setButtonText(info.displayName);
        btn.setTooltip(instrumentTooltipFor(info.id));
        btn.setClickingTogglesState(false);
        btn.onClick = [this, i, info]()
        {
            if (instrumentAttachment != nullptr)
                instrumentAttachment->setValueAsCompleteGesture(static_cast<float>(i));
            showToast(juce::String("Instrumen ") + info.displayName + " (" + info.category + ") aktif.");
        };
        addAndMakeVisible(btn);
    }

    instrumentDisplay.setTooltip("Panggung visual instrumen aktif: menampilkan foto, status jumlah berkas, progres Demo, bentuk gelombang, dan osiloskop langsung.");
    addAndMakeVisible(instrumentDisplay);
    alatBox.setTooltip("Pilih alat musik tambahan yang ingin ditampilkan dan dimainkan.");
    alatBox.onChange = [this]()
    {
        const juce::String chosen = alatBox.getSelectedId() <= 1 ? juce::String() : alatBox.getText();
        audioProcessor.setLainnyaAlat(chosen);
        refreshInstrumentView();
        if (!suppressActionPopups)
            showToast(chosen.isEmpty() ? "Menampilkan seluruh alat tambahan." : ("Alat tambahan aktif: " + chosen + "."));
    };
    addChildComponent(alatBox);
    addChildComponent(toast);
    stereoMeter.setTooltip("Meter level keluaran stereo Kiri (L) dan Kanan (R) secara langsung.");
    addAndMakeVisible(stereoMeter);
    adsrCurve.setTooltip("Grafik amplop ADSR (Attack, Decay, Sustain, Release) yang membentuk karakter bunyi.");
    addAndMakeVisible(adsrCurve);
    variationPanel.setTooltip("Ruang variasi bunyi per nada/pad: klik V1..V10 untuk memutar, klik kanan untuk ganti/ekspor/hapus, atau klik + Pad.");
    addAndMakeVisible(variationPanel);
    addAndMakeVisible(pitchWheel);
    larasKeyboard.setTooltip("Papan pad/laras: klik untuk membunyikan, tekan huruf A-Z di papan ketik, seret berkas audio ke pad atau area kosong, atau klik kanan untuk opsi.");
    addAndMakeVisible(larasKeyboard);
    addChildComponent(tutorialOverlay);

    tutorialOverlay.onFinished = [this](bool dontShowAgain)
    {
        audioProcessor.setTutorialCompleted(dontShowAgain);
        showToast("Panduan ditutup. Anda dapat membukanya kembali kapan saja melalui tombol Panduan di pojok kanan atas.");
    };

    pitchWheel.setTooltip("Roda Pitch Bend virtual (+/-200 sen), otomatis kembali ke tengah saat dilepas.");
    pitchWheel.onPitchBendChanged = [this](double norm)
    {
        audioProcessor.setVirtualPitchBend(norm);
    };

    larasKeyboard.onSlotSelected = [this](int slotIndex)
    {
        refreshVariationPanel(slotIndex);
        refreshSampleStartScope();
    };

    larasKeyboard.onFilesDropped = [this](int slot, const juce::Array<juce::File>& files) { handleFilesDropped(slot, files); };
    larasKeyboard.onPianoNoteFilesDropped = [this](int note, const juce::Array<juce::File>& files)
    {
        afterPadChange(audioProcessor.addRecordingsToMidiNote(note, files),
                       "Bunyi tuts " + juce::MidiMessage::getMidiNoteName(note, true, true, 3)
                           + " diganti (1 tuts = 1 bunyi).");
    };
    larasKeyboard.onSlotContextMenu = [this](int slot) { showPadMenu(slot); };

    larasKeyboard.onSlotMoved = [this](int from, int to)
    {
        const juce::String err = audioProcessor.moveSlot(from, to);
        if (err.isNotEmpty())
        {
            showToast(err);
            return;
        }
        refreshInstrumentView();
        larasKeyboard.setSelectedSlotIndex(to);
        refreshVariationPanel(to);
        if (audioProcessor.isPianoLayoutActive())
            showToast("Rekaman dipindah ke tuts " + juce::MidiMessage::getMidiNoteName(
                          larasKeyboard.midiNoteForSlot(to), true, true, 3)
                          + ". Semua variasi ikut pindah. Tekan " + cmdKeyLabel() + "+Z untuk mengurungkan.");
        else
            showToast("Urutan pad diperbarui. Tekan " + cmdKeyLabel() + "+Z untuk mengurungkan.");
    };

    variationPanel.onVariationClicked = [this](int midiNote, int variationIndex)
    {
        audioProcessor.selectAndPreviewVariation(midiNote, variationIndex);
        showToast("Memutar variasi V" + juce::String(variationIndex + 1) + " (klik kanan tombol variasi untuk ganti, ekspor, atau hapus).");
    };

    variationPanel.onVariationContextMenu = [this](int midiNote, int variationIndex)
    {
        showVariationMenu(midiNote, variationIndex);
    };

    variationPanel.onAddPadClicked = [this]()
    {
        showToast("Tambah Pad: pilih satu atau beberapa berkas audio (.wav, .aif, .flac) untuk langsung dijadikan pad baru.");
        juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
        chooseAudioFiles("Pilih berkas audio (setiap berkas menjadi satu pad baru)", [safe](const juce::Array<juce::File>& files)
        {
            if (safe != nullptr)
                safe->handleFilesDropped(-1, files);
        });
    };

    variationPanel.onMovePadLeft = [this]()
    {
        const int cur = larasKeyboard.getSelectedSlotIndex();
        if (cur > 0)
        {
            const juce::String err = audioProcessor.moveSlot(cur, cur - 1);
            if (err.isNotEmpty())
            {
                showToast(err);
                return;
            }
            refreshInstrumentView();
            larasKeyboard.setSelectedSlotIndex(cur - 1);
            refreshVariationPanel(cur - 1);
            showToast("Pad terpilih digeser satu posisi ke kiri.");
        }
    };

    variationPanel.onMovePadRight = [this]()
    {
        auto bank = audioProcessor.getActiveBankSnapshot();
        const int cur = larasKeyboard.getSelectedSlotIndex();
        if (bank != nullptr && cur >= 0 && cur + 1 < static_cast<int>(bank->slots.size()))
        {
            const juce::String err = audioProcessor.moveSlot(cur, cur + 1);
            if (err.isNotEmpty())
            {
                showToast(err);
                return;
            }
            refreshInstrumentView();
            larasKeyboard.setSelectedSlotIndex(cur + 1);
            refreshVariationPanel(cur + 1);
            showToast("Pad terpilih digeser satu posisi ke kanan.");
        }
    };

    variationPanel.onReorderModeToggled = [this](bool enabled)
    {
        larasKeyboard.setReorderMode(enabled);
        showToast(enabled ? "Mode Susun Pad aktif: seret pad atau tuts ke posisi baru."
                          : "Mode Susun Pad dinonaktifkan: klik pad kembali membunyikan nada.");
        if (enabled)
            showFeatureTipOnce("reorder",
                               "Susun Urutan Pad",
                               "Mode Susun Pad aktif. Seret satu pad atau tuts ke posisi baru; pad lain bergeser mengisi tempatnya dan isi pad ikut berpindah.\n"
                               "Cara lain: tahan Shift lalu seret, atau Shift + panah kiri/kanan.\n"
                               "Pada tampilan PAD dan TUTS urutan pad bergeser. Pada PIANO 88, rekaman dipindahkan "
                               "ke tuts tujuan (pad asal jadi kosong). Tekan " + cmdKeyLabel() + "+Z untuk mengurungkan.");
    };

    variationPanel.onResetPadOrder = [this]()
    {
        audioProcessor.resetPadOrder();
        larasKeyboard.setReorderMode(false);
        variationPanel.setReorderModeState(false);
        refreshInstrumentView();
        showToast("Urutan pad dikembalikan ke susunan bawaan.");
    };

    // Studio Rack Tabs
    tabSoundButton.setClickingTogglesState(false);
    tabFxButton.setClickingTogglesState(false);
    tabSoundButton.setTooltip("Tab Suara & Nada: atur cara memilih variasi, kepekaan pukulan, pergeseran nada (pitch), ombak, warna nada, volume, dan bentuk amplop bunyi.");
    tabFxButton.setTooltip("Tab Efek & Ruang: atur penyetara 3 pita, kehangatan analog, pan kiri-kanan, gaung ruang, muat .MID, dan rekam .WAV.");
    tabSoundButton.onClick = [this]()
    {
        setActiveRackTab(0);
        showToast("Tab Suara & Nada: atur variasi bunyi, kepekaan pukulan, pergeseran nada, ombak, warna nada, dan bentuk amplop bunyi.");
    };
    tabFxButton.onClick    = [this]()
    {
        setActiveRackTab(1);
        showToast("Tab Efek & Ruang: atur penyetara 3 pita, kehangatan analog, pan kiri-kanan, gaung ruang, muat .MID, dan rekam .WAV.");
    };
    addAndMakeVisible(tabSoundButton);
    addAndMakeVisible(tabFxButton);

    voiceBadgeLabel.setText("0/16", juce::dontSendNotification);
    voiceBadgeLabel.setJustificationType(juce::Justification::centredRight);
    voiceBadgeLabel.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    voiceBadgeLabel.setTooltip("Jumlah suara polifoni yang sedang berbunyi secara bersamaan (maksimal 16 suara).");
    addAndMakeVisible(voiceBadgeLabel);

    // Tab 0 Controls
    variationBox.addItem("Bergilir", 1);
    variationBox.addItem("Acak", 2);
    variationBox.addItem("Pilih Manual", 3);
    variationBox.setTooltip("Mode pemilihan variasi bunyi setiap kali nada/pad dimainkan (Bergilir, Acak, atau Pilih Manual).");
    variationBox.onChange = [this]()
    {
        if (!suppressActionPopups)
            showToast("Mode variasi aktif: " + variationBox.getText() + ".");
    };
    addAndMakeVisible(variationBox);

    velCurveBox.addItem("Dinamika: Lembut", 1);
    velCurveBox.addItem("Dinamika: Normal", 2);
    velCurveBox.addItem("Dinamika: Kuat", 3);
    velCurveBox.setTooltip("Kurva respons kekuatan pukul MIDI terhadap kekerasan suara (Lembut, Normal, atau Kuat).");
    velCurveBox.onChange = [this]()
    {
        if (!suppressActionPopups)
            showToast("Kurva dinamika aktif: " + velCurveBox.getText() + ".");
    };
    addAndMakeVisible(velCurveBox);

    pitetButton.setClickingTogglesState(true);
    pitetButton.setTooltip("Teknik Pitet (redam): meredam getaran nada sebelumnya secara halus saat nada baru dipukul.");
    pitetButton.onClick = [this]()
    {
        showToast(pitetButton.getToggleState()
                      ? "Mode Pitet aktif: nada sebelumnya diredam halus saat nada baru dipukul."
                      : "Mode Pitet nonaktif: setiap nada dibiarkan beresonansi penuh.");
    };
    addAndMakeVisible(pitetButton);

    velLayerButton.setClickingTogglesState(true);
    velLayerButton.setTooltip("Velocity Layer: memilih rekaman Pelan, Sedang, atau Keras sesuai kekuatan pukul MIDI.");
    velLayerButton.onClick = [this]()
    {
        showToast(velLayerButton.getToggleState()
                      ? "Velocity Layer aktif: memilih rekaman berdasarkan dinamika pukulan."
                      : "Velocity Layer nonaktif: semua variasi diputar tanpa pemilahan dinamika.");
    };
    addAndMakeVisible(velLayerButton);

    // Awal Sampel (Sample Start) & Mode Putar global
    sampleStartSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    sampleStartSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 54, 18);
    sampleStartSlider.setTextValueSuffix(" ms");
    sampleStartSlider.setTooltip("Awal Sampel: mulai audio dari titik ini (0-1000 ms). Berlaku untuk semua pad yang belum punya setelan sendiri. Klik ganda untuk kembali ke 0.");
    sampleStartSlider.onValueChange = [this]()
    {
        playbackSettleTicks = 0;
        // Terapkan seketika agar perubahan langsung terdengar pada nada berikutnya.
        audioProcessor.applySampleStartMs(static_cast<float>(sampleStartSlider.getValue()));
        refreshSampleStartScope();
    };
    sampleStartSlider.onDragStart = [this]()
    {
        showFeatureTipOnce("sampleStart",
                           "Awal Sampel",
                           "Geser AWAL SAMPEL untuk melewati bagian awal rekaman (0-1000 ms), misalnya untuk membuang bunyi klik atau tarikan napas sebelum nada.\n"
                           "Setelan ini berlaku untuk semua pad. Bila sebuah pad punya setelan sendiri, keterangan di bawah slider akan menyebutnya; tekan Ikuti Global untuk kembali memakai nilai ini.");
    };
    addAndMakeVisible(sampleStartSlider);

    sampleStartLabel.setText("AWAL SAMPEL", juce::dontSendNotification);
    sampleStartLabel.setJustificationType(juce::Justification::centredLeft);
    sampleStartLabel.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    sampleStartLabel.setTooltip(sampleStartSlider.getTooltip());
    addAndMakeVisible(sampleStartLabel);

    sampleStartScopeLabel.setFont(juce::FontOptions(10.0f));
    sampleStartScopeLabel.setJustificationType(juce::Justification::centredLeft);
    sampleStartScopeLabel.setColour(juce::Label::textColourId, SadalarasPalette::textMuted);
    addAndMakeVisible(sampleStartScopeLabel);

    sampleStartFollowButton.setTooltip("Kembalikan pad terpilih agar mengikuti Awal Sampel global.");
    sampleStartFollowButton.onClick = [this]()
    {
        const int idx = larasKeyboard.getSelectedSlotIndex();
        if (idx < 0)
            return;
        afterPadChange(audioProcessor.setPadPlaybackForSlot(idx, -1.0f, -1, -1.0f, -1),
                       "Pad ini kembali mengikuti Awal Sampel global.");
        audioProcessor.applySampleStartMs(static_cast<float>(sampleStartSlider.getValue()));
        refreshSampleStartScope();
    };
    addAndMakeVisible(sampleStartFollowButton);
    sampleStartFollowButton.setVisible(false);

    playbackModeBox.addItem("Otomatis (sesuai jenis alat)", 1);
    playbackModeBox.addItem("Klasik (berhenti saat tuts dilepas)", 2);
    playbackModeBox.addItem("One-Shot (bunyi sampai rekaman habis)", 3);
    playbackModeBox.setTooltip("Cara memutar rekaman. Otomatis: perkusi, kolotomis, dan vokal diputar penuh, alat melodis berhenti saat tuts dilepas. Klasik: semua berhenti saat tuts dilepas. One-Shot: semua diputar sampai habis. Setelan per pad lewat klik kanan pad.");
    playbackModeBox.onChange = [this]()
    {
        playbackSettleTicks = 0;
        if (!suppressActionPopups)
        {
            showToast("Cara putar untuk semua pad: " + playbackModeBox.getText() + ".");
            showFeatureTipOnce("playbackMode",
                               "Cara Putar: Otomatis, Klasik, One-Shot",
                               "Otomatis memilih sendiri: perkusi, kolotomis, dan vokal diputar penuh, alat melodis berhenti saat tuts dilepas.\n"
                               "Klasik: semua bunyi berhenti saat tuts dilepas.\n"
                               "One-Shot: semua bunyi diputar sampai rekaman habis.\n"
                               "Setelan per pad diatur lewat klik kanan pad dan disimpan otomatis.");
        }
    };
    addAndMakeVisible(playbackModeBox);

    keyboardLayoutButton.setClickingTogglesState(false);
    keyboardLayoutButton.setTooltip("Tukar antara tampilan Piano 88 dan Pad. Tampilan TUTS tetap tersedia sebagai mode lanjutan.");
    keyboardLayoutButton.onClick = [this]() { toggleKeyboardLayout(); };
    addAndMakeVisible(keyboardLayoutButton);

    pianoRangeDownButton.setTooltip("Geser rentang piano satu oktaf ke kiri (nada lebih rendah).");
    pianoRangeDownButton.onClick = [this]() { larasKeyboard.shiftPianoRange(-1); refreshKeyboardLayoutUi(); };
    addAndMakeVisible(pianoRangeDownButton);
    pianoRangeUpButton.setTooltip("Geser rentang piano satu oktaf ke kanan (nada lebih tinggi).");
    pianoRangeUpButton.onClick = [this]() { larasKeyboard.shiftPianoRange(1); refreshKeyboardLayoutUi(); };
    addAndMakeVisible(pianoRangeUpButton);
    pianoRangeLabel.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    pianoRangeLabel.setJustificationType(juce::Justification::centred);
    pianoRangeLabel.setColour(juce::Label::textColourId, SadalarasPalette::textMuted);
    tempoStatusLabel.setJustificationType(juce::Justification::centredRight);
("Acuan nada A4 (Hz) untuk tampilan frekuensi pada tuts. Baku 440 Hz.");
    for (int hz = 438; hz <= 446; ++hz)
        tuningBox.addItem("A4 " + juce::String(hz), hz - 437);
    tuningBox.setSelectedId(juce::jlimit(438, 446, audioProcessor.getAppSetting("tuningA4", "440").getIntValue()) - 437,
                            juce::dontSendNotification);
    larasKeyboard.setTuningReference(juce::jlimit(438, 446, audioProcessor.getAppSetting("tuningA4", "440").getIntValue()));
    tuningBox.onChange = [this]()
    {
        const int hz = tuningBox.getSelectedId() + 437;
        audioProcessor.setAppSetting("tuningA4", juce::String(hz));
        larasKeyboard.setTuningReference(hz);
        showToast("Acuan nada diatur ke A4 = " + juce::String(hz) + " Hz.");
    };
    addAndMakeVisible(tuningBox);
    addAndMakeVisible(keyboardHintLabel);

    configureRotarySlider(pitchSlider,   pitchLabel,   "PITCH",   " ct", 0.0,
                          "Geser tala halus (+/-100 sen) tanpa merusak interval laras asli. Klik ganda untuk reset.",
                          "pitchCents");
    configureRotarySlider(ombakSlider,   ombakLabel,   "OMBAK",   " ct", 0.0,
                          "Efek ombak (detune stereo pengumbang-pengisep khas gamelan). Klik ganda untuk reset.",
                          "ombakCents");
    configureRotarySlider(toneSlider,    toneLabel,    "WARNA",   "",    0.0,
                          "Warna nada: putar ke kiri untuk karakter hangat/lembut, ke kanan untuk lebih terang. Klik ganda untuk reset.",
                          "toneColor");
    configureRotarySlider(gainSlider,    gainLabel,    "GAIN",    "",    0.80,
                          "Volume utama keluaran audio (mengatur instrumen, Demo, dan pratinjau Sesi Excel). Klik ganda untuk reset.",
                          "gain");
    configureRotarySlider(attackSlider,  attackLabel,  "ATTACK",  " s",  0.005,
                          "Waktu naik awal bunyi (Attack) dalam detik. Klik ganda untuk reset.",
                          "attack");
    configureRotarySlider(decaySlider,   decayLabel,   "DECAY",   " s",  0.50,
                          "Waktu turun dari puncak menuju tingkat Sustain. Klik ganda untuk reset.",
                          "decay");
    configureRotarySlider(sustainSlider, sustainLabel, "SUSTAIN", "",    1.0,
                          "Tingkat volume tahan selama tuts/pad ditekan. Klik ganda untuk reset.",
                          "sustain");
    configureRotarySlider(releaseSlider, releaseLabel, "RELEASE", " s",  0.80,
                          "Panjang gaung ekor suara setelah tuts/pad dilepas. Klik ganda untuk reset.",
                          "release");

    // Tab 1 Controls (3-Band EQ, Warmth, Pan, Reverb, Direct WAV Recorder)
    configureRotarySlider(eqLowSlider,      eqLowLabel,      "EQ LOW",  " dB", 0.0,
                          "Ekualiser frekuensi rendah (180 Hz) untuk bobot gong dan kendang. Klik ganda untuk reset.",
                          "eqLow");
    configureRotarySlider(eqMidSlider,      eqMidLabel,      "EQ MID",  " dB", 0.0,
                          "Ekualiser frekuensi tengah (1100 Hz) untuk kejelasan karakter instrumen. Klik ganda untuk reset.",
                          "eqMid");
    configureRotarySlider(eqHighSlider,     eqHighLabel,     "EQ HIGH", " dB", 0.0,
                          "Ekualiser frekuensi tinggi (5500 Hz) untuk kilau logam dan detail pukulan. Klik ganda untuk reset.",
                          "eqHigh");
    configureRotarySlider(warmthSlider,     warmthLabel,     "WARMTH",  "",    0.0,
                          "Saturasi preamp analog lembut untuk menambah kehangatan suara. Klik ganda untuk reset.",
                          "warmth");
    configureRotarySlider(panSlider,        panLabel,        "PAN",     "",    0.0,
                          "Posisi stereo Kiri (-1) hingga Kanan (+1). Klik ganda untuk kembali ke tengah.",
                          "pan");
    configureRotarySlider(reverbRoomSlider, reverbRoomLabel, "RUANG",   "",    0.48,
                          "Ukuran ruang akustik (studio kering hingga pendopo luas). Klik ganda untuk reset.",
                          "reverbRoom");
    configureRotarySlider(reverbMixSlider,  reverbMixLabel,  "REVERB",  "",    0.22,
                          "Kadar pantulan ruang yang dicampurkan ke suara instrumen. Klik ganda untuk reset.",
                          "reverbMix");

    loadMidiButton.setTooltip("Muat dan putar berkas MIDI eksternal (.mid) sebagai Demo instrumen aktif.");
    loadMidiButton.onClick = [this]()
    {
        showToast("Muat .MID: pilih berkas MIDI eksternal untuk diputar sebagai Demo.");
        loadMidiDemoFile();
    };
    addAndMakeVisible(loadMidiButton);

    recordWavButton.setClickingTogglesState(false);
    recordWavButton.setTooltip("Rekam langsung permainan Anda ke berkas .wav 24-bit stereo (hasilnya langsung siap diputar di Demo).");
    recordWavButton.onClick = [this]() { toggleWavRecording(); };
    addAndMakeVisible(recordWavButton);

    fxHintLabel.setText("EQ, kehangatan, pan, dan gaung. Klik ganda kenop untuk reset.",
                        juce::dontSendNotification);
    fxHintLabel.setFont(juce::FontOptions(10.0f));
    fxHintLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(fxHintLabel);

    auto& apvts = audioProcessor.getAPVTS();
    variationAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "variationMode", variationBox);
    velCurveAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "velCurve",      velCurveBox);
    pitetAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "pitetMode",       pitetButton);
    velLayerAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "velocityLayer",   velLayerButton);
    sampleStartAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "sampleStart", sampleStartSlider);
    playbackModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "playbackMode", playbackModeBox);

    lastAppliedSampleStart = apvts.getRawParameterValue("sampleStart")->load();
    if (auto* pb = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("playbackMode")))
        lastAppliedPlaybackMode = pb->getIndex();

    {
        const auto savedLayout = audioProcessor.getAppSetting("keyboardLayout", "piano88");
        LarasKeyboardComponent::LayoutMode initialMode = LarasKeyboardComponent::LayoutMode::Piano88;
        if (savedLayout.equalsIgnoreCase("pad")) initialMode = LarasKeyboardComponent::LayoutMode::Pad;
        else if (savedLayout.equalsIgnoreCase("tuts")) initialMode = LarasKeyboardComponent::LayoutMode::Tuts;
        larasKeyboard.setLayoutMode(initialMode);
        audioProcessor.setActivePianoLayout(initialMode == LarasKeyboardComponent::LayoutMode::Piano88);
    }
    refreshKeyboardLayoutUi();

    pitchAttachment      = std::make_unique<SliderAttachment>(apvts, "pitchCents", pitchSlider);
    ombakAttachment      = std::make_unique<SliderAttachment>(apvts, "ombakCents", ombakSlider);
    toneAttachment       = std::make_unique<SliderAttachment>(apvts, "toneColor",  toneSlider);
    gainAttachment       = std::make_unique<SliderAttachment>(apvts, "gain",       gainSlider);
    attackAttachment     = std::make_unique<SliderAttachment>(apvts, "attack",     attackSlider);
    decayAttachment      = std::make_unique<SliderAttachment>(apvts, "decay",      decaySlider);
    sustainAttachment    = std::make_unique<SliderAttachment>(apvts, "sustain",    sustainSlider);
    releaseAttachment    = std::make_unique<SliderAttachment>(apvts, "release",    releaseSlider);

    eqLowAttachment      = std::make_unique<SliderAttachment>(apvts, "eqLow",      eqLowSlider);
    eqMidAttachment      = std::make_unique<SliderAttachment>(apvts, "eqMid",      eqMidSlider);
    eqHighAttachment     = std::make_unique<SliderAttachment>(apvts, "eqHigh",     eqHighSlider);
    warmthAttachment     = std::make_unique<SliderAttachment>(apvts, "warmth",     warmthSlider);
    panAttachment        = std::make_unique<SliderAttachment>(apvts, "pan",        panSlider);
    reverbRoomAttachment = std::make_unique<SliderAttachment>(apvts, "reverbRoom", reverbRoomSlider);
    reverbMixAttachment  = std::make_unique<SliderAttachment>(apvts, "reverbMix",  reverbMixSlider);

    if (auto* larasParam = apvts.getParameter("laras"))
    {
        larasAttachment = std::make_unique<juce::ParameterAttachment>(
            *larasParam,
            [this](float value)
            {
                const int idx = juce::roundToInt(value);
                slendroButton.setToggleState(idx == 0, juce::dontSendNotification);
                pelogButton.setToggleState(idx == 1, juce::dontSendNotification);
                audioProcessor.reloadActiveBank();
                refreshInstrumentView();
            },
            nullptr);
        larasAttachment->sendInitialUpdate();
    }

    if (auto* instParam = apvts.getParameter("instrument"))
    {
        instrumentAttachment = std::make_unique<juce::ParameterAttachment>(
            *instParam,
            [this](float value)
            {
                const int idx = juce::jlimit(0, InstrumentModel::kInstrumentCount - 1, juce::roundToInt(value));
                for (int i = 0; i < InstrumentModel::kInstrumentCount; ++i)
                    instrumentButtons[static_cast<size_t>(i)].setToggleState(i == idx, juce::dontSendNotification);
                audioProcessor.reloadActiveBank();
                refreshInstrumentView();
            },
            nullptr);
        instrumentAttachment->sendInitialUpdate();
    }

    setActiveRackTab(0);
    refreshPresetList();
    setResizable(true, true);
    setResizeLimits(920, 620, 1440, 960);
    setSize(980, 660);
    suppressActionPopups = false;
    startTimerHz(30);

    const bool tutorialVersionOutdated = audioProcessor.getAppSetting("tutorialVersion", "1").getIntValue() < 5;
    if (audioProcessor.shouldAutoShowTutorial() || tutorialVersionOutdated)
    {
        juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
        juce::MessageManager::callAsync([safe]()
        {
            if (safe != nullptr)
                safe->startHelpCentre();
        });
    }
}

VLTSadalarasAudioProcessorEditor::~VLTSadalarasAudioProcessorEditor()
{
    stopTimer();
    audioProcessor.stopSessionPreviewAudio();
    sessionWindow.reset();
    setLookAndFeel(nullptr);
}

bool VLTSadalarasAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (tutorialOverlay.isActive())
        return tutorialOverlay.keyPressed(key);
    if (key == juce::KeyPress('f', juce::ModifierKeys::commandModifier, 0))
    {
        findPad();
        return true;
    }
    if (key == juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0))
    {
        doUndoPadEdit();
        return true;
    }
    return larasKeyboard.keyPressed(key);
}

bool VLTSadalarasAudioProcessorEditor::keyStateChanged(bool isKeyDown)
{
    if (tutorialOverlay.isActive())
        return false;
    return larasKeyboard.keyStateChanged(isKeyDown);
}

void VLTSadalarasAudioProcessorEditor::shiftPianoRangeAndRefresh(int octaveDelta)
{
    if (larasKeyboard.getLayoutMode() != LarasKeyboardComponent::LayoutMode::Piano88)
        return;
    larasKeyboard.shiftPianoRange(octaveDelta);
    refreshKeyboardLayoutUi();
}

void VLTSadalarasAudioProcessorEditor::refreshKeyboardLayoutUi()
{
    const auto mode = larasKeyboard.getLayoutMode();
    const bool tuts = mode == LarasKeyboardComponent::LayoutMode::Tuts;
    const bool piano88 = mode == LarasKeyboardComponent::LayoutMode::Piano88;
    pianoRangeDownButton.setVisible(piano88);
    pianoRangeUpButton.setVisible(piano88);
    pianoRangeLabel.setVisible(piano88);
    pianoRangeLabel.setText("Rentang " + larasKeyboard.getPianoRangeLabel(), juce::dontSendNotification);
    pianoRangeDownButton.setEnabled(piano88 && larasKeyboard.canShiftPianoRange(-1));
    pianoRangeUpButton.setEnabled(piano88 && larasKeyboard.canShiftPianoRange(1));
    keyboardLayoutButton.setButtonText(piano88 ? "Tampilan: PIANO 88"
                                               : (tuts ? "Tampilan: TUTS" : "Tampilan: PAD"));
    keyboardLayoutButton.setToggleState(tuts || piano88, juce::dontSendNotification);

    juce::String hint;
    if (piano88)
        hint = "Piano 88 tuts A0-C8. Kuning = oktaf variasi, putih = oktaf artikulasi, abu-abu = kosong. Panah atas/bawah = oktaf papan ketik.";
    else if (tuts)
        hint = "Klik tuts atau tahan tombol A-Z untuk bunyi. Panah atas/bawah = oktaf papan ketik. Klik kanan = opsi pad.";
    else
        hint = "Klik pad atau tahan tombol A-Z untuk bunyi. Panah atas/bawah = oktaf papan ketik. Seret berkas audio ke sini.";

    if (lastActiveMidiText.isNotEmpty())
        hint += "  |  MIDI: " + lastActiveMidiText;
    keyboardHintLabel.setText(hint, juce::dontSendNotification);
}

void VLTSadalarasAudioProcessorEditor::toggleKeyboardLayout()
{
    const auto current = larasKeyboard.getLayoutMode();
    const auto next = current == LarasKeyboardComponent::LayoutMode::Pad
                          ? LarasKeyboardComponent::LayoutMode::Piano88
                          : LarasKeyboardComponent::LayoutMode::Pad;
    const char* saved = next == LarasKeyboardComponent::LayoutMode::Pad ? "pad" : "piano88";

    larasKeyboard.setLayoutMode(next);
    audioProcessor.setAppSetting("keyboardLayout", saved);
    audioProcessor.setActivePianoLayout(next == LarasKeyboardComponent::LayoutMode::Piano88);
    refreshKeyboardLayoutUi();
    refreshVariationPanel(larasKeyboard.getSelectedSlotIndex());

    showToast(next == LarasKeyboardComponent::LayoutMode::Piano88
                  ? "Tampilan Piano 88 aktif. Seret audio ke tuts untuk memetakan nada."
                  : "Tampilan Pad aktif. Klik kembali untuk beralih ke Piano 88.");
}

void VLTSadalarasAudioProcessorEditor::setActiveRackTab(int tabIndex)
{
    activeRackTab = juce::jlimit(0, 1, tabIndex);
    const bool showSound = (activeRackTab == 0);
    const bool showFx    = (activeRackTab == 1);

    tabSoundButton.setToggleState(showSound, juce::dontSendNotification);
    tabFxButton.setToggleState(showFx, juce::dontSendNotification);

    variationBox.setVisible(showSound);
    velCurveBox.setVisible(showSound);
    pitetButton.setVisible(showSound);
    velLayerButton.setVisible(showSound);
    adsrCurve.setVisible(showSound);
    sampleStartSlider.setVisible(showSound);
    sampleStartLabel.setVisible(showSound);
    sampleStartScopeLabel.setVisible(showSound);
    if (showSound)
        refreshSampleStartScope();
    else
        sampleStartFollowButton.setVisible(false);
    playbackModeBox.setVisible(showSound);

    pitchSlider.setVisible(showSound);   pitchLabel.setVisible(showSound);
    ombakSlider.setVisible(showSound);   ombakLabel.setVisible(showSound);
    toneSlider.setVisible(showSound);    toneLabel.setVisible(showSound);
    gainSlider.setVisible(showSound);    gainLabel.setVisible(showSound);
    attackSlider.setVisible(showSound);  attackLabel.setVisible(showSound);
    decaySlider.setVisible(showSound);   decayLabel.setVisible(showSound);
    sustainSlider.setVisible(showSound); sustainLabel.setVisible(showSound);
    releaseSlider.setVisible(showSound); releaseLabel.setVisible(showSound);

    eqLowSlider.setVisible(showFx);      eqLowLabel.setVisible(showFx);
    eqMidSlider.setVisible(showFx);      eqMidLabel.setVisible(showFx);
    eqHighSlider.setVisible(showFx);     eqHighLabel.setVisible(showFx);
    warmthSlider.setVisible(showFx);     warmthLabel.setVisible(showFx);
    panSlider.setVisible(showFx);        panLabel.setVisible(showFx);
    reverbRoomSlider.setVisible(showFx); reverbRoomLabel.setVisible(showFx);
    reverbMixSlider.setVisible(showFx);  reverbMixLabel.setVisible(showFx);
    loadMidiButton.setVisible(showFx);
    recordWavButton.setVisible(showFx);
    fxHintLabel.setVisible(showFx);

    resized();
    repaint();
}

void VLTSadalarasAudioProcessorEditor::timerCallback()
{
    stereoMeter.setLevels(audioProcessor.getOutputLevelL(), audioProcessor.getOutputLevelR());

    float scopeBuf[128] {};
    audioProcessor.copyScopeSamples(scopeBuf, 128);
    instrumentDisplay.updateOscilloscope(scopeBuf, 128);

    auto& apvts = audioProcessor.getAPVTS();
    adsrCurve.setParameters(apvts.getRawParameterValue("attack")->load(),
                            apvts.getRawParameterValue("decay")->load(),
                            apvts.getRawParameterValue("sustain")->load(),
                            apvts.getRawParameterValue("release")->load());

    const int voicesNow = audioProcessor.getActiveVoiceCount();
    if (voicesNow != displayedVoices)
    {
        displayedVoices = voicesNow;
        voiceBadgeLabel.setText(juce::String(voicesNow) + "/16", juce::dontSendNotification);
    }

    const bool rec = audioProcessor.isRecordingWav();
    recordWavButton.setButtonText(rec ? "HENTI REKAM" : "REKAM .WAV");
    recordWavButton.setColour(juce::TextButton::buttonColourId,
                              rec ? SadalarasPalette::error : SadalarasPalette::knobBody);

    const bool demoOn = audioProcessor.isAnyDemoPlaying();
    demoButton.setButtonText(demoOn ? "HENTI" : "DEMO");
    demoButton.setToggleState(demoOn, juce::dontSendNotification);

    instrumentDisplay.setDemoPlaybackStatus(demoOn,
                                            audioProcessor.getActiveDemoLabel(),
                                            audioProcessor.isAudioDemoPlaying(),
                                            audioProcessor.getAudioDemoProgress(),
                                            audioProcessor.getAudioDemoPositionSec(),
                                            audioProcessor.getAudioDemoDurationSec());

    const juce::uint64 noteMaskNow = larasKeyboard.computeActiveNoteMask();
    if (noteMaskNow != lastKeyboardNoteMask)
    {
        lastKeyboardNoteMask = noteMaskNow;
        larasKeyboard.repaint();
    }

    // Indikator nada MIDI / papan ketik yang sedang aktif (semua channel).
    {
        auto& ks = audioProcessor.getKeyboardState();
        juce::String active;
        for (int n = 0; n < 128; ++n)
        {
            if (ks.isNoteOnForChannels(0xffff, n))
            {
                if (active.isNotEmpty())
                    active += ", ";
                active += juce::MidiMessage::getMidiNoteName(n, true, true, 3);
            }
        }
        if (active != lastActiveMidiText)
        {
            lastActiveMidiText = active;
            refreshKeyboardLayoutUi();
        }
    }

    // Status tempo: DAW (host) atau tempo internal (Standalone).
    {
        juce::String tempoText;
        const bool hostTempo = audioProcessor.isHostTempoAvailable();
        const bool following = audioProcessor.isTempoFollowingHost();
        if (hostTempo)
        {
            const double bpm = audioProcessor.getHostTempoBpm();
            const juce::String bpmStr = juce::String(bpm, 1);
            if (following)
                tempoText = "DAW " + bpmStr + " BPM  " + (audioProcessor.isHostTransportPlaying() ? "TERSINKRON" : "SIAP TRANSPORT");
            else
                tempoText = "DAW " + bpmStr + " BPM  MANUAL";
        }
        else
        {
            tempoText = "Tempo Internal " + juce::String(juce::roundToInt(audioProcessor.getDemoTempoBpm())) + " BPM";
        }

        if (tempoText != lastTempoStatusText)
        {
            lastTempoStatusText = tempoText;
            tempoStatusLabel.setText(tempoText, juce::dontSendNotification);
            tempoStatusLabel.setColour(juce::Label::textColourId,
                                       following ? SadalarasPalette::accent : SadalarasPalette::textMuted);
        }

        if (!tempoTipChecked && hostTempo && !suppressActionPopups)
        {
            tempoTipChecked = true;
            showFeatureTipOnce("tempoSync",
                               "Tempo Mengikuti DAW",
                               "VLT Sadalaras mengikuti tempo dan tombol Play/Stop dari DAW:\n"
                               "- Pola Demo MIDI ikut BPM DAW dan selalu mulai di ketukan bar.\n"
                               "- Demo mulai dan berhenti bersama tombol Play/Stop DAW.\n"
                               "- Label di baris keyboard menampilkan BPM dari DAW.\n"
                               "- Mau memakai tempo sendiri? Buka menu Demo > Tempo, lalu lepas sinkron.");
        }
    }

    // Muat ulang bank setelah Sample Start / Mode Putar global stabil (debounce ~8 tick).
    {
        const float curStart = apvts.getRawParameterValue("sampleStart")->load();
        int curMode = 0;
        if (auto* pb = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("playbackMode")))
            curMode = pb->getIndex();
        if (std::abs(curStart - lastAppliedSampleStart) > 0.01f || curMode != lastAppliedPlaybackMode)
        {
            if (std::abs(curStart - pendingSampleStart) < 0.01f && curMode == pendingPlaybackMode)
                ++playbackSettleTicks;
            else
            {
                pendingSampleStart = curStart;
                pendingPlaybackMode = curMode;
                playbackSettleTicks = 0;
            }
            if (playbackSettleTicks >= 8 && !audioProcessor.isLoadingBank())
            {
                lastAppliedSampleStart = curStart;
                lastAppliedPlaybackMode = curMode;
                playbackSettleTicks = 0;
                audioProcessor.reloadActiveBank();
            }
        }
    }

    const int mlVersion = audioProcessor.getMidiLearnVersion();
    if (mlVersion != lastMidiLearnVersion)
    {
        lastMidiLearnVersion = mlVersion;
        refreshSliderMidiTooltips();
        const juce::String learnMsg = audioProcessor.getMidiLearnLastMessage();
        if (learnMsg.isNotEmpty() && !suppressActionPopups)
            showToast(learnMsg);
    }

    instrumentDisplay.setLoading(audioProcessor.isLoadingBank());
    instrumentDisplay.setLastTriggeredText(audioProcessor.getLastTriggeredInfo());
    instrumentDisplay.setWaveformSample(audioProcessor.getLastTriggeredVariation());

    const int triggeredMidi = audioProcessor.getLastTriggeredMidiNote();
    if (triggeredMidi >= 0)
    {
        auto bank = audioProcessor.getActiveBankSnapshot();
        if (bank != nullptr)
        {
            const auto it = bank->midiToSlotIndex.find(triggeredMidi);
            if (it != bank->midiToSlotIndex.end())
            {
                const int slotIdx = static_cast<int>(it->second);
                if (triggeredMidi != lastObservedMidiNote)
                {
                    lastObservedMidiNote = triggeredMidi;
                    larasKeyboard.setSelectedSlotIndex(slotIdx);
                    refreshVariationPanel(slotIdx);
                }
                variationPanel.setActiveVariationIndex(audioProcessor.getLastTriggeredVariationIndex());
            }
        }
    }
}

void VLTSadalarasAudioProcessorEditor::refreshInstrumentView()
{
    auto bank = audioProcessor.getActiveBankSnapshot();
    if (bank == nullptr)
        return;

    // Nama preset tidak boleh tertinggal bila instrumen atau laras sudah berganti.
    if (presetBox.getSelectedId() > 0 && presetKeyNow() != presetKey)
        presetBox.setSelectedId(0, juce::dontSendNotification);
    refreshAlatBox();

    const int activeInstIdx = static_cast<int>(bank->instrument);
    for (int i = 0; i < InstrumentModel::kInstrumentCount; ++i)
        instrumentButtons[static_cast<size_t>(i)].setToggleState(i == activeInstIdx, juce::dontSendNotification);

    slendroButton.setToggleState(bank->laras == Laras::Slendro, juce::dontSendNotification);
    pelogButton.setToggleState(bank->laras == Laras::Pelog, juce::dontSendNotification);

    lastObservedMidiNote = -1;
    instrumentDisplay.setLoading(audioProcessor.isLoadingBank());
    instrumentDisplay.setInstrument(bank->instrument,
                                    bank->laras,
                                    audioProcessor.getActiveInstrumentImageFile(),
                                    bank->totalAudioFiles,
                                    static_cast<int>(bank->slots.size()),
                                    bank->failedAudioFiles,
                                    bank->lastErrorMessage);
    instrumentDisplay.setSessionSummaryText(audioProcessor.getActiveSessionSummaryForInstrument(bank->instrument));
    instrumentDisplay.setWaveformSample(audioProcessor.getLastTriggeredVariation());
    larasKeyboard.setBank(bank);
    refreshVariationPanel(larasKeyboard.getSelectedSlotIndex());
    refreshSampleStartScope();
}

int VLTSadalarasAudioProcessorEditor::presetKeyNow() const
{
    auto& apvts = audioProcessor.getAPVTS();
    return static_cast<int>(apvts.getRawParameterValue("instrument")->load()) * 2
         + static_cast<int>(apvts.getRawParameterValue("laras")->load());
}

void VLTSadalarasAudioProcessorEditor::refreshAlatBox()
{
    auto bank = audioProcessor.getActiveBankSnapshot();
    const bool on = bank != nullptr && bank->instrument == InstrumentId::Lainnya;
    alatBox.setVisible(on);
    if (!on)
        return;

    alatBox.clear(juce::dontSendNotification);
    alatBox.addItem("Semua alat tambahan", 1);
    const auto names = audioProcessor.getLainnyaAlatNames();
    for (int i = 0; i < names.size(); ++i)
        alatBox.addItem(names[i], i + 2);
    const auto current = audioProcessor.getLainnyaAlat();
    const int idx = current.isEmpty() ? -1 : names.indexOf(current, true);
    alatBox.setSelectedId(idx >= 0 ? idx + 2 : 1, juce::dontSendNotification);
}

void VLTSadalarasAudioProcessorEditor::afterPadChange(const juce::String& error, const juce::String& okMessage)
{
    if (error.isNotEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "VLT Sadalaras", error, "OK", this);
        return;
    }
    refreshInstrumentView();
    if (sessionWindow != nullptr)
        sessionWindow->refreshFromSession();
    if (okMessage.isNotEmpty())
        showToast(okMessage);
}

void VLTSadalarasAudioProcessorEditor::showToast(const juce::String& message)
{
    toast.show(message, larasKeyboard.getBounds());
}

void VLTSadalarasAudioProcessorEditor::refreshSampleStartScope()
{
    auto bank = audioProcessor.getActiveBankSnapshot();
    const int idx = larasKeyboard.getSelectedSlotIndex();

    bool overridden = false;
    float ms = 0.0f;
    if (bank != nullptr && idx >= 0 && idx < static_cast<int>(bank->slots.size()))
    {
        overridden = bank->slots[static_cast<size_t>(idx)].startOverridden;
        ms = bank->slots[static_cast<size_t>(idx)].startMs;
    }

    const bool wasVisible = sampleStartFollowButton.isVisible();
    sampleStartFollowButton.setVisible(overridden);
    if (wasVisible != overridden)
        resized();
    sampleStartScopeLabel.setColour(juce::Label::textColourId,
                                    overridden ? SadalarasPalette::accent : SadalarasPalette::textMuted);
    sampleStartScopeLabel.setText(overridden
                                      ? ("Pad ini khusus: " + juce::String(juce::roundToInt(ms))
                                             + " ms (slider tidak berlaku)")
                                      : "Berlaku untuk semua pad",
                                  juce::dontSendNotification);
}

void VLTSadalarasAudioProcessorEditor::showFeatureTipOnce(const juce::String& key,
                                                          const juce::String& title,
                                                          const juce::String& body)
{
    if (audioProcessor.getAppSetting("tip_" + key, "0") == "1")
        return;
    audioProcessor.setAppSetting("tip_" + key, "1");
    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, title, body, "Mengerti", this);
}

void VLTSadalarasAudioProcessorEditor::doUndoPadEdit()
{
    const auto err = audioProcessor.undoPadEdit();
    if (err.isNotEmpty())
        showToast(err);
    else
        afterPadChange({}, "Perubahan pad diurungkan");
}

void VLTSadalarasAudioProcessorEditor::findPad()
{
    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    askOneText("Cari pad", "Ketik sebagian nama pad:", "", [safe](const juce::String& query)
    {
        if (safe == nullptr || query.trim().isEmpty())
            return;
        auto bank = safe->audioProcessor.getActiveBankSnapshot();
        if (bank == nullptr)
            return;
        const int n = static_cast<int>(bank->slots.size());
        const int start = safe->larasKeyboard.getSelectedSlotIndex();
        int found = -1, matches = 0;
        for (int step = 1; step <= n; ++step)   // mulai dari pad setelah yang terpilih, lalu berputar
        {
            const int i = (start + step + n) % n;
            const auto& s = bank->slots[static_cast<size_t>(i)];
            if (s.label.containsIgnoreCase(query.trim()) || s.keyId.containsIgnoreCase(query.trim()))
            {
                ++matches;
                if (found < 0)
                    found = i;
            }
        }
        if (found < 0)
        {
            safe->showToast("Tidak ada pad \"" + query.trim() + "\"");
            return;
        }
        safe->larasKeyboard.setSelectedSlotIndex(found);
        safe->refreshVariationPanel(found);
        safe->showToast("Pad \"" + bank->slots[static_cast<size_t>(found)].label + "\" dipilih (" + juce::String(matches) + " cocok)");
    });
}

void VLTSadalarasAudioProcessorEditor::exportAlatPackage()
{
    const auto alat = audioProcessor.getLainnyaAlat();
    fileChooser = std::make_unique<juce::FileChooser>("Simpan paket alat",
                                                      juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                                                          .getChildFile(alat + ".vltalat"),
                                                      "*.vltalat");
    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                 | juce::FileBrowserComponent::warnAboutOverwriting,
                             [safe](const juce::FileChooser& fc)
    {
        if (safe == nullptr || fc.getResult() == juce::File())
            return;
        auto target = fc.getResult();
        if (!target.hasFileExtension("vltalat"))
            target = target.withFileExtension("vltalat");
        const auto note = safe->audioProcessor.exportAlatPackage(target);
        const bool failed = note.isNotEmpty() && !note.containsIgnoreCase("tidak ditemukan dan tidak ikut");
        if (failed)
            safe->afterPadChange(note);
        else
            safe->showToast(note.isEmpty() ? "Paket disimpan: " + target.getFileName() : note);
    });
}

void VLTSadalarasAudioProcessorEditor::importAlatPackage()
{
    fileChooser = std::make_unique<juce::FileChooser>("Pilih paket alat (.vltalat)", juce::File(), "*.vltalat;*.zip");
    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                             [safe](const juce::FileChooser& fc)
    {
        if (safe != nullptr && fc.getResult().existsAsFile())
            safe->afterPadChange(safe->audioProcessor.importAlatPackage(fc.getResult()), "Paket alat diimpor");
    });
}

void VLTSadalarasAudioProcessorEditor::chooseInstrumentImage()
{
    fileChooser = std::make_unique<juce::FileChooser>("Pilih foto (.png atau .jpg)", juce::File(), "*.png;*.jpg;*.jpeg");
    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                             [safe](const juce::FileChooser& fc)
    {
        if (safe == nullptr || !fc.getResult().existsAsFile())
            return;
        const auto err = safe->audioProcessor.setInstrumentImage(fc.getResult());
        safe->afterPadChange(err, "Foto diganti");
    });
}

void VLTSadalarasAudioProcessorEditor::showHelp()
{
    const juce::String mod = cmdKeyLabel();
    juce::AlertWindow::showMessageBoxAsync(
        juce::MessageBoxIconType::InfoIcon, "Ringkasan Panduan dan Pintasan VLT Sadalaras",
        juce::String(juce::CharPointer_UTF8(
            "MEMAINKAN ALAT\n"
            "- Klik pad, tekan huruf A S D F dan seterusnya di papan ketik, atau mainkan perangkat MIDI.\n"
            "- Tombol Tampilan berganti PAD, TUTS, PIANO 88, lalu kembali ke PAD. PIANO 88 menampilkan seluruh piano A0 sampai C8.\n"
            "- Warna tuts: kuning untuk oktaf variasi, putih untuk oktaf artikulasi, abu-abu untuk tuts tanpa rekaman.\n"
            "- Angka pada tuts menunjukkan nada dan frekuensinya mengikuti acuan A4 yang dipilih (baku 440 Hz).\n"
            "- Aktifkan Susun Pad lalu seret pad atau tuts untuk mengubah urutan. Shift + Panah kiri/kanan juga bisa.\n"
            "- Klik kanan pad untuk memilih Klasik atau One-Shot, mengatur Awal Sampel, dan mengatur BPM asli rekaman.\n"
            "- Slider AWAL SAMPEL (0-1000 ms) dan pilihan cara putar untuk semua pad ada di tab SUARA & NADA.\n\n"
            "MENAMBAH DAN MENGELOLA REKAMAN\n"
            "- Seret berkas .wav, .aif, .aiff, atau .flac ke pad untuk menambah variasi bunyi.\n"
            "- Seret ke area kosong atau klik tombol + Pad untuk membuat pad baru.\n"
            "- Klik kanan pad untuk menambah rekaman, mengubah nama, atau menghapus pad.\n"
            "- Klik kanan tombol variasi (V1, V2, dan seterusnya) untuk memutar, mengganti, mengekspor, atau menghapus variasi.\n\n"
            "PEMUTAR DEMO\n"
            "- Tombol v di samping DEMO membuka Demo Cepat: putar rekaman acak, acak berulang, sumber acak, atau memilih sendiri.\n"
            "- Menu yang sama juga memuat rekaman Sesi DEMO, folder Recordings, pad aktif, Pratinjau Semua Pad, dan pola MIDI dengan tempo.\n"
            "- Rekaman baru dari Sesi Excel, tombol + Pad, atau Rekam .WAV langsung tersedia tanpa perlu menutup aplikasi.\n\n"
            "SESI EXCEL DAN EKSPOR ARSIP\n"
            "- Tombol Sesi Excel memuat impor/ekspor .xlsx atau .csv, pratinjau audio per baris, dan perapian ejaan baku.\n"
            "- Menu Rekaman... > Ekspor Arsip Rekaman atau Paket Alat (.vltalat) untuk membagikan alat beserta seluruh rekamannya.\n\n"
            "PINTASAN PAPAN KETIK\n"
            "- ")) + mod + "+F: cari pad berdasarkan nama.\n"
        + "- " + mod + "+Z: urungkan perubahan pad atau alat terakhir (hingga 30 langkah).\n"
        + "- Esc: tutup jendela panduan.",
        "OK", this);
}

std::vector<TutorialOverlay::Step> VLTSadalarasAudioProcessorEditor::buildQuickStartSteps()
{
    std::vector<TutorialOverlay::Step> steps;

    steps.push_back({
        "Kenali Tampilan",
        "Area besar berisi pad alat musik. Setiap pad adalah satu bunyi.",
        "Pad yang menyala berarti sedang dibunyikan. Abaikan dulu bagian lain; kita mulai dari yang paling dasar.",
        [this]() { return larasKeyboard.getBounds(); },
        false,
        juce::String("MULAI CEPAT"),
        {},
        -1,
        nullptr,
        "Klik salah satu pad untuk mendengar bunyinya.",
        [this]() { return audioProcessor.getTriggerCount() > 0; }
    });

    steps.push_back({
        "Membunyikan Pad",
        "Klik pad dengan tetikus, tekan huruf A sampai Z, atau mainkan controller MIDI.",
        "Bunyi berhenti saat tombol dilepas. Pada instrumen perkusi, bunyi biasanya diputar penuh.",
        [this]() { return larasKeyboard.getBounds(); },
        false,
        juce::String("MULAI CEPAT")
    });

    steps.push_back({
        "Mengatur Awal Bunyi dan Cara Putar",
        "Tab SUARA & NADA berisi AWAL SAMPEL dan pilihan cara putar: Otomatis, Klasik, atau One-Shot.",
        "Awal Sampel melewati bagian awal rekaman. One-Shot membuat bunyi terdengar sampai habis; Klasik berhenti saat tuts dilepas.",
        [this]() { return sampleStartSlider.getBounds().getUnion(playbackModeBox.getBounds()); },
        false,
        juce::String("MULAI CEPAT"),
        {},
        -1,
        [this]() { setActiveRackTab(0); }
    });

    steps.push_back({
        "Mengganti Tampilan Pad",
        "Tombol 'Tampilan' berganti PAD, TUTS, lalu PIANO 88, dan kembali ke PAD.",
        "Keterangan warna pada tampilan tuts: kuning berarti oktaf variasi, putih berarti oktaf artikulasi, abu-abu berarti belum ada rekaman.",
        [this]() { return keyboardLayoutButton.getBounds(); },
        false,
        juce::String("MULAI CEPAT")
    });

    steps.push_back({
        "Menyusun Urutan Pad",
        "Klik 'Susun Pad', lalu seret pad atau tuts ke posisi baru. Pad lain ikut bergeser.",
        "Bila keliru, tekan Ctrl (Windows) atau Cmd (macOS) lalu Z untuk mengurungkan.",
        [this]() { return variationPanel.getBounds().getUnion(larasKeyboard.getBounds()); },
        false,
        juce::String("MULAI CEPAT")
    });

    steps.push_back({
        "Bantuan Selalu Tersedia",
        "Tombol Panduan di pojok kanan atas membuka panduan ini lagi, tur lengkap, dan daftar pintasan papan ketik.",
        "Arahkan kursor ke tombol mana pun untuk membaca penjelasan singkat. Semua setelan tersimpan otomatis.",
        [this]() { return guideButton.getBounds(); },
        false,
        juce::String("MULAI CEPAT")
    });

    return steps;
}

void VLTSadalarasAudioProcessorEditor::startHelpCentre()
{
    std::vector<TutorialOverlay::Step> steps;
    using Choice = TutorialOverlay::Step::Choice;

    steps.push_back({
        "Apa yang ingin Anda lakukan?",
        "Pilih satu topik. Bantuan akan menjelaskan langkah singkatnya dan menyorot bagian yang terkait.",
        {},
        [this]() { return keyboardLayoutButton.getBounds().getUnion(larasKeyboard.getBounds()); },
        false,
        "PUSAT BANTUAN",
        {}, -1, nullptr, {}, {},
        { { "Memasukkan audio ke piano", 1 },
          { "Memilih atau menggeser oktaf", 2 },
          { "Mendengar bunyi", 3 },
          { "Beralih antara Piano dan Pad", 4 },
          { "Mengganti atau menghapus audio", 5 } },
        false, 0 });

    steps.push_back({
        "Memasukkan audio ke piano",
        "Pada tampilan Piano, seret berkas .wav, .aif, .aiff, atau .flac ke tuts yang dituju. Tuts kosong akan dibuatkan nada baru; tuts yang sudah terisi menambah variasi bunyi.",
        "Tuts yang sudah dipilih ditandai. Audio tidak diubah nadanya secara otomatis.",
        [this]() { return larasKeyboard.getBounds(); },
        false, "PUSAT BANTUAN" });

    steps.push_back({
        "Memilih atau menggeser oktaf",
        "Klik − Oktaf atau + Oktaf untuk menggeser rentang piano satu oktaf. Rentang berhenti di batas A0–C8, tidak berputar.",
        "Menggeser tampilan tidak mengubah posisi rekaman yang sudah tersimpan.",
        [this]() { return keyboardLayoutButton.getBounds(); },
        false, "PUSAT BANTUAN" });

    steps.push_back({
        "Mendengar bunyi",
        "Klik tuts yang sudah berisi rekaman. Gunakan tombol variasi untuk memilih bunyi lain dari tuts yang sama.",
        "Tuts kosong tidak berbunyi sampai audio ditambahkan.",
        [this]() { return larasKeyboard.getBounds(); },
        false, "PUSAT BANTUAN" });

    steps.push_back({
        "Beralih antara Piano dan Pad",
        "Klik tombol Tampilan untuk berganti Piano 88 dan Pad. Pilihan ini berlaku untuk semua instrumen dan tersimpan saat aplikasi dibuka lagi.",
        "Pad berguna untuk melihat semua bunyi sekaligus; Piano berguna untuk menempatkan bunyi pada nada tertentu.",
        [this]() { return keyboardLayoutButton.getBounds(); },
        false, "PUSAT BANTUAN" });

    steps.push_back({
        "Mengganti atau menghapus audio",
        "Pilih tuts atau pad, lalu klik kanan tombol variasi untuk mengganti, mengekspor, atau menghapus audio. Klik kanan pad untuk mengatur seluruh bunyinya.",
        "Periksa nama nada dan variasi sebelum menghapus.",
        [this]() { return variationPanel.getBounds(); },
        false, "PUSAT BANTUAN" });

    tutorialOverlay.setBounds(getLocalBounds());
    tutorialOverlay.start(std::move(steps), 0, true);
    audioProcessor.setAppSetting("tutorialVersion", "5");
}

void VLTSadalarasAudioProcessorEditor::showGuideMenu()
{
    juce::PopupMenu menu;
    menu.addItem(5, "Tanya tentang aplikasi (Pusat Bantuan)");
    menu.addItem(6, "Memasukkan audio ke piano");
    menu.addSeparator();
    menu.addItem(1, "Sambutan Awal dan Tur Panduan Lengkap");
    menu.addItem(2, "Mulai Tur Panduan Lengkap");
    menu.addItem(4, "Tur Fitur Baru (TUTS, PIANO 88, Awal Sampel, Susun Pad)");
    menu.addSeparator();
    menu.addItem(3, "Ringkasan Pintasan Papan Ketik...");

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&guideButton), [safe](int choice)
    {
        if (safe == nullptr || choice == 0)
            return;
        if (choice == 1)      safe->startTutorial(true);
        else if (choice == 2) safe->startTutorial(false);
        else if (choice == 3) safe->showHelp();
        else if (choice == 4) safe->startTutorial(false, static_cast<int>(safe->buildQuickStartSteps().size()) + 1);
        else if (choice == 5) safe->startHelpCentre();
        else if (choice == 6) { safe->startHelpCentre(); }
    });
}

void VLTSadalarasAudioProcessorEditor::startTutorial(bool includeWelcome, int startIndex)
{
    const juce::String mod = cmdKeyLabel();
    std::vector<TutorialOverlay::Step> steps;

    auto quickSteps = buildQuickStartSteps();
    const int quickCount = static_cast<int>(quickSteps.size());

    if (includeWelcome)
    {
        steps.push_back({
            "Selamat Datang di VLT Sadalaras",
            "Perangkat instrumen virtual dan pengarsipan musik tradisi berbasis rekaman asli laras Slendro dan Pelog (tanpa konversi 12-TET). "
            "Dirancang khusus untuk tim rekaman, tim pengarsipan, dan pemanfaatan musik tradisi secara profesional di Windows serta macOS.",
            "Klik 'Mulai Tur Panduan' untuk mengenal setiap tombol langkah demi langkah, atau 'Panduan Langkah Cepat' bila Anda ingin langsung bisa memakai aplikasi ini.",
            nullptr,
            true,
            juce::String("MULAI"),
            juce::String("Panduan Langkah Cepat"),
            1,
            nullptr,
            {},
            {}
        });

        // Tombol kedua pada kartu sambutan melompat ke panduan lengkap.
        steps.back().altJumpIndex = 1 + quickCount;
    }

    for (auto& step : quickSteps)
        steps.push_back(std::move(step));

    steps.push_back({
        "1. Pilih Instrumen dan Alat Tambahan",
        "Pilih instrumen utama (Kendang, Slompret, Gong, Kenong/Kethuk, Angklung, Bonang, Ketipung, Senggak) atau tab 'Lainnya' untuk alat musik tambahan buatan tim Anda.",
        "Setiap instrumen langsung memuat foto, daftar pad, dan variasi rekamannya seketika saat diklik.",
        [this]()
        {
            return instrumentButtons.front().getBounds().getUnion(instrumentButtons.back().getBounds());
        },
        false
    });

    steps.push_back({
        "2. Laras Slendro, Pelog, dan Preset",
        "Gunakan tombol SLENDRO (5 nada per oktaf) atau PELOG (7 nada per oktaf) untuk instrumen melodis. Daftar Preset dan tombol Simpan memungkinkan Anda menyimpan serta memuat setelan suara dan urutan pad.",
        "Memuat preset bawaan tidak akan menghapus urutan pad khusus yang sudah Anda susun.",
        [this]()
        {
            return presetBox.getBounds().getUnion(pelogButton.getBounds());
        },
        false
    });

    steps.push_back({
        "3. Panggung Visual, Progres Demo, dan Meter Level",
        "Area ini menampilkan foto alat, jumlah berkas audio yang termuat, status pemutaran Demo beserta bilah waktunya, bentuk gelombang suara, dan meter level kiri-kanan.",
        "Foto alat bisa diganti kapan saja lewat menu Rekaman... > Ganti Foto Instrumen.",
        [this]()
        {
            return instrumentDisplay.getBounds();
        },
        false
    });

    steps.push_back({
        "4. Papan Pad dan Cara Memainkan",
        "Klik pad dengan tetikus, tekan tombol huruf A sampai Z pada papan ketik komputer, atau hubungkan controller MIDI. Pad akan ikut menyala otomatis saat Demo atau MIDI diputar.",
        "Seret berkas .wav, .aif, .aiff, atau .flac langsung ke pad untuk menambah variasi, atau ke area kosong untuk langsung membuat pad baru.",
        [this]()
        {
            return larasKeyboard.getBounds();
        },
        false
    });

    steps.push_back({
        "5. Ruang Variasi Bunyi dan Tombol + Pad",
        "Klik tombol V1, V2, dan seterusnya untuk menguji variasi rekaman pad terpilih. Klik kanan tombol variasi untuk mengganti berkas audio, mengekspor, atau menghapus variasi tersebut.",
        "Gunakan tombol + Pad untuk langsung menambah pad baru dari berkas audio tanpa perlu menutup atau membuka ulang aplikasi.",
        [this]()
        {
            return variationPanel.getBounds();
        },
        false
    });

    steps.push_back({
        "6. Pemutar Demo (Rekaman Audio dan MIDI)",
        "Klik tombol panah (v) di sebelah DEMO untuk memilih rekaman dari baris DEMO di Sesi Excel, folder Recordings, pad instrumen aktif, Pratinjau Semua Pad, atau pola Demo MIDI beserta tempo BPM.",
        "Rekaman baru yang Anda tambahkan atau rekam dengan Rekam .WAV langsung muncul di daftar Demo dan dapat diekspor kembali.",
        [this]()
        {
            return demoButton.getBounds().getUnion(demoMenuButton.getBounds());
        },
        false
    });

    steps.push_back({
        "7. Rak Suara, Efek Ruang, dan Rekam .WAV",
        "Tab SUARA & NADA mengatur variasi bunyi, pitet, nada, ombak, warna nada, dan amplop ADSR. Tab EFEK & RUANG menyediakan penyetara 3 pita, kehangatan analog, reverb, Muat .MID, dan Rekam .WAV 24-bit.",
        "Arahkan kursor ke setiap kenop atau tombol untuk membaca penjelasannya. Klik ganda kenop untuk kembali ke nilai baku.",
        [this]()
        {
            return tabSoundButton.getBounds().getUnion(stereoMeter.getBounds());
        },
        false
    });

    steps.push_back({
        "8. Sesi Excel, Perapian Bahasa, dan Ekspor Arsip",
        "Buka 'Sesi Excel' untuk mengimpor/ekspor tabel .xlsx/.csv, memutar pratinjau audio tiap baris, dan merapikan ejaan profesional. Menu 'Rekaman...' menyediakan ekspor arsip (.vltalat), pencarian pad, dan batal perubahan.",
        "Pintasan cepat: " + mod + "+F untuk cari pad, " + mod + "+Z untuk urungkan, dan arahkan kursor pada tombol mana pun untuk melihat petunjuk.",
        [this]()
        {
            return sessionButton.getBounds().getUnion(guideButton.getBounds());
        },
        false
    });

    steps.push_back({
        "9. Tampilan PAD, TUTS, dan PIANO 88",
        "Tombol 'Tampilan' berganti PAD, TUTS, PIANO 88, lalu kembali ke PAD. TUTS menampilkan satu tuts per pad. PIANO 88 menampilkan piano penuh A0 sampai C8 dengan tuts terang untuk nada yang ada rekamannya dan abu-abu untuk yang kosong.",
        "Warna tuts: kuning untuk oktaf variasi, putih untuk oktaf artikulasi. Klik atau seret tuts untuk bunyi, tahan tombol A-Z, dan pakai Panah atas/bawah untuk menggeser oktaf papan ketik. Klik kanan tuts untuk mengatur cara putar dan Awal Sampel pad tersebut.",
        [this]()
        {
            return keyboardLayoutButton.getBounds();
        },
        false
    });

    steps.push_back({
        "10. Awal Sampel dan Cara Putar",
        "Slider AWAL SAMPEL (0-1000 ms) melewati bagian awal rekaman untuk semua pad. Pilihan cara putar: Otomatis, Klasik (berhenti saat tuts dilepas), dan One-Shot (bunyi sampai rekaman habis).",
        "Pad yang punya setelan sendiri ditandai di bawah slider, dan bisa dikembalikan lewat tombol Ikuti Global. Setelan per pad lewat klik kanan pad dan tersimpan otomatis.",
        [this]()
        {
            return sampleStartSlider.getBounds().getUnion(playbackModeBox.getBounds());
        },
        false
    });
    steps.back().onShow = [this]() { setActiveRackTab(0); };

    steps.push_back({
        "11. Demo Cepat",
        "Tombol panah (v) di samping DEMO membuka menu Demo Cepat: Putar Rekaman Acak, Acak + Loop, Sumber Acak (Sesi DEMO / Recordings / Pad Aktif), dan Putar Rekaman Pilihan Sendiri.",
        "Rekaman acak tidak mengulang kandidat yang sama sampai semua kandidat terpakai.",
        [this]()
        {
            return demoMenuButton.getBounds();
        },
        false
    });

    steps.push_back({
        "12. Susun Urutan Pad",
        "Aktifkan tombol 'Susun Pad', lalu seret pad atau tuts ke posisi baru. Pad lain bergeser mengikuti dan nomor MIDI pad menyesuaikan posisinya. Cara ini sama pada tampilan PAD, TUTS, dan PIANO 88.",
        "Tekan " + mod + "+Z untuk mengurungkan perubahan urutan.",
        [this]()
        {
            return variationPanel.getBounds().getUnion(larasKeyboard.getBounds());
        },
        false
    });

    steps.push_back({
        "13. Sinkron Tempo dan Transport DAW",
        "Saat dipakai di DAW (VST3 atau AU), VLT Sadalaras mengikuti BPM dan posisi bar dari DAW. Pola Demo MIDI mengikuti tempo, terkunci ke ketukan bar, dan mulai-berhenti bersama tombol Play/Stop DAW.",
        "Label di baris keyboard menampilkan BPM dari DAW. Tanpa DAW (mode aplikasi mandiri), dipakai Tempo Internal yang bisa diatur di menu Demo.",
        [this]()
        {
            return tempoStatusLabel.getBounds();
        },
        false
    });

    steps.push_back({
        "14. Rekaman WAV Ikut Tempo DAW",
        "Rekaman bertanda tempo pada nama berkas (misalnya rebab_120bpm.wav) atau yang BPM-nya diatur lewat klik kanan pad akan mengikuti tempo DAW. Rekaman pukulan dipercepat apa adanya, rekaman melodi dijaga nadanya.",
        "Rekaman hasil REKAM otomatis diberi tanda BPM. Klik kanan pad > Tempo Asli Rekaman untuk mengatur manual atau mematikan sinkron.",
        [this]()
        {
            return larasKeyboard.getBounds();
        },
        false
    });

    tutorialOverlay.setBounds(getLocalBounds());
    tutorialOverlay.start(std::move(steps), startIndex, true);
}

void VLTSadalarasAudioProcessorEditor::showDemoMenu()
{
    const auto sources = audioProcessor.getAvailableDemoSources();
    const juce::String activeKey = audioProcessor.getActiveDemoSourceKey();

    juce::PopupMenu menu;
    std::vector<juce::File> fileById;
    int nextId = 100;

    auto addGroup = [&](const juce::String& groupName, const juce::String& heading)
    {
        bool any = false;
        for (const auto& s : sources)
            if (s.group == groupName) { any = true; break; }
        if (!any)
            return;

        menu.addSectionHeader(heading);
        for (const auto& s : sources)
        {
            if (s.group != groupName)
                continue;
            const int id = nextId++;
            fileById.push_back(s.file);
            const bool ticked = !s.missing && ("audio:" + s.file.getFullPathName().toLowerCase() == activeKey);
            const juce::String title = s.missing ? (s.label + " (berkas tidak ditemukan)") : s.label;
            menu.addItem(id, title, !s.missing, ticked);
        }
    };

    // Demo Cepat: undian acak atau rekaman pilihan sendiri
    menu.addSectionHeader("Demo Cepat");
    menu.addItem(40, "Putar Rekaman Acak");
    menu.addItem(41, "Acak + Loop", true, audioProcessor.isDemoLooping());
    juce::PopupMenu randomSourceSub;
    randomSourceSub.addItem(42, "Sesi DEMO", true, audioProcessor.isDemoRandomGroupEnabled(0));
    randomSourceSub.addItem(43, "Rekaman Tersimpan (Recordings)", true, audioProcessor.isDemoRandomGroupEnabled(1));
    randomSourceSub.addItem(44, "Pad Instrumen Aktif", true, audioProcessor.isDemoRandomGroupEnabled(2));
    menu.addSubMenu("Sumber Acak", randomSourceSub);
    menu.addItem(45, "Putar Rekaman Pilihan Sendiri...");
    menu.addSeparator();

    addGroup("Sesi DEMO", "Rekaman Demo (Sesi Excel)");
    addGroup("Rekaman Tersimpan", "Rekaman Tersimpan (Recordings)");

    // Sub-menu untuk rekaman pada pad instrumen aktif
    juce::PopupMenu padSub;
    bool hasPadAudio = false;
    for (const auto& s : sources)
    {
        if (s.group != "Pad Instrumen Aktif")
            continue;
        hasPadAudio = true;
        const int id = nextId++;
        fileById.push_back(s.file);
        const bool ticked = ("audio:" + s.file.getFullPathName().toLowerCase() == activeKey);
        padSub.addItem(id, s.label, true, ticked);
    }
    if (hasPadAudio)
        menu.addSubMenu("Rekaman Pad Instrumen Aktif", padSub);

    menu.addSeparator();
    menu.addSectionHeader("Demo Instrumen dan MIDI");
    menu.addItem(1, "Pratinjau Semua Pad Terisi", true, activeKey == "pad_preview");
    menu.addItem(2, "Pola Demo MIDI Bawaan", true, activeKey == "adaptive_midi");

    juce::PopupMenu tempoSub;
    const int curBpm = juce::roundToInt(audioProcessor.getDemoTempoBpm());
    const bool hostTempoAvailable = audioProcessor.isHostTempoAvailable();
    const bool tempoFollowingHost = hostTempoAvailable && audioProcessor.isTempoFollowingHost();
    if (hostTempoAvailable)
    {
        tempoSub.addItem(19, "Ikut Tempo & Transport DAW (Phase-lock)", true, tempoFollowingHost);
        tempoSub.addSeparator();
    }
    static constexpr int bpms[] = { 70, 90, 110, 130, 150 };
    for (int i = 0; i < 5; ++i)
        tempoSub.addItem(20 + i, "Tempo Internal " + juce::String(bpms[i]) + " BPM", true,
                         !tempoFollowingHost && std::abs(curBpm - bpms[i]) <= 5);
    menu.addSubMenu(hostTempoAvailable
                        ? ("Tempo DAW: " + juce::String(audioProcessor.getHostTempoBpm(), 1) + " BPM")
                        : ("Tempo Internal (" + juce::String(curBpm) + " BPM)"),
                    tempoSub);

    menu.addItem(3, "Muat Berkas MIDI Eksternal (.mid)...", true, activeKey == "ext_midi");
    menu.addSeparator();
    menu.addItem(4, "Ulangi Pemutaran Demo (Loop)", true, audioProcessor.isDemoLooping());
    menu.addItem(5, "Pilih dan Tambahkan Berkas Audio Demo...");
    const juce::File selAudio = audioProcessor.getSelectedDemoAudioFile();
    menu.addItem(6, "Simpan / Ekspor Rekaman Demo Terpilih...", selAudio.existsAsFile());
    menu.addItem(7, "Simpan Pola Demo MIDI + Tempo Map (.mid)...");

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&demoMenuButton),
                       [safe, fileById = std::move(fileById), selAudio](int choice)
    {
        if (safe == nullptr)
            return;
        safe->showFeatureTipOnce("demoCepat",
                                 "Demo Cepat",
                                 "Menu Demo kini punya bagian 'Demo Cepat':\n"
                                 "- Putar Rekaman Acak: memilih rekaman acak tanpa mengulang sampai semua kandidat terpakai.\n"
                                 "- Acak + Loop: mengulang rekaman terpilih terus-menerus.\n"
                                 "- Sumber Acak: pilih dari Sesi DEMO, Rekaman Tersimpan (Recordings), atau Pad Instrumen Aktif.\n"
                                 "- Putar Rekaman Pilihan Sendiri: pilih berkas audio mana pun dari komputer.");
        if (choice == 0)
            return;

        if (choice >= 100 && choice - 100 < static_cast<int>(fileById.size()))
        {
            const auto f = fileById[static_cast<size_t>(choice - 100)];
            const auto err = safe->audioProcessor.selectDemoAudioFile(f, true);
            safe->showToast(err.isEmpty() ? ("Memutar rekaman Demo: " + f.getFileName()) : err);
            return;
        }

        if (choice == 19)
        {
            const bool nowFollow = !safe->audioProcessor.isTempoFollowingHost();
            safe->audioProcessor.setFollowHostTransport(nowFollow);
            safe->showToast(nowFollow ? "Demo mengikuti tempo dan transport DAW (phase-lock ke bar)."
                                      : "Sinkron DAW dilepas: Demo memakai tempo internal.");
            return;
        }

        if (choice >= 20 && choice < 25)
        {
            static constexpr double bpmsVal[] = { 70.0, 90.0, 110.0, 130.0, 150.0 };
            const double bpm = bpmsVal[choice - 20];
            const bool wasFollowing = safe->audioProcessor.isTempoFollowingHost();
            if (wasFollowing)
                safe->audioProcessor.setFollowHostTransport(false);
            safe->audioProcessor.setDemoTempoBpm(bpm);
            safe->showToast(juce::String("Tempo internal diatur ke ") + juce::String(static_cast<int>(bpm)) + " BPM"
                            + (wasFollowing ? " (sinkron DAW dilepas)." : "."));
            return;
        }

        switch (choice)
        {
            case 40:
            case 41:
            {
                if (choice == 41)
                    safe->audioProcessor.setDemoLooping(true);
                const auto err = safe->audioProcessor.playRandomDemoRecording(true);
                safe->showToast(err.isEmpty()
                                    ? ((choice == 41 ? "Acak + Loop: memutar " : "Rekaman acak: ")
                                       + safe->audioProcessor.getActiveDemoLabel())
                                    : err);
                break;
            }
            case 42:
            case 43:
            case 44:
            {
                const int groupIdx = choice - 42;
                const bool next = !safe->audioProcessor.isDemoRandomGroupEnabled(groupIdx);
                safe->audioProcessor.setDemoRandomGroupEnabled(groupIdx, next);
                static const char* names[3] = { "Sesi DEMO", "Recordings", "Pad Instrumen Aktif" };
                safe->showToast(juce::String("Sumber Demo Acak ") + names[groupIdx] + (next ? " diaktifkan." : " dinonaktifkan."));
                break;
            }
            case 45:
                safe->chooseAudioFiles("Pilih rekaman Anda sendiri untuk diputar di Demo",
                                       [safe](const juce::Array<juce::File>& files)
                {
                    if (safe == nullptr || files.isEmpty())
                        return;
                    for (const auto& f : files)
                        safe->audioProcessor.addDemoRecordingToSession(f);
                    const auto err = safe->audioProcessor.selectDemoAudioFile(files.getFirst(), true);
                    if (safe->sessionWindow != nullptr)
                        safe->sessionWindow->refreshFromSession();
                    safe->showToast(err.isEmpty()
                                        ? ("Memutar rekaman pilihan Anda: " + files.getFirst().getFileName())
                                        : err);
                });
                break;
            case 1:
                safe->audioProcessor.selectDemoPadPreview(true);
                safe->showToast("Memutar Pratinjau Semua Pad Terisi pada instrumen aktif.");
                break;
            case 2:
                safe->audioProcessor.selectDemoAdaptiveMidi(true);
                safe->showToast("Memutar Pola Demo MIDI Bawaan (" + juce::String(juce::roundToInt(safe->audioProcessor.getDemoTempoBpm())) + " BPM).");
                break;
            case 3:
                safe->loadMidiDemoFile();
                break;
            case 4:
            {
                const bool nextLoop = !safe->audioProcessor.isDemoLooping();
                safe->audioProcessor.setDemoLooping(nextLoop);
                safe->showToast(nextLoop ? "Mode Ulangi Demo (Loop) diaktifkan."
                                         : "Mode Ulangi Demo (Loop) dinonaktifkan.");
                break;
            }
            case 5:
                safe->chooseAudioFiles("Pilih berkas audio untuk ditambahkan dan diputar di Demo",
                                       [safe](const juce::Array<juce::File>& files)
                {
                    if (safe == nullptr || files.isEmpty())
                        return;
                    for (const auto& f : files)
                        safe->audioProcessor.addDemoRecordingToSession(f);
                    const auto err = safe->audioProcessor.selectDemoAudioFile(files.getFirst(), true);
                    if (safe->sessionWindow != nullptr)
                        safe->sessionWindow->refreshFromSession();
                    safe->showToast(err.isEmpty()
                                        ? ("Rekaman ditambahkan ke Demo dan langsung diputar: " + files.getFirst().getFileName())
                                        : err);
                });
                break;
            case 6:
                safe->exportRecordingWithChooser(selAudio, "Simpan / Ekspor Rekaman Demo");
                break;
            case 7:
            {
                const int bpm = juce::jlimit(20, 300, juce::roundToInt(safe->audioProcessor.getEffectiveTempoBpm()));
                safe->fileChooser = std::make_unique<juce::FileChooser>(
                    "Simpan Pola Demo MIDI dengan Tempo Map (.mid)",
                    juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                        .getChildFile("Sadalaras_Demo_" + juce::String(bpm) + "bpm.mid"),
                    "*.mid");
                juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> editor = safe;
                safe->fileChooser->launchAsync(juce::FileBrowserComponent::saveMode
                                                   | juce::FileBrowserComponent::canSelectFiles
                                                   | juce::FileBrowserComponent::warnAboutOverwriting,
                                               [editor](const juce::FileChooser& fc)
                {
                    if (editor == nullptr || fc.getResult() == juce::File())
                        return;
                    auto target = fc.getResult();
                    if (!target.hasFileExtension("mid"))
                        target = target.withFileExtension("mid");
                    const auto err = editor->audioProcessor.saveDemoMidiWithTempoMap(target);
                    if (err.isNotEmpty())
                        editor->showToast(err);
                    else
                        editor->showToast("Pola MIDI + tempo map disimpan: " + target.getFileName());
                });
                break;
            }
            default: break;
        }
    });
}

void VLTSadalarasAudioProcessorEditor::showVariationMenu(int midiNote, int variationIndex)
{
    auto bank = audioProcessor.getActiveBankSnapshot();
    if (bank == nullptr)
        return;
    const auto it = bank->midiToSlotIndex.find(midiNote);
    if (it == bank->midiToSlotIndex.end())
        return;
    const int slotIndex = static_cast<int>(it->second);
    const auto& slot = bank->slots[static_cast<size_t>(slotIndex)];
    if (variationIndex < 0 || variationIndex >= static_cast<int>(slot.variations.size()))
        return;

    const auto var = slot.variations[static_cast<size_t>(variationIndex)];
    const juce::File srcFile = (var != nullptr) ? var->sourceFile : juce::File();

    juce::PopupMenu menu;
    menu.addSectionHeader("Variasi V" + juce::String(variationIndex + 1) + ": " + (var != nullptr ? var->fileName : juce::String()));
    menu.addItem(1, "Putar Variasi Ini");
    menu.addItem(2, "Ganti Berkas Audio Variasi Ini...");
    menu.addItem(3, "Ekspor Berkas Audio Variasi Ini...", srcFile.existsAsFile());
    menu.addItem(4, "Hapus Variasi Ini dari Sesi...", var != nullptr && var->sessionRowIndex >= 0);
    menu.addSeparator();
    menu.addItem(5, "Tampilkan Berkas di Folder", srcFile.existsAsFile());

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options(), [safe, midiNote, slotIndex, variationIndex, srcFile](int choice)
    {
        if (safe == nullptr || choice == 0)
            return;
        switch (choice)
        {
            case 1:
                safe->audioProcessor.selectAndPreviewVariation(midiNote, variationIndex);
                safe->showToast("Memutar variasi V" + juce::String(variationIndex + 1) + ".");
                break;
            case 2:
                safe->chooseAudioFiles("Pilih berkas audio pengganti untuk V" + juce::String(variationIndex + 1),
                                       [safe, slotIndex, variationIndex](const juce::Array<juce::File>& files)
                {
                    if (safe != nullptr && !files.isEmpty())
                        safe->afterPadChange(safe->audioProcessor.replaceVariationInSlot(slotIndex, variationIndex, files.getFirst()),
                                             "Variasi V" + juce::String(variationIndex + 1) + " diganti seketika.");
                });
                break;
            case 3:
                safe->exportRecordingWithChooser(srcFile, "Ekspor Berkas Audio Variasi");
                break;
            case 4:
                juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                                 .withIconType(juce::MessageBoxIconType::QuestionIcon)
                                                 .withTitle("Hapus Variasi dari Sesi")
                                                 .withMessage("Hapus tautan variasi V" + juce::String(variationIndex + 1)
                                                              + " dari sesi? Berkas audio asli tidak dihapus dan dapat diurungkan dengan "
                                                              + cmdKeyLabel() + "+Z.")
                                                 .withButton("Hapus").withButton("Batal")
                                                 .withAssociatedComponent(safe.getComponent()),
                                             [safe, slotIndex, variationIndex](int r)
                {
                    if (safe != nullptr && r == 1)
                        safe->afterPadChange(safe->audioProcessor.removeVariationFromSlot(slotIndex, variationIndex),
                                             "Variasi dihapus dari sesi. Tekan " + cmdKeyLabel() + "+Z untuk mengurungkan.");
                });
                break;
            case 5:
                if (srcFile.existsAsFile())
                    srcFile.revealToUser();
                break;
            default: break;
        }
    });
}

void VLTSadalarasAudioProcessorEditor::exportRecordingWithChooser(const juce::File& sourceFile, const juce::String& dialogTitle)
{
    if (!sourceFile.existsAsFile())
    {
        showToast("Berkas rekaman tidak ditemukan untuk diekspor.");
        return;
    }

    const juce::String ext = sourceFile.getFileExtension();
    const juce::String pattern = ext.isNotEmpty() ? ("*" + ext) : SampleBankLoader::getAudioWildcard();
    fileChooser = std::make_unique<juce::FileChooser>(
        dialogTitle,
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(sourceFile.getFileName()),
        pattern);

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                 | juce::FileBrowserComponent::warnAboutOverwriting,
                             [safe, sourceFile, ext](const juce::FileChooser& fc)
    {
        if (safe == nullptr || fc.getResult() == juce::File())
            return;
        auto target = fc.getResult();
        if (ext.isNotEmpty() && !target.hasFileExtension(ext))
            target = target.withFileExtension(ext);
        const auto err = safe->audioProcessor.exportRecordingFile(sourceFile, target);
        if (err.isNotEmpty())
            safe->afterPadChange(err);
        else
            safe->showToast("Rekaman berhasil diekspor: " + target.getFileName());
    });
}

void VLTSadalarasAudioProcessorEditor::exportActiveInstrumentArchive()
{
    auto bank = audioProcessor.getActiveBankSnapshot();
    const juce::String baseName = (bank != nullptr && bank->instrument == InstrumentId::Lainnya && audioProcessor.getLainnyaAlat().isNotEmpty())
                                      ? audioProcessor.getLainnyaAlat()
                                      : (bank != nullptr ? juce::String(InstrumentModel::getInfo(bank->instrument).displayName) : juce::String("Sadalaras"));
    fileChooser = std::make_unique<juce::FileChooser>(
        "Ekspor Arsip Rekaman Instrumen (.vltalat)",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(baseName + ".vltalat"),
        "*.vltalat");

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                 | juce::FileBrowserComponent::warnAboutOverwriting,
                             [safe](const juce::FileChooser& fc)
    {
        if (safe == nullptr || fc.getResult() == juce::File())
            return;
        auto target = fc.getResult();
        if (!target.hasFileExtension("vltalat"))
            target = target.withFileExtension("vltalat");
        const auto note = safe->audioProcessor.exportActiveInstrumentArchive(target);
        const bool failed = note.isNotEmpty() && !note.containsIgnoreCase("tidak ditemukan dan tidak ikut");
        if (failed)
            safe->afterPadChange(note);
        else
            safe->showToast(note.isEmpty() ? ("Arsip rekaman disimpan: " + target.getFileName()) : note);
    });
}

void VLTSadalarasAudioProcessorEditor::chooseAudioFiles(const juce::String& title,
                                                         std::function<void(const juce::Array<juce::File>&)> done)
{
    fileChooser = std::make_unique<juce::FileChooser>(title, audioProcessor.getLibraryRoot().getChildFile("Samples"),
                                                      "*.wav;*.aif;*.aiff;*.flac");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                 | juce::FileBrowserComponent::canSelectMultipleItems,
                             [done = std::move(done)](const juce::FileChooser& fc)
    {
        const auto results = fc.getResults();
        if (!results.isEmpty())
            done(results);
    });
}

void VLTSadalarasAudioProcessorEditor::askOneText(const juce::String& title, const juce::String& message,
                                                   const juce::String& initial,
                                                   std::function<void(const juce::String&)> done)
{
    auto* aw = new juce::AlertWindow(title, message, juce::MessageBoxIconType::NoIcon, this);
    aw->addTextEditor("teks", initial, "");
    aw->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
    aw->addButton("Batal", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    aw->enterModalState(true, juce::ModalCallbackFunction::create([aw, done = std::move(done)](int result)
    {
        if (result == 1)
            done(aw->getTextEditorContents("teks"));
    }), true);
}

void VLTSadalarasAudioProcessorEditor::promptAddAlat()
{
    auto* aw = new juce::AlertWindow("Tambah Alat Musik",
                                     "Alat baru akan muncul di tab \"Lainnya\". Setiap nama pad menjadi satu pad kosong "
                                     "yang dapat langsung diisi dengan menyeret berkas audio (.wav, .aif, .flac).",
                                     juce::MessageBoxIconType::NoIcon, this);
    aw->addTextEditor("nama", "", "Nama alat (misalnya Suling, Rebab)");
    aw->addComboBox("jenis", { "Pad bebas (isi nama pad di bawah)", "Alat bernada Slendro (pad 1 2 3 5 6)",
                               "Alat bernada Pelog (pad 1 2 3 4 5 6 7)" }, "Jenis alat");
    aw->addTextEditor("pad", "Pad 1", "Nama pad, pisahkan dengan koma");
    aw->addButton("Buat dan pilih foto...", 1, juce::KeyPress(juce::KeyPress::returnKey));
    aw->addButton("Buat tanpa foto", 2);
    aw->addButton("Batal", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    aw->enterModalState(true, juce::ModalCallbackFunction::create([safe, aw](int result)
    {
        if (safe == nullptr || result == 0)
            return;
        const auto nama = aw->getTextEditorContents("nama");
        juce::StringArray pads;
        const int jenis = aw->getComboBoxComponent("jenis")->getSelectedItemIndex();
        if (jenis == 1)
            pads = { "1", "2", "3", "5", "6" };
        else if (jenis == 2)
            pads = { "1", "2", "3", "4", "5", "6", "7" };
        else
            pads.addTokens(aw->getTextEditorContents("pad"), ",", "");

        if (result == 2)
        {
            safe->afterPadChange(safe->audioProcessor.addAlat(nama, pads, {}), "Alat \"" + nama.trim() + "\" ditambahkan");
            return;
        }
        safe->fileChooser = std::make_unique<juce::FileChooser>("Pilih foto alat (.png atau .jpg)", juce::File(), "*.png;*.jpg;*.jpeg");
        safe->fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                       [safe, nama, pads](const juce::FileChooser& fc)
        {
            if (safe != nullptr)
                safe->afterPadChange(safe->audioProcessor.addAlat(nama, pads, fc.getResult()), "Alat \"" + nama.trim() + "\" ditambahkan");
        });
    }), true);
}

void VLTSadalarasAudioProcessorEditor::handleFilesDropped(int slotIndex, const juce::Array<juce::File>& files)
{
    afterPadChange(slotIndex >= 0 ? audioProcessor.addRecordingsToSlot(slotIndex, files)
                                  : audioProcessor.addRecordingsAsNewPads(files),
                   juce::String(files.size()) + (slotIndex >= 0 ? " rekaman ditambahkan ke pad" : " pad baru dibuat"));
}

void VLTSadalarasAudioProcessorEditor::showRecordingMenu()
{
    const auto alat = audioProcessor.getLainnyaAlat();
    auto bank = audioProcessor.getActiveBankSnapshot();
    const bool inLainnya = bank != nullptr && bank->instrument == InstrumentId::Lainnya;
    const juce::String mod = cmdKeyLabel();
    const juce::File lastRec = audioProcessor.getLastRecordedWavFile();

    juce::PopupMenu menu;
    menu.addItem(1, "Tambah Alat Musik...");
    menu.addItem(2, "Tambah Rekaman ke Pad Terpilih...", bank != nullptr && !bank->slots.empty());
    menu.addItem(3, "Buat Pad Baru dari Berkas Audio...");
    menu.addItem(13, "Cari Pad... (" + mod + "+F)", bank != nullptr && !bank->slots.empty());
    menu.addSeparator();
    menu.addItem(14, "Impor Paket Alat (.vltalat)...");
    menu.addItem(15, "Ekspor Arsip Rekaman Instrumen Ini (.vltalat)...", bank != nullptr && bank->totalAudioFiles > 0);
    menu.addItem(16, "Ekspor Rekaman Terakhir (.wav)...", lastRec.existsAsFile());
    if (inLainnya && alat.isNotEmpty())
    {
        menu.addSeparator();
        menu.addItem(4, "Ubah Nama Alat \"" + alat + "\"...");
        menu.addItem(5, "Hapus Alat \"" + alat + "\"...");
    }
    menu.addSeparator();
    menu.addItem(9, "Urungkan Perubahan Pad (" + mod + "+Z)", audioProcessor.canUndoPadEdit());
    menu.addItem(10, "Ganti Foto Instrumen Ini...", !inLainnya || alat.isNotEmpty());
    menu.addItem(11, "Kembalikan Foto Bawaan", audioProcessor.hasUserInstrumentImage());
    menu.addSeparator();
    menu.addItem(6, "Buka Folder Samples");
    menu.addItem(17, "Buka Folder Rekaman Hasil (Recordings)");
    menu.addItem(7, "Buka Folder Sesi");
    menu.addItem(8, "Ganti Folder Pustaka...");
    menu.addSeparator();
    menu.addItem(12, "Bantuan dan Pintasan...");

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&folderButton), [safe, alat, lastRec](int choice)
    {
        if (safe == nullptr || choice == 0)
            return;
        auto& proc = safe->audioProcessor;
        switch (choice)
        {
            case 1: safe->promptAddAlat(); break;
            case 2:
                safe->chooseAudioFiles("Pilih rekaman untuk pad terpilih", [safe](const juce::Array<juce::File>& files)
                {
                    if (safe != nullptr)
                        safe->handleFilesDropped(safe->larasKeyboard.getSelectedSlotIndex(), files);
                });
                break;
            case 3:
                safe->chooseAudioFiles("Pilih rekaman (setiap berkas menjadi satu pad)", [safe](const juce::Array<juce::File>& files)
                {
                    if (safe != nullptr)
                        safe->handleFilesDropped(-1, files);
                });
                break;
            case 4:
                safe->askOneText("Ubah Nama Alat", "Nama baru untuk \"" + alat + "\":", alat, [safe](const juce::String& n)
                {
                    if (safe != nullptr)
                        safe->afterPadChange(safe->audioProcessor.renameAlat(n), "Nama alat berhasil diubah.");
                });
                break;
            case 5:
                juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                                 .withIconType(juce::MessageBoxIconType::QuestionIcon)
                                                 .withTitle("Hapus Alat")
                                                 .withMessage("Hapus alat \"" + alat + "\" beserta semua pad dan rekamannya dari sesi? "
                                                              "Berkas audio aslinya tidak dihapus.")
                                                 .withButton("Hapus").withButton("Batal")
                                                 .withAssociatedComponent(safe.getComponent()),
                                             [safe](int r)
                {
                    if (safe != nullptr && r == 1)
                        safe->afterPadChange(safe->audioProcessor.deleteAlat(), "Alat dihapus. Tekan " + cmdKeyLabel() + "+Z untuk mengurungkan.");
                });
                break;
            case 6:
            {
                auto dir = proc.getLibraryRoot().getChildFile("Samples");
                (dir.isDirectory() ? dir : proc.getLibraryRoot()).revealToUser();
                break;
            }
            case 7:
            {
                auto dir = VLTSadalarasAudioProcessor::getUserSessionsDirectory();
                dir.createDirectory();
                dir.revealToUser();
                break;
            }
            case 8: safe->chooseLibraryFolder(); break;
            case 9: safe->doUndoPadEdit(); break;
            case 10: safe->chooseInstrumentImage(); break;
            case 11:
                proc.clearInstrumentImage();
                safe->afterPadChange({}, "Foto bawaan dikembalikan.");
                break;
            case 12: safe->showHelp(); break;
            case 13: safe->findPad(); break;
            case 14: safe->importAlatPackage(); break;
            case 15: safe->exportActiveInstrumentArchive(); break;
            case 16: safe->exportRecordingWithChooser(lastRec, "Ekspor Rekaman Terakhir (.wav)"); break;
            case 17:
            {
                auto dir = VLTSadalarasAudioProcessor::getUserRecordingsDirectory();
                dir.createDirectory();
                dir.revealToUser();
                break;
            }
            default: break;
        }
    });
}

void VLTSadalarasAudioProcessorEditor::showPadMenu(int slotIndex)
{
    auto bank = audioProcessor.getActiveBankSnapshot();
    const bool onPad = bank != nullptr && slotIndex >= 0 && slotIndex < static_cast<int>(bank->slots.size());
    const bool fixedNote = onPad && InstrumentModel::getInfo(bank->instrument).usesLarasScale
                           && bank->slots[static_cast<size_t>(slotIndex)].octave > 0;

    juce::PopupMenu menu;
    PadPlaybackMeta meta;
    if (onPad)
    {
        const auto& slot = bank->slots[static_cast<size_t>(slotIndex)];
        meta = audioProcessor.getPadPlaybackMetaForSlot(slotIndex);

        menu.addItem(1, "Tambah Rekaman ke Pad Ini...");
        menu.addItem(2, "Ubah Nama Pad...", !fixedNote);
        menu.addItem(3, fixedNote ? "Kosongkan Pad (Hapus Rekaman Sesi)..." : "Hapus Pad...");
        menu.addSeparator();
        menu.addSectionHeader("Cara Putar Pad Ini: " + juce::String(juce::roundToInt(slot.startMs)) + " ms | "
                              + (slot.playbackMode == PlaybackMode::OneShot ? "One-Shot" : "Klasik"));
        menu.addItem(10, "Klasik: berhenti saat tuts dilepas", true, slot.playbackMode == PlaybackMode::Klasik);
        menu.addItem(11, "One-Shot: bunyi sampai rekaman habis", true, slot.playbackMode == PlaybackMode::OneShot);
        menu.addItem(12, "Atur Awal Sampel Pad Ini...");
        menu.addItem(13, "Ikuti Semua Setelan Global",
                     meta.startMs >= 0.0f || meta.mode >= 0 || meta.sourceBpm >= 0.0f || meta.stretchMode >= 0);
        menu.addSeparator();

        // Sinkron tempo rekaman (P1): BPM asli + cara mengulur.
        juce::String tempoInfo;
        if (meta.sourceBpm < 0.0f)
            tempoInfo = slot.sourceBpm > 0.0
                            ? ("Otomatis " + juce::String(juce::roundToInt(slot.sourceBpm)) + " BPM")
                            : "Tanpa tag BPM";
        else if (meta.sourceBpm == 0.0f)
            tempoInfo = "Tidak ikut tempo";
        else
            tempoInfo = "Manual " + juce::String(juce::roundToInt(meta.sourceBpm)) + " BPM";
        menu.addSectionHeader("Tempo & Ulur: " + tempoInfo + " | "
                              + (slot.stretchMode == TempoStretchMode::JagaNada ? "Jaga Nada" : "Varispeed"));

        juce::PopupMenu bpmSub;
        bpmSub.addItem(20, "Otomatis dari tag nama berkas (mis. _120bpm)", true, meta.sourceBpm < 0.0f);
        bpmSub.addItem(21, "Jangan ikut tempo (kecepatan asli)", true, meta.sourceBpm == 0.0f);
        bpmSub.addSeparator();
        bpmSub.addItem(22, "Atur BPM asli secara manual...", true, meta.sourceBpm > 0.0f);
        menu.addSubMenu("Tempo Asli Rekaman (BPM)", bpmSub);

        juce::PopupMenu stretchSub;
        stretchSub.addItem(30, "Otomatis: perkusi ikut cepat, melodi nada tetap", true, meta.stretchMode < 0);
        stretchSub.addItem(31, "Varispeed: kecepatan berubah, nada ikut bergeser", true, meta.stretchMode == 0);
        stretchSub.addItem(32, "Jaga Nada: durasi ikut tempo, nada tetap", true, meta.stretchMode == 1);
        menu.addSubMenu("Cara Mengikuti Tempo", stretchSub);
        menu.addSeparator();
    }
    menu.addItem(4, "Buat Pad Baru dari Berkas Audio...");

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options(), [safe, bank, slotIndex, fixedNote, meta](int choice)
    {
        if (safe == nullptr)
            return;
        safe->showFeatureTipOnce("padMenu",
                                 "Menu Klik Kanan Pad",
                                 "Klik kanan pad untuk mengurus pad ini:\n"
                                 "- Menambah rekaman, mengubah nama, atau menghapus pad.\n"
                                 "- Memilih cara putar Klasik atau One-Shot khusus pad ini.\n"
                                 "- Mengatur Awal Sampel pad ini (0-1000 ms).\n"
                                 "- Mengatur BPM asli rekaman dan cara mengikuti tempo DAW.\n"
                                 "- Kembali memakai seluruh setelan global.");
        if (choice == 0)
            return;
        switch (choice)
        {
            case 10:
            case 11:
            {
                const int modeOverride = (choice == 11) ? 1 : 0;
                safe->afterPadChange(safe->audioProcessor.setPadPlaybackForSlot(slotIndex, meta.startMs, modeOverride,
                                                                                meta.sourceBpm, meta.stretchMode),
                                     modeOverride == 1 ? "Pad ini memakai mode One-Shot (putar penuh sampai sampel habis)."
                                                       : "Pad ini memakai mode Klasik (mengikuti pelepasan tuts).");
                break;
            }
            case 12:
            {
                const auto& slotRef = bank->slots[static_cast<size_t>(slotIndex)];
                const bool padHasOwnStart = meta.startMs >= 0.0f;
                const juce::String initialText = padHasOwnStart
                                                     ? juce::String(juce::roundToInt(slotRef.startMs))
                                                     : juce::String();
                safe->askOneText("Awal Sampel Pad Ini",
                                 "Mulai audio dari berapa milidetik (0-1000)? Kosongkan lalu tekan OK untuk memakai nilai global. Sekarang: "
                                     + (padHasOwnStart ? (juce::String(juce::roundToInt(slotRef.startMs)) + " ms (khusus pad ini)")
                                                       : juce::String("mengikuti nilai global")),
                                 initialText,
                                 [safe, slotIndex, meta](const juce::String& n)
                {
                    if (safe == nullptr)
                        return;
                    const juce::String t = n.trim();
                    const float ms = t.isEmpty() ? -1.0f : static_cast<float>(juce::jlimit(0, 1000, t.getIntValue()));
                    safe->afterPadChange(safe->audioProcessor.setPadPlaybackForSlot(slotIndex, ms, meta.mode,
                                                                                    meta.sourceBpm, meta.stretchMode),
                                         ms < 0.0f ? "Pad ini kembali mengikuti Awal Sampel global."
                                                   : ("Awal Sampel pad ini diatur ke " + juce::String(static_cast<int>(ms)) + " ms."));
                });
                break;
            }
            case 13:
                safe->afterPadChange(safe->audioProcessor.setPadPlaybackForSlot(slotIndex, -1.0f, -1, -1.0f, -1),
                                     "Seluruh setelan pad ini kembali mengikuti nilai global.");
                break;
            case 20:
                safe->afterPadChange(safe->audioProcessor.setPadPlaybackForSlot(slotIndex, meta.startMs, meta.mode,
                                                                                -1.0f, meta.stretchMode),
                                     "Tempo asli pad dibaca otomatis dari tag nama berkas (mis. _120bpm.wav).");
                break;
            case 21:
                safe->afterPadChange(safe->audioProcessor.setPadPlaybackForSlot(slotIndex, meta.startMs, meta.mode,
                                                                                0.0f, meta.stretchMode),
                                     "Pad ini tidak mengikuti tempo (selalu kecepatan asli).");
                break;
            case 22:
            {
                const auto& slot = bank->slots[static_cast<size_t>(slotIndex)];
                const juce::String initial = juce::String(juce::roundToInt(slot.sourceBpm > 0.0
                                                                               ? slot.sourceBpm
                                                                               : safe->audioProcessor.getEffectiveTempoBpm()));
                safe->askOneText("Tempo Asli Rekaman (BPM)",
                                 "Berapa BPM asli rekaman pada pad ini (20-300)? Rekaman akan mengikuti tempo DAW berdasarkan angka ini. Sekarang: "
                                     + (slot.sourceBpm > 0.0 ? (juce::String(juce::roundToInt(slot.sourceBpm)) + " BPM")
                                                             : juce::String("belum ada")) + ".",
                                 initial,
                                 [safe, slotIndex, meta](const juce::String& n)
                {
                    if (safe == nullptr)
                        return;
                    const double bpm = juce::jlimit(20.0, 300.0, n.trim().getDoubleValue());
                    safe->afterPadChange(safe->audioProcessor.setPadPlaybackForSlot(slotIndex, meta.startMs, meta.mode,
                                                                                    static_cast<float>(bpm), meta.stretchMode),
                                         "Tempo asli pad diatur ke " + juce::String(juce::roundToInt(bpm))
                                             + " BPM; pad mengikuti tempo DAW.");
                });
                break;
            }
            case 30:
                safe->afterPadChange(safe->audioProcessor.setPadPlaybackForSlot(slotIndex, meta.startMs, meta.mode,
                                                                                meta.sourceBpm, -1),
                                     "Cara mengikuti tempo kembali otomatis: perkusi lebih cepat, melodi tetap nadanya.");
                break;
            case 31:
                safe->afterPadChange(safe->audioProcessor.setPadPlaybackForSlot(slotIndex, meta.startMs, meta.mode,
                                                                                meta.sourceBpm, 0),
                                     "Pad memakai Varispeed: kecepatan mengikuti tempo dan nada ikut bergeser.");
                break;
            case 32:
                safe->afterPadChange(safe->audioProcessor.setPadPlaybackForSlot(slotIndex, meta.startMs, meta.mode,
                                                                                meta.sourceBpm, 1),
                                     "Pad memakai Jaga Nada: durasi mengikuti tempo dan nada tetap.");
                break;
            case 1:
                safe->chooseAudioFiles("Pilih rekaman untuk pad ini", [safe, slotIndex](const juce::Array<juce::File>& files)
                {
                    if (safe != nullptr)
                        safe->handleFilesDropped(slotIndex, files);
                });
                break;
            case 2:
            {
                auto label = bank->slots[static_cast<size_t>(slotIndex)].label;
                if (bank->instrument == InstrumentId::Lainnya && label.contains(" - "))
                    label = label.fromFirstOccurrenceOf(" - ", false, false);
                safe->askOneText("Ubah nama pad", "Nama baru untuk pad ini:", label, [safe, slotIndex](const juce::String& n)
                {
                    if (safe != nullptr)
                        safe->afterPadChange(safe->audioProcessor.renameSlot(slotIndex, n), "Nama pad diubah");
                });
                break;
            }
            case 3:
                juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                                 .withIconType(juce::MessageBoxIconType::QuestionIcon)
                                                 .withTitle(fixedNote ? "Kosongkan Pad" : "Hapus Pad")
                                                 .withMessage(juce::String(fixedNote ? "Hapus rekaman sesi pada pad " : "Hapus pad ")
                                                              + "\"" + bank->slots[static_cast<size_t>(slotIndex)].label
                                                              + "\" dari sesi? Berkas audio aslinya tidak dihapus.")
                                                 .withButton("Hapus").withButton("Batal")
                                                 .withAssociatedComponent(safe.getComponent()),
                                             [safe, slotIndex](int r)
                {
                    if (safe != nullptr && r == 1)
                        safe->afterPadChange(safe->audioProcessor.deleteSlot(slotIndex),
                                             "Pad dihapus. Tekan " + cmdKeyLabel() + "+Z untuk mengurungkan.");
                });
                break;
            case 4:
                safe->chooseAudioFiles("Pilih rekaman (setiap berkas menjadi satu pad)", [safe](const juce::Array<juce::File>& files)
                {
                    if (safe != nullptr)
                        safe->handleFilesDropped(-1, files);
                });
                break;
            default: break;
        }
    });
}

void VLTSadalarasAudioProcessorEditor::refreshVariationPanel(int slotIndex)
{
    auto bank = audioProcessor.getActiveBankSnapshot();
    if (bank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(bank->slots.size()))
    {
        variationPanel.setSlot(nullptr, false, -1);
        return;
    }

    const auto& slot = bank->slots[static_cast<size_t>(slotIndex)];
    const bool usesLaras = InstrumentModel::getInfo(bank->instrument).usesLarasScale;
    const int activeVar = (audioProcessor.getLastTriggeredMidiNote() == slot.midiNote)
                              ? audioProcessor.getLastTriggeredVariationIndex()
                              : audioProcessor.getManualVariationForNote(slot.midiNote);
    variationPanel.setSlot(&slot, usesLaras, activeVar);
}

void VLTSadalarasAudioProcessorEditor::refreshPresetList()
{
    presetBox.clear(juce::dontSendNotification);
    presetFiles = audioProcessor.getAvailablePresets();
    for (int i = 0; i < presetFiles.size(); ++i)
    {
        const juce::String display = presetFiles[i].getFileNameWithoutExtension().replaceCharacter('_', ' ');
        presetBox.addItem(display, i + 1);
    }
}

void VLTSadalarasAudioProcessorEditor::chooseLibraryFolder()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Pilih Folder Utama Pustaka (berisi folder Samples, Assets, dan Presets)",
        audioProcessor.getLibraryRoot());

    auto chooserFlags = juce::FileBrowserComponent::openMode
                      | juce::FileBrowserComponent::canSelectDirectories;

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    fileChooser->launchAsync(chooserFlags, [safe](const juce::FileChooser& fc)
    {
        if (safe == nullptr)
            return;
        const auto selected = fc.getResult();
        if (selected.isDirectory())
        {
            safe->audioProcessor.setLibraryRoot(selected);
            safe->refreshPresetList();
            safe->refreshInstrumentView();
            safe->showToast("Folder pustaka diperbarui seketika: " + selected.getFileName());
        }
    });
}

void VLTSadalarasAudioProcessorEditor::saveCurrentPreset()
{
    const auto presetsDir = audioProcessor.getPresetsDirectory();
    presetsDir.createDirectory();

    fileChooser = std::make_unique<juce::FileChooser>(
        "Simpan Preset VLT Sadalaras (.xml)",
        presetsDir.getChildFile("Preset_Baru.xml"),
        "*.xml");

    auto chooserFlags = juce::FileBrowserComponent::saveMode
                      | juce::FileBrowserComponent::canSelectFiles
                      | juce::FileBrowserComponent::warnAboutOverwriting;

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    fileChooser->launchAsync(chooserFlags, [safe](const juce::FileChooser& fc)
    {
        if (safe == nullptr)
            return;
        auto target = fc.getResult();
        if (target != juce::File())
        {
            if (!target.hasFileExtension(".xml"))
                target = target.withFileExtension(".xml");

            if (safe->audioProcessor.savePresetToFile(target))
            {
                safe->refreshPresetList();
                safe->showToast("Preset berhasil disimpan: " + target.getFileName());
            }
            else
            {
                safe->showToast("Gagal menyimpan preset ke " + target.getFileName());
            }
        }
    });
}

void VLTSadalarasAudioProcessorEditor::openSessionEditor()
{
    if (sessionWindow == nullptr)
    {
        sessionWindow = std::make_unique<SessionEditorWindow>(
            audioProcessor.getSamplingSession(),
            audioProcessor.getLibraryRoot(),
            [this]()
            {
                audioProcessor.saveSessionAutosave();
                audioProcessor.reloadActiveBank();
                refreshInstrumentView();
            },
            [this](const juce::File& audioFile)
            {
                return audioProcessor.toggleSessionPreviewAudio(audioFile);
            },
            [this]()
            {
                audioProcessor.stopSessionPreviewAudio();
            },
            [this]()
            {
                return audioProcessor.isSessionPreviewPlaying();
            },
            [this]()
            {
                return audioProcessor.getSessionPreviewFile();
            });
    }
    sessionWindow->setVisible(true);
    sessionWindow->toFront(true);
}

void VLTSadalarasAudioProcessorEditor::toggleWavRecording()
{
    if (audioProcessor.isRecordingWav())
    {
        const juce::File saved = audioProcessor.stopRecordingWav();
        if (saved.existsAsFile())
        {
            audioProcessor.addDemoRecordingToSession(saved);
            if (sessionWindow != nullptr)
                sessionWindow->refreshFromSession();
            showToast("Rekaman disimpan (" + saved.getFileName() + ") dan langsung siap diputar di menu Demo.");
        }
        else
        {
            showToast("Perekaman audio dihentikan.");
        }
        return;
    }

    const juce::File recDir = VLTSadalarasAudioProcessor::getUserRecordingsDirectory();
    recDir.createDirectory();

    // Nama berkas memuat tag tempo (mis. _120bpm) supaya rekaman otomatis dikenali
    // dan dapat mengikuti tempo DAW saat dipakai ulang pada pad.
    const int recBpm = juce::jlimit(20, 300, juce::roundToInt(audioProcessor.getEffectiveTempoBpm()));
    fileChooser = std::make_unique<juce::FileChooser>(
        "Simpan Rekaman Langsung (.wav)",
        recDir.getChildFile("Sadalaras_Rec_" + juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S")
                            + "_" + juce::String(recBpm) + "bpm.wav"),
        "*.wav");

    auto chooserFlags = juce::FileBrowserComponent::saveMode
                      | juce::FileBrowserComponent::canSelectFiles
                      | juce::FileBrowserComponent::warnAboutOverwriting;

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    fileChooser->launchAsync(chooserFlags, [safe](const juce::FileChooser& fc)
    {
        if (safe == nullptr)
            return;
        auto target = fc.getResult();
        if (target != juce::File())
        {
            if (!target.hasFileExtension(".wav"))
                target = target.withFileExtension(".wav");
            if (safe->audioProcessor.startRecordingWav(target))
                safe->showToast("Sedang merekam ke " + target.getFileName() + " (klik HENTI REKAM jika selesai).");
            else
                safe->showToast("Gagal memulai perekaman ke " + target.getFileName());
        }
    });
}

void VLTSadalarasAudioProcessorEditor::loadMidiDemoFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Pilih Berkas MIDI (.mid) untuk Demo VLT Sadalaras",
        audioProcessor.getLibraryRoot(),
        "*.mid;*.midi");

    auto chooserFlags = juce::FileBrowserComponent::openMode
                      | juce::FileBrowserComponent::canSelectFiles;

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    fileChooser->launchAsync(chooserFlags, [safe](const juce::FileChooser& fc)
    {
        if (safe == nullptr)
            return;
        const auto file = fc.getResult();
        if (file.existsAsFile())
        {
            if (safe->audioProcessor.loadExternalMidiDemo(file))
                safe->showToast("Memutar berkas MIDI Demo: " + file.getFileName());
            else
                safe->showToast("Berkas MIDI tidak valid atau tidak berisi notasi nada.");
        }
    });
}

void VLTSadalarasAudioProcessorEditor::configureRotarySlider(juce::Slider& slider,
                                                             juce::Label& label,
                                                             const juce::String& text,
                                                             const juce::String& suffix,
                                                             double defaultValue,
                                                             const juce::String& tooltipText,
                                                             const juce::String& paramId)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 16);
    slider.setTextValueSuffix(suffix);
    slider.setDoubleClickReturnValue(true, defaultValue);
    slider.setTooltip(tooltipText);
    addAndMakeVisible(slider);

    if (paramId.isNotEmpty())
    {
        sliderMidiBindings.push_back({ &slider, paramId, tooltipText });
        slider.addMouseListener(this, false);
    }

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    label.setTooltip(tooltipText);
    addAndMakeVisible(label);
}

void VLTSadalarasAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    if (!e.mods.isPopupMenu())
        return;
    auto* slider = dynamic_cast<juce::Slider*>(e.eventComponent);
    if (slider == nullptr)
        return;

    juce::String paramId;
    for (const auto& binding : sliderMidiBindings)
    {
        if (binding.slider == slider)
        {
            paramId = binding.paramId;
            break;
        }
    }
    if (paramId.isEmpty())
        return;

    const bool armedHere = audioProcessor.isMidiLearnArmed()
                           && audioProcessor.getMidiLearnTargetId() == paramId;
    const int boundCc = audioProcessor.getMidiLearnCc(paramId);

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    juce::PopupMenu menu;
    menu.addItem(1, armedHere
                        ? "MIDI Learn: menunggu CC... (pilih untuk membatalkan)"
                        : "MIDI Learn: ikat kenop ini ke CC berikutnya");
    if (boundCc >= 0)
        menu.addItem(2, "Hapus pemetaan MIDI (CC " + juce::String(boundCc) + ")");
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(slider), [safe, paramId](int choice)
    {
        if (safe == nullptr || choice == 0)
            return;
        if (choice == 1)
        {
            if (safe->audioProcessor.isMidiLearnArmed()
                && safe->audioProcessor.getMidiLearnTargetId() == paramId)
                safe->audioProcessor.cancelMidiLearn();
            else
                safe->audioProcessor.startMidiLearn(paramId);
        }
        else if (choice == 2)
            safe->audioProcessor.clearMidiLearn(paramId);
    });
}

void VLTSadalarasAudioProcessorEditor::refreshSliderMidiTooltips()
{
    for (const auto& binding : sliderMidiBindings)
    {
        if (binding.slider == nullptr)
            continue;
        const int cc = audioProcessor.getMidiLearnCc(binding.paramId);
        juce::String tip = binding.baseTooltip;
        if (cc >= 0)
            tip += " MIDI CC " + juce::String(cc) + " terikat (klik kanan untuk menghapus).";
        binding.slider->setTooltip(tip);
    }
}

void VLTSadalarasAudioProcessorEditor::paint(juce::Graphics& g)
{
    using namespace SadalarasPalette;
    juce::ColourGradient bgGrad(surface.darker(0.18f), 0.0f, 0.0f,
                                background, 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    auto area = getLocalBounds().reduced(16);

    // Flagship Header title + subtle brushed brass accent underline
    auto header = area.removeFromTop(36);
    g.setColour(accent);
    g.setFont(juce::FontOptions(18.5f, juce::Font::bold));
    g.drawText("VLT SADALARAS", header.removeFromLeft(156), juce::Justification::centredLeft);

    g.setColour(brassBorder.withAlpha(0.7f));
    g.drawHorizontalLine(header.getBottom() + 2, 16.0f, static_cast<float>(getWidth() - 16));

    area.removeFromTop(50);

    // Right studio rack card
    const int stageHeight = juce::jmax(304, static_cast<int>(area.getHeight() * 0.57f));
    auto mainStage = area.removeFromTop(stageHeight);
    const int leftStageW = juce::jmax(348, static_cast<int>(mainStage.getWidth() * 0.42f));
    mainStage.removeFromLeft(leftStageW + 12);
    mainStage.removeFromRight(36);

    g.setColour(surface);
    g.fillRoundedRectangle(mainStage.toFloat(), 8.0f);
    g.setColour(brassBorder);
    g.drawRoundedRectangle(mainStage.toFloat(), 8.0f, 1.1f);
}

void VLTSadalarasAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16);

    // Header controls
    auto header = area.removeFromTop(36);
    header.removeFromLeft(160);

    guideButton.setBounds(header.removeFromRight(66).reduced(0, 4));
    header.removeFromRight(4);
    folderButton.setBounds(header.removeFromRight(80).reduced(0, 4));
    header.removeFromRight(4);
    reloadButton.setBounds(header.removeFromRight(76).reduced(0, 4));
    header.removeFromRight(4);
    sessionButton.setBounds(header.removeFromRight(72).reduced(0, 4));
    header.removeFromRight(4);
    demoMenuButton.setBounds(header.removeFromRight(22).reduced(0, 4));
    header.removeFromRight(2);
    demoButton.setBounds(header.removeFromRight(52).reduced(0, 4));
    header.removeFromRight(6);
    pelogButton.setBounds(header.removeFromRight(56).reduced(0, 4));
    header.removeFromRight(4);
    slendroButton.setBounds(header.removeFromRight(64).reduced(0, 4));
    header.removeFromRight(6);

    savePresetButton.setBounds(header.removeFromRight(56).reduced(0, 4));
    header.removeFromRight(4);
    presetBox.setBounds(header.reduced(0, 4));

    area.removeFromTop(10);

    // Instrument selector bar (8 instruments)
    auto instBar = area.removeFromTop(30);
    const int gap = 6;
    const int btnW = (instBar.getWidth() - gap * (InstrumentModel::kInstrumentCount - 1))
                   / InstrumentModel::kInstrumentCount;
    for (int i = 0; i < InstrumentModel::kInstrumentCount; ++i)
    {
        instrumentButtons[static_cast<size_t>(i)].setBounds(instBar.removeFromLeft(btnW));
        instBar.removeFromLeft(gap);
    }

    area.removeFromTop(10);

    // Main stage: InstrumentDisplay (left) + Tabbed Studio Rack (center-right) + StereoMeter (far right)
    const int stageHeight = juce::jmax(304, static_cast<int>(area.getHeight() * 0.57f));
    auto mainStage = area.removeFromTop(stageHeight);
    const int leftStageW = juce::jmax(348, static_cast<int>(mainStage.getWidth() * 0.42f));

    const auto displayBounds = mainStage.removeFromLeft(leftStageW);
    instrumentDisplay.setBounds(displayBounds);
    alatBox.setBounds(displayBounds.getX() + 14, displayBounds.getY() + 46,
                      juce::jmin(220, displayBounds.getWidth() - 28), 24);
    mainStage.removeFromLeft(12);

    stereoMeter.setBounds(mainStage.removeFromRight(28));
    mainStage.removeFromRight(8);

    auto ctrl = mainStage.reduced(12, 8);

    // Rack Tab Header + Voice Counter
    auto tabRow = ctrl.removeFromTop(24);
    tabSoundButton.setBounds(tabRow.removeFromLeft(126));
    tabRow.removeFromLeft(6);
    tabFxButton.setBounds(tabRow.removeFromLeft(120));
    voiceBadgeLabel.setBounds(tabRow.removeFromRight(58));

    ctrl.removeFromTop(8);

    if (activeRackTab == 0)
    {
        // Tab 0: SUARA & NADA
        auto modeRow = ctrl.removeFromTop(26);
        const int modeW = (modeRow.getWidth() - 18) / 4;
        variationBox.setBounds(modeRow.removeFromLeft(modeW + 14));
        modeRow.removeFromLeft(6);
        velCurveBox.setBounds(modeRow.removeFromLeft(modeW + 4));
        modeRow.removeFromLeft(6);
        pitetButton.setBounds(modeRow.removeFromLeft(modeW - 14));
        modeRow.removeFromLeft(6);
        velLayerButton.setBounds(modeRow);

        ctrl.removeFromTop(4);

        auto playRow = ctrl.removeFromTop(24);
        sampleStartLabel.setBounds(playRow.removeFromLeft(84));
        sampleStartSlider.setBounds(playRow.removeFromLeft(juce::jmin(200, playRow.getWidth() / 2)));
        playRow.removeFromLeft(8);
        playbackModeBox.setBounds(playRow.removeFromLeft(juce::jmin(190, playRow.getWidth())));

        ctrl.removeFromTop(2);
        auto scopeRow = ctrl.removeFromTop(16);
        if (sampleStartFollowButton.isVisible())
            sampleStartFollowButton.setBounds(scopeRow.removeFromRight(84));
        sampleStartScopeLabel.setBounds(scopeRow);

        ctrl.removeFromTop(4);

        const int topRowH = juce::jmax(76, static_cast<int>(ctrl.getHeight() * 0.30f));
        auto topKnobRow = ctrl.removeFromTop(topRowH);
        const int topW = topKnobRow.getWidth() / 4;
        auto placeTop = [&](juce::Slider& s, juce::Label& l)
        {
            auto cell = topKnobRow.removeFromLeft(topW).reduced(4, 0);
            l.setBounds(cell.removeFromTop(14));
            s.setBounds(cell);
        };
        placeTop(pitchSlider, pitchLabel);
        placeTop(ombakSlider, ombakLabel);
        placeTop(toneSlider,  toneLabel);
        placeTop(gainSlider,  gainLabel);

        ctrl.removeFromTop(4);
        adsrCurve.setBounds(ctrl.removeFromTop(34));
        ctrl.removeFromTop(4);

        const int adsrW = ctrl.getWidth() / 4;
        auto placeAdsr = [&](juce::Slider& s, juce::Label& l)
        {
            auto cell = ctrl.removeFromLeft(adsrW).reduced(4, 0);
            l.setBounds(cell.removeFromTop(14));
            s.setBounds(cell);
        };
        placeAdsr(attackSlider,  attackLabel);
        placeAdsr(decaySlider,   decayLabel);
        placeAdsr(sustainSlider, sustainLabel);
        placeAdsr(releaseSlider, releaseLabel);
    }
    else
    {
        // Tab 1: EFEK & RUANG
        auto fxTopBar = ctrl.removeFromTop(26);
        recordWavButton.setBounds(fxTopBar.removeFromRight(86));
        fxTopBar.removeFromRight(6);
        loadMidiButton.setBounds(fxTopBar.removeFromRight(78));
        fxTopBar.removeFromRight(8);
        fxHintLabel.setBounds(fxTopBar);

        ctrl.removeFromTop(10);

        const int rowH = (ctrl.getHeight() - 10) / 2;
        auto eqRow = ctrl.removeFromTop(rowH);
        const int eqW = eqRow.getWidth() / 4;
        auto placeEq = [&](juce::Slider& s, juce::Label& l)
        {
            auto cell = eqRow.removeFromLeft(eqW).reduced(4, 0);
            l.setBounds(cell.removeFromTop(14));
            s.setBounds(cell);
        };
        placeEq(eqLowSlider,  eqLowLabel);
        placeEq(eqMidSlider,  eqMidLabel);
        placeEq(eqHighSlider, eqHighLabel);
        placeEq(warmthSlider, warmthLabel);

        ctrl.removeFromTop(10);

        auto spaceRow = ctrl;
        const int spW = spaceRow.getWidth() / 3;
        auto placeSp = [&](juce::Slider& s, juce::Label& l)
        {
            auto cell = spaceRow.removeFromLeft(spW).reduced(10, 0);
            l.setBounds(cell.removeFromTop(14));
            s.setBounds(cell);
        };
        placeSp(panSlider,        panLabel);
        placeSp(reverbRoomSlider, reverbRoomLabel);
        placeSp(reverbMixSlider,  reverbMixLabel);
    }

    area.removeFromTop(10);
    variationPanel.setBounds(area.removeFromTop(64));

    area.removeFromTop(4);
    auto kbBar = area.removeFromTop(20);
    keyboardLayoutButton.setBounds(kbBar.removeFromRight(128).reduced(0, 2));
    pianoRangeUpButton.setBounds(kbBar.removeFromRight(58).reduced(1, 2));
    pianoRangeLabel.setBounds(kbBar.removeFromRight(88).reduced(1, 2));
    pianoRangeDownButton.setBounds(kbBar.removeFromRight(58).reduced(1, 2));
    kbBar.removeFromRight(6);
    tempoStatusLabel.setBounds(kbBar.removeFromRight(130));
    kbBar.removeFromRight(6);
    tuningBox.setBounds(kbBar.removeFromRight(86).reduced(0, 2));
    kbBar.removeFromRight(6);
    keyboardHintLabel.setBounds(kbBar);
    area.removeFromTop(2);
    pitchWheel.setBounds(area.removeFromLeft(42));
    area.removeFromLeft(8);
    larasKeyboard.setBounds(area);

    tutorialOverlay.setBounds(getLocalBounds());
}
