/*
    Luthier — physical modelling acoustic guitar
    PluginProcessor.cpp
*/
#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr int openStringsStandard[6] = { 40, 45, 50, 55, 59, 64 }; // E2 A2 D3 G3 B3 E4

    constexpr int tuningTable[6][6] =
    {
        { 40, 45, 50, 55, 59, 64 },   // Standard E
        { 38, 45, 50, 55, 59, 64 },   // Drop D
        { 38, 45, 50, 55, 57, 62 },   // DADGAD
        { 38, 43, 50, 55, 59, 62 },   // Open G  (D G D G B D)
        { 38, 45, 50, 54, 57, 62 },   // Open D
        { 39, 44, 49, 54, 58, 63 }    // Eb standard
    };

    constexpr float stringPan[6] = { -0.62f, -0.38f, -0.14f, 0.14f, 0.38f, 0.62f };

    struct PresetValue { const char* id; float value; };

    struct FactoryPreset
    {
        const char* name;
        PresetValue values[16];
    };

    const FactoryPreset factoryPresets[] =
    {
        { "Concert Nylon", {
            { ParamID::tuning, 0 }, { ParamID::capo, 0 }, { ParamID::pickPos, 0.18f },
            { ParamID::pickHard, 0.32f }, { ParamID::damping, 7.0f }, { ParamID::brightness, 0.48f },
            { ParamID::inharm, 0.18f }, { ParamID::body, 0.86f }, { ParamID::bodyChar, 0.42f },
            { ParamID::sympathetic, 0.28f }, { ParamID::drive, 0.08f }, { ParamID::width, 0.72f },
            { ParamID::reverb, 0.26f }, { ParamID::strum, 18.0f }, { ParamID::velSens, 0.70f },
            { ParamID::output, 0.0f } } },

        { "Bossa Nylon", {
            { ParamID::tuning, 0 }, { ParamID::capo, 0 }, { ParamID::pickPos, 0.28f },
            { ParamID::pickHard, 0.22f }, { ParamID::damping, 6.0f }, { ParamID::brightness, 0.42f },
            { ParamID::inharm, 0.15f }, { ParamID::body, 0.92f }, { ParamID::bodyChar, 0.38f },
            { ParamID::sympathetic, 0.35f }, { ParamID::drive, 0.05f }, { ParamID::width, 0.62f },
            { ParamID::reverb, 0.18f }, { ParamID::strum, 24.0f }, { ParamID::velSens, 0.78f },
            { ParamID::output, 0.0f } } },

        { "Steel Dreadnought", {
            { ParamID::tuning, 0 }, { ParamID::capo, 0 }, { ParamID::pickPos, 0.12f },
            { ParamID::pickHard, 0.86f }, { ParamID::damping, 11.0f }, { ParamID::brightness, 0.78f },
            { ParamID::inharm, 0.50f }, { ParamID::body, 0.72f }, { ParamID::bodyChar, 0.72f },
            { ParamID::sympathetic, 0.18f }, { ParamID::drive, 0.15f }, { ParamID::width, 0.78f },
            { ParamID::reverb, 0.20f }, { ParamID::strum, 12.0f }, { ParamID::velSens, 0.60f },
            { ParamID::output, 0.0f } } },

        { "Fingerstyle OM", {
            { ParamID::tuning, 0 }, { ParamID::capo, 0 }, { ParamID::pickPos, 0.21f },
            { ParamID::pickHard, 0.44f }, { ParamID::damping, 9.0f }, { ParamID::brightness, 0.62f },
            { ParamID::inharm, 0.38f }, { ParamID::body, 0.80f }, { ParamID::bodyChar, 0.55f },
            { ParamID::sympathetic, 0.30f }, { ParamID::drive, 0.10f }, { ParamID::width, 0.70f },
            { ParamID::reverb, 0.30f }, { ParamID::strum, 30.0f }, { ParamID::velSens, 0.80f },
            { ParamID::output, 0.0f } } },

        { "Ambient Bloom", {
            { ParamID::tuning, 2 }, { ParamID::capo, 0 }, { ParamID::pickPos, 0.30f },
            { ParamID::pickHard, 0.20f }, { ParamID::damping, 16.0f }, { ParamID::brightness, 0.55f },
            { ParamID::inharm, 0.30f }, { ParamID::body, 0.95f }, { ParamID::bodyChar, 0.60f },
            { ParamID::sympathetic, 0.55f }, { ParamID::drive, 0.20f }, { ParamID::width, 0.95f },
            { ParamID::reverb, 0.62f }, { ParamID::strum, 40.0f }, { ParamID::velSens, 0.85f },
            { ParamID::output, 0.0f } } },

        { "Muted Percussive", {
            { ParamID::tuning, 1 }, { ParamID::capo, 0 }, { ParamID::pickPos, 0.08f },
            { ParamID::pickHard, 0.95f }, { ParamID::damping, 2.5f }, { ParamID::brightness, 0.85f },
            { ParamID::inharm, 0.60f }, { ParamID::body, 0.55f }, { ParamID::bodyChar, 0.80f },
            { ParamID::sympathetic, 0.05f }, { ParamID::drive, 0.30f }, { ParamID::width, 0.50f },
            { ParamID::reverb, 0.12f }, { ParamID::strum, 6.0f }, { ParamID::velSens, 0.50f },
            { ParamID::output, 0.0f } } }
    };
}

