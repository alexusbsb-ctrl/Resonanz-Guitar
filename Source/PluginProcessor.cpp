#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    constexpr float pi = 3.14159265358979323846f;
    float getParam(juce::AudioProcessorValueTreeState& state, const char* id)
    {
        return state.getRawParameterValue(id)->load();
    }
}

ResonanzSteelAudioProcessor::ResonanzSteelAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzSteelAudioProcessor::createParameterLayout()
{
    using P = juce::AudioProcessorValueTreeState;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back(std::make_unique<juce::AudioParameterFloat>("decay", "String Decay", juce::NormalisableRange<float>(0.80f, 0.9997f), 0.994f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("brightness", "Pick Brightness", juce::NormalisableRange<float>(0.05f, 1.0f), 0.62f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("body", "Body Resonance", juce::NormalisableRange<float>(0.0f, 1.0f), 0.65f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("stereo", "Stereo Width", juce::NormalisableRange<float>(0.0f, 1.0f), 0.55f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("output", "Output", juce::NormalisableRange<float>(-24.0f, 6.0f), -3.0f));
    return { p.begin(), p.end() };
}

void ResonanzSteelAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    for (auto& v : voices) v.delay.assign(static_cast<size_t>(sampleRate / 35.0) + 8, 0.0f);
    bodyLow.prepare({ sampleRate, static_cast<juce::uint32>(samplesPerBlock), 1 });
    bodyLow.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    bodyLow.setCutoffFrequency(180.0f);
    bodyHigh.prepare({ sampleRate, static_cast<juce::uint32>(samplesPerBlock), 1 });
    bodyHigh.setType(juce::dsp::StateVariableTPTFilterType::bandpass);
    bodyHigh.setCutoffFrequency(115.0f);
    bodyHigh.setResonance(0.7f);
}

bool ResonanzSteelAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ResonanzSteelAudioProcessor::StringVoice::start(int midiNote, float vel, double sr,
                                                      float decay, float brightness, float stereoPan)
{
    note = midiNote; velocity = vel; damping = decay; pan = stereoPan;
    const double frequency = juce::MidiMessage::getMidiNoteInHertz(midiNote);
    delayLength = juce::jlimit(2, static_cast<int>(delay.size()) - 2,
                               static_cast<int>(sr / frequency));
    writePos = 0; lowpass = 0.0f; last = 0.0f; age = 0; active = true;

    // Pluck position changes the harmonic spectrum; a short noise burst excites the string.
    const int pluckWidth = juce::jlimit(2, delayLength / 2,
                                        static_cast<int>(delayLength * (0.08f + 0.38f * (1.0f - brightness))));
    juce::Random random;
    for (int i = 0; i < delayLength; ++i)
    {
        const float envelope = (i < pluckWidth) ? (1.0f - static_cast<float>(i) / pluckWidth) : 0.0f;
        delay[static_cast<size_t>(i)] = (random.nextFloat() * 2.0f - 1.0f) * envelope * (0.5f + 0.5f * brightness);
    }
    // Tiny deterministic asymmetry avoids an overly sterile loop.
    delay[static_cast<size_t>(pluckWidth % delayLength)] += 0.15f;
}

float ResonanzSteelAudioProcessor::StringVoice::tick()
{
    if (!active || delayLength < 2) return 0.0f;
    const int readPos = (writePos + 1) % delayLength;
    const float current = delay[static_cast<size_t>(readPos)];
    const float next = delay[static_cast<size_t>((readPos + 1) % delayLength)];

    // Averaging filter models frequency-dependent string loss; feedback controls decay.
    lowpass = 0.5f * (current + next);
    const float dispersion = 0.985f * lowpass + 0.015f * last;
    last = dispersion;
    delay[static_cast<size_t>(writePos)] = dispersion * damping;
    writePos = (writePos + 1) % delayLength;

    if (++age > 8 && std::abs(dispersion) < 0.000002f) active = false;
    return dispersion * velocity;
}

void ResonanzSteelAudioProcessor::noteOn(int note, float velocity)
{
    const float decay = getParam(parameters, "decay");
    const float brightness = getParam(parameters, "brightness");
    const float width = getParam(parameters, "stereo");
    auto* voice = &voices[0];
    for (auto& v : voices)
        if (!v.active) { voice = &v; break; }
    if (voice->active)
        for (auto& v : voices) if (v.age > voice->age) voice = &v;

    const float pan = (static_cast<float>(note % 12) / 11.0f - 0.5f) * width;
    voice->start(note, velocity, currentSampleRate, decay, brightness, pan);
}

void ResonanzSteelAudioProcessor::noteOff(int note)
{
    // Natural string release is retained; note-off only shortens the sustain slightly.
    for (auto& v : voices)
        if (v.active && v.note == note) v.damping = juce::jmin(v.damping, 0.985f);
}

void ResonanzSteelAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    keyboardState.processNextMidiBuffer(midi, 0, buffer.getNumSamples(), true);
    buffer.clear();
    const int channels = getTotalNumOutputChannels();
    const float body = getParam(parameters, "body");
    const float gain = juce::Decibels::decibelsToGain(getParam(parameters, "output"));

    auto event = midi.cbegin();
    const auto eventEnd = midi.cend();
    for (int s = 0; s < buffer.getNumSamples(); ++s)
    {
        while (event != eventEnd)
        {
            const auto metadata = *event;
            if (metadata.samplePosition > s)
                break;

            // JUCE 8 exposes MidiMessageMetadata, not the old pair<sample, message>.
            if (metadata.samplePosition == s)
            {
                const auto& message = metadata.getMessage();
                if (message.isNoteOn())
                    noteOn(message.getNoteNumber(), message.getFloatVelocity());
                else if (message.isNoteOff())
                    noteOff(message.getNoteNumber());
            }
            ++event;
        }

        float left = 0.0f, right = 0.0f;
        for (auto& v : voices)
        {
            if (!v.active) continue;
            const float sample = v.tick();
            const float l = std::sqrt(0.5f * (1.0f - v.pan));
            const float r = std::sqrt(0.5f * (1.0f + v.pan));
            left += sample * l;
            right += sample * r;
        }

        // A pair of broad resonances approximates the wooden soundboard response.
        const float mono = 0.5f * (left + right);
        const float low = bodyLow.processSample(0, mono);
        const float mid = bodyHigh.processSample(0, mono);
        const float resonantBody = mono + body * (0.55f * low + 1.8f * mid);
        left = (left + body * resonantBody * 0.35f) * gain * 0.22f;
        right = (right + body * resonantBody * 0.35f) * gain * 0.22f;
        if (channels > 0) buffer.setSample(0, s, left);
        if (channels > 1) buffer.setSample(1, s, right);
    }
}

juce::AudioProcessorEditor* ResonanzSteelAudioProcessor::createEditor()
{
    return new ResonanzSteelAudioProcessorEditor(*this);
}

void ResonanzSteelAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}
void ResonanzSteelAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ResonanzSteelAudioProcessor();
}
