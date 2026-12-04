/*
    Resonanz Steel — physical modelling acoustic guitar
    GuitarBody.h — radiating body / soundboard model.

    The guitar body is a set of lightly damped resonances (Helmholtz air mode,
    top and back plate modes, higher structural modes). Each mode is a
    constant-peak-gain band-pass biquad with its own frequency, Q, level and
    stereo position, so the body has width without any artificial chorusing.

    Pure C++ (no JUCE).
*/
#pragma once

#include <algorithm>
#include <cmath>

namespace resonanz
{

class GuitarBody
{
public:
    static constexpr int numModes = 12;

    void prepare (double sampleRate) noexcept
    {
        sr = (float) sampleRate;
        reset();
        updateCoefficients();
    }

    void reset() noexcept
    {
        for (auto& m : modes)
            m.reset();

        airL = airR = 0.0f;
    }

    void setCharacter (float c) noexcept
    {
        c = std::clamp (c, 0.0f, 1.0f);
        if (std::fabs (c - character) < 1.0e-4f)
            return;

        character = c;
        updateCoefficients();
    }

    void process (float in, float& outL, float& outR) noexcept
    {
        // A tiny bit of top-plate compression: real soundboards are not
        // perfectly linear, and this keeps loud chords from getting brittle.
        const float drive = std::tanh (in * 1.15f);

        float l = 0.0f, r = 0.0f;

        for (int i = 0; i < numModes; ++i)
        {
            const float y = modes[i].process (drive) * gains[i];
            l += y * panL[i];
            r += y * panR[i];
        }

        // gentle top-end roll-off of the radiation
        airL += airCoef * (l - airL);
        airR += airCoef * (r - airR);

        outL = airL;
        outR = airR;
    }

private:
    struct Biquad
    {
        float b0 = 1.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void reset() noexcept { z1 = z2 = 0.0f; }

        void setBandPass (float freq, float q, float sampleRate) noexcept
        {
            const float w = 6.28318530718f * freq / sampleRate;
            const float cw = std::cos (w);
            const float alpha = std::sin (w) / (2.0f * std::max (q, 0.1f));
            const float a0 = 1.0f + alpha;

            b0 = alpha / a0;
            b2 = -alpha / a0;
            a1 = (-2.0f * cw) / a0;
            a2 = (1.0f - alpha) / a0;
        }

        float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = -a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    void updateCoefficients() noexcept
    {
        // Reference resonances of a steel-string dreadnought / OM body.
        static constexpr float baseFreq[numModes] =
            { 102.0f, 190.0f, 278.0f, 392.0f, 505.0f, 640.0f,
              780.0f,  940.0f, 1150.0f, 1400.0f, 1760.0f, 2250.0f };

        static constexpr float baseQ[numModes] =
            { 11.0f, 13.0f, 15.0f, 17.0f, 19.0f, 21.0f,
              24.0f, 26.0f, 29.0f, 32.0f, 35.0f, 38.0f };

        static constexpr float baseGain[numModes] =
            { 1.00f, 0.78f, 0.62f, 0.50f, 0.40f, 0.33f,
              0.27f, 0.22f, 0.18f, 0.14f, 0.11f, 0.08f };

        static constexpr float basePan[numModes] =
            { 0.00f, -0.18f, 0.14f, -0.10f, 0.16f, -0.20f,
              0.12f, -0.14f, 0.18f, -0.12f, 0.10f, 0.00f };

        // character: 0 = small body (GS Mini / parlour), 1 = large rosewood
        // dreadnought. The range is deliberately wide so the eight factory
        // voices are clearly different instruments, not EQ variations.
        const float size = 0.70f + 0.60f * character;
        const float qScale = 0.65f + 0.70f * character;

        // one-pole radiation roll-off around 6 kHz
        airCoef = 1.0f - std::exp (-6.28318530718f * 6000.0f / sr);

        for (int i = 0; i < numModes; ++i)
        {
            const float f = std::min (baseFreq[i] * size, sr * 0.45f);
            modes[i].setBandPass (f, baseQ[i] * qScale, sr);
            gains[i] = baseGain[i];

            const float pan = basePan[i];
            const float angle = (pan + 1.0f) * 0.25f * 3.14159265359f;
            panL[i] = std::cos (angle) * 1.55f;
            panR[i] = std::sin (angle) * 1.55f;
        }
    }

    Biquad modes[numModes];
    float gains[numModes] {};
    float panL[numModes] {};
    float panR[numModes] {};
    float sr = 48000.0f;
    float character = 0.5f;
    float airL = 0.0f, airR = 0.0f;
    float airCoef = 0.5f;
};

} // namespace resonanz
