#pragma once

#include <array>
#include <cstddef>

namespace resonanz
{
// Banco independente de JUCE: a interface e a DAW usam a mesma tabela.
inline constexpr std::array<const char*, 20> kPresetParameterIds {
    "pickPos", "pickupPos", "brightness", "damping", "sustain", "stiffness",
    "palmMute", "drive", "tone", "playMode", "strumDir", "strumSpeed",
    "strumHumanize", "arpPattern", "arpRate", "arpOctaves", "arpGate",
    "outputGain", "limiterCeiling", "limiterMode"
};

struct FactoryPreset
{
    const char* name;
    std::array<float, 20> values;
};

constexpr FactoryPreset makePreset (const char* name, float pick, float pickup,
                                    float bright, float damping, float sustain,
                                    float stiffness, float mute, float drive,
                                    float tone, float output = 0.0f)
{
    return { name, { pick, pickup, bright, damping, sustain, stiffness, mute, drive, tone,
                     0.0f, 2.0f, 26.0f, 0.25f, 0.0f, 3.0f, 1.0f, 0.72f,
                     output, -0.3f, 0.0f } };
}

// Aproximacoes artisticas no motor eletrico existente, sem samples ou modelos
// medidos dos instrumentos citados. Os novos timbres usam drive zero.
inline constexpr std::array<FactoryPreset, 6> kFactoryPresets {{
    makePreset ("Default",                   0.22f, 0.14f, 0.65f, 0.32f, 0.72f, 0.20f, 0.00f, 0.24f, 0.68f),
    makePreset ("Martin D-28 (inspirado)",   0.30f, 0.22f, 0.62f, 0.27f, 0.84f, 0.12f, 0.00f, 0.00f, 0.72f, 1.0f),
    makePreset ("Martin D-18 (inspirado)",   0.26f, 0.19f, 0.54f, 0.40f, 0.68f, 0.10f, 0.02f, 0.00f, 0.62f, 1.5f),
    makePreset ("Martin 000-28 (inspirado)", 0.34f, 0.24f, 0.58f, 0.34f, 0.77f, 0.08f, 0.00f, 0.00f, 0.69f, 1.0f),
    makePreset ("Taylor 814ce (inspirado)",  0.20f, 0.16f, 0.86f, 0.22f, 0.85f, 0.16f, 0.00f, 0.00f, 0.92f, 0.5f),
    makePreset ("Taylor GS Mini (inspirado)",0.24f, 0.18f, 0.73f, 0.46f, 0.60f, 0.09f, 0.03f, 0.00f, 0.80f, 1.5f)
}};

constexpr bool isValidPresetIndex (int index) noexcept
{
    return index >= 0 && index < static_cast<int> (kFactoryPresets.size());
}

template <typename Apply>
bool visitPresetParameters (int index, Apply&& apply)
{
    if (! isValidPresetIndex (index))
        return false;
    const auto& preset = kFactoryPresets[static_cast<std::size_t> (index)];
    for (std::size_t i = 0; i < kPresetParameterIds.size(); ++i)
        apply (kPresetParameterIds[i], preset.values[i]);
    return true;
}
} // namespace resonanz
