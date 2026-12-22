cmake_minimum_required(VERSION 3.22)

project(SwellChop VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# JUCE wird beim ersten Konfigurieren automatisch von GitHub geladen
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SwellChop
    COMPANY_NAME                "SwellChop"
    PLUGIN_MANUFACTURER_CODE    Swlc
    PLUGIN_CODE                 Swc1
    FORMATS                     VST3
    PRODUCT_NAME                "SwellChop"
    VST3_CATEGORIES             Fx
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE)

target_sources(SwellChop PRIVATE
    Source/Engine/PauseDetector.cpp
    Source/Engine/RiserEngine.cpp
    Source/Engine/StutterEngine.cpp
    Source/Engine/LfoEngine.cpp
    Source/Engine/FX.cpp
    Source/Engine/Renderer.cpp
    Source/PluginProcessor.cpp
    Source/UI/WaveView.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(SwellChop PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(SwellChop
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
