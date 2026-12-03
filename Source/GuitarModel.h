#pragma once
#include <array>

// Physical model description of a steel-string acoustic guitar body + strings.
struct BodyMode { float freq, q, gain; };

struct GuitarModel
{
    const char* name;
    std::array<BodyMode, 6> modes;   // body resonances (air, top, back, sparkle)
    float stringLossHz;              // string loop low-pass cutoff (brilliance of steel)
    float dispersion;                // stiffness/inharmonicity of steel strings
};

// Taylor: modern, bright, articulate, tight bass (Grand Auditorium style)
static const GuitarModel kTaylor {
    "Taylor",
    {{ {108.f, 9.f, 0.9f}, {215.f, 12.f, 1.0f}, {395.f, 10.f, 0.7f},
       {1150.f, 6.f, 0.45f}, {2800.f, 4.f, 0.35f}, {5200.f, 3.f, 0.25f} }},
    9500.f, 0.18f
};

// Martin: vintage dreadnought, deep bass, warm and rich mids
static const GuitarModel kMartin {
    "Martin",
    {{ {96.f, 8.f, 1.2f}, {188.f, 10.f, 1.1f}, {290.f, 9.f, 0.8f},
       {620.f, 6.f, 0.5f}, {1900.f, 4.f, 0.28f}, {3800.f, 3.f, 0.15f} }},
    7200.f, 0.14f
};
