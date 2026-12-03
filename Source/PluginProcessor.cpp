#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout ResonanzProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&] (const char* id, const char* name, float def)
    { p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, 0.0f, 1.0f, def)); };
    add ("pluck", "Pluck Position", 0.15f);
    add ("bright", "Brightness", 0.6f);
    add ("decay", "Sustain", 0.6f);
    add ("damp", "Damping", 0.3f);
    add ("pickup", "Pickup Position", 0.2f);
    add ("body", "Body Resonance", 0.4f);
    add ("drive", "Drive", 0.35f);
    add ("tone", "Tone", 0.6f);
    add ("reverb", "Room", 0.2f);
    add ("volume", "Volume", 0.7f);
    return { p.begin(), p.end() };
}

ResonanzProcessor::ResonanzProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < 8; ++i) synth.addVoice (new GuitarVoice (gp));
    synth.addSound (new GuitarSound());
}

bool ResonanzProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto o = l.getMainOutputChannelSet();
    return o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono();
}

void ResonanzProcessor::prepareToPlay (double sampleRate, int block)
{
    sr = sampleRate;
    synth.setCurrentPlaybackSampleRate (sampleRate);
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) block, 1 };
    bodyL.prepare (spec); bodyR.prepare (spec); toneL.prepare (spec); toneR.prepare (spec);
    reverb.prepare ({ sampleRate, (juce::uint32) block, 2 });
    updateParams();
}

void ResonanzProcessor::updateParams()
{
    auto v = [&] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    gp.pluckPos = 0.05f + 0.45f * v ("pluck");
    gp.brightness = v ("bright");
    gp.decay = v ("decay");
    gp.damping = v ("damp");
    gp.pickupPos = 0.05f + 0.4f * v ("pickup");
    gp.body = v ("body");
    gp.drive = v ("drive");
    gp.tone = v ("tone");

    const float bodyGain = juce::Decibels::decibelsToGain (gp.body * 9.0f);
    auto c1 = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, 110.0, 1.2, bodyGain);
    auto c2 = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, 2400.0, 1.0, juce::Decibels::decibelsToGain (gp.body * 5.0f));
    *bodyL.get<0>().coefficients = *c1; *bodyR.get<0>().coefficients = *c1;
    *bodyL.get<1>().coefficients = *c2; *bodyR.get<1>().coefficients = *c2;
    auto t = juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, 1500.0 + gp.tone * 12000.0);
    *toneL.coefficients = *t; *toneR.coefficients = *t;

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.6f; rp.damping = 0.5f; rp.width = 1.0f;
    rp.wetLevel = v ("reverb") * 0.5f; rp.dryLevel = 1.0f;
    reverb.setParameters (rp);
}

void ResonanzProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    updateParams();
    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);
    buffer.clear();
    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

    const float drive = 1.0f + gp.drive * 25.0f;
    const float vol = apvts.getRawParameterValue ("volume")->load();
    float peak = 0.0f;
    for (int c = 0; c < buffer.getNumChannels(); ++c)
    {
        auto* d = buffer.getWritePointer (c);
        auto& body = c == 0 ? bodyL : bodyR;
        auto& tone = c == 0 ? toneL : toneR;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float x = d[i] * 0.6f;
            x = body.get<0>().processSample (x);
            x = body.get<1>().processSample (x);
            x = std::tanh (x * drive) / std::tanh (drive) * (gp.drive > 0.01f ? 1.0f : 1.0f); // amp saturation
            x = tone.processSample (x);
            d[i] = x * vol;
            peak = juce::jmax (peak, std::abs (d[i]));
        }
    }
    juce::dsp::AudioBlock<float> blk (buffer);
    if (buffer.getNumChannels() == 2) reverb.process (juce::dsp::ProcessContextReplacing<float> (blk));
    outputLevel.store (juce::jmax (peak, outputLevel.load() * 0.9f));
}

juce::AudioProcessorEditor* ResonanzProcessor::createEditor() { return new ResonanzEditor (*this); }

void ResonanzProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void ResonanzProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzProcessor(); }