LuthierAudioProcessor::LuthierAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createLuthierLayout())
{
    pPickPos     = apvts.getRawParameterValue (ParamID::pickPos);
    pPickHard    = apvts.getRawParameterValue (ParamID::pickHard);
    pDamping     = apvts.getRawParameterValue (ParamID::damping);
    pBrightness  = apvts.getRawParameterValue (ParamID::brightness);
    pInharm      = apvts.getRawParameterValue (ParamID::inharm);
    pBody        = apvts.getRawParameterValue (ParamID::body);
    pBodyChar    = apvts.getRawParameterValue (ParamID::bodyChar);
    pSympathetic = apvts.getRawParameterValue (ParamID::sympathetic);
    pDrive       = apvts.getRawParameterValue (ParamID::drive);
    pWidth       = apvts.getRawParameterValue (ParamID::width);
    pReverb      = apvts.getRawParameterValue (ParamID::reverb);
    pStrum       = apvts.getRawParameterValue (ParamID::strum);
    pVelSens     = apvts.getRawParameterValue (ParamID::velSens);
    pOutput      = apvts.getRawParameterValue (ParamID::output);
    pTuning      = apvts.getRawParameterValue (ParamID::tuning);
    pCapo        = apvts.getRawParameterValue (ParamID::capo);
}

void LuthierAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;

    for (auto& s : strings)
        s.prepare (sampleRate);

    for (auto& s : sympatheticStrings)
    {
        s.prepare (sampleRate);
        s.reset();
    }

    lastTuning = -1;
    lastCapo = -1;

    body.prepare (sampleRate);
    reverb.prepare (sampleRate);
    reverb.setParameters (0.55f, 0.35f);

    outputGain.reset (sampleRate, 0.05);
    outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));

    reverbMix.reset (sampleRate, 0.05);
    reverbMix.setCurrentAndTargetValue (pReverb->load());

    couplingState = 0.0f;
    numPending = 0;
    sustainPedal = false;
    pitchBendSemitones = 0.0f;

    for (auto& e : energies)
        e.store (0.0f);

    for (int i = 0; i < 128; ++i)
        keyDown[i] = false;

    for (int i = 0; i < numStrings; ++i)
        stringNote[i] = -1;

    // give the strings a sensible default pitch before the first note
    for (int i = 0; i < numStrings; ++i)
        strings[i].setFrequency (frequencyOf (openStringsStandard[i]));

    updateSympatheticTuning();
}

void LuthierAudioProcessor::releaseResources()
{
}

bool LuthierAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::disabled();
}

