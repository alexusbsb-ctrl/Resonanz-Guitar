#include "GuitarVoice.h"

void StringWaveguide::prepare (double sr)
{
    sampleRate = sr;
    line.assign ((size_t) (sr / 20.0) + 8, 0.f);
    writePos = 0;
}

void StringWaveguide::excite (float freq, const VoiceParams& p, float velocity, juce::Random& rng)
{
    const auto& m = p.model == 0 ? kTaylor : kMartin;

    // Dispersion allpass (steel stiffness) adds a small phase delay — compensate.
    dispCoef = -m.dispersion * (0.5f + 0.5f * (float) juce::jlimit (0.0, 1.0, freq / 1000.0));
    const float dispDelay = (1.f - dispCoef) / (1.f + dispCoef);

    // Loss filter: one-pole low-pass, cutoff from model + brightness.
    const float cutoff = juce::jlimit (500.f, (float) sampleRate * 0.45f,
                                       m.stringLossHz * (0.35f + 1.3f * p.brightness) * (0.6f + 0.4f * velocity));
    lpCoef = std::exp (-juce::MathConstants<float>::twoPi * cutoff / (float) sampleRate);
    const float lpDelay = lpCoef / (1.f - lpCoef) * 0.5f; // approx group delay at low freqs

    const float period = (float) sampleRate / freq - dispDelay - lpDelay * 0.15f;
    length = juce::jlimit (2, (int) line.size() - 2, (int) std::floor (period - 0.5f));
    frac = period - (float) length;
    apCoef = (1.f - frac) / (1.f + frac);
    apState = lpState = dispState = 0.f;

    // Decay time (T60) from 0.8 s to 14 s, shorter for high notes.
    const float t60 = (0.8f + 13.f * p.decay * p.decay) * std::pow (110.f / freq, 0.35f);
    feedback = std::pow (0.001f, 1.f / (t60 * freq));
    extraLoss = 0.f;

    // Excitation: filtered noise burst (pick) shaped by hardness.
    std::fill (line.begin(), line.end(), 0.f);
    float s = 0.f;
    const float pickLP = 0.15f + 0.8f * p.pickHardness;
    std::vector<float> exc ((size_t) length);
    for (int i = 0; i < length; ++i)
    {
        float n = rng.nextFloat() * 2.f - 1.f;
        s += pickLP * (n - s);
        float win = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) length);
        exc[(size_t) i] = s * (0.4f + 0.6f * win) * velocity;
    }
    // Pick-position comb: subtract delayed copy (nodes at multiples of 1/pickPos).
    const int pickDelay = juce::jmax (1, (int) (p.pickPos * (float) length));
    for (int i = 0; i < length; ++i)
    {
        float d = i >= pickDelay ? exc[(size_t) (i - pickDelay)] : 0.f;
        line[(size_t) i] = exc[(size_t) i] - d;
    }
    writePos = length;
    energy = 1.f;
}

float StringWaveguide::process()
{
    const int size = (int) line.size();
    int readPos = writePos - length; if (readPos < 0) readPos += size;
    float x = line[(size_t) readPos];

    // Fractional delay allpass
    float y = apCoef * x + apState; apState = x - apCoef * y;
    // Dispersion allpass
    float d = dispCoef * y + dispState; dispState = y - dispCoef * d;
    // Loss low-pass
    lpState = (1.f - lpCoef) * d + lpCoef * lpState;
    float out = lpState * feedback * (1.f - extraLoss);

    line[(size_t) writePos] = out;
    if (++writePos >= size) writePos = 0;
    energy = 0.9995f * energy + 0.0005f * out * out * 50.f;
    return x;
}

void GuitarVoice::setCurrentPlaybackSampleRate (double sr)
{
    SynthesiserVoice::setCurrentPlaybackSampleRate (sr);
    if (sr > 0) { polA.prepare (sr); polB.prepare (sr); }
}

void GuitarVoice::startNote (int note, float vel, juce::SynthesiserSound*, int)
{
    const float f = (float) juce::MidiMessage::getMidiNoteInHertz (note);
    const float cents = 0.5f + 3.f * params.detune;
    polA.excite (f, params, vel, rng);
    polB.excite (f * std::pow (2.f, cents / 1200.f), params, vel * 0.7f, rng);
    releasing = false; releaseGain = 1.f; silentCount = 0;
}

void GuitarVoice::stopNote (float, bool allowTail)
{
    if (! allowTail) { clearCurrentNote(); return; }
    releasing = true;
    polA.damp (0.004f); polB.damp (0.004f); // finger/palm damping
}

void GuitarVoice::renderNextBlock (juce::AudioBuffer<float>& buf, int start, int num)
{
    if (! isVoiceActive()) return;
    auto* L = buf.getWritePointer (0);
    auto* R = buf.getNumChannels() > 1 ? buf.getWritePointer (1) : nullptr;
    for (int i = 0; i < num; ++i)
    {
        float a = polA.process(), b = polB.process();
        if (releasing) releaseGain *= 0.99985f;
        a *= releaseGain * 0.5f; b *= releaseGain * 0.5f;
        L[start + i] += a + 0.6f * b;
        if (R) R[start + i] += 0.6f * a + b;
    }
    if ((polA.isSilent() && polB.isSilent()) || releaseGain < 0.0005f) clearCurrentNote();
}

void BodyResonator::prepare (double sr, int) { sampleRate = sr; for (auto& ch : filters) for (auto& f : ch) f.reset(); }

void BodyResonator::update (const GuitarModel& m, float size)
{
    for (size_t i = 0; i < m.modes.size(); ++i)
    {
        const auto& md = m.modes[i];
        float f = juce::jlimit (30.f, (float) sampleRate * 0.45f, md.freq / size);
        auto c = juce::IIRCoefficients::makeBandPass (sampleRate, f, md.q);
        for (auto& ch : filters) ch[i].setCoefficients (c);
        gains[i] = md.gain;
    }
}

void BodyResonator::process (juce::AudioBuffer<float>& buf, float mix)
{
    const int n = buf.getNumSamples();
    for (int ch = 0; ch < juce::jmin (2, buf.getNumChannels()); ++ch)
    {
        auto* d = buf.getWritePointer (ch);
        for (int i = 0; i < n; ++i)
        {
            float dry = d[i], wet = 0.f;
            for (size_t k = 0; k < 6; ++k) wet += gains[k] * filters[(size_t) ch][k].processSingleSampleRaw (dry);
            d[i] = dry * (1.f - 0.5f * mix) + wet * mix * 1.6f;
        }
    }
}
