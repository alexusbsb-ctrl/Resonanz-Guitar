cmake_minimum_required(VERSION 3.22)
project(ResonanzGuitar VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ResonanzGuitar
    COMPANY_NAME "Resonanz Audio"
    BUNDLE_ID "com.resonanzaudio.resonanzguitar"
    PLUGIN_MANUFACTURER_CODE Rsnz
    PLUGIN_CODE RsGt
    FORMATS VST3 Standalone
    PRODUCT_NAME "Resonanz-Guitar"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(ResonanzAssets SOURCES Resources/guitar.jpg)

juce_generate_juce_header(ResonanzGuitar)

target_sources(ResonanzGuitar PRIVATE
    Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/GuitarVoice.cpp)

target_compile_definitions(ResonanzGuitar PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(ResonanzGuitar PRIVATE ResonanzAssets
    juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
