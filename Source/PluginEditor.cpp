#include "PluginEditor.h"
#include "SadalarasPalette.h"
#include <cmath>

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
    presetBox.onChange = [this]()
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx < presetFiles.size())
        {
            if (audioProcessor.loadPresetFromFile(presetFiles[idx]))
            {
                presetKey = presetKeyNow();
                refreshInstrumentView();
            }
        }
    };
    addAndMakeVisible(presetBox);

    savePresetButton.onClick = [this]() { saveCurrentPreset(); };
    addAndMakeVisible(savePresetButton);

    // Laras + Session + Reload + Folder
    slendroButton.setClickingTogglesState(false);
    pelogButton.setClickingTogglesState(false);
    slendroButton.onClick = [this]()
    {
        if (larasAttachment != nullptr)
            larasAttachment->setValueAsCompleteGesture(0.0f);
    };
    pelogButton.onClick = [this]()
    {
        if (larasAttachment != nullptr)
            larasAttachment->setValueAsCompleteGesture(1.0f);
    };
    addAndMakeVisible(slendroButton);
    addAndMakeVisible(pelogButton);

    demoButton.setTooltip("Putar / hentikan Demo MIDI otomatis untuk instrumen & laras aktif");
    demoButton.onClick = [this]() { audioProcessor.toggleMidiDemo(); };
    addAndMakeVisible(demoButton);

    sessionButton.setTooltip("Buka Template & Editor Sesi Sampling Excel (.xlsx / .csv)");
    sessionButton.onClick = [this]() { openSessionEditor(); };
    addAndMakeVisible(sessionButton);

    reloadButton.setTooltip("Muat ulang semua file .wav & gambar dari folder library");
    reloadButton.onClick = [this]()
    {
        audioProcessor.reloadActiveBank();
        refreshPresetList();
        refreshInstrumentView();
    };
    addAndMakeVisible(reloadButton);

    folderButton.onClick = [this]() { showRecordingMenu(); };
    folderButton.setTooltip("Tambah alat musik, rekaman, atau pad; buka folder; ganti folder pustaka");
    addAndMakeVisible(folderButton);

    // 8 Instrument selector buttons
    const auto& allInstruments = InstrumentModel::getAllInstruments();
    for (int i = 0; i < InstrumentModel::kInstrumentCount; ++i)
    {
        auto& btn = instrumentButtons[static_cast<size_t>(i)];
        btn.setButtonText(allInstruments[static_cast<size_t>(i)].displayName);
        btn.setClickingTogglesState(false);
        btn.onClick = [this, i]()
        {
            if (instrumentAttachment != nullptr)
                instrumentAttachment->setValueAsCompleteGesture(static_cast<float>(i));
        };
        addAndMakeVisible(btn);
    }

    addAndMakeVisible(instrumentDisplay);
    alatBox.setTooltip("Pilih alat tambahan yang ingin dimainkan");
    alatBox.onChange = [this]()
    {
        audioProcessor.setLainnyaAlat(alatBox.getSelectedId() <= 1 ? juce::String() : alatBox.getText());
        refreshInstrumentView();
    };
    addChildComponent(alatBox);
    addChildComponent(toast);
    addAndMakeVisible(stereoMeter);
    addAndMakeVisible(adsrCurve);
    addAndMakeVisible(variationPanel);
    addAndMakeVisible(pitchWheel);
    addAndMakeVisible(larasKeyboard);

    pitchWheel.setTooltip("Virtual Pitch Bend (+/-200 ct, otomatis kembali ke 0 saat dilepas)");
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
    };

    variationPanel.onVariationClicked = [this](int midiNote, int variationIndex)
    {
        audioProcessor.selectAndPreviewVariation(midiNote, variationIndex);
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
        }
    };

    variationPanel.onReorderModeToggled = [this](bool enabled)
    {
        larasKeyboard.setReorderMode(enabled);
    };

    variationPanel.onResetPadOrder = [this]()
    {
        audioProcessor.resetPadOrder();
        larasKeyboard.setReorderMode(false);
        variationPanel.setReorderModeState(false);
        refreshInstrumentView();
    };

    // Studio Rack Tabs
    tabSoundButton.setClickingTogglesState(false);
    tabFxButton.setClickingTogglesState(false);
    tabSoundButton.onClick = [this]() { setActiveRackTab(0); };
    tabFxButton.onClick    = [this]() { setActiveRackTab(1); };
    addAndMakeVisible(tabSoundButton);
    addAndMakeVisible(tabFxButton);

    voiceBadgeLabel.setText("0/16", juce::dontSendNotification);
    voiceBadgeLabel.setJustificationType(juce::Justification::centredRight);
    voiceBadgeLabel.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    voiceBadgeLabel.setTooltip("Jumlah suara (polyphonic voices) aktif");
    addAndMakeVisible(voiceBadgeLabel);

    // Tab 0 Controls
    variationBox.addItem("Round-Robin", 1);
    variationBox.addItem("Random", 2);
    variationBox.addItem("Pilih Manual", 3);
    addAndMakeVisible(variationBox);

    velCurveBox.addItem("Vel: Soft", 1);
    velCurveBox.addItem("Vel: Normal", 2);
    velCurveBox.addItem("Vel: Hard", 3);
    addAndMakeVisible(velCurveBox);

    pitetButton.setClickingTogglesState(true);
    pitetButton.setTooltip("Meredam getaran nada sebelumnya saat nada baru dipukul (teknik pitet / choke)");
    addAndMakeVisible(pitetButton);

    velLayerButton.setClickingTogglesState(true);
    velLayerButton.setTooltip("Memilih rekaman .wav Pelan/Sedang/Keras sesuai kekuatan pukul MIDI");
    addAndMakeVisible(velLayerButton);

    configureRotarySlider(pitchSlider,   pitchLabel,   "PITCH",   " ct", 0.0);
    configureRotarySlider(ombakSlider,   ombakLabel,   "OMBAK",   " ct", 0.0);
    configureRotarySlider(toneSlider,    toneLabel,    "WARNA",   "",    0.0);
    configureRotarySlider(gainSlider,    gainLabel,    "GAIN",    "",    0.80);
    configureRotarySlider(attackSlider,  attackLabel,  "ATTACK",  " s",  0.005);
    configureRotarySlider(decaySlider,   decayLabel,   "DECAY",   " s",  0.50);
    configureRotarySlider(sustainSlider, sustainLabel, "SUSTAIN", "",    1.0);
    configureRotarySlider(releaseSlider, releaseLabel, "RELEASE", " s",  0.80);

    // Tab 1 Controls (3-Band EQ, Warmth, Pan, Reverb, Direct WAV Recorder)
    configureRotarySlider(eqLowSlider,      eqLowLabel,      "EQ LOW",  " dB", 0.0);
    configureRotarySlider(eqMidSlider,      eqMidLabel,      "EQ MID",  " dB", 0.0);
    configureRotarySlider(eqHighSlider,     eqHighLabel,     "EQ HIGH", " dB", 0.0);
    configureRotarySlider(warmthSlider,     warmthLabel,     "WARMTH",  "",    0.0);
    configureRotarySlider(panSlider,        panLabel,        "PAN",     "",    0.0);
    configureRotarySlider(reverbRoomSlider, reverbRoomLabel, "RUANG",   "",    0.48);
    configureRotarySlider(reverbMixSlider,  reverbMixLabel,  "REVERB",  "",    0.22);

    loadMidiButton.setTooltip("Muat & putar file MIDI eksternal (.mid) sebagai demo");
    loadMidiButton.onClick = [this]() { loadMidiDemoFile(); };
    addAndMakeVisible(loadMidiButton);

    recordWavButton.setClickingTogglesState(false);
    recordWavButton.setTooltip("Rekam langsung permainanmu ke file .wav 24-bit stereo");
    recordWavButton.onClick = [this]() { toggleWavRecording(); };
    addAndMakeVisible(recordWavButton);

    fxHintLabel.setText("3-Band Musical EQ, Preamp Warmth, Stereo Pan & Reverb Pendopo (klik ganda knob = reset)",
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
    setResizeLimits(880, 620, 1400, 960);
    setSize(960, 660);
    startTimerHz(30);
}

