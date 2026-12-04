/*
    Resonanz Steel — physical modelling acoustic guitar
    PluginProcessor.h
*/
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_events/juce_events.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "Parameters.h"
#include "dsp/GuitarString.h"
#include "dsp/GuitarBody.h"
#include "dsp/Reverb.h"

class ResonanzAudioProcessor final : public juce::AudioProcessor,
                                    private juce::AsyncUpdater
{
public:
    static constexpr int numStrings = 6;

    ResonanzAudioProcessor();
    ~ResonanzAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }

    int getNumPrograms() override { return numPrograms; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    // ---- editor telemetry -------------------------------------------------
    float getStringEnergy (int index) const noexcept
    {
        return energies[(size_t) juce::jlimit (0, numStrings - 1, index)].load (std::memory_order_relaxed);
    }

    int getStringNote (int index) const noexcept
    {
        return stringNote[juce::jlimit (0, numStrings - 1, index)];
    }

private:
    struct PendingTrigger
    {
        int stringIndex = 0;
        int atSample = 0;
        int note = 60;
        float velocity = 0.8f;
        bool done = false;
    };

    int chooseString (int midiNote) const;
    float frequencyOf (int midiNote) const;
    void triggerString (int stringIndex, int note, float velocity);
    void releaseNote (int note);
    void applyProgram (int index);
    void handleAsyncUpdate() override;
    void updateSympatheticTuning();

    resonanz::GuitarString strings[numStrings];
    resonanz::GuitarString sympatheticStrings[numStrings];
    resonanz::GuitarBody body;
    resonanz::Reverb reverb;

    std::array<std::atomic<float>, numStrings> energies {};
    int stringNote[numStrings] = { -1, -1, -1, -1, -1, -1 };
    bool keyDown[128] {};
    bool sustainPedal = false;
    float pitchBendSemitones = 0.0f;

    PendingTrigger pending[32];
    int numPending = 0;

    // cached raw parameter pointers
    std::atomic<float>* pPickPos = nullptr;
    std::atomic<float>* pPickHard = nullptr;
    std::atomic<float>* pDamping = nullptr;
    std::atomic<float>* pBrightness = nullptr;
    std::atomic<float>* pInharm = nullptr;
    std::atomic<float>* pBody = nullptr;
    std::atomic<float>* pBodyChar = nullptr;
    std::atomic<float>* pSympathetic = nullptr;
    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pWidth = nullptr;
    std::atomic<float>* pReverb = nullptr;
    std::atomic<float>* pStrum = nullptr;
    std::atomic<float>* pVelSens = nullptr;
    std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pTuning = nullptr;
    std::atomic<float>* pCapo = nullptr;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outputGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> reverbMix;

    double currentSampleRate = 48000.0;
    float couplingState = 0.0f;
    int lastTuning = -1, lastCapo = -1;
    int currentProgram = 0;
    std::atomic<int> pendingProgram { -1 };

    static constexpr int numPrograms = 8;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzAudioProcessor)
};
