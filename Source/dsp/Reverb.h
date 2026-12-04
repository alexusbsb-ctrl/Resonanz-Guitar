/*
    Resonanz Steel — physical modelling acoustic guitar
    Reverb.h — small, musical Schroeder/Freeverb-style room.

    Kept deliberately simple and deterministic: 8 damped comb filters in
    parallel into 4 series all-passes per channel, with a stereo offset.
    Pure C++ (no JUCE).
*/
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace resonanz
{

class Reverb
{
public:
    void prepare (double sampleRate) noexcept
    {
        static constexpr int combTune[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
        static constexpr int apTune[4]   = { 556, 441, 341, 225 };
        static constexpr int spread = 23;

        const double scale = sampleRate / 44100.0;

        for (int i = 0; i < 8; ++i)
        {
            const int n = std::max (8, (int) std::lround (combTune[i] * scale));
            combsL[i].setSize (n);
            combsR[i].setSize (n + std::max (1, (int) std::lround (spread * scale)));
        }

        for (int i = 0; i < 4; ++i)
        {
            const int n = std::max (8, (int) std::lround (apTune[i] * scale));
            apsL[i].setSize (n);
            apsR[i].setSize (n + std::max (1, (int) std::lround (spread * scale)));
        }

        feedback = 0.84f;
        damp = 0.28f;
    }

    void reset() noexcept
    {
        for (int i = 0; i < 8; ++i)
        {
            combsL[i].reset();
            combsR[i].reset();
        }

        for (int i = 0; i < 4; ++i)
        {
            apsL[i].reset();
            apsR[i].reset();
        }
    }

    /** size 0..1, damping 0..1 */
    void setParameters (float size, float damping) noexcept
    {
        feedback = 0.70f + 0.28f * std::clamp (size, 0.0f, 1.0f);
        damp = 0.05f + 0.75f * std::clamp (damping, 0.0f, 1.0f);
    }

    void process (float inL, float inR, float& outL, float& outR) noexcept
    {
        const float input = (inL + inR) * 0.5f * 0.035f;

        float l = 0.0f, r = 0.0f;

        for (int i = 0; i < 8; ++i)
        {
            l += combsL[i].process (input, feedback, damp);
            r += combsR[i].process (input, feedback, damp);
        }

        for (int i = 0; i < 4; ++i)
        {
            l = apsL[i].process (l);
            r = apsR[i].process (r);
        }

        outL = l;
        outR = r;
    }

private:
    struct Comb
    {
        std::vector<float> buf;
        int idx = 0;
        float store = 0.0f;

        void setSize (int n) { buf.assign ((size_t) n, 0.0f); idx = 0; store = 0.0f; }
        void reset() { std::fill (buf.begin(), buf.end(), 0.0f); idx = 0; store = 0.0f; }

        float process (float in, float fb, float dmp) noexcept
        {
            const float out = buf[(size_t) idx];
            store = out * (1.0f - dmp) + store * dmp;
            buf[(size_t) idx] = in + store * fb;

            if (++idx >= (int) buf.size())
                idx = 0;

            return out;
        }
    };

    struct Allpass
    {
        std::vector<float> buf;
        int idx = 0;

        void setSize (int n) { buf.assign ((size_t) n, 0.0f); idx = 0; }
        void reset() { std::fill (buf.begin(), buf.end(), 0.0f); idx = 0; }

        float process (float in) noexcept
        {
            const float b = buf[(size_t) idx];
            const float out = -in + b;
            buf[(size_t) idx] = in + b * 0.5f;

            if (++idx >= (int) buf.size())
                idx = 0;

            return out;
        }
    };

    Comb combsL[8], combsR[8];
    Allpass apsL[4], apsR[4];
    float feedback = 0.84f, damp = 0.28f;
};

} // namespace resonanz