VLTSadalarasAudioProcessorEditor::~VLTSadalarasAudioProcessorEditor()
{
    stopTimer();
    sessionWindow.reset();
    setLookAndFeel(nullptr);
}

bool VLTSadalarasAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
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
    recordWavButton.setButtonText(rec ? "STOP REC" : "REC .WAV");
    recordWavButton.setColour(juce::TextButton::buttonColourId,
                              rec ? SadalarasPalette::error : SadalarasPalette::knobBody);

    const bool demoOn = audioProcessor.isMidiDemoPlaying();
    demoButton.setButtonText(demoOn ? "STOP" : "DEMO");
    demoButton.setToggleState(demoOn, juce::dontSendNotification);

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
    juce::AlertWindow::showMessageBoxAsync(
        juce::MessageBoxIconType::InfoIcon, "Bantuan VLT Sadalaras",
        juce::String(juce::CharPointer_UTF8(
            "MAIN\n"
            "- Klik pad, tekan tuts A S D F ..., atau pakai MIDI.\n"
            "- Shift + seret pad, atau Shift + panah: geser urutan pad.\n\n"
            "TAMBAH REKAMAN\n"
            "- Seret file .wav ke pad: jadi variasi pad itu.\n"
            "- Seret ke area kosong: jadi pad baru.\n"
            "- Klik kanan pad: tambah rekaman, ubah nama, hapus.\n\n"
            "ALAT BARU\n"
            "- Rekaman... > Tambah alat musik. Alat muncul di tombol Lainnya.\n"
            "- Rekaman... > Ganti foto instrumen ini.\n\n"
            "SESI EXCEL\n"
            "- Tombol Sesi Excel: impor, edit, dan simpan .xlsx atau .csv.\n\n"
            "PAKET ALAT\n"
            "- Rekaman... > Ekspor alat ini sebagai paket: simpan alat + foto + rekaman jadi satu berkas .vltalat.\n"
            "- Rekaman... > Impor paket alat: pasang paket dari komputer lain.\n"
            "- Ctrl/Cmd+F: cari pad.\n\n"
            "URUNGKAN\n"
            "- Ctrl+Z (Windows) atau Cmd+Z (Mac) mengurungkan perubahan pad.")),
        "OK", this);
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
    auto* aw = new juce::AlertWindow("Tambah alat musik",
                                     "Alat baru muncul di tombol \"Lainnya\". Setiap nama pad menjadi satu pad kosong "
                                     "yang bisa diisi dengan menyeret file .wav.",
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

    juce::PopupMenu menu;
    menu.addItem(1, "Tambah alat musik...");
    menu.addItem(2, "Tambah rekaman ke pad terpilih...", bank != nullptr && !bank->slots.empty());
    menu.addItem(3, "Buat pad baru dari file .wav...");
    menu.addItem(13, "Cari pad... (Ctrl/Cmd+F)", bank != nullptr && !bank->slots.empty());
    menu.addItem(14, "Impor paket alat (.vltalat)...");
    menu.addItem(15, "Ekspor alat ini sebagai paket...", inLainnya && alat.isNotEmpty());
    if (inLainnya && alat.isNotEmpty())
    {
        menu.addSeparator();
        menu.addItem(4, "Ubah nama alat \"" + alat + "\"...");
        menu.addItem(5, "Hapus alat \"" + alat + "\"...");
    }
    menu.addSeparator();
    menu.addItem(9, "Urungkan perubahan pad (Ctrl/Cmd+Z)", audioProcessor.canUndoPadEdit());
    menu.addItem(10, "Ganti foto instrumen ini...", !inLainnya || alat.isNotEmpty());
    menu.addItem(11, "Kembalikan foto bawaan", audioProcessor.hasUserInstrumentImage());
    menu.addSeparator();
    menu.addItem(6, "Buka folder rekaman");
    menu.addItem(7, "Buka folder sesi");
    menu.addItem(8, "Ganti folder pustaka...");
    menu.addSeparator();
    menu.addItem(12, "Bantuan dan pintasan...");

    juce::Component::SafePointer<VLTSadalarasAudioProcessorEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&folderButton), [safe, alat](int choice)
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
                safe->chooseAudioFiles("Pilih rekaman (tiap file menjadi satu pad)", [safe](const juce::Array<juce::File>& files)
                {
                    if (safe != nullptr)
                        safe->handleFilesDropped(-1, files);
                });
                break;
            case 4:
                safe->askOneText("Ubah nama alat", "Nama baru untuk \"" + alat + "\":", alat, [safe](const juce::String& n)
                {
                    if (safe != nullptr)
                        safe->afterPadChange(safe->audioProcessor.renameAlat(n), "Nama alat diubah");
                });
                break;
            case 5:
                juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                                 .withIconType(juce::MessageBoxIconType::QuestionIcon)
                                                 .withTitle("Hapus alat")
                                                 .withMessage("Hapus alat \"" + alat + "\" beserta semua pad dan rekamannya dari sesi? "
                                                              "Berkas .wav aslinya tidak dihapus.")
                                                 .withButton("Hapus").withButton("Batal")
                                                 .withAssociatedComponent(safe.getComponent()),
                                             [safe](int r)
                {
                    if (safe != nullptr && r == 1)
                        safe->afterPadChange(safe->audioProcessor.deleteAlat(), "Alat dihapus. Tekan Ctrl/Cmd+Z untuk mengurungkan");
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
                safe->afterPadChange({}, "Foto bawaan dikembalikan");
                break;
            case 12: safe->showHelp(); break;
            case 13: safe->findPad(); break;
            case 14: safe->importAlatPackage(); break;
            case 15: safe->exportAlatPackage(); break;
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
        menu.addItem(1, "Tambah rekaman ke pad ini...");
        menu.addItem(2, "Ubah nama pad...", !fixedNote);
        menu.addItem(3, fixedNote ? "Kosongkan pad (hapus rekaman sesi)..." : "Hapus pad...");
        menu.addSeparator();
    }
    menu.addItem(4, "Buat pad baru dari file .wav...");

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
                                                 .withTitle(fixedNote ? "Kosongkan pad" : "Hapus pad")
                                                 .withMessage(juce::String(fixedNote ? "Hapus rekaman sesi pada pad " : "Hapus pad ")
                                                              + "\"" + bank->slots[static_cast<size_t>(slotIndex)].label
                                                              + "\" dari sesi? Berkas .wav aslinya tidak dihapus.")
                                                 .withButton("Hapus").withButton("Batal")
                                                 .withAssociatedComponent(safe.getComponent()),
                                             [safe, slotIndex](int r)
                {
                    if (safe != nullptr && r == 1)
                        safe->afterPadChange(safe->audioProcessor.deleteSlot(slotIndex), "Pad dihapus. Tekan Ctrl/Cmd+Z untuk mengurungkan");
                });
                break;
            case 4:
                safe->chooseAudioFiles("Pilih rekaman (tiap file menjadi satu pad)", [safe](const juce::Array<juce::File>& files)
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
        "Pilih Folder Root Library (berisi folder Samples, Assets & Presets)",
        audioProcessor.getLibraryRoot());

    auto chooserFlags = juce::FileBrowserComponent::openMode
                      | juce::FileBrowserComponent::canSelectDirectories;

    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        const auto selected = fc.getResult();
        if (selected.isDirectory())
        {
            audioProcessor.setLibraryRoot(selected);
            refreshPresetList();
            refreshInstrumentView();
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

    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        auto target = fc.getResult();
        if (target != juce::File())
        {
            if (!target.hasFileExtension(".xml"))
                target = target.withFileExtension(".xml");

            if (audioProcessor.savePresetToFile(target))
                refreshPresetList();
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
            });
    }
    sessionWindow->setVisible(true);
    sessionWindow->toFront(true);
}

