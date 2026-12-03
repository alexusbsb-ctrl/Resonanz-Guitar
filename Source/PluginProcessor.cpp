#include "PluginProcessor.h"
#include "PluginEditor.h"

const std::vector<Preset>& ResonanzProcessor::presets()
{
    //            name                      mdl decay bright pick  hard  body  size  detune rev  gain
    static const std::vector<Preset> p {
        { "Taylor 814ce Studio",          0, 0.60f, 0.70f, 0.14f, 0.60f, 0.60f, 1.00f, 0.30f, 0.20f, 0.70f },
        { "Taylor Sparkle Strum",         0, 0.55f, 0.88f, 0.10f, 0.85f, 0.50f, 1.05f, 0.45f, 0.25f, 0.65f },
        { "Taylor Fingerstyle Intimo",    0, 0.70f, 0.50f, 0.22f, 0.35f, 0.65f, 1.00f, 0.25f, 0.30f, 0.75f },
        { "Taylor Baby Parlor",           0, 0.45f, 0.75f, 0.16f, 0.60f, 0.55f, 1.18f, 0.35f, 0.15f, 0.70f },
        { "Taylor Hall Shimmer",          0, 0.85f, 0.80f, 0.12f, 0.55f, 0.55f, 0.98f, 0.60f, 0.55f, 0.65f },
        { "Martin D-28 Dreadnought",      1, 0.65f, 0.55f, 0.15f, 0.65f, 0.75f, 0.95f, 0.30f, 0.20f, 0.70f },
        { "Martin HD-28 Bluegrass",       1, 0.55f, 0.70f, 0.09f, 0.90f, 0.70f, 0.95f, 0.40f, 0.12f, 0.65f },
        { "Martin 000-18 Vintage",        1, 0.60f, 0.45f, 0.20f, 0.45f, 0.65f, 1.05f, 0.25f, 0.25f, 0.75f },
        { "Martin OM Fingerpicker",       1, 0.75f, 0.52f, 0.24f, 0.30f, 0.70f, 1.02f, 0.30f, 0.30f, 0.75f },
        { "Martin Deep Ballad",           1, 0.90f, 0.40f, 0.18f, 0.40f, 0.85f, 0.88f, 0.50f, 0.50f, 0.65f },
    };
    return p;
}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "model", 1 }, "Model", StringArray { "Taylor", "Martin" }, 0));
    auto add = [&] (const char* id, const char* name, float lo, float hi, float def)
    { v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi), def)); };
    add ("decay", "Sustain", 0.f, 1.f, 0.6f);
    add ("bright", "Brilho", 0.f, 1.f, 0.7f);
    add ("pick", "Posicao Palheta", 0.05f, 0.5f, 0.14f);
    add ("hard", "Ataque", 0.f, 1.f, 0.6f);
    add ("body", "Corpo", 0.f, 1.f, 0.6f);
    add ("size", "Tamanho Corpo", 0.8f, 1.2f, 1.f);
    add ("detune", "Chorus Cordas", 0.f, 1.f, 0.3f);
    add ("reverb", "Ambiencia", 0.f, 1.f, 0.2f);
    add ("gain", "Volume", 0.f, 1.f, 0.7f);
    return { v.begin(), v.end() };
}

ResonanzProcessor::ResonanzProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < 12; ++i) synth.addVoice (new GuitarVoice (vp));
    synth.addSound (new GuitarSound());
    setCurrentProgram (0);
}

bool ResonanzProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ResonanzProcessor::prepareToPlay (double sr, int block)
{
    synth.setCurrentPlaybackSampleRate (sr);
    body.prepare (sr, 2); lastModel = -1;
    reverb.prepare ({ sr, (juce::uint32) block, 2 });
}

void ResonanzProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buf.clear();
    keyboardState.processNextMidiBuffer (midi, 0, buf.getNumSamples(), true);

    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    vp.model = (int) g ("model"); vp.decay = g ("decay"); vp.brightness = g ("bright");
    vp.pickPos = g ("pick"); vp.pickHardness = g ("hard"); vp.body = g ("body");
    vp.bodySize = g ("size"); vp.detune = g ("detune");

    if (vp.model != lastModel || vp.bodySize != lastSize)
    {
        body.update (vp.model == 0 ? kTaylor : kMartin, vp.bodySize);
        lastModel = vp.model; lastSize = vp.bodySize;
    }

    synth.renderNextBlock (buf, midi, 0, buf.getNumSamples());
    body.process (buf, vp.body);

    juce::Reverb::Parameters rp; rp.roomSize = 0.55f; rp.damping = 0.45f;
    rp.wetLevel = g ("reverb") * 0.45f; rp.dryLevel = 1.f - g ("reverb") * 0.3f; rp.width = 1.f;
    reverb.setParameters (rp);
    juce::dsp::AudioBlock<float> blk (buf);
    reverb.process (juce::dsp::ProcessContextReplacing<float> (blk));

    const float gain = juce::Decibels::decibelsToGain (-24.f + 30.f * g ("gain"));
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
        auto* d = buf.getWritePointer (ch);
        for (int i = 0; i < buf.getNumSamples(); ++i) d[i] = std::tanh (d[i] * gain);
    }
}

int ResonanzProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String ResonanzProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? presets()[(size_t) i].name : ""; }

void ResonanzProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    const auto& p = presets()[(size_t) i];
    auto set = [this] (const char* id, float v)
    { if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
    set ("model", (float) p.model); set ("decay", p.decay); set ("bright", p.bright);
    set ("pick", p.pickPos); set ("hard", p.hardness); set ("body", p.body);
    set ("size", p.size); set ("detune", p.detune); set ("reverb", p.reverb); set ("gain", p.gain);
}

void ResonanzProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void ResonanzProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.isValid()) { apvts.replaceState (t); currentProgram = t.getProperty ("program", 0); }
    }
}

juce::AudioProcessorEditor* ResonanzProcessor::createEditor() { return new ResonanzEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzProcessor(); }
