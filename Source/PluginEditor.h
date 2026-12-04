#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonanzSteelAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit ResonanzSteelAudioProcessorEditor(ResonanzSteelAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    ResonanzSteelAudioProcessor& processor;
    juce::MidiKeyboardComponent keyboard { processor.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard };
    juce::Slider decay, brightness, body, stereo, output;
    juce::Label title, subtitle;
    std::array<juce::Label, 5> sliderLabels;
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> decayAttachment, brightnessAttachment, bodyAttachment, stereoAttachment, outputAttachment;
    void setupSlider(juce::Slider&, juce::Label&, const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzSteelAudioProcessorEditor)
};
