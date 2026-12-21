#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "InstrumentDisplay.h"
#include "LarasKeyboard.h"
#include "SessionEditorWindow.h"
#include "StudioMeters.h"
#include "TutorialOverlay.h"
#include "VariationPanel.h"
#include <array>
#include <cstdint>
#include <vector>

class SadalarasLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    SadalarasLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;
};

// Pop-up informasi kontekstual singkat yang muncul saat tombol diklik atau aksi dijalankan.
class ToastBubble final : public juce::Component, private juce::Timer
{
public:
    ToastBubble() { setInterceptsMouseClicks(false, false); }
    void show(const juce::String& message, juce::Rectangle<int> within)
    {
        text = message;
        const int w = juce::jlimit(240, juce::jmax(240, within.getWidth() - 24), 48 + text.length() * 7);
        setBounds(within.getCentreX() - w / 2, within.getY() + 8, w, 32);
        setVisible(true);
        toFront(false);
        startTimer(4200);
        repaint();
    }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(SadalarasPalette::surface.withAlpha(0.97f));
        g.fillRoundedRectangle(r, 8.0f);
        g.setColour(SadalarasPalette::accent);
        g.drawRoundedRectangle(r, 8.0f, 1.5f);
        g.setColour(SadalarasPalette::textPrimary);
        g.setFont(juce::FontOptions(12.0f));
        g.drawFittedText(text, getLocalBounds().reduced(12, 3), juce::Justification::centred, 1);
    }
private:
    void timerCallback() override { stopTimer(); setVisible(false); }
    juce::String text;
};

class VLTSadalarasAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit VLTSadalarasAudioProcessorEditor(VLTSadalarasAudioProcessor&);
    ~VLTSadalarasAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    bool keyStateChanged(bool isKeyDown) override;

