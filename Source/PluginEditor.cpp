#include "PluginEditor.h"
#include "SadalarasPalette.h"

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
                            .reduced(6.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float arcRadius = radius - 3.0f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    juce::Path bgArc;
    bgArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                        rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(trackOff);
    g.strokePath(bgArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                           rotaryStartAngle, angle, true);
    g.setColour(accent);
    g.strokePath(valueArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    const float dialRadius = radius * 0.68f;
    g.setColour(knobBody);
    g.fillEllipse(centre.x - dialRadius, centre.y - dialRadius,
                  dialRadius * 2.0f, dialRadius * 2.0f);
    g.setColour(border);
    g.drawEllipse(centre.x - dialRadius, centre.y - dialRadius,
                  dialRadius * 2.0f, dialRadius * 2.0f, 1.2f);

    juce::Path pointer;
    const float pointerLength = dialRadius * 0.65f;
    pointer.addRoundedRectangle(-1.5f, -dialRadius + 4.0f, 3.0f, pointerLength, 1.5f);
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

    g.setColour(fill);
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

    // Preset selector + save button
    presetBox.setTextWhenNothingSelected("Pilih Preset...");
    presetBox.onChange = [this]()
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx < presetFiles.size())
        {
            if (audioProcessor.loadPresetFromFile(presetFiles[idx]))
                refreshInstrumentView();
        }
    };
    addAndMakeVisible(presetBox);

    savePresetButton.onClick = [this]() { saveCurrentPreset(); };
    addAndMakeVisible(savePresetButton);

    // Laras selector (Slendro / Pelog)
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

    folderButton.onClick = [this]() { chooseLibraryFolder(); };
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
    addAndMakeVisible(variationPanel);
    addAndMakeVisible(larasKeyboard);

    larasKeyboard.onSlotSelected = [this](int slotIndex)
    {
        refreshVariationPanel(slotIndex);
    };

    variationPanel.onVariationClicked = [this](int midiNote, int variationIndex)
    {
        audioProcessor.selectAndPreviewVariation(midiNote, variationIndex);
    };

    // Controls: Variation mode + Pitet/Mute + Velocity Layering
    variationBox.addItem("Round-Robin", 1);
    variationBox.addItem("Random", 2);
    variationBox.addItem("Pilih Manual", 3);
    addAndMakeVisible(variationBox);

    pitetButton.setClickingTogglesState(true);
    pitetButton.setTooltip("Meredam getaran nada sebelumnya saat nada baru dipukul (teknik pitet / choke)");
    addAndMakeVisible(pitetButton);

    velLayerButton.setClickingTogglesState(true);
    velLayerButton.setTooltip("Memilih rekaman .wav Pelan/Sedang/Keras sesuai kekuatan pukul MIDI");
    addAndMakeVisible(velLayerButton);

    configureRotarySlider(pitchSlider,      pitchLabel,      "PITCH",   " ct");
    configureRotarySlider(reverbRoomSlider, reverbRoomLabel, "RUANG",   "");
    configureRotarySlider(reverbMixSlider,  reverbMixLabel,  "REVERB",  "");
    configureRotarySlider(gainSlider,       gainLabel,       "GAIN",    "");
    configureRotarySlider(attackSlider,     attackLabel,     "ATTACK",  " s");
    configureRotarySlider(decaySlider,      decayLabel,      "DECAY",   " s");
    configureRotarySlider(sustainSlider,    sustainLabel,    "SUSTAIN", "");
    configureRotarySlider(releaseSlider,    releaseLabel,    "RELEASE", " s");

    auto& apvts = audioProcessor.getAPVTS();
    variationAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, "variationMode", variationBox);
    pitetAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, "pitetMode", pitetButton);
    velLayerAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, "velocityLayer", velLayerButton);

    pitchAttachment      = std::make_unique<SliderAttachment>(apvts, "pitchCents", pitchSlider);
    reverbRoomAttachment = std::make_unique<SliderAttachment>(apvts, "reverbRoom", reverbRoomSlider);
    reverbMixAttachment  = std::make_unique<SliderAttachment>(apvts, "reverbMix",  reverbMixSlider);
    gainAttachment       = std::make_unique<SliderAttachment>(apvts, "gain",       gainSlider);
    attackAttachment     = std::make_unique<SliderAttachment>(apvts, "attack",     attackSlider);
    decayAttachment      = std::make_unique<SliderAttachment>(apvts, "decay",      decaySlider);
    sustainAttachment    = std::make_unique<SliderAttachment>(apvts, "sustain",    sustainSlider);
    releaseAttachment    = std::make_unique<SliderAttachment>(apvts, "release",    releaseSlider);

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

    refreshPresetList();
    startTimerHz(15);
    setSize(860, 610);
}

