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

    guideButton.setTooltip("Buka sambutan awal, tur panduan interaktif 8 langkah, atau ringkasan pintasan papan ketik.");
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
    };

    larasKeyboard.onFilesDropped = [this](int slot, const juce::Array<juce::File>& files) { handleFilesDropped(slot, files); };
    larasKeyboard.onSlotContextMenu = [this](int slot) { showPadMenu(slot); };

    larasKeyboard.onSlotMoved = [this](int from, int to)
    {
        audioProcessor.moveSlot(from, to);
        refreshInstrumentView();
        larasKeyboard.setSelectedSlotIndex(to);
        refreshVariationPanel(to);
        showToast("Urutan pad diperbarui dan disimpan otomatis.");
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
            audioProcessor.moveSlot(cur, cur - 1);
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
            audioProcessor.moveSlot(cur, cur + 1);
            refreshInstrumentView();
            larasKeyboard.setSelectedSlotIndex(cur + 1);
            refreshVariationPanel(cur + 1);
            showToast("Pad terpilih digeser satu posisi ke kanan.");
        }
    };

    variationPanel.onReorderModeToggled = [this](bool enabled)
    {
        larasKeyboard.setReorderMode(enabled);
        showToast(enabled ? "Mode Susun Pad aktif: seret pad langsung ke posisi baru."
                          : "Mode Susun Pad dinonaktifkan: klik pad kembali membunyikan nada.");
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
    tabSoundButton.setTooltip("Tab Suara & Pitch: atur mode variasi, dinamika, pitet, pitch, ombak, warna nada, gain, dan ADSR.");
    tabFxButton.setTooltip("Tab Efek & Ruang: atur EQ 3-Band, kehangatan analog, pan stereo, reverb ruang, muat .MID, dan rekam .WAV.");
    tabSoundButton.onClick = [this]()
    {
        setActiveRackTab(0);
        showToast("Tab Suara & Pitch: atur variasi bunyi, pitet, pitch, ombak, warna nada, dan amplop ADSR.");
    };
    tabFxButton.onClick    = [this]()
    {
        setActiveRackTab(1);
        showToast("Tab Efek & Ruang: atur EQ 3-Band, kehangatan analog, pan, reverb, muat .MID, dan rekam .WAV.");
    };
    addAndMakeVisible(tabSoundButton);
    addAndMakeVisible(tabFxButton);

    voiceBadgeLabel.setText("0/16", juce::dontSendNotification);
    voiceBadgeLabel.setJustificationType(juce::Justification::centredRight);
    voiceBadgeLabel.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    voiceBadgeLabel.setTooltip("Jumlah suara polifoni yang sedang berbunyi secara bersamaan (maksimal 16 suara).");
    addAndMakeVisible(voiceBadgeLabel);

    // Tab 0 Controls
    variationBox.addItem("Bergilir (Round-Robin)", 1);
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

    configureRotarySlider(pitchSlider,   pitchLabel,   "PITCH",   " ct", 0.0,
                          "Geser tala halus (+/-100 sen) tanpa merusak interval laras asli. Klik ganda untuk reset.");
    configureRotarySlider(ombakSlider,   ombakLabel,   "OMBAK",   " ct", 0.0,
                          "Efek ombak (detune stereo pengumbang-pengisep khas gamelan). Klik ganda untuk reset.");
    configureRotarySlider(toneSlider,    toneLabel,    "WARNA",   "",    0.0,
                          "Warna nada: putar ke kiri untuk karakter hangat/lembut, ke kanan untuk lebih terang. Klik ganda untuk reset.");
    configureRotarySlider(gainSlider,    gainLabel,    "GAIN",    "",    0.80,
                          "Volume utama keluaran audio (mengatur instrumen, Demo, dan pratinjau Sesi Excel). Klik ganda untuk reset.");
    configureRotarySlider(attackSlider,  attackLabel,  "ATTACK",  " s",  0.005,
                          "Waktu naik awal bunyi (Attack) dalam detik. Klik ganda untuk reset.");
    configureRotarySlider(decaySlider,   decayLabel,   "DECAY",   " s",  0.50,
                          "Waktu turun dari puncak menuju tingkat Sustain. Klik ganda untuk reset.");
    configureRotarySlider(sustainSlider, sustainLabel, "SUSTAIN", "",    1.0,
                          "Tingkat volume tahan selama tuts/pad ditekan. Klik ganda untuk reset.");
    configureRotarySlider(releaseSlider, releaseLabel, "RELEASE", " s",  0.80,
                          "Panjang gaung ekor suara setelah tuts/pad dilepas. Klik ganda untuk reset.");

    // Tab 1 Controls (3-Band EQ, Warmth, Pan, Reverb, Direct WAV Recorder)
    configureRotarySlider(eqLowSlider,      eqLowLabel,      "EQ LOW",  " dB", 0.0,
                          "Ekualiser frekuensi rendah (180 Hz) untuk bobot gong dan kendang. Klik ganda untuk reset.");
    configureRotarySlider(eqMidSlider,      eqMidLabel,      "EQ MID",  " dB", 0.0,
                          "Ekualiser frekuensi tengah (1100 Hz) untuk kejelasan karakter instrumen. Klik ganda untuk reset.");
    configureRotarySlider(eqHighSlider,     eqHighLabel,     "EQ HIGH", " dB", 0.0,
                          "Ekualiser frekuensi tinggi (5500 Hz) untuk kilau logam dan detail pukulan. Klik ganda untuk reset.");
    configureRotarySlider(warmthSlider,     warmthLabel,     "WARMTH",  "",    0.0,
                          "Saturasi preamp analog lembut untuk menambah kehangatan suara. Klik ganda untuk reset.");
    configureRotarySlider(panSlider,        panLabel,        "PAN",     "",    0.0,
                          "Posisi stereo Kiri (-1) hingga Kanan (+1). Klik ganda untuk kembali ke tengah.");
    configureRotarySlider(reverbRoomSlider, reverbRoomLabel, "RUANG",   "",    0.48,
                          "Ukuran ruang akustik (studio kering hingga pendopo luas). Klik ganda untuk reset.");
    configureRotarySlider(reverbMixSlider,  reverbMixLabel,  "REVERB",  "",    0.22,
                          "Kadar pantulan ruang yang dicampurkan ke suara instrumen. Klik ganda untuk reset.");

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

    fxHintLabel.setText("EQ 3-Band, Kehangatan Analog, Pan Stereo & Reverb Pendopo (klik ganda kenop = reset)",
                        juce::dontSendNotification);
    fxHintLabel.setFont(juce::FontOptions(10.0f));
    fxHintLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(fxHintLabel);

    auto& apvts = audioProcessor.getAPVTS();
    variationAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "variationMode", variationBox);
    velCurveAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "velCurve",      velCurveBox);
    pitetAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "pitetMode",       pitetButton);
    velLayerAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "velocityLayer",   velLayerButton);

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

    if (audioProcessor.shouldAutoShowTutorial())
    {
        juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
        juce::MessageManager::callAsync([safe]()
        {
            if (safe != nullptr)
                safe->startTutorial(true);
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
            "MEMAINKAN INSTRUMEN\n"
            "- Klik pad, tekan huruf A S D F ... di papan ketik, atau gunakan perangkat MIDI.\n"
            "- Tahan Shift lalu seret pad (atau Shift + panah kiri/kanan) untuk mengatur urutan pad.\n\n"
            "MENAMBAH DAN MENGELOLA REKAMAN\n"
            "- Seret berkas .wav, .aif, .aiff, atau .flac ke pad untuk menambah variasi.\n"
            "- Seret ke area kosong atau klik tombol + Pad untuk langsung membuat pad baru.\n"
            "- Klik kanan pad untuk tambah rekaman, ubah nama, atau hapus pad.\n"
            "- Klik kanan tombol variasi (V1, V2, ...) untuk putar, ganti, ekspor, atau hapus variasi.\n\n"
            "PEMUTAR DEMO\n"
            "- Klik tombol v di samping DEMO untuk memilih rekaman Sesi DEMO, folder Recordings, pad aktif, Pratinjau Semua Pad, atau pola MIDI + Tempo BPM.\n"
            "- Rekaman baru dari Sesi Excel, + Pad, atau Rekam .WAV langsung tersedia seketika tanpa perlu menutup aplikasi.\n\n"
            "SESI EXCEL DAN EKSPOR ARSIP\n"
            "- Tombol Sesi Excel: impor/ekspor .xlsx atau .csv, dengar pratinjau audio langsung, dan rapikan ejaan baku.\n"
            "- Menu Rekaman... > Ekspor Arsip Rekaman / Paket Alat (.vltalat) untuk membagikan alat beserta seluruh rekamannya.\n\n"
            "PINTASAN PAPAN KETIK\n"
            "- ")) + mod + "+F: cari pad berdasarkan nama.\n"
        + "- " + mod + "+Z: urungkan perubahan pad atau alat terakhir (hingga 30 langkah).\n"
        + "- Esc: tutup jendela panduan interaktif.",
        "OK", this);
}

