/*
    Resonanz Steel — physical modelling acoustic guitar
    Parameters.h — parameter identifiers and APVTS layout.
*/
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ParamID
{
    inline constexpr const char* tuning      = "tuning";
    inline constexpr const char* capo        = "capo";
    inline constexpr const char* pickPos     = "pickPos";
    inline constexpr const char* pickHard    = "pickHard";
    inline constexpr const char* damping     = "damping";
    inline constexpr const char* brightness  = "brightness";
    inline constexpr const char* inharm      = "inharm";
    inline constexpr const char* body        = "body";
    inline constexpr const char* bodyChar    = "bodyChar";
    inline constexpr const char* sympathetic = "sympathetic";
    inline constexpr const char* drive       = "drive";
    inline constexpr const char* width       = "width";
    inline constexpr const char* reverb      = "reverb";
    inline constexpr const char* strum       = "strum";
    inline constexpr const char* velSens     = "velSens";
    inline constexpr const char* output      = "output";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createResonanzLayout()
{
    using namespace juce;

    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamID::tuning, 1 }, "Tuning",
        StringArray { "Standard E", "Drop D", "DADGAD", "Open G", "Open D", "Eb Standard" }, 0));

    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { ParamID::capo, 1 }, "Capo", 0, 7, 0));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::pickPos, 1 }, "Pick Position",
        NormalisableRange<float> (0.02f, 0.48f, 0.001f), 0.13f,
        AudioParameterFloatAttributes().withLabel ("pos")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::pickHard, 1 }, "Pick Hardness",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.85f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::damping, 1 }, "String Decay",
        NormalisableRange<float> (1.5f, 20.0f, 0.01f), 12.0f,
        AudioParameterFloatAttributes().withLabel ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::brightness, 1 }, "Brightness",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.66f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::inharm, 1 }, "Inharmonicity",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.52f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::body, 1 }, "Body",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.94f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::bodyChar, 1 }, "Body Size",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.93f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::sympathetic, 1 }, "Sympathetic",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.22f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::drive, 1 }, "Drive",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.14f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::width, 1 }, "Width",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.80f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::reverb, 1 }, "Room",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.22f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::strum, 1 }, "Strum Spread",
        NormalisableRange<float> (0.0f, 60.0f, 0.1f), 14.0f,
        AudioParameterFloatAttributes().withLabel ("ms")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::velSens, 1 }, "Velocity",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.65f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::output, 1 }, "Output",
        NormalisableRange<float> (-24.0f, 6.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    return layout;
}
