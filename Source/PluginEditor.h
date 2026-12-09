#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "InstrumentDisplay.h"
#include "LarasKeyboard.h"
#include "SessionEditorWindow.h"
#include "StudioMeters.h"
#include "VariationPanel.h"
#include <array>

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

// Pesan singkat yang muncul di atas papan pad lalu hilang sendiri.
class ToastBubble final : public juce::Component, private juce::Timer
{
public:
    ToastBubble() { setInterceptsMouseClicks(false, false); }
    void show(const juce::String& message, juce::Rectangle<int> within)
    {
        text = message;
        const int w = juce::jmin(within.getWidth() - 20, 60 + text.length() * 7);
        setBounds(within.getCentreX() - w / 2, within.getBottom() - 46, w, 30);
        setVisible(true);
        toFront(false);
        startTimer(3600);
        repaint();
    }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(SadalarasPalette::surface.withAlpha(0.96f));
        g.fillRoundedRectangle(r, 15.0f);
        g.setColour(SadalarasPalette::accent);
        g.drawRoundedRectangle(r, 15.0f, 1.5f);
        g.setColour(SadalarasPalette::textPrimary);
        g.setFont(juce::FontOptions(12.5f));
        g.drawFittedText(text, getLocalBounds().reduced(12, 2), juce::Justification::centred, 1);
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

private:
    void timerCallback() override;
    void configureRotarySlider(juce::Slider& slider, juce::Label& label,
                               const juce::String& text, const juce::String& suffix,
                               double defaultValue);
    void setActiveRackTab(int tabIndex);
    void refreshInstrumentView();
    void refreshVariationPanel(int slotIndex);
    void refreshPresetList();
    void chooseLibraryFolder();
    void saveCurrentPreset();
    void openSessionEditor();
    void toggleWavRecording();
    void loadMidiDemoFile();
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
    void doUndoPadEdit();
    void chooseInstrumentImage();
    void showHelp();
    void findPad();
    void exportAlatPackage();
    void importAlatPackage();

    VLTSadalarasAudioProcessor& audioProcessor;
    SadalarasLookAndFeel lookAndFeel;

    juce::ComboBox presetBox;
    juce::TextButton savePresetButton { "Simpan" };
    juce::Array<juce::File> presetFiles;

    juce::TextButton slendroButton { "SLENDRO" };
    juce::TextButton pelogButton   { "PELOG" };
    juce::TextButton demoButton    { "DEMO" };
    juce::TextButton sessionButton { "Sesi Excel" };
    juce::TextButton reloadButton  { "Reload" };
    juce::TextButton folderButton  { "Rekaman..." };
    juce::ComboBox alatBox;   // pilihan alat tambahan, hanya tampil di instrumen "Lainnya"
    int presetKey = -1;
    ToastBubble toast;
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
    juce::TextButton tabSoundButton { "SUARA & PITCH" };
    juce::TextButton tabFxButton    { "EFEK & RUANG" };
    juce::Label voiceBadgeLabel;

    // Tab 0 controls
    juce::ComboBox variationBox;
    juce::ComboBox velCurveBox;
    juce::TextButton pitetButton    { "PITET" };
    juce::TextButton velLayerButton { "VEL. LAYER" };

    // Tab 1 controls
    juce::TextButton loadMidiButton  { "Load .mid" };
    juce::TextButton recordWavButton { "REC .WAV" };
    juce::Label fxHintLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> variationAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> velCurveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> pitetAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> velLayerAttachment;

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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VLTSadalarasAudioProcessorEditor)
};
