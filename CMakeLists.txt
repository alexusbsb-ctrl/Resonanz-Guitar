cmake_minimum_required(VERSION 3.22)
project(ResonanzViolao VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ResonanzViolao
    COMPANY_NAME "Resonanz"
    PLUGIN_MANUFACTURER_CODE Rsnz
    PLUGIN_CODE RsVl
    FORMATS VST3 Standalone
    PRODUCT_NAME "Resonanz-Violao"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth)

juce_add_binary_data(ResonanzAssets SOURCES Resources/guitar.png)

target_sources(ResonanzViolao PRIVATE
    Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/GuitarVoice.cpp)

target_compile_definitions(ResonanzViolao PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(ResonanzViolao PRIVATE ResonanzAssets
    juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
