#include "PluginEditor.h"

namespace Palette
{
    const juce::Colour background  { 0xff16181d };
    const juce::Colour surface     { 0xff20242c };
    const juce::Colour border      { 0xff2e3440 };
    const juce::Colour accent      { 0xffe59a3c };
    const juce::Colour textPrimary { 0xffeceff4 };
    const juce::Colour textMuted   { 0xff9aa4b2 };
    const juce::Colour knobBody    { 0xff272c36 };
    const juce::Colour trackOff    { 0xff353c4a };
}

SadalarasLookAndFeel::SadalarasLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, Palette::textPrimary);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, Palette::background);
    setColour(juce::Label::textColourId, Palette::textMuted);
    setColour(juce::TextButton::buttonColourId, Palette::knobBody);
    setColour(juce::TextButton::buttonOnColourId, Palette::accent);
    setColour(juce::TextButton::textColourOffId, Palette::textPrimary);
    setColour(juce::TextButton::textColourOnId, Palette::background);
    setColour(juce::ComboBox::backgroundColourId, Palette::knobBody);
    setColour(juce::ComboBox::outlineColourId, Palette::border);
    setColour(juce::ComboBox::textColourId, Palette::textPrimary);
}

void SadalarasLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider&)
{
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
    g.setColour(Palette::trackOff);
    g.strokePath(bgArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                           rotaryStartAngle, angle, true);
    g.setColour(Palette::accent);
    g.strokePath(valueArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    const float dialRadius = radius * 0.68f;
    g.setColour(Palette::knobBody);
    g.fillEllipse(centre.x - dialRadius, centre.y - dialRadius,
                  dialRadius * 2.0f, dialRadius * 2.0f);
    g.setColour(Palette::border);
    g.drawEllipse(centre.x - dialRadius, centre.y - dialRadius,
                  dialRadius * 2.0f, dialRadius * 2.0f, 1.2f);

    juce::Path pointer;
    const float pointerLength = dialRadius * 0.65f;
    pointer.addRoundedRectangle(-1.5f, -dialRadius + 4.0f, 3.0f, pointerLength, 1.5f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(Palette::textPrimary);
    g.fillPath(pointer);
}

void SadalarasLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                const juce::Colour& backgroundColour,
                                                bool shouldDrawButtonAsHighlighted,
                                                bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    auto fill = backgroundColour;

    if (shouldDrawButtonAsDown)
        fill = fill.darker(0.15f);
    else if (shouldDrawButtonAsHighlighted && !button.getToggleState())
        fill = fill.brighter(0.08f);

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, 5.0f);

    g.setColour(button.getToggleState() ? Palette::accent : Palette::border);
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
}

VLTSadalarasAudioProcessorEditor::VLTSadalarasAudioProcessorEditor(VLTSadalarasAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      larasKeyboard(p.getKeyboardState())
{
    setLookAndFeel(&lookAndFeel);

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

    variationBox.addItem("Round-Robin", 1);
    variationBox.addItem("Random", 2);
    variationBox.addItem("Pilih Manual", 3);
    addAndMakeVisible(variationBox);

    variationLabel.setText("VARIASI BUNYI", juce::dontSendNotification);
    variationLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    addAndMakeVisible(variationLabel);

    configureRotarySlider(attackSlider,  attackLabel,  "ATTACK",  " s");
    configureRotarySlider(decaySlider,   decayLabel,   "DECAY",   " s");
    configureRotarySlider(sustainSlider, sustainLabel, "SUSTAIN", "");
    configureRotarySlider(releaseSlider, releaseLabel, "RELEASE", " s");
    configureRotarySlider(gainSlider,    gainLabel,    "GAIN",    "");

    auto& apvts = audioProcessor.getAPVTS();
    variationAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, "variationMode", variationBox);
    attackAttachment  = std::make_unique<SliderAttachment>(apvts, "attack",  attackSlider);
    decayAttachment   = std::make_unique<SliderAttachment>(apvts, "decay",   decaySlider);
    sustainAttachment = std::make_unique<SliderAttachment>(apvts, "sustain", sustainSlider);
    releaseAttachment = std::make_unique<SliderAttachment>(apvts, "release", releaseSlider);
    gainAttachment    = std::make_unique<SliderAttachment>(apvts, "gain",    gainSlider);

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

    startTimerHz(15);
    setSize(820, 590);
}

