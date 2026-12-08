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

class VLTSadalarasAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit VLTSadalarasAudioProcessorEditor(VLTSadalarasAudioProcessor&);
    ~VLTSadalarasAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void configureRotarySlider(juce::Slider& slider, juce::Label& label,
                               const juce::String& text, const juce::String& suffix,
                               double defaultValue);
    void refreshInstrumentView();
    void refreshVariationPanel(int slotIndex);
    void refreshPresetList();
    void chooseLibraryFolder();
    void saveCurrentPreset();
    void openSessionEditor();

    VLTSadalarasAudioProcessor& audioProcessor;
    SadalarasLookAndFeel lookAndFeel;

    juce::ComboBox presetBox;
    juce::TextButton savePresetButton { "Simpan" };
    juce::Array<juce::File> presetFiles;

    juce::TextButton slendroButton { "SLENDRO" };
    juce::TextButton pelogButton   { "PELOG" };
    juce::TextButton sessionButton { "Sesi Excel" };
    juce::TextButton reloadButton  { "Reload" };
    juce::TextButton folderButton  { "Folder WAV..." };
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

    juce::ComboBox variationBox;
    juce::TextButton pitetButton    { "PITET / MUTE" };
    juce::TextButton velLayerButton { "VEL. LAYER" };
    juce::Label voiceBadgeLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> variationAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> pitetAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> velLayerAttachment;

    juce::Slider pitchSlider;
    juce::Slider ombakSlider;
    juce::Slider toneSlider;
    juce::Slider reverbRoomSlider;
    juce::Slider reverbMixSlider;
    juce::Slider gainSlider;
    juce::Slider attackSlider;
    juce::Slider decaySlider;
    juce::Slider sustainSlider;
    juce::Slider releaseSlider;

    juce::Label pitchLabel;
    juce::Label ombakLabel;
    juce::Label toneLabel;
    juce::Label reverbRoomLabel;
    juce::Label reverbMixLabel;
    juce::Label gainLabel;
    juce::Label attackLabel;
    juce::Label decayLabel;
    juce::Label sustainLabel;
    juce::Label releaseLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> pitchAttachment;
    std::unique_ptr<SliderAttachment> ombakAttachment;
    std::unique_ptr<SliderAttachment> toneAttachment;
    std::unique_ptr<SliderAttachment> reverbRoomAttachment;
    std::unique_ptr<SliderAttachment> reverbMixAttachment;
    std::unique_ptr<SliderAttachment> gainAttachment;
    std::unique_ptr<SliderAttachment> attackAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment;
    std::unique_ptr<SliderAttachment> sustainAttachment;
    std::unique_ptr<SliderAttachment> releaseAttachment;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<SessionEditorWindow> sessionWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VLTSadalarasAudioProcessorEditor)
};
