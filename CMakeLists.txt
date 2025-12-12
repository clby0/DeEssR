# DeEssR - VST3 De-Esser Plugin
# CMake build configuration

cmake_minimum_required(VERSION 3.22)

# Project name and version
project(DeEssR VERSION 1.0.0)

# C++ standard - JUCE requires C++17 or higher
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Option to specify JUCE location, or fetch it automatically
option(FETCH_JUCE "Download JUCE automatically" ON)

if(FETCH_JUCE)
    # Automatically download JUCE from GitHub
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 7.0.9  # Stable version
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
else()
    # Use local JUCE installation
    find_package(JUCE CONFIG REQUIRED)
endif()

# Create the plugin target
juce_add_plugin(DeEssR
    # Plugin identification
    COMPANY_NAME "DeEssR"
    PLUGIN_MANUFACTURER_CODE Desr
    PLUGIN_CODE Dsr1

    # Plugin formats to build
    FORMATS VST3 Standalone  # VST3 for FL Studio, Standalone for testing

    # Plugin name
    PRODUCT_NAME "DeEssR"

    # Plugin is a synth or effect?
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE

    # Plugin category
    VST3_CATEGORIES "Fx" "Dynamics"

    # Copy plugin to system folder after build (optional)
    COPY_PLUGIN_AFTER_BUILD FALSE
)

# Generate JUCE header
juce_generate_juce_header(DeEssR)

# Add source files
target_sources(DeEssR
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

# Preprocessor definitions
target_compile_definitions(DeEssR
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

# Link required JUCE modules
target_link_libraries(DeEssR
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp               # For FFT and DSP utilities
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Print build info
message(STATUS "DeEssR VST3 Plugin configured successfully!")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
