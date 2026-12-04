#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>

class ResonanzSteelAudioProcessor : public juce::AudioProcessor
{
public:
    ResonanzSteelAudioProcessor();
    ~ResonanzSteelAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz Steel"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    juce::MidiKeyboardState keyboardState;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct StringVoice
    {
        std::vector<float> delay;
        int writePos = 0;
        int delayLength = 0;
        int note = -1;
        float velocity = 0.0f;
        float damping = 0.996f;
        float lowpass = 0.0f;
        float last = 0.0f;
        float pan = 0.0f;
        bool active = false;
        int age = 0;
        void start(int midiNote, float vel, double sr, float decay, float brightness, float stereoPan);
        float tick();
        void stop() { active = false; }
    };

    static constexpr int maxVoices = 32;
    std::array<StringVoice, maxVoices> voices;
    juce::dsp::StateVariableTPTFilter<float> bodyLow, bodyHigh;
    double currentSampleRate = 44100.0;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayoutInstance();
    void noteOn(int note, float velocity);
    void noteOff(int note);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzSteelAudioProcessor)
};
