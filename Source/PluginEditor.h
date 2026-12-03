#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class NeonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeonLookAndFeel();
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
    void refreshPresetBox();
    ResonanzProcessor& proc;
    NeonLookAndFeel lnf;
    juce::Image guitar;
    juce::ComboBox presetBox, modelBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    struct Knob { std::unique_ptr<juce::Slider> s; std::unique_ptr<juce::Label> l;
                  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; };
    std::vector<Knob> knobs;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAtt;
    juce::MidiKeyboardComponent keyboard;
    int shownProgram = -1;
};
