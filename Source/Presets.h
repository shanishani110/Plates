/*
    Presets.h
    ---------
    Plates' factory preset library -- 10 hand-designed starting points
    covering the classic plate-reverb range this control set is built
    for (bright and tight through dark and long), browsed with the LCD's
    prev/next arrows or the LOAD button's "Factory Presets" submenu. On
    top of these, a separate user preset system (see PluginProcessor.h's
    getUserPresetsFolder() and friends, and the LOAD/SAVE buttons in
    PluginEditor.cpp) lets you save and recall your own tweaks the same
    way.

    REBUILT FOR THE DATTORRO ENGINE
    --------------------------------
    Retuned from scratch for the new 16-parameter Dattorro-topology set
    (see PluginProcessor.h's ParamIDs) -- the old CloudSeedCore-era
    values (lowShelf/highShelf tone controls, separate Early/Late Out
    balance, and the four hidden texture seed fields) have no equivalent
    in Dattorro's fixed topology and are gone. Each preset keeps the
    same character its name always promised -- Bright Plate is still
    bright and tight, Dark Plate still dark and long -- just expressed
    through the real Dattorro parameters (Bandwidth, Decay Diffusion,
    Damping, and so on) instead.

    Every preset here deliberately keeps Mix at 100% wet (see
    ParamIDs::mix) -- these are reverb-character presets, not dry/wet
    balance presets; how much of your own dry signal to blend back in is
    left as a separate decision for whatever's actually in the session,
    made with the Mix knob itself once one of these is loaded. Freeze and
    Bypass are likewise always off in every preset -- both are
    performance actions, not part of a preset's own character.

    Every one of these is a first pass, tuned by ear during design
    rather than against real source material in a mix -- treat them as
    strong starting points worth adjusting further, same spirit as the
    rest of the plugin family's own factory libraries.
*/

#pragma once

#include <juce_core/juce_core.h>
#include <vector>
#include <utility>
#include "PluginProcessor.h"

struct FactoryPreset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values;
};

