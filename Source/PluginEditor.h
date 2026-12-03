#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonanzLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ResonanzLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
};

class ResonanzEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ResonanzEditor (ResonanzProcessor&);
    ~ResonanzEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    struct Knob { juce::Slider slider; juce::Label label; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att; };
    ResonanzProcessor& proc;
    ResonanzLookAndFeel lnf;
    juce::Image guitar;
    std::array<Knob, 10> knobs;
    juce::MidiKeyboardComponent keyboard;
    float meter = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzEditor)
};
