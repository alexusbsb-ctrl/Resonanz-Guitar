cmake_minimum_required(VERSION 3.22)

project(Luthier VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version" FORCE)
    # Build a universal binary when configured on Apple Silicon or Intel.
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architectures" FORCE)
endif()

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
juce_add_plugin(Luthier
    COMPANY_NAME               "Luthier Audio"
    BUNDLE_ID                  "com.luthieraudio.luthier"
    IS_SYNTH                   TRUE
    NEEDS_MIDI_INPUT           TRUE
    NEEDS_MIDI_OUTPUT          FALSE
    IS_MIDI_EFFECT             FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD    FALSE
    PLUGIN_MANUFACTURER_CODE   LTHR
    PLUGIN_CODE                LTH1
    FORMATS                    VST3 Standalone
    PRODUCT_NAME               "Luthier"
    VERSION                    "1.0.0"
    COMPANY_COPYRIGHT          "Copyright (c) 2026 Luthier Audio")

target_sources(Luthier PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Luthier PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

target_link_libraries(Luthier PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags)

# ---------------------------------------------------------------------------
# Optional offline renderer (no JUCE, no plugin host needed)
#   cmake -B build -DLUTHIER_BUILD_TOOLS=ON
#   ./build/LuthierOffline demo.wav
# ---------------------------------------------------------------------------
option(LUTHIER_BUILD_TOOLS "Build the standalone offline DSP renderer" OFF)

if (LUTHIER_BUILD_TOOLS)
    add_executable(LuthierOffline tools/offline_render.cpp)
    target_include_directories(LuthierOffline PRIVATE Source/dsp)
    target_compile_features(LuthierOffline PRIVATE cxx_std_17)
endif()