inline const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> presets
    {
        {
            "Bright Plate",
            {
                // ---- Input ----
                { ParamIDs::inputLevel, 0.50f },
                { ParamIDs::predelay, 0.0f },
                { ParamIDs::bandwidth, 0.95f },
                { ParamIDs::diffusion, 0.85f },

                // ---- Plate ----
                { ParamIDs::size, 0.35f },
                { ParamIDs::decay, 0.45f },
                { ParamIDs::decayDiffusion, 0.85f },
                { ParamIDs::damping, 0.15f },

                // ---- Modulation ----
                { ParamIDs::modDepth, 0.10f },
                { ParamIDs::modRate, 0.20f },

                // ---- Tone ----
                { ParamIDs::lowCut, 0.10f },
                { ParamIDs::highCut, 0.95f },

                // ---- Output ----
                { ParamIDs::mix, 1.0f },
                { ParamIDs::width, 0.40f },

                // ---- Performance ----
                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },
            }
        },
        {
            "Vocal Plate",
            {
                // ---- Input ----
                { ParamIDs::inputLevel, 0.50f },
                { ParamIDs::predelay, 0.08f },
                { ParamIDs::bandwidth, 0.85f },
                { ParamIDs::diffusion, 0.80f },

                // ---- Plate ----
                { ParamIDs::size, 0.40f },
                { ParamIDs::decay, 0.50f },
                { ParamIDs::decayDiffusion, 0.85f },
                { ParamIDs::damping, 0.35f },

                // ---- Modulation ----
                { ParamIDs::modDepth, 0.15f },
                { ParamIDs::modRate, 0.22f },

                // ---- Tone ----
                { ParamIDs::lowCut, 0.15f },
                { ParamIDs::highCut, 0.80f },

                // ---- Output ----
                { ParamIDs::mix, 1.0f },
                { ParamIDs::width, 0.30f },

                // ---- Performance ----
                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },
            }
        },
        {
            "Drum Plate",
            {
                // ---- Input ----
                { ParamIDs::inputLevel, 0.50f },
                { ParamIDs::predelay, 0.0f },
                { ParamIDs::bandwidth, 0.90f },
                { ParamIDs::diffusion, 0.90f },

                // ---- Plate ----
                { ParamIDs::size, 0.25f },
                { ParamIDs::decay, 0.30f },
                { ParamIDs::decayDiffusion, 0.90f },
                { ParamIDs::damping, 0.20f },

                // ---- Modulation ----
                { ParamIDs::modDepth, 0.05f },
                { ParamIDs::modRate, 0.30f },

                // ---- Tone ----
                { ParamIDs::lowCut, 0.12f },
                { ParamIDs::highCut, 0.88f },

                // ---- Output ----
                { ParamIDs::mix, 1.0f },
                { ParamIDs::width, 0.45f },

                // ---- Performance ----
                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },
            }
        },
        {
            "Dark Plate",
            {
                // ---- Input ----
                { ParamIDs::inputLevel, 0.50f },
                { ParamIDs::predelay, 0.03f },
                { ParamIDs::bandwidth, 0.65f },
                { ParamIDs::diffusion, 0.75f },

                // ---- Plate ----
                { ParamIDs::size, 0.50f },
                { ParamIDs::decay, 0.60f },
                { ParamIDs::decayDiffusion, 0.80f },
                { ParamIDs::damping, 0.75f },

                // ---- Modulation ----
                { ParamIDs::modDepth, 0.20f },
                { ParamIDs::modRate, 0.20f },

                // ---- Tone ----
                { ParamIDs::lowCut, 0.30f },
                { ParamIDs::highCut, 0.35f },

                // ---- Output ----
                { ParamIDs::mix, 1.0f },
                { ParamIDs::width, 0.35f },

                // ---- Performance ----
                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },
            }
        },
        {
            "Small Room Plate",
            {
                // ---- Input ----
                { ParamIDs::inputLevel, 0.50f },
                { ParamIDs::predelay, 0.0f },
                { ParamIDs::bandwidth, 0.85f },
                { ParamIDs::diffusion, 0.70f },

                // ---- Plate ----
                { ParamIDs::size, 0.20f },
                { ParamIDs::decay, 0.25f },
                { ParamIDs::decayDiffusion, 0.75f },
                { ParamIDs::damping, 0.25f },

                // ---- Modulation ----
                { ParamIDs::modDepth, 0.10f },
                { ParamIDs::modRate, 0.25f },

                // ---- Tone ----
                { ParamIDs::lowCut, 0.15f },
                { ParamIDs::highCut, 0.85f },

                // ---- Output ----
                { ParamIDs::mix, 1.0f },
                { ParamIDs::width, 0.25f },

                // ---- Performance ----
                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },
            }
        },
        {
            "Vintage Plate",
            {
                // ---- Input ----
                { ParamIDs::inputLevel, 0.50f },
                { ParamIDs::predelay, 0.03f },
                { ParamIDs::bandwidth, 0.70f },
                { ParamIDs::diffusion, 0.70f },

                // ---- Plate ----
                { ParamIDs::size, 0.45f },
                { ParamIDs::decay, 0.55f },
                { ParamIDs::decayDiffusion, 0.75f },
                { ParamIDs::damping, 0.50f },

                // ---- Modulation ----
                { ParamIDs::modDepth, 0.25f },
                { ParamIDs::modRate, 0.18f },

                // ---- Tone ----
                { ParamIDs::lowCut, 0.20f },
                { ParamIDs::highCut, 0.55f },

                // ---- Output ----
                { ParamIDs::mix, 1.0f },
                { ParamIDs::width, 0.30f },

                // ---- Performance ----
                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },
            }
        },
        {
            "Long Plate",
            {
                // ---- Input ----
                { ParamIDs::inputLevel, 0.50f },
                { ParamIDs::predelay, 0.10f },
                { ParamIDs::bandwidth, 0.80f },
                { ParamIDs::diffusion, 0.80f },

                // ---- Plate ----
                { ParamIDs::size, 0.65f },
                { ParamIDs::decay, 0.85f },
                { ParamIDs::decayDiffusion, 0.85f },
                { ParamIDs::damping, 0.35f },

                // ---- Modulation ----
                { ParamIDs::modDepth, 0.30f },
                { ParamIDs::modRate, 0.15f },

                // ---- Tone ----
                { ParamIDs::lowCut, 0.15f },
                { ParamIDs::highCut, 0.75f },

                // ---- Output ----
                { ParamIDs::mix, 1.0f },
                { ParamIDs::width, 0.50f },

                // ---- Performance ----
                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },
            }
        },
        {
            "Percussion Plate",
            {
                // ---- Input ----
                { ParamIDs::inputLevel, 0.50f },
                { ParamIDs::predelay, 0.0f },
                { ParamIDs::bandwidth, 0.85f },
                { ParamIDs::diffusion, 0.95f },

                // ---- Plate ----
                { ParamIDs::size, 0.15f },
                { ParamIDs::decay, 0.20f },
                { ParamIDs::decayDiffusion, 0.90f },
                { ParamIDs::damping, 0.15f },

                // ---- Modulation ----
                { ParamIDs::modDepth, 0.05f },
                { ParamIDs::modRate, 0.35f },

                // ---- Tone ----
                { ParamIDs::lowCut, 0.20f },
                { ParamIDs::highCut, 0.90f },

                // ---- Output ----
                { ParamIDs::mix, 1.0f },
                { ParamIDs::width, 0.40f },

                // ---- Performance ----
                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },
            }
        },
        {
            "Ambient Plate",
            {
                // ---- Input ----
                { ParamIDs::inputLevel, 0.50f },
                { ParamIDs::predelay, 0.08f },
                { ParamIDs::bandwidth, 0.80f },
                { ParamIDs::diffusion, 0.82f },

                // ---- Plate ----
                { ParamIDs::size, 0.55f },
                { ParamIDs::decay, 0.70f },
                { ParamIDs::decayDiffusion, 0.85f },
                { ParamIDs::damping, 0.40f },

                // ---- Modulation ----
                { ParamIDs::modDepth, 0.40f },
                { ParamIDs::modRate, 0.30f },

                // ---- Tone ----
                { ParamIDs::lowCut, 0.15f },
                { ParamIDs::highCut, 0.78f },

                // ---- Output ----
                { ParamIDs::mix, 1.0f },
                { ParamIDs::width, 0.60f },

                // ---- Performance ----
                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },
            }
        },
        {
            "Studio Plate",
            {
                // ---- Input ----
                { ParamIDs::inputLevel, 0.50f },
                { ParamIDs::predelay, 0.03f },
                { ParamIDs::bandwidth, 0.85f },
                { ParamIDs::diffusion, 0.78f },

                // ---- Plate ----
                { ParamIDs::size, 0.42f },
                { ParamIDs::decay, 0.50f },
                { ParamIDs::decayDiffusion, 0.85f },
                { ParamIDs::damping, 0.30f },

                // ---- Modulation ----
                { ParamIDs::modDepth, 0.20f },
                { ParamIDs::modRate, 0.25f },

                // ---- Tone ----
                { ParamIDs::lowCut, 0.18f },
                { ParamIDs::highCut, 0.82f },

                // ---- Output ----
                { ParamIDs::mix, 1.0f },
                { ParamIDs::width, 0.35f },

                // ---- Performance ----
                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },
            }
        },
    };

    return presets;
}
