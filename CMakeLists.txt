cmake_minimum_required(VERSION 3.22)
project(ANIMA VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ANIMA_BUILD_TESTS "Build standalone C++20 DSP verification suite" ON)
option(ANIMA_COPY_VST3 "Copy VST3 to Windows Common Files after build" OFF)

# Fetch JUCE 8 automatically unless -DJUCE_DIR=/path/to/JUCE is provided
if(DEFINED JUCE_DIR)
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(ANIMA
    COMPANY_NAME "Aether DSP"
    COMPANY_WEBSITE "https://aetherdsp.local"
    BUNDLE_ID "com.aetherdsp.anima"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${ANIMA_COPY_VST3}
    PLUGIN_MANUFACTURER_CODE Aeth
    PLUGIN_CODE Anma
    FORMATS VST3 Standalone
    PRODUCT_NAME "ANIMA"
    VST3_CATEGORIES "Fx" "Vocal" "Distortion" "Dynamics"
)

target_sources(ANIMA PRIVATE
    Source/Core/AnimaDSPEngine.cpp
    Source/Presets/PresetManager.cpp
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
)

target_include_directories(ANIMA PRIVATE Source)

target_compile_definitions(ANIMA PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(ANIMA PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

if(MSVC)
    target_compile_options(ANIMA PRIVATE $<$<CONFIG:Release>:/O2 /fp:fast /Oi>)
else()
    target_compile_options(ANIMA PRIVATE $<$<CONFIG:Release>:-O3 -ffast-math>)
endif()

if(ANIMA_BUILD_TESTS)
    add_executable(AnimaDSPTests
        Tests/DSPTestSuite.cpp
        Source/Core/AnimaDSPEngine.cpp
    )
    target_include_directories(AnimaDSPTests PRIVATE Source)
    if(MSVC)
        target_compile_options(AnimaDSPTests PRIVATE /W4 $<$<CONFIG:Release>:/O2>)
    else()
        target_compile_options(AnimaDSPTests PRIVATE -Wall -Wextra -Wpedantic -O3)
    endif()
endif()
