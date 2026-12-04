cmake_minimum_required(VERSION 3.22)

project(ResonanzSteel VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    add_compile_options(/MP)
endif()

# ---------------------------------------------------------------------------
# JUCE
# ---------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        7.0.12
    GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(JUCE)

# ---------------------------------------------------------------------------
# Plugin target
# ---------------------------------------------------------------------------
juce_add_plugin(ResonanzSteel
    COMPANY_NAME               "Resonanz Audio"
    BUNDLE_ID                  "com.resonanzaudio.resonanzsteel"
    IS_SYNTH                   TRUE
    NEEDS_MIDI_INPUT           TRUE
    NEEDS_MIDI_OUTPUT          FALSE
    IS_MIDI_EFFECT             FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD    FALSE
    PLUGIN_MANUFACTURER_CODE   RSNZ
    PLUGIN_CODE                RSN1
    FORMATS                    VST3 Standalone
    PRODUCT_NAME               "Resonanz Steel"
    VERSION                    "1.0.0"
    COMPANY_COPYRIGHT          "Copyright (c) 2026 Resonanz Audio")

target_sources(ResonanzSteel PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(ResonanzSteel PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

target_link_libraries(ResonanzSteel PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags)

# ---------------------------------------------------------------------------
# Optional offline renderer (no JUCE, no plugin host needed)
#   cmake -B build -DRESONANZ_BUILD_TOOLS=ON
#   ./build/ResonanzOffline demo.wav
# ---------------------------------------------------------------------------
option(RESONANZ_BUILD_TOOLS "Build the standalone offline DSP renderer" OFF)

if (RESONANZ_BUILD_TOOLS)
    add_executable(ResonanzOffline tools/offline_render.cpp)
    target_include_directories(ResonanzOffline PRIVATE Source/dsp)
    target_compile_features(ResonanzOffline PRIVATE cxx_std_17)
endif()