private:
    void timerCallback() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void configureRotarySlider(juce::Slider& slider, juce::Label& label,
                               const juce::String& text, const juce::String& suffix,
                               double defaultValue, const juce::String& tooltipText,
                               const juce::String& paramId);
    void refreshSliderMidiTooltips();
    void setActiveRackTab(int tabIndex);
    void toggleKeyboardLayout();
    void refreshKeyboardLayoutUi();
    void refreshInstrumentView();
    void refreshVariationPanel(int slotIndex);
    void refreshPresetList();
    void chooseLibraryFolder();
    void saveCurrentPreset();
    void openSessionEditor();
    void toggleWavRecording();
    void loadMidiDemoFile();
    void showDemoMenu();
    void showGuideMenu();
    void startTutorial(bool includeWelcome, int startIndex = 0);
    void startHelpCentre();
    void shiftPianoRangeAndRefresh(int octaveDelta);
    std::vector<TutorialOverlay::Step> buildQuickStartSteps();
    void showFeatureTipOnce(const juce::String& key, const juce::String& title, const juce::String& body);
    void showVariationMenu(int midiNote, int variationIndex);
    void exportRecordingWithChooser(const juce::File& sourceFile, const juce::String& dialogTitle);
    void exportActiveInstrumentArchive();
    int presetKeyNow() const;
    void showRecordingMenu();
    void showPadMenu(int slotIndex);
    void handleFilesDropped(int slotIndex, const juce::Array<juce::File>& files);
    void chooseAudioFiles(const juce::String& title, std::function<void(const juce::Array<juce::File>&)> done);
    void promptAddAlat();
    void askOneText(const juce::String& title, const juce::String& message, const juce::String& initial,
                    std::function<void(const juce::String&)> done);
    void refreshAlatBox();
    void afterPadChange(const juce::String& error, const juce::String& okMessage = {});
    void showToast(const juce::String& message);
    void refreshSampleStartScope();
    void doUndoPadEdit();
    void chooseInstrumentImage();
    void showHelp();
    void findPad();
    void exportAlatPackage();
    void importAlatPackage();

    VLTSadalarasAudioProcessor& audioProcessor;
    SadalarasLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltipWindow { this, 450 };

    juce::ComboBox presetBox;
    juce::TextButton savePresetButton { "Simpan" };
    juce::Array<juce::File> presetFiles;

    juce::TextButton slendroButton  { "SLENDRO" };
    juce::TextButton pelogButton    { "PELOG" };
    juce::TextButton demoButton     { "DEMO" };
    juce::TextButton demoMenuButton { "" };
    juce::TextButton sessionButton  { "Sesi Excel" };
    juce::TextButton reloadButton   { "Muat Ulang" };
    juce::TextButton folderButton   { "Rekaman..." };
    juce::TextButton guideButton    { "Panduan" };
    juce::ComboBox alatBox;   // pilihan alat tambahan, hanya tampil di instrumen "Lainnya"
    int presetKey = -1;
    bool suppressActionPopups = true;
    juce::uint64 lastKeyboardNoteMask = 0;
    ToastBubble toast;
    TutorialOverlay tutorialOverlay;
    std::unique_ptr<juce::ParameterAttachment> larasAttachment;

    std::array<juce::TextButton, InstrumentModel::kInstrumentCount> instrumentButtons;
    std::unique_ptr<juce::ParameterAttachment> instrumentAttachment;

    InstrumentDisplay instrumentDisplay;
    StereoLevelMeter stereoMeter;
    AdsrCurveDisplay adsrCurve;
    VariationPanel variationPanel;
    PitchWheelComponent pitchWheel;
    LarasKeyboardComponent larasKeyboard;
    int lastObservedMidiNote = -1;
    int displayedVoices = 0;

    // Tabbed Studio Rack selector
    int activeRackTab = 0; // 0 = Suara & Pitch, 1 = Efek & Ruang
    juce::TextButton tabSoundButton { "SUARA & NADA" };
    juce::TextButton tabFxButton    { "EFEK & RUANG" };
    juce::Label voiceBadgeLabel;

    // Tab 0 controls
    juce::ComboBox variationBox;
    juce::ComboBox velCurveBox;
    juce::TextButton pitetButton    { "PITET" };
    juce::TextButton velLayerButton { "VEL. LAYER" };
    juce::Slider sampleStartSlider;
    juce::Label  sampleStartLabel;
    juce::Label  sampleStartScopeLabel;
    juce::TextButton sampleStartFollowButton { "Ikuti Global" };
    juce::ComboBox playbackModeBox;
    juce::ComboBox tuningBox;

    // Baris atas keyboard: tombol tampilan PAD/TUTS + petunjuk cepat.
    juce::TextButton keyboardLayoutButton { "Tampilan: PIANO 88" };
    juce::TextButton pianoRangeDownButton { "− Oktaf" };
    juce::TextButton pianoRangeUpButton { "+ Oktaf" };
    juce::Label pianoRangeLabel;
    juce::Label keyboardHintLabel;
    juce::Label tempoStatusLabel;

    juce::String lastActiveMidiText;
    juce::String lastTempoStatusText;
    bool tempoTipChecked = false;
    float lastAppliedSampleStart = 0.0f;
    int lastAppliedPlaybackMode = 0;
    float pendingSampleStart = -1.0f;
    int pendingPlaybackMode = -1;
    int playbackSettleTicks = 0;

    // Tab 1 controls
    juce::TextButton loadMidiButton  { "Muat .MID" };
    juce::TextButton recordWavButton { "REKAM .WAV" };
    juce::Label fxHintLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> variationAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> velCurveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> pitetAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> velLayerAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sampleStartAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> playbackModeAttachment;

    // Tab 0 sliders
    juce::Slider pitchSlider, ombakSlider, toneSlider, gainSlider;
    juce::Slider attackSlider, decaySlider, sustainSlider, releaseSlider;
    juce::Label  pitchLabel, ombakLabel, toneLabel, gainLabel;
    juce::Label  attackLabel, decayLabel, sustainLabel, releaseLabel;

    // Tab 1 sliders (3-Band EQ, Warmth, Pan, Reverb Room & Mix)
    juce::Slider eqLowSlider, eqMidSlider, eqHighSlider, warmthSlider;
    juce::Slider panSlider, reverbRoomSlider, reverbMixSlider;
    juce::Label  eqLowLabel, eqMidLabel, eqHighLabel, warmthLabel;
    juce::Label  panLabel, reverbRoomLabel, reverbMixLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> pitchAttachment, ombakAttachment, toneAttachment, gainAttachment;
    std::unique_ptr<SliderAttachment> attackAttachment, decayAttachment, sustainAttachment, releaseAttachment;
    std::unique_ptr<SliderAttachment> eqLowAttachment, eqMidAttachment, eqHighAttachment, warmthAttachment;
    std::unique_ptr<SliderAttachment> panAttachment, reverbRoomAttachment, reverbMixAttachment;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<SessionEditorWindow> sessionWindow;

    // MIDI Learn (klik kanan kenop) dan latihan pada tur pemula
    struct SliderMidiBinding
    {
        juce::Slider* slider = nullptr;
        juce::String paramId;
        juce::String baseTooltip;
    };
    std::vector<SliderMidiBinding> sliderMidiBindings;
    int lastMidiLearnVersion = -1;
    int tutorialPracticeBaseline = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VLTSadalarasAudioProcessorEditor)
};
