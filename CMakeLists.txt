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

# Embeds Source/Fonts/BebasNeue-Regular.ttf so the "SHANI ARSHAD" byline
# (header + About screen) renders in Bebas Neue on every machine, whether
# or not that font happens to be installed system-wide -- see PlatesFonts
# in CustomLookAndFeel.h/.cpp.
juce_add_binary_data(PlatesBinaryData
    SOURCES
        Source/Fonts/BebasNeue-Regular.ttf)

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
    # Plates' reverb is now a from-scratch implementation of Jon
    # Dattorro's published plate topology (see Source/PlateEngine/
    # DattorroPlate.h's own header comment) -- it no longer uses the
    # vendored CloudSeedCore engine at all. PlateDSPPrimitives.h and
    # DattorroPlate.h are header-only and pulled in via #include, so
    # DattorroPlate.cpp is the only compile unit PlateEngine needs here.
    Source/PlateEngine/DattorroPlate.cpp)

target_compile_definitions(Plates PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Plates PRIVATE
    PlatesBinaryData
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
