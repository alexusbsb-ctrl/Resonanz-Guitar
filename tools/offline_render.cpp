/*
    Resonanz Steel — offline DSP renderer (optional developer tool).

    Builds the same physical model as the plugin, without JUCE or a host, and
    writes a stereo WAV file so the sound can be auditioned and regression
    tested in CI or on a laptop.

        cmake -B build -DRESONANZ_BUILD_TOOLS=ON
        cmake --build build --config Release
        ./build/ResonanzOffline demo.wav
*/
#include "GuitarString.h"
#include "GuitarBody.h"
#include "Reverb.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
    constexpr double sampleRate = 48000.0;
    constexpr int numStrings = 6;

    const int openMidi[6] = { 40, 45, 50, 55, 59, 64 };
    const float stringPan[6] = { -0.62f, -0.38f, -0.14f, 0.14f, 0.38f, 0.62f };

    double noteToHz (int note)
    {
        return 440.0 * std::pow (2.0, (note - 69) / 12.0);
    }

    void writeWav (const std::string& path, const std::vector<float>& left,
                   const std::vector<float>& right)
    {
        const int frames = (int) left.size();
        const int channels = 2;
        const int bits = 16;
        const int dataBytes = frames * channels * (bits / 8);

        std::vector<std::uint8_t> header (44, 0);
        auto put32 = [&header] (int offset, std::uint32_t v)
        {
            header[(size_t) offset + 0] = (std::uint8_t) (v & 0xff);
            header[(size_t) offset + 1] = (std::uint8_t) ((v >> 8) & 0xff);
            header[(size_t) offset + 2] = (std::uint8_t) ((v >> 16) & 0xff);
            header[(size_t) offset + 3] = (std::uint8_t) ((v >> 24) & 0xff);
        };
        auto put16 = [&header] (int offset, std::uint16_t v)
        {
            header[(size_t) offset + 0] = (std::uint8_t) (v & 0xff);
            header[(size_t) offset + 1] = (std::uint8_t) ((v >> 8) & 0xff);
        };

        std::memcpy (header.data(), "RIFF", 4);
        put32 (4, (std::uint32_t) (36 + dataBytes));
        std::memcpy (header.data() + 8, "WAVEfmt ", 8);
        put32 (16, 16);
        put16 (20, 1);
        put16 (22, (std::uint16_t) channels);
        put32 (24, (std::uint32_t) sampleRate);
        put32 (28, (std::uint32_t) (sampleRate * channels * (bits / 8)));
        put16 (32, (std::uint16_t) (channels * (bits / 8)));
        put16 (34, (std::uint16_t) bits);
        std::memcpy (header.data() + 36, "data", 4);
        put32 (40, (std::uint32_t) dataBytes);

        FILE* f = std::fopen (path.c_str(), "wb");
        if (f == nullptr)
        {
            std::fprintf (stderr, "cannot open %s\n", path.c_str());
            return;
        }

        std::fwrite (header.data(), 1, header.size(), f);

        std::vector<std::int16_t> interleaved ((size_t) frames * 2);

        for (int i = 0; i < frames; ++i)
        {
            const float l = std::clamp (left[(size_t) i], -1.0f, 1.0f);
            const float r = std::clamp (right[(size_t) i], -1.0f, 1.0f);
            interleaved[(size_t) i * 2] = (std::int16_t) std::lround (l * 32767.0f);
            interleaved[(size_t) i * 2 + 1] = (std::int16_t) std::lround (r * 32767.0f);
        }

        std::fwrite (interleaved.data(), sizeof (std::int16_t), interleaved.size(), f);
        std::fclose (f);
    }
}

