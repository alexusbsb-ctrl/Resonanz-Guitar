/*
    Resonanz Steel — physical modelling acoustic guitar
    PluginEditor.h
*/
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "PluginProcessor.h"

class ResonanzAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit ResonanzAudioProcessorEditor (ResonanzAudioProcessor&);
    ~ResonanzAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    static float amplitudeScale (float amp, float energy);

    struct Knob final : public juce::Component
    {
        Knob (ResonanzAudioProcessor&, const juce::String& parameterID,
              const juce::String& displayName, const juce::String& suffix = {});

        void resized() override;

        juce::Slider slider;
        juce::Label nameLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
    };

    class ResonanzLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                               float sliderPosProportional, float rotaryStartAngle,
                               float rotaryEndAngle, juce::Slider&) override;
    };

    ResonanzAudioProcessor& processor;
    ResonanzLookAndFeel lookAndFeel;

    struct KnobEntry
    {
        std::unique_ptr<Knob> knob;
        int row = 0, column = 0;
    };

    std::vector<KnobEntry> knobs;

    juce::ComboBox tuningBox, capoBox, programBox;
    juce::Label tuningLabel, capoLabel, programLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> tuningAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> capoAttachment;

    juce::MidiKeyboardComponent keyboard;

    juce::Rectangle<int> stringArea;

    float phases[6] { 0.0f, 1.1f, 2.3f, 3.7f, 4.9f, 5.6f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzAudioProcessorEditor)
};