float LuthierAudioProcessor::frequencyOf (int midiNote) const
{
    return 440.0f * std::pow (2.0f, (float) (midiNote - 69) / 12.0f);
}

int LuthierAudioProcessor::chooseString (int midiNote) const
{
    const int tuningIndex = juce::jlimit (0, 5, (int) pTuning->load());
    const int capo = juce::jlimit (0, 7, (int) pCapo->load());

    int best = -1;
    int bestFret = 1000;

    for (int s = 0; s < numStrings; ++s)
    {
        const int fret = midiNote - tuningTable[tuningIndex][s] - capo;

        if (fret >= 0 && fret <= 15 && fret < bestFret)
        {
            bestFret = fret;
            best = s;
        }
    }

    if (best >= 0)
        return best;

    // out of range: use the string closest in pitch
    best = 0;
    int closest = 1000;

    for (int s = 0; s < numStrings; ++s)
    {
        const int distance = std::abs (midiNote - tuningTable[tuningIndex][s]);
        if (distance < closest)
        {
            closest = distance;
            best = s;
        }
    }

    return best;
}

void LuthierAudioProcessor::updateSympatheticTuning()
{
    const int tuningIndex = juce::jlimit (0, 5, (int) pTuning->load());
    const int capo = juce::jlimit (0, 7, (int) pCapo->load());

    if (tuningIndex == lastTuning && capo == lastCapo)
        return;

    lastTuning = tuningIndex;
    lastCapo = capo;

    for (int s = 0; s < numStrings; ++s)
    {
        sympatheticStrings[s].setDampingSeconds (9.0f);
        sympatheticStrings[s].setBrightness (0.78f);
        sympatheticStrings[s].setInharmonicity (0.22f);
        sympatheticStrings[s].setFrequency (frequencyOf (tuningTable[tuningIndex][s] + capo));
    }
}

void LuthierAudioProcessor::triggerString (int stringIndex, int note, float velocity)
{
    if (stringIndex < 0 || stringIndex >= numStrings)
        return;

    const float bendRatio = std::pow (2.0f, pitchBendSemitones / 12.0f);
    strings[stringIndex].setFrequency (frequencyOf (note) * bendRatio);

    const float sens = juce::jlimit (0.0f, 1.0f, pVelSens->load());
    const float amp = std::pow (juce::jlimit (0.0f, 1.0f, velocity), 1.0f + 1.4f * sens);

    const float hardness = juce::jlimit (0.0f, 1.0f,
                                         pPickHard->load() + 0.15f * (velocity - 0.5f));

    strings[stringIndex].trigger (amp, pPickPos->load(), hardness);
    stringNote[stringIndex] = note;
}

void LuthierAudioProcessor::releaseNote (int note)
{
    for (int s = 0; s < numStrings; ++s)
        if (stringNote[s] == note)
            strings[s].release();
}

void LuthierAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();

    buffer.clear();

    if (numSamples <= 0)
        return;

    // Keep strummed notes that are still waiting from the previous block: a
    // 60 ms strum spread is much longer than a typical 128-512 sample block.
    {
        int write = 0;

        for (int read = 0; read < numPending; ++read)
            if (! pending[read].done)
                pending[write++] = pending[read];

        numPending = write;
    }

    // on-screen keyboard (editor) and any other MidiKeyboardState source
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    // ---- parameters -------------------------------------------------------
    const float damping     = pDamping->load();
    const float brightness  = pBrightness->load();
    const float inharm      = pInharm->load();
    const float bodyAmount  = pBody->load();
    const float bodyChar    = pBodyChar->load();
    const float sympathetic = pSympathetic->load();
    const float drive       = pDrive->load();
    const float width       = pWidth->load();
    const float strumMs     = pStrum->load();

    for (auto& s : strings)
    {
        s.setDampingSeconds (damping);
        s.setBrightness (brightness);
        s.setInharmonicity (inharm);
    }

    updateSympatheticTuning();

    body.setCharacter (bodyChar);
    reverb.setParameters (0.45f + 0.45f * bodyAmount, 0.15f + 0.5f * (1.0f - brightness));

    outputGain.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    reverbMix.setTargetValue (pReverb->load());

    // ---- MIDI -------------------------------------------------------------
    struct CollectedNote { int note; float velocity; int offset; };
    std::array<CollectedNote, 16> collected {};
    int numCollected = 0;

    for (const auto metadata : midi)
    {
        const auto m = metadata.getMessage();
        const int offset = juce::jlimit (0, numSamples - 1, metadata.samplePosition);

        if (m.isNoteOn())
        {
            keyDown[juce::jlimit (0, 127, m.getNoteNumber())] = true;

            if (numCollected < (int) collected.size())
                collected[(size_t) numCollected++] = { m.getNoteNumber(), m.getFloatVelocity(), offset };
            else
                triggerString (chooseString (m.getNoteNumber()), m.getNoteNumber(), m.getFloatVelocity());
        }
        else if (m.isNoteOff())
        {
            const int note = juce::jlimit (0, 127, m.getNoteNumber());
            keyDown[note] = false;

            if (! sustainPedal)
                releaseNote (note);
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            for (int s = 0; s < numStrings; ++s)
                strings[s].release();

            for (int i = 0; i < 128; ++i)
                keyDown[i] = false;
        }
        else if (m.isPitchWheel())
        {
            const float bend = ((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f;
            const float newBend = bend * 2.0f;

            if (std::fabs (newBend - pitchBendSemitones) > 1.0e-4f)
            {
                pitchBendSemitones = newBend;

                for (int s = 0; s < numStrings; ++s)
                    if (stringNote[s] >= 0)
                        strings[s].setFrequency (frequencyOf (stringNote[s])
                                                 * std::pow (2.0f, pitchBendSemitones / 12.0f));
            }
        }
        else if (m.isController())
        {
            const int cc = m.getControllerNumber();
            const int value = m.getControllerValue();

            if (cc == 64)
            {
                const bool down = value >= 64;

                if (sustainPedal && ! down)
                {
                    for (int s = 0; s < numStrings; ++s)
                        if (stringNote[s] >= 0 && ! keyDown[stringNote[s]])
                            strings[s].release();
                }

                sustainPedal = down;
            }
            else if (cc == 1)
            {
                // mod wheel: progressively damps the strings
                const float amount = (float) value / 127.0f;

                if (amount > 0.95f)
                    for (auto& s : strings)
                        s.mute();
            }
            else if (cc == 123)
            {
                for (auto& s : strings)
                    s.release();
            }
        }
        else if (m.isProgramChange())
        {
            // applying a preset touches parameters and the UI, so it must not
            // happen on the audio thread
            pendingProgram.store (m.getProgramChangeNumber());
            triggerAsyncUpdate();
        }
    }

    // Chord detection for strumming: rank the notes of this block by pitch.
    if (numCollected > 1)
        std::sort (collected.begin(), collected.begin() + numCollected,
                   [] (const auto& a, const auto& b) { return a.note < b.note; });

    const float strumSamples = strumMs * 0.001f * (float) currentSampleRate;
    const int perNoteSamples = (int) (strumSamples * 0.4f);

    for (int i = 0; i < numCollected; ++i)
    {
        const int s = chooseString (collected[(size_t) i].note);

        if (numPending < 32)
        {
            auto& p = pending[numPending++];
            p.stringIndex = s;
            p.note = collected[(size_t) i].note;
            p.velocity = collected[(size_t) i].velocity;
            p.atSample = collected[(size_t) i].offset + i * perNoteSamples;
            p.done = false;

            // pre-tune so the first rendered sample is already at pitch
            strings[s].setFrequency (frequencyOf (p.note)
                                     * std::pow (2.0f, pitchBendSemitones / 12.0f));
        }
        else
        {
            triggerString (s, collected[(size_t) i].note, collected[(size_t) i].velocity);
        }
    }

    // ---- audio ------------------------------------------------------------
    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    const float symGain = 0.0035f * sympathetic;
    const float symMix = 1.8f * sympathetic;
    const float bodyGain = bodyAmount * 0.90f;
    const float dryGain = 1.0f - 0.55f * bodyAmount;
    const float driveGain = 1.0f + drive * 4.0f;
    const float makeup = 3.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        for (int p = 0; p < numPending; ++p)
        {
            if (! pending[p].done && pending[p].atSample <= n)
            {
                triggerString (pending[p].stringIndex, pending[p].note, pending[p].velocity);
                pending[p].done = true;
            }
        }

        float outs[numStrings];
        float sum = 0.0f;

        for (int s = 0; s < numStrings; ++s)
        {
            outs[s] = strings[s].process();
            sum += outs[s];
        }

        // Sympathetic resonance: the bridge drives a second, passive bank of
        // strings. The bank is feed-forward only (its output never returns to
        // the played strings), which is both physical and unconditionally
        // stable, even with very long decay times.
        couplingState += 0.16f * (sum - couplingState);

        float sympatheticOut[numStrings];

        for (int s = 0; s < numStrings; ++s)
        {
            sympatheticStrings[s].addCoupling (couplingState * symGain);
            sympatheticOut[s] = sympatheticStrings[s].process();
        }

        float dl = 0.0f, dr = 0.0f;

        for (int s = 0; s < numStrings; ++s)
        {
            const float pan = stringPan[s] * width;
            const float lGain = std::sqrt (0.5f * (1.0f - pan));
            const float rGain = std::sqrt (0.5f * (1.0f + pan));

            dl += (outs[s] + sympatheticOut[s] * symMix) * lGain;
            dr += (outs[s] + sympatheticOut[s] * symMix) * rGain;
        }

        float bodyL = 0.0f, bodyR = 0.0f;
        body.process (sum * 0.30f, bodyL, bodyR);

        float l = (dl * dryGain + bodyL * bodyGain) * makeup;
        float r = (dr * dryGain + bodyR * bodyGain) * makeup;

        // soundboard / preamp saturation (unity gain for small signals)
        l = std::tanh (l * driveGain) / driveGain;
        r = std::tanh (r * driveGain) / driveGain;

        float wetL = 0.0f, wetR = 0.0f;
        reverb.process (l, r, wetL, wetR);

        const float mix = reverbMix.getNextValue();
        l = l * (1.0f - mix * 0.85f) + wetL * mix * 0.55f;
        r = r * (1.0f - mix * 0.85f) + wetR * mix * 0.55f;

        const float g = outputGain.getNextValue();
        left[n]  = juce::jlimit (-1.0f, 1.0f, l * g);
        right[n] = juce::jlimit (-1.0f, 1.0f, r * g);
    }

    for (int p = 0; p < numPending; ++p)
        if (! pending[p].done)
            pending[p].atSample = juce::jmax (0, pending[p].atSample - numSamples);

    for (int s = 0; s < numStrings; ++s)
        energies[(size_t) s].store (strings[s].getEnergy(), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* LuthierAudioProcessor::createEditor()
{
    return new LuthierAudioProcessorEditor (*this);
}

void LuthierAudioProcessor::applyProgram (int index)
{
    index = juce::jlimit (0, numPrograms - 1, index);

    for (const auto& v : factoryPresets[index].values)
    {
        if (auto* p = apvts.getParameter (v.id))
            p->setValueNotifyingHost (p->convertTo0to1 (v.value));
    }

    currentProgram = index;
}

void LuthierAudioProcessor::handleAsyncUpdate()
{
    const int p = pendingProgram.exchange (-1);

    if (p >= 0)
        setCurrentProgram (p);
}

void LuthierAudioProcessor::setCurrentProgram (int index)
{
    applyProgram (index);
}

const juce::String LuthierAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= numPrograms)
        return {};

    return factoryPresets[index].name;
}

void LuthierAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        if (auto xml = state.createXml())
            copyXmlToBinary (*xml, destData);
    }
}

void LuthierAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LuthierAudioProcessor();
}