void VLTSadalarasAudioProcessorEditor::toggleWavRecording()
{
    if (audioProcessor.isRecordingWav())
    {
        audioProcessor.stopRecordingWav();
        return;
    }

    const juce::File recDir = audioProcessor.getLibraryRoot().getChildFile("Recordings");
    recDir.createDirectory();

    fileChooser = std::make_unique<juce::FileChooser>(
        "Simpan Rekaman Langsung (.wav)",
        recDir.getChildFile("Sadalaras_Rec_" + juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S") + ".wav"),
        "*.wav");

    auto chooserFlags = juce::FileBrowserComponent::saveMode
                      | juce::FileBrowserComponent::canSelectFiles
                      | juce::FileBrowserComponent::warnAboutOverwriting;

    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        auto target = fc.getResult();
        if (target != juce::File())
        {
            if (!target.hasFileExtension(".wav"))
                target = target.withFileExtension(".wav");
            audioProcessor.startRecordingWav(target);
        }
    });
}

void VLTSadalarasAudioProcessorEditor::loadMidiDemoFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Pilih File MIDI (.mid) untuk Demo VLT Sadalaras",
        audioProcessor.getLibraryRoot(),
        "*.mid;*.midi");

    auto chooserFlags = juce::FileBrowserComponent::openMode
                      | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file.existsAsFile())
            audioProcessor.loadExternalMidiDemo(file);
    });
}

