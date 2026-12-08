#include "FactoryPresets.h"
#include "DSP/GuitarSynthEngine.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
#include <vector>

static void check (bool condition, const char* message)
{
    if (! condition) { std::cerr << "[FAIL] " << message << '\n'; std::exit (1); }
    std::cout << "[PASS] " << message << '\n';
}

int main()
{
    check (resonanz::kFactoryPresets.size() == 6, "Default mais exatamente cinco novos presets");
    const std::array<float, 20> originalDefaults {
        0.22f, 0.14f, 0.65f, 0.32f, 0.72f, 0.20f, 0.0f, 0.24f, 0.68f,
        0.0f, 2.0f, 26.0f, 0.25f, 0.0f, 3.0f, 1.0f, 0.72f, 0.0f, -0.3f, 0.0f
    };
    check (resonanz::kFactoryPresets[0].values == originalDefaults, "Default preserva todos os valores originais");
    int calls = 0;
    check (! resonanz::visitPresetParameters (-1, [&] (const char*, float) { ++calls; })
           && ! resonanz::visitPresetParameters (6, [&] (const char*, float) { ++calls; })
           && calls == 0, "Indices invalidos nao alteram parametros");

    for (std::size_t i = 1; i < resonanz::kFactoryPresets.size(); ++i)
    {
        check (resonanz::kFactoryPresets[i].values[7] == 0.0f, "Preset de violao usa drive zero");
        for (std::size_t j = 0; j < i; ++j)
            check (resonanz::kFactoryPresets[i].values != resonanz::kFactoryPresets[j].values,
                   "Cada preset tem regulagem de timbre distinta");
    }

    for (int index = 0; index < 6; ++index)
    {
        std::map<std::string, float> values;
        resonanz::visitPresetParameters (index, [&] (const char* id, float v) { values[id] = v; });
        check (values.size() == 20, "Carregar preset restaura os vinte parametros");
        using namespace resonanz::dsp;
        SynthParams p;
        p.stringParams.pickPosition = values.at ("pickPos");
        p.stringParams.pickupPosition = values.at ("pickupPos");
        p.stringParams.brightness = values.at ("brightness");
        p.stringParams.damping = values.at ("damping");
        p.stringParams.sustain = values.at ("sustain");
        p.stringParams.stiffness = values.at ("stiffness");
        p.stringParams.palmMute = values.at ("palmMute");
        p.drive = values.at ("drive"); p.tone = values.at ("tone");
        p.outputGainDb = values.at ("outputGain");
        p.limiterCeilingDb = values.at ("limiterCeiling");
        GuitarSynthEngine engine;
        engine.prepare (48000.0, 256);
        for (int note : { 40, 47, 52, 55, 59, 64 })
            engine.pushNoteOn (0, note, 0.85f, p);
        std::vector<float> left (256), right (256);
        float peak = 0.0f;
        bool safe = true;
        const float ceiling = std::pow (10.0f, -0.3f / 20.0f);
        for (int block = 0; block < 80; ++block)
        {
            engine.renderBlock (left.data(), right.data(), 256, 120.0, p);
            for (std::size_t n = 0; n < left.size(); ++n)
            {
                safe = safe && std::isfinite (left[n]) && std::isfinite (right[n])
                    && std::abs (left[n]) <= ceiling + 1.0e-5f
                    && std::abs (right[n]) <= ceiling + 1.0e-5f;
                peak = std::max (peak, std::abs (left[n]));
            }
        }
        check (safe && peak > 0.01f, "Preset produz audio e respeita o limiter sem NaN/Inf");
    }
    std::cout << "Todos os testes de presets passaram.\n";
}
