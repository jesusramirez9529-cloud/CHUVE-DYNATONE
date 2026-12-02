#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ConsoleKnobLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
};
class EqualizadordinamicoAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                        private juce::Timer
{
public:
    explicit EqualizadordinamicoAudioProcessorEditor (EqualizadordinamicoAudioProcessor&);
    ~EqualizadordinamicoAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    EqualizadordinamicoAudioProcessor& audioProcessor;
    ConsoleKnobLookAndFeel consoleKnobLookAndFeel;
    juce::ImageComponent brandLogo;

    std::array<juce::ToggleButton, EqualizadordinamicoAudioProcessor::bandCount> bandOn;
    std::array<juce::ToggleButton, EqualizadordinamicoAudioProcessor::bandCount> bandSelect;
    std::array<juce::ComboBox, EqualizadordinamicoAudioProcessor::bandCount> filterType;
    std::array<juce::Label, EqualizadordinamicoAudioProcessor::bandCount> filterTypeLabel;
    std::array<juce::Slider, EqualizadordinamicoAudioProcessor::bandCount> frequency, gain, q, threshold, range, attack, release;
    std::array<std::array<juce::Label, 7>, EqualizadordinamicoAudioProcessor::bandCount> controlLabels;
    juce::ComboBox saturationMode;
    juce::Slider drive, mix, output;
    juce::Label title, selectedBandTitle, modeLabel, driveLabel, mixLabel, outputLabel;
    int selectedBand = 0;
    int draggedBand = -1;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<ComboAttachment>> filterAttachments;
    std::unique_ptr<ComboAttachment> modeAttachment;
    std::array<float, EqualizadordinamicoAudioProcessor::spectrumSize> spectrum {};

    void timerCallback() override;
    void selectBand (int band);
    void setParameterFromGraph (const juce::String& parameterId, float value);
    void configureSlider (juce::Slider& slider, const juce::String& suffix);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EqualizadordinamicoAudioProcessorEditor)
};
