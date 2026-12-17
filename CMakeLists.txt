cmake_minimum_required(VERSION 3.22)
project(BassForge VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

# JUCE is downloaded automatically (or use a local copy with -DFETCHCONTENT_SOURCE_DIR_JUCE=path)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

option(BF_COPY_AFTER_BUILD "Copy the plugin into the system plugin folder after building" OFF)
option(BF_BUILD_RENDER "Build the offline preset renderer (dev tool)" OFF)

juce_add_plugin(BassForge
    COMPANY_NAME "Lilian Bennet"
    PRODUCT_NAME "BassForge"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${BF_COPY_AFTER_BUILD}
    PLUGIN_MANUFACTURER_CODE Lbnt
    PLUGIN_CODE Bfrg
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    FORMATS VST3 AU Standalone)

set(BF_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_sources(BassForge PRIVATE ${BF_SOURCES})

target_compile_definitions(BassForge PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(BassForge
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(BF_BUILD_RENDER)
    juce_add_console_app(BassForgeRender PRODUCT_NAME "BassForgeRender")
    target_sources(BassForgeRender PRIVATE Tools/Render.cpp ${BF_SOURCES})
    target_compile_definitions(BassForgeRender PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(BassForgeRender PRIVATE juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags)
endif()