VLTSadalarasAudioProcessorEditor::~VLTSadalarasAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void VLTSadalarasAudioProcessorEditor::timerCallback()
{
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

    lastObservedMidiNote = -1;
    instrumentDisplay.setInstrument(bank->instrument,
                                    bank->laras,
                                    audioProcessor.getActiveInstrumentImageFile(),
                                    bank->totalAudioFiles,
                                    static_cast<int>(bank->slots.size()));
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

void VLTSadalarasAudioProcessorEditor::chooseLibraryFolder()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Pilih Folder Root Library (berisi folder Samples & Assets)",
        audioProcessor.getLibraryRoot());

    auto flags = juce::FileBrowserComponent::openMode
               | juce::FileBrowserComponent::canSelectDirectories;

    fileChooser->launchAsync(flags, [this](const juce::FileChooser& fc)
    {
        const auto selected = fc.getResult();
        if (selected.isDirectory())
        {
            audioProcessor.setLibraryRoot(selected);
            refreshInstrumentView();
        }
    });
}

void VLTSadalarasAudioProcessorEditor::configureRotarySlider(juce::Slider& slider,
                                                             juce::Label& label,
                                                             const juce::String& text,
                                                             const juce::String& suffix)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
    slider.setTextValueSuffix(suffix);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    addAndMakeVisible(label);
}

void VLTSadalarasAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(Palette::background);

    auto area = getLocalBounds().reduced(16);

    // Header
    auto header = area.removeFromTop(36);
    g.setColour(Palette::textPrimary);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("VLT SADALARAS", header.removeFromLeft(200), juce::Justification::centredLeft);

    g.setColour(Palette::textMuted);
    g.setFont(juce::FontOptions(11.5f));
    g.drawText("SAMPLER LARAS TRADISI (3 OKTAF)", header.removeFromLeft(240), juce::Justification::centredLeft);

    area.removeFromTop(48); // space for instrument selector bar

    // Right controls panel card
    auto mainStage = area.removeFromTop(270);
    mainStage.removeFromLeft(380); // left is InstrumentDisplay
    mainStage.removeFromLeft(12);

    g.setColour(Palette::surface);
    g.fillRoundedRectangle(mainStage.toFloat(), 8.0f);
    g.setColour(Palette::border);
    g.drawRoundedRectangle(mainStage.toFloat(), 8.0f, 1.0f);

    g.setColour(Palette::textMuted);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText("KONTROL AMPLITUDO & OUTPUT",
               mainStage.reduced(12, 8).removeFromTop(16),
               juce::Justification::centredLeft);
}

void VLTSadalarasAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16);

    // Header controls (right side)
    auto header = area.removeFromTop(36);
    folderButton.setBounds(header.removeFromRight(106).reduced(0, 4));
    header.removeFromRight(8);
    pelogButton.setBounds(header.removeFromRight(82).reduced(0, 4));
    header.removeFromRight(6);
    slendroButton.setBounds(header.removeFromRight(90).reduced(0, 4));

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
    auto mainStage = area.removeFromTop(270);
    instrumentDisplay.setBounds(mainStage.removeFromLeft(380));
    mainStage.removeFromLeft(12);

    auto ctrl = mainStage.reduced(14, 10);
    ctrl.removeFromTop(22);

    // Top row of controls: Variation Mode + Master Gain
    auto topCtrl = ctrl.removeFromTop(106);
    auto varArea = topCtrl.removeFromLeft(185);
    variationLabel.setBounds(varArea.removeFromTop(18));
    varArea.removeFromTop(6);
    variationBox.setBounds(varArea.removeFromTop(28));

    auto gainArea = topCtrl.reduced(24, 0);
    gainLabel.setBounds(gainArea.removeFromTop(16));
    gainSlider.setBounds(gainArea);

    ctrl.removeFromTop(8);

    // Bottom row of controls: ADSR knobs
    const int knobW = ctrl.getWidth() / 4;
    auto placeKnob = [&](juce::Slider& slider, juce::Label& label)
    {
        auto cell = ctrl.removeFromLeft(knobW).reduced(4, 0);
        label.setBounds(cell.removeFromTop(16));
        slider.setBounds(cell);
    };

    placeKnob(attackSlider,  attackLabel);
    placeKnob(decaySlider,   decayLabel);
    placeKnob(sustainSlider, sustainLabel);
    placeKnob(releaseSlider, releaseLabel);

    area.removeFromTop(10);
    variationPanel.setBounds(area.removeFromTop(62));

    area.removeFromTop(10);
    larasKeyboard.setBounds(area);
}
