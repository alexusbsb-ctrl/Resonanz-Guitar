/*
    Resonanz Steel — physical modelling acoustic guitar
    GuitarString.h — digital waveguide string model.

    Pure C++ (no JUCE) so it can be unit-tested offline.

    Model
    -----
    A single string is a feedback delay line ("digital waveguide"):

        excitation -> (+) -> delay line -> loop filter -> dispersion -> gain -> (+)
                       ^                                                        |
                       +--------------------------------------------------------+

    * The excitation is written into the delay line as an initial displacement
      shaped by pluck position and pick hardness (classic extended Karplus-Strong).
    * A one-pole low-pass in the loop gives frequency dependent damping
      (brightness / "air" of the string).
    * A first-order all-pass adds slight inharmonicity (string stiffness).
    * Loop gain is derived from the requested T60 so decay time is musical
      rather than arbitrary.
    * The exact phase delay of both filters is compensated when computing the
      loop length, so tuning stays accurate across the whole range.
*/
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace resonanz
{

class GuitarString
{
public:
    void prepare (double sampleRate) noexcept
    {
        sr = (float) sampleRate;

        int n = 1;
        while (n < (int) (sr * 0.10f)) // room for ~10 Hz
            n <<= 1;

        buffer.assign ((size_t) n, 0.0f);
        mask = n - 1;
        writePos = 0;

        // per-sample release coefficient (~140 ms to silence once damped)
        releaseCoef = std::exp (-6.907755f / (0.14f * sr));

        reset();
        updateLoop();
    }

    void reset() noexcept
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        writePos = 0;
        lpState = 0.0f;
        apX1 = apY1 = 0.0f;
        dcX = dcY = 0.0f;
        coupling = 0.0f;
        releaseGain = 1.0f;
        releasing = false;
        energy = 0.0f;
        rng = 0x9E3779B9u;
    }

    void setFrequency (float hz) noexcept
    {
        hz = std::clamp (hz, 25.0f, sr * 0.45f);
        if (std::fabs (hz - frequency) < 1.0e-4f)
            return;

        frequency = hz;
        updateLoop();
    }

    void setDampingSeconds (float seconds) noexcept
    {
        seconds = std::clamp (seconds, 0.4f, 40.0f);
        if (std::fabs (seconds - t60) < 1.0e-4f)
            return;

        t60 = seconds;
        updateLoop();
    }

    void setBrightness (float b) noexcept
    {
        b = std::clamp (b, 0.0f, 1.0f);
        if (std::fabs (b - brightness) < 1.0e-4f)
            return;

        brightness = b;
        updateLoop();
    }

    void setInharmonicity (float i) noexcept
    {
        i = std::clamp (i, 0.0f, 1.0f);
        if (std::fabs (i - inharmonicity) < 1.0e-4f)
            return;

        inharmonicity = i;
        updateLoop();
    }

    /** Excite the string. velocity 0..1, pickPosition 0..0.5 (fraction of
        the string length), hardness 0..1 (soft fingertip .. hard pick). */
    void trigger (float velocity, float pickPosition, float hardness) noexcept
    {
        releasing = false;
        releaseGain = 1.0f;

        const int D = std::max (8, (int) std::floor (delaySamples));

        // Damp whatever is still ringing on this string so a re-picked note
        // does not double in level.
        for (auto& s : buffer)
            s *= 0.25f;

        const float p = std::clamp (pickPosition, 0.02f, 0.48f);
        const float smooth = std::clamp (0.92f - 0.87f * hardness, 0.04f, 0.94f);
        const float noiseAmt = 0.035f * (0.25f + hardness);

        float prev = 0.0f;
        float sum = 0.0f;

        for (int k = 1; k <= D; ++k)
        {
            const float x = (float) k / (float) D;

            // triangular plucked shape, peak at the plucking point
            const float tri = (x < p) ? (x / p) : ((1.0f - x) / (1.0f - p));

            // rounding of the pluck corner = pick contact width
            prev += (1.0f - smooth) * (tri - prev);

            const float noise = (nextNoise() * 2.0f - 1.0f) * noiseAmt;
            const float v = prev + noise;

            buffer[(size_t) ((writePos - k) & mask)] = v;
            sum += v;
        }

        // remove DC so the loop never drifts
        const float dc = sum / (float) D;
        for (int k = 1; k <= D; ++k)
            buffer[(size_t) ((writePos - k) & mask)] -= dc;

        const float amp = 0.55f * std::clamp (velocity, 0.0f, 1.0f);
        for (int k = 1; k <= D; ++k)
            buffer[(size_t) ((writePos - k) & mask)] *= amp;

        // small pick transient (the "click" of the plectrum)
        buffer[(size_t) ((writePos - 1) & mask)] += noiseAmt * 2.0f * amp;
    }

    void release() noexcept
    {
        releasing = true;
    }

    void mute() noexcept
    {
        releasing = true;
        releaseGain = std::min (releaseGain, 0.35f);
    }

    /** Sympathetic / body-to-string coupling, consumed on the next sample. */
    void addCoupling (float x) noexcept
    {
        coupling += x;
    }

    float process() noexcept
    {
        const float raw = readDelay (delaySamples);

        // one-pole low-pass (frequency dependent damping)
        lpState = (1.0f - lpCoef) * raw + lpCoef * lpState;
        float s = lpState;

        // first-order all-pass (string stiffness / inharmonicity)
        const float ap = apCoef * s + apX1 - apCoef * apY1;
        apX1 = s;
        apY1 = ap;
        s = ap;

        float y = s * loopGain;

        if (releasing)
        {
            y *= releaseGain;
            releaseGain *= releaseCoef;

            if (releaseGain < 1.0e-4f)
            {
                releaseGain = 1.0e-4f;
                releasing = false;
            }
        }

        y += coupling;
        coupling = 0.0f;

        buffer[(size_t) writePos] = y;
        writePos = (writePos + 1) & mask;

        // DC blocker on the output
        const float hp = raw - dcX + 0.9995f * dcY;
        dcX = raw;
        dcY = hp;

        energy += (std::fabs (hp) - energy) * 0.0008f;

        return hp;
    }

    float getEnergy() const noexcept { return energy; }
    float getFrequency() const noexcept { return frequency; }

private:
    static float allpassPhaseDelay (float coef, float omega) noexcept
    {
        if (omega < 1.0e-5f)
            return 0.0f;

        const float c = std::cos (omega);
        const float s = std::sin (omega);

        // H(e^jw) = (coef + e^-jw) / (1 + coef e^-jw)
        const float nr = coef + c, ni = -s;
        const float dr = 1.0f + coef * c, di = -coef * s;

        const float phi = std::atan2 (ni, nr) - std::atan2 (di, dr);
        const float d = -phi / omega;

        return (d > 0.0f && d < 4.0f) ? d : 0.0f;
    }

    void updateLoop() noexcept
    {
        const float period = sr / frequency;
        const float omega = 6.28318530718f * frequency / sr;

        // 0 = open/bright, 1 = heavily damped high end
        lpCoef = std::clamp (0.05f + 0.80f * (1.0f - brightness), 0.03f, 0.90f);

        const float lpDelay = (omega > 1.0e-4f)
                                ? std::atan2 (lpCoef * std::sin (omega),
                                              1.0f - lpCoef * std::cos (omega)) / omega
                                : lpCoef / (1.0f - lpCoef);

        apCoef = -0.34f * inharmonicity;
        const float apDelay = allpassPhaseDelay (apCoef, omega);

        delaySamples = std::clamp (period - lpDelay - apDelay,
                                   4.0f, (float) (mask - 4));

        loopGain = std::exp (-6.907755278f * delaySamples / (t60 * sr));
        loopGain = std::min (loopGain, 0.99995f);
    }

    float readDelay (float delay) const noexcept
    {
        float pos = (float) writePos - delay;

        while (pos < 0.0f)
            pos += (float) (mask + 1);

        const int i = (int) pos;
        const float f = pos - (float) i;

        const float y0 = buffer[(size_t) ((i - 1) & mask)];
        const float y1 = buffer[(size_t) (i & mask)];
        const float y2 = buffer[(size_t) ((i + 1) & mask)];
        const float y3 = buffer[(size_t) ((i + 2) & mask)];

        // third-order Lagrange interpolation
        const float c0 = -f * (f - 1.0f) * (f - 2.0f) * (1.0f / 6.0f);
        const float c1 = (f + 1.0f) * (f - 1.0f) * (f - 2.0f) * 0.5f;
        const float c2 = -(f + 1.0f) * f * (f - 2.0f) * 0.5f;
        const float c3 = (f + 1.0f) * f * (f - 1.0f) * (1.0f / 6.0f);

        return c0 * y0 + c1 * y1 + c2 * y2 + c3 * y3;
    }

    float nextNoise() noexcept
    {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        return (float) (rng & 0x00FFFFFFu) / (float) 0x01000000u;
    }

    std::vector<float> buffer;
    int mask = 0, writePos = 0;
    float sr = 48000.0f;

    float frequency = 110.0f, t60 = 8.0f, brightness = 0.65f, inharmonicity = 0.35f;
    float delaySamples = 436.0f, loopGain = 0.999f;
    float lpCoef = 0.33f, lpState = 0.0f;
    float apCoef = -0.1f, apX1 = 0.0f, apY1 = 0.0f;
    float dcX = 0.0f, dcY = 0.0f;
    float coupling = 0.0f;
    float releaseGain = 1.0f, releaseCoef = 0.999f;
    bool releasing = false;
    float energy = 0.0f;
    std::uint32_t rng = 0x9E3779B9u;
};

} // namespace resonanz