VLTSadalarasAudioProcessorEditor::~VLTSadalarasAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void VLTSadalarasAudioProcessorEditor::timerCallback()
{
    instrumentDisplay.setLoading(audioProcessor.isLoadingBank());
    instrumentDisplay.setLastTriggeredText(audioProcessor.getLastTriggeredInfo());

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
    larasKeyboard.setBank(bank);
    refreshVariationPanel(larasKeyboard.getSelectedSlotIndex());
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

void VLTSadalarasAudioProcessorEditor::configureRotarySlider(juce::Slider& slider,
                                                             juce::Label& label,
                                                             const juce::String& text,
                                                             const juce::String& suffix)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 17);
    slider.setTextValueSuffix(suffix);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    addAndMakeVisible(label);
}

void VLTSadalarasAudioProcessorEditor::paint(juce::Graphics& g)
{
    using namespace SadalarasPalette;
    g.fillAll(background);

    auto area = getLocalBounds().reduced(16);

    // Header title
    auto header = area.removeFromTop(36);
    g.setColour(textPrimary);
    g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
    g.drawText("VLT SADALARAS", header.removeFromLeft(175), juce::Justification::centredLeft);

    area.removeFromTop(48);

    // Right controls panel card
    auto mainStage = area.removeFromTop(286);
    mainStage.removeFromLeft(390);
    mainStage.removeFromLeft(12);

    g.setColour(surface);
    g.fillRoundedRectangle(mainStage.toFloat(), 8.0f);
    g.setColour(border);
    g.drawRoundedRectangle(mainStage.toFloat(), 8.0f, 1.0f);

    g.setColour(textMuted);
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText("KONTROL PERMAINAN, RUANG & AMPLITUDO",
               mainStage.reduced(12, 8).removeFromTop(15),
               juce::Justification::centredLeft);
}

void VLTSadalarasAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16);

    // Header controls
    auto header = area.removeFromTop(36);
    header.removeFromLeft(182);

    folderButton.setBounds(header.removeFromRight(102).reduced(0, 4));
    header.removeFromRight(6);
    pelogButton.setBounds(header.removeFromRight(76).reduced(0, 4));
    header.removeFromRight(4);
    slendroButton.setBounds(header.removeFromRight(84).reduced(0, 4));
    header.removeFromRight(10);

    savePresetButton.setBounds(header.removeFromRight(68).reduced(0, 4));
    header.removeFromRight(6);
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

    area.removeFromTop(12);

    // Main stage: InstrumentDisplay (left) + Controls (right)
    auto mainStage = area.removeFromTop(286);
    instrumentDisplay.setBounds(mainStage.removeFromLeft(390));
    mainStage.removeFromLeft(12);

    auto ctrl = mainStage.reduced(12, 10);
    ctrl.removeFromTop(20);

    // Row 1: Variation mode + Pitet/Mute + Velocity Layer
    auto modeRow = ctrl.removeFromTop(28);
    variationBox.setBounds(modeRow.removeFromLeft(142));
    modeRow.removeFromLeft(8);
    pitetButton.setBounds(modeRow.removeFromLeft(122));
    modeRow.removeFromLeft(8);
    velLayerButton.setBounds(modeRow);

    ctrl.removeFromTop(10);

    // Row 2: Fine Pitch, Reverb Room, Reverb Mix, Master Gain
    auto spaceRow = ctrl.removeFromTop(104);
    const int topKnobW = spaceRow.getWidth() / 4;
    auto placeTopKnob = [&](juce::Slider& slider, juce::Label& label)
    {
        auto cell = spaceRow.removeFromLeft(topKnobW).reduced(4, 0);
        label.setBounds(cell.removeFromTop(15));
        slider.setBounds(cell);
    };
    placeTopKnob(pitchSlider,      pitchLabel);
    placeTopKnob(reverbRoomSlider, reverbRoomLabel);
    placeTopKnob(reverbMixSlider,  reverbMixLabel);
    placeTopKnob(gainSlider,       gainLabel);

    ctrl.removeFromTop(6);

    // Row 3: ADSR knobs
    const int adsrKnobW = ctrl.getWidth() / 4;
    auto placeAdsrKnob = [&](juce::Slider& slider, juce::Label& label)
    {
        auto cell = ctrl.removeFromLeft(adsrKnobW).reduced(4, 0);
        label.setBounds(cell.removeFromTop(15));
        slider.setBounds(cell);
    };
    placeAdsrKnob(attackSlider,  attackLabel);
    placeAdsrKnob(decaySlider,   decayLabel);
    placeAdsrKnob(sustainSlider, sustainLabel);
    placeAdsrKnob(releaseSlider, releaseLabel);

    area.removeFromTop(10);
    variationPanel.setBounds(area.removeFromTop(64));

    area.removeFromTop(10);
    larasKeyboard.setBounds(area);
}
