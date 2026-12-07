#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "InstrumentDisplay.h"
#include "LarasKeyboard.h"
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
                               const juce::String& text, const juce::String& suffix);
    void refreshInstrumentView();
    void refreshVariationPanel(int slotIndex);
    void chooseLibraryFolder();

    VLTSadalarasAudioProcessor& audioProcessor;
    SadalarasLookAndFeel lookAndFeel;

    juce::TextButton slendroButton { "SLENDRO" };
    juce::TextButton pelogButton   { "PELOG" };
    juce::TextButton folderButton  { "Folder WAV..." };
    std::unique_ptr<juce::ParameterAttachment> larasAttachment;

    std::array<juce::TextButton, InstrumentModel::kInstrumentCount> instrumentButtons;
    std::unique_ptr<juce::ParameterAttachment> instrumentAttachment;

    InstrumentDisplay instrumentDisplay;
    VariationPanel variationPanel;
    LarasKeyboardComponent larasKeyboard;
    int lastObservedMidiNote = -1;

    juce::ComboBox variationBox;
    juce::Label variationLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> variationAttachment;

    juce::Slider attackSlider;
    juce::Slider decaySlider;
    juce::Slider sustainSlider;
    juce::Slider releaseSlider;
    juce::Slider gainSlider;

    juce::Label attackLabel;
    juce::Label decayLabel;
    juce::Label sustainLabel;
    juce::Label releaseLabel;
    juce::Label gainLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> attackAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment;
    std::unique_ptr<SliderAttachment> sustainAttachment;
    std::unique_ptr<SliderAttachment> releaseAttachment;
    std::unique_ptr<SliderAttachment> gainAttachment;

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VLTSadalarasAudioProcessorEditor)
};