int main (int argc, char** argv)
{
    const std::string path = (argc > 1) ? argv[1] : "resonanz_demo.wav";

    resonanz::GuitarString strings[numStrings];
    resonanz::GuitarString sympathetic[numStrings];
    resonanz::GuitarBody body;
    resonanz::Reverb reverb;

    for (int i = 0; i < numStrings; ++i)
    {
        strings[i].prepare (sampleRate);
        strings[i].setFrequency ((float) noteToHz (openMidi[i]));
        strings[i].setDampingSeconds (12.0f);
        strings[i].setBrightness (0.66f);
        strings[i].setInharmonicity (0.52f);

        sympathetic[i].prepare (sampleRate);
        sympathetic[i].setFrequency ((float) noteToHz (openMidi[i]));
        sympathetic[i].setDampingSeconds (9.0f);
        sympathetic[i].setBrightness (0.78f);
        sympathetic[i].setInharmonicity (0.22f);
    }

    body.prepare (sampleRate);
    body.setCharacter (0.93f);
    reverb.prepare (sampleRate);
    reverb.setParameters (0.8f, 0.3f);

    const int total = (int) (sampleRate * 8.0);
    std::vector<float> outL ((size_t) total), outR ((size_t) total);

    // E major-ish arpeggio, then a strummed chord
    struct Hit { int sample; int note; float velocity; };
    const Hit hits[] =
    {
        { 0,                   40, 0.95f }, { 6000,  47, 0.85f },
        { 12000,               52, 0.85f }, { 18000, 56, 0.90f },
        { 24000,               59, 0.85f }, { 30000, 64, 0.95f },
        { (int) (sampleRate * 3.0), 40, 1.0f }, { (int) (sampleRate * 3.0) + 1400, 45, 0.9f },
        { (int) (sampleRate * 3.0) + 2800, 50, 0.9f }, { (int) (sampleRate * 3.0) + 4200, 55, 0.9f },
        { (int) (sampleRate * 3.0) + 5600, 59, 0.95f }, { (int) (sampleRate * 3.0) + 7000, 64, 1.0f },
        { (int) (sampleRate * 6.0), 45, 0.9f }, { (int) (sampleRate * 6.0) + 2000, 52, 0.8f }
    };

    int nextHit = 0;
    float coupling = 0.0f;
    double peak = 0.0;

    for (int n = 0; n < total; ++n)
    {
        while (nextHit < (int) (sizeof (hits) / sizeof (hits[0])) && hits[nextHit].sample == n)
        {
            const int note = hits[nextHit].note;
            int best = 0, bestFret = 999;

            for (int s = 0; s < numStrings; ++s)
            {
                const int fret = note - openMidi[s];
                if (fret >= 0 && fret <= 15 && fret < bestFret)
                {
                    bestFret = fret;
                    best = s;
                }
            }

            strings[best].setFrequency ((float) noteToHz (note));
            strings[best].trigger (hits[nextHit].velocity, 0.13f, 0.85f);
            ++nextHit;
        }

        float outs[numStrings], symOut[numStrings];
        float sum = 0.0f;

        for (int s = 0; s < numStrings; ++s)
        {
            outs[s] = strings[s].process();
            sum += outs[s];
        }

        coupling += 0.16f * (sum - coupling);

        for (int s = 0; s < numStrings; ++s)
        {
            sympathetic[s].addCoupling (coupling * 0.0035f * 0.22f);
            symOut[s] = sympathetic[s].process();
        }

        float l = 0.0f, r = 0.0f;

        for (int s = 0; s < numStrings; ++s)
        {
            const float pan = stringPan[s] * 0.72f;
            l += (outs[s] + symOut[s] * 0.40f) * std::sqrt (0.5f * (1.0f - pan));
            r += (outs[s] + symOut[s] * 0.40f) * std::sqrt (0.5f * (1.0f + pan));
        }

        float bodyL = 0.0f, bodyR = 0.0f;
        body.process (sum * 0.30f, bodyL, bodyR);

        l = (l * (1.0f - 0.55f * 0.80f) + bodyL * 0.80f * 0.90f) * 3.0f;
        r = (r * (1.0f - 0.55f * 0.80f) + bodyR * 0.80f * 0.90f) * 3.0f;

        l = std::tanh (l * 1.4f) / 1.4f;
        r = std::tanh (r * 1.4f) / 1.4f;

        float wetL = 0.0f, wetR = 0.0f;
        reverb.process (l, r, wetL, wetR);

        l = l * 0.813f + wetL * 0.22f * 0.55f;
        r = r * 0.813f + wetR * 0.22f * 0.55f;

        outL[(size_t) n] = l;
        outR[(size_t) n] = r;

        peak = std::max (peak, (double) std::max (std::fabs (l), std::fabs (r)));
    }

    writeWav (path, outL, outR);

    std::printf ("wrote %s  (%.1f s, peak %.3f)\n", path.c_str(),
                 (double) total / sampleRate, peak);

    return 0;
}