void VLTSadalarasAudioProcessorEditor::configureRotarySlider(juce::Slider& slider,
                                                             juce::Label& label,
                                                             const juce::String& text,
                                                             const juce::String& suffix,
                                                             double defaultValue)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 16);
    slider.setTextValueSuffix(suffix);
    slider.setDoubleClickReturnValue(true, defaultValue);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(10.0f, juce::Font::bold));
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
    g.setFont(juce::FontOptions(19.5f, juce::Font::bold));
    g.drawText("VLT SADALARAS", header.removeFromLeft(175), juce::Justification::centredLeft);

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
    header.removeFromLeft(182);

    folderButton.setBounds(header.removeFromRight(92).reduced(0, 4));
    header.removeFromRight(4);
    reloadButton.setBounds(header.removeFromRight(54).reduced(0, 4));
    header.removeFromRight(4);
    sessionButton.setBounds(header.removeFromRight(74).reduced(0, 4));
    header.removeFromRight(4);
    demoButton.setBounds(header.removeFromRight(54).reduced(0, 4));
    header.removeFromRight(6);
    pelogButton.setBounds(header.removeFromRight(62).reduced(0, 4));
    header.removeFromRight(4);
    slendroButton.setBounds(header.removeFromRight(70).reduced(0, 4));
    header.removeFromRight(6);

    savePresetButton.setBounds(header.removeFromRight(58).reduced(0, 4));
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
}
