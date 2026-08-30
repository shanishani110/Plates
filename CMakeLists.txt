cmake_minimum_required(VERSION 3.22)

# Default to a Release (optimized) build when nothing else was requested.
# This matters more than it looks like it should: Unix Makefiles (what
# `cmake -B build` on macOS generates unless told otherwise) is a
# SINGLE-CONFIG generator, meaning the optimization level is locked in at
# CONFIGURE time by CMAKE_BUILD_TYPE, not at BUILD time -- the --config
# Release flag on `cmake --build build --config Release` only means
# anything for multi-config generators like Xcode, and is silently
# ignored here. Configuring with a plain `cmake -B build` (no
# -DCMAKE_BUILD_TYPE=...) leaves CMAKE_BUILD_TYPE empty, which means NONE
# of CMAKE_CXX_FLAGS_RELEASE's "-O3 -DNDEBUG" ever gets applied -- every
# build silently compiles fully unoptimized (closer to -O0), no matter
# how the build STEP is invoked. This bit CloudShade and SHSixty both
# before it was caught, so it's built in from day one here. This default
# only kicks in if the build wasn't already configured one way or the
# other, so `-DCMAKE_BUILD_TYPE=Debug` still works exactly like it
# always did when you actually want that.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

# Build for both Apple Silicon and Intel Macs from this one build, so the
# plugin works on any Mac you hand it to, not just yours.
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Build architectures for macOS" FORCE)

project(Plates VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")

# Point at the same local JUCE checkout every other plugin in the family
# (Shaverb, CloudShade, Crimson Drive, ...) uses, so nothing downloads and
# every project always builds against the same JUCE version.
add_subdirectory(../../JUCE JUCE)

juce_add_plugin(Plates
    COMPANY_NAME "Shani Arshad"
    BUNDLE_ID "com.shaniarshad.plates"
    PLUGIN_MANUFACTURER_CODE ShAr
    PLUGIN_CODE Plat
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Plates"
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_SYNTH FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_CATEGORIES "Fx" "Reverb"
    AU_MAIN_TYPE "kAudioUnitType_Effect")

target_sources(Plates PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/CustomLookAndFeel.cpp
    Source/AboutView.cpp
    Source/cloudseed-core/Parameters.cpp
    # Biquad and RandomBuffer are the two pieces of the vendored engine that
    # aren't header-only -- their function bodies live in these .cpp files,
    # not in the .h files that declare them. Every other cloudseed-core
    # class (ReverbController, ReverbChannel, DelayLine, ...) is implemented
    # entirely inline in its header, so it didn't need an entry here -- but
    # these two do, or the linker has no code to find for them. Same
    # vendored engine CloudShade uses -- see Source/cloudseed-core/LICENSE.txt.
    Source/cloudseed-core/DSP/Biquad.cpp
    Source/cloudseed-core/DSP/RandomBuffer.cpp)

target_compile_definitions(Plates PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    # Required by the vendored CloudSeedCore engine (Source/cloudseed-core)
    # -- BUFFER_SIZE is the fixed internal chunk size ReverbController::
    # Process() processes audio in, MAX_STR_SIZE bounds a couple of fixed
    # char buffers in its parameter-label plumbing. Both come straight
    # from CloudSeedCore's own README build instructions.
    BUFFER_SIZE=2048
    MAX_STR_SIZE=32)

target_link_libraries(Plates PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