void VLTSadalarasAudioProcessorEditor::showGuideMenu()
{
    juce::PopupMenu menu;
    menu.addItem(1, "Tampilkan Sambutan Awal dan Tur Panduan (8 Langkah)");
    menu.addItem(2, "Mulai Langsung Tur Panduan Interaktif");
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
    });
}

void VLTSadalarasAudioProcessorEditor::startTutorial(bool includeWelcome)
{
    const juce::String mod = cmdKeyLabel();
    std::vector<TutorialOverlay::Step> steps;

    if (includeWelcome)
    {
        steps.push_back({
            "Selamat Datang di VLT Sadalaras",
            "Perangkat instrumen virtual dan pengarsipan musik tradisi berbasis rekaman asli laras Slendro dan Pelog (tanpa konversi 12-TET). "
            "Dirancang khusus untuk tim rekaman, tim pengarsipan, dan pemanfaatan musik tradisi secara profesional di Windows serta macOS.",
            "Klik 'Mulai Tur Panduan' untuk mengenal setiap tombol secara interaktif, atau 'Langsung Gunakan' untuk langsung bekerja.",
            nullptr,
            true
        });
    }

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
        "3. Panggung Visual, Progres Demo, dan Meter Stereo",
        "Area ini menampilkan foto instrumen, jumlah berkas audio termuat, status pemutaran Demo lengkap dengan bilah waktu, gelombang suara, serta meter level L/R secara langsung.",
        "Anda dapat mengganti foto instrumen kapan saja lewat menu Rekaman... > Ganti Foto Instrumen.",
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
        "Gunakan tab SUARA & PITCH untuk mengatur mode variasi, pitet, pitch, ombak, warna nada, dan ADSR. Tab EFEK & RUANG menyediakan EQ 3-Band, kehangatan analog, reverb, Muat .MID, dan Rekam .WAV 24-bit.",
        "Arahkan kursor ke setiap kenop atau tombol untuk membaca penjelasan fungsinya; klik ganda kenop untuk kembali ke nilai baku.",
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

    tutorialOverlay.setBounds(getLocalBounds());
    tutorialOverlay.start(std::move(steps), 0, true);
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
    static constexpr int bpms[] = { 70, 90, 110, 130, 150 };
    for (int i = 0; i < 5; ++i)
        tempoSub.addItem(20 + i, juce::String(bpms[i]) + " BPM", true, std::abs(curBpm - bpms[i]) <= 5);
    menu.addSubMenu("Tempo Demo MIDI (" + juce::String(curBpm) + " BPM)", tempoSub);

    menu.addItem(3, "Muat Berkas MIDI Eksternal (.mid)...", true, activeKey == "ext_midi");
    menu.addSeparator();
    menu.addItem(4, "Ulangi Pemutaran Demo (Loop)", true, audioProcessor.isDemoLooping());
    menu.addItem(5, "Pilih dan Tambahkan Berkas Audio Demo...");
    const juce::File selAudio = audioProcessor.getSelectedDemoAudioFile();
    menu.addItem(6, "Simpan / Ekspor Rekaman Demo Terpilih...", selAudio.existsAsFile());

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&demoMenuButton),
                       [safe, fileById = std::move(fileById), selAudio](int choice)
    {
        if (safe == nullptr || choice == 0)
            return;

        if (choice >= 100 && choice - 100 < static_cast<int>(fileById.size()))
        {
            const auto f = fileById[static_cast<size_t>(choice - 100)];
            const auto err = safe->audioProcessor.selectDemoAudioFile(f, true);
            safe->showToast(err.isEmpty() ? ("Memutar rekaman Demo: " + f.getFileName()) : err);
            return;
        }

        if (choice >= 20 && choice < 25)
        {
            static constexpr double bpmsVal[] = { 70.0, 90.0, 110.0, 130.0, 150.0 };
            const double bpm = bpmsVal[choice - 20];
            safe->audioProcessor.setDemoTempoBpm(bpm);
            safe->showToast("Tempo Demo MIDI diatur ke " + juce::String(static_cast<int>(bpm)) + " BPM.");
            return;
        }

        switch (choice)
        {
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
    if (onPad)
    {
        menu.addItem(1, "Tambah Rekaman ke Pad Ini...");
        menu.addItem(2, "Ubah Nama Pad...", !fixedNote);
        menu.addItem(3, fixedNote ? "Kosongkan Pad (Hapus Rekaman Sesi)..." : "Hapus Pad...");
        menu.addSeparator();
    }
    menu.addItem(4, "Buat Pad Baru dari Berkas Audio...");

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options(), [safe, bank, slotIndex, fixedNote](int choice)
    {
        if (safe == nullptr || choice == 0)
            return;
        switch (choice)
        {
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

    fileChooser = std::make_unique<juce::FileChooser>(
        "Simpan Rekaman Langsung (.wav)",
        recDir.getChildFile("Sadalaras_Rec_" + juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S") + ".wav"),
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
                                                             const juce::String& tooltipText)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 16);
    slider.setTextValueSuffix(suffix);
    slider.setDoubleClickReturnValue(true, defaultValue);
    slider.setTooltip(tooltipText);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    label.setTooltip(tooltipText);
    addAndMakeVisible(label);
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
        // Tab 0: SUARA & PITCH
        auto modeRow = ctrl.removeFromTop(26);
        const int modeW = (modeRow.getWidth() - 18) / 4;
        variationBox.setBounds(modeRow.removeFromLeft(modeW + 14));
        modeRow.removeFromLeft(6);
        velCurveBox.setBounds(modeRow.removeFromLeft(modeW + 4));
        modeRow.removeFromLeft(6);
        pitetButton.setBounds(modeRow.removeFromLeft(modeW - 14));
        modeRow.removeFromLeft(6);
        velLayerButton.setBounds(modeRow);

        ctrl.removeFromTop(8);

        const int topRowH = juce::jmax(92, static_cast<int>(ctrl.getHeight() * 0.39f));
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

        ctrl.removeFromTop(6);
        adsrCurve.setBounds(ctrl.removeFromTop(38));
        ctrl.removeFromTop(6);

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

    area.removeFromTop(10);
    pitchWheel.setBounds(area.removeFromLeft(42));
    area.removeFromLeft(8);
    larasKeyboard.setBounds(area);

    tutorialOverlay.setBounds(getLocalBounds());
}
