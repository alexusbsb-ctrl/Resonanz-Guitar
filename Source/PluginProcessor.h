#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "GuitarVoice.h"

struct Preset { const char* name; int model; float decay, bright, pickPos, hardness, body, size, detune, reverb, gain; };

class ResonanzProcessor : public juce::AudioProcessor
{
public:
    ResonanzProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz-Violao"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    static const std::vector<Preset>& presets();
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::Synthesiser synth;
    VoiceParams vp;
    BodyResonator body;
    juce::dsp::Reverb reverb;
    int currentProgram = 0, lastModel = -1; float lastSize = -1.f;
};
