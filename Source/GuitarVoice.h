#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "GuitarModel.h"

struct VoiceParams
{
    int   model = 0;          // 0 Taylor, 1 Martin
    float decay = 0.6f;       // 0..1
    float brightness = 0.6f;  // 0..1
    float pickPos = 0.15f;    // 0.05..0.5
    float pickHardness = 0.6f;// 0..1
    float body = 0.6f;        // 0..1 body resonance mix
    float bodySize = 1.0f;    // 0.8..1.2
    float detune = 0.3f;      // polarization detune 0..1
};

class GuitarSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

// Extended Karplus-Strong digital waveguide with two polarisations,
// dispersion allpass, fractional-delay tuning and pick-position comb.
class StringWaveguide
{
public:
    void prepare (double sr);
    void excite (float freq, const VoiceParams& p, float velocity, juce::Random& rng);
    float process();
    void damp (float amount) { extraLoss = amount; }
    bool isSilent() const { return energy < 1.0e-6f; }
private:
    std::vector<float> line;
    int writePos = 0, length = 2;
    float frac = 0.f, apState = 0.f, apCoef = 0.f;
    float lpState = 0.f, lpCoef = 0.5f, feedback = 0.99f;
    float dispState = 0.f, dispCoef = 0.f;
    float extraLoss = 0.f, energy = 0.f;
    double sampleRate = 44100.0;
};

class GuitarVoice : public juce::SynthesiserVoice
{
public:
    explicit GuitarVoice (const VoiceParams& shared) : params (shared) {}
    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<GuitarSound*> (s) != nullptr; }
    void startNote (int note, float vel, juce::SynthesiserSound*, int) override;
    void stopNote (float, bool allowTail) override;
    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}
    void renderNextBlock (juce::AudioBuffer<float>&, int start, int num) override;
    void setCurrentPlaybackSampleRate (double sr) override;
private:
    const VoiceParams& params;
    StringWaveguide polA, polB;
    juce::Random rng;
    bool releasing = false;
    float releaseGain = 1.f;
    int silentCount = 0;
};

// Shared body resonator (parallel modal filter bank) applied on the mix.
class BodyResonator
{
public:
    void prepare (double sr, int channels);
    void update (const GuitarModel& m, float size);
    void process (juce::AudioBuffer<float>& buf, float mix);
private:
    double sampleRate = 44100.0;
    std::array<std::array<juce::IIRFilter, 6>, 2> filters;
    std::array<float, 6> gains {};
};
