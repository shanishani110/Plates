/*
    Presets.h
    ---------
    Plates' factory preset library -- 10 hand-designed starting points
    covering the classic plate-reverb range this smaller control set is
    built for (bright and tight through dark and long), browsed with the
    LCD's prev/next arrows or the LOAD button's "Factory Presets"
    submenu. On top of these, a separate user preset system (see
    PluginProcessor.h's getUserPresetsFolder() and friends, and the
    LOAD/SAVE buttons in PluginEditor.cpp) lets you save and recall your
    own tweaks the same way.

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
                { ParamIDs::inputMix, 0.3f },
                { ParamIDs::lowCut,   0.4f },
                { ParamIDs::highCut,  0.9f },

                { ParamIDs::predelay,  0.0f },
                { ParamIDs::size,      0.35f },
                { ParamIDs::decay,     0.45f },
                { ParamIDs::diffusion, 0.85f },

                { ParamIDs::modAmount, 0.1f },
                { ParamIDs::modRate,   0.2f },

                { ParamIDs::lowShelf,  0.7f },
                { ParamIDs::highShelf, 0.9f },
                { ParamIDs::damping,   0.15f },

                { ParamIDs::mix,      1.0f },
                { ParamIDs::width,    0.4f },
                { ParamIDs::earlyOut, 0.5f },
                { ParamIDs::lateOut,  0.65f },

                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },

                { ParamIDs::seedTap,           0.2f },
                { ParamIDs::seedDiffusion,     0.35f },
                { ParamIDs::seedDelay,         0.55f },
                { ParamIDs::seedPostDiffusion, 0.7f },
            }
        },
        {
            "Vocal Plate",
            {
                { ParamIDs::inputMix, 0.25f },
                { ParamIDs::lowCut,   0.5f },
                { ParamIDs::highCut,  0.75f },

                { ParamIDs::predelay,  0.03f },
                { ParamIDs::size,      0.4f },
                { ParamIDs::decay,     0.5f },
                { ParamIDs::diffusion, 0.8f },

                { ParamIDs::modAmount, 0.15f },
                { ParamIDs::modRate,   0.22f },

                { ParamIDs::lowShelf,  0.72f },
                { ParamIDs::highShelf, 0.8f },
                { ParamIDs::damping,   0.35f },

                { ParamIDs::mix,      1.0f },
                { ParamIDs::width,    0.3f },
                { ParamIDs::earlyOut, 0.45f },
                { ParamIDs::lateOut,  0.6f },

                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },

                { ParamIDs::seedTap,           0.45f },
                { ParamIDs::seedDiffusion,     0.6f },
                { ParamIDs::seedDelay,         0.25f },
                { ParamIDs::seedPostDiffusion, 0.5f },
            }
        },
        {
            "Drum Plate",
            {
                { ParamIDs::inputMix, 0.35f },
                { ParamIDs::lowCut,   0.45f },
                { ParamIDs::highCut,  0.85f },

                { ParamIDs::predelay,  0.0f },
                { ParamIDs::size,      0.25f },
                { ParamIDs::decay,     0.3f },
                { ParamIDs::diffusion, 0.9f },

                { ParamIDs::modAmount, 0.05f },
                { ParamIDs::modRate,   0.3f },

                { ParamIDs::lowShelf,  0.6f },
                { ParamIDs::highShelf, 0.85f },
                { ParamIDs::damping,   0.2f },

                { ParamIDs::mix,      1.0f },
                { ParamIDs::width,    0.45f },
                { ParamIDs::earlyOut, 0.6f },
                { ParamIDs::lateOut,  0.5f },

                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },

                { ParamIDs::seedTap,           0.65f },
                { ParamIDs::seedDiffusion,     0.15f },
                { ParamIDs::seedDelay,         0.8f },
                { ParamIDs::seedPostDiffusion, 0.3f },
            }
        },
        {
            "Dark Plate",
            {
                { ParamIDs::inputMix, 0.2f },
                { ParamIDs::lowCut,   0.35f },
                { ParamIDs::highCut,  0.55f },

                { ParamIDs::predelay,  0.02f },
                { ParamIDs::size,      0.5f },
                { ParamIDs::decay,     0.6f },
                { ParamIDs::diffusion, 0.75f },

                { ParamIDs::modAmount, 0.2f },
                { ParamIDs::modRate,   0.2f },

                { ParamIDs::lowShelf,  0.8f },
                { ParamIDs::highShelf, 0.55f },
                { ParamIDs::damping,   0.75f },

                { ParamIDs::mix,      1.0f },
                { ParamIDs::width,    0.35f },
                { ParamIDs::earlyOut, 0.5f },
                { ParamIDs::lateOut,  0.65f },

                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },

                { ParamIDs::seedTap,           0.3f },
                { ParamIDs::seedDiffusion,     0.7f },
                { ParamIDs::seedDelay,         0.4f },
                { ParamIDs::seedPostDiffusion, 0.6f },
            }
        },
        {
            "Small Room Plate",
            {
                { ParamIDs::inputMix, 0.3f },
                { ParamIDs::lowCut,   0.45f },
                { ParamIDs::highCut,  0.85f },

                { ParamIDs::predelay,  0.0f },
                { ParamIDs::size,      0.2f },
                { ParamIDs::decay,     0.25f },
                { ParamIDs::diffusion, 0.7f },

                { ParamIDs::modAmount, 0.1f },
                { ParamIDs::modRate,   0.25f },

                { ParamIDs::lowShelf,  0.7f },
                { ParamIDs::highShelf, 0.85f },
                { ParamIDs::damping,   0.25f },

                { ParamIDs::mix,      1.0f },
                { ParamIDs::width,    0.25f },
                { ParamIDs::earlyOut, 0.55f },
                { ParamIDs::lateOut,  0.4f },

                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },

                { ParamIDs::seedTap,           0.55f },
                { ParamIDs::seedDiffusion,     0.4f },
                { ParamIDs::seedDelay,         0.2f },
                { ParamIDs::seedPostDiffusion, 0.65f },
            }
        },
        {
            "Vintage Plate",
            {
                { ParamIDs::inputMix, 0.28f },
                { ParamIDs::lowCut,   0.4f },
                { ParamIDs::highCut,  0.65f },

                { ParamIDs::predelay,  0.02f },
                { ParamIDs::size,      0.45f },
                { ParamIDs::decay,     0.55f },
                { ParamIDs::diffusion, 0.7f },

                { ParamIDs::modAmount, 0.25f },
                { ParamIDs::modRate,   0.18f },

                { ParamIDs::lowShelf,  0.78f },
                { ParamIDs::highShelf, 0.65f },
                { ParamIDs::damping,   0.5f },

                { ParamIDs::mix,      1.0f },
                { ParamIDs::width,    0.3f },
                { ParamIDs::earlyOut, 0.5f },
                { ParamIDs::lateOut,  0.62f },

                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },

                { ParamIDs::seedTap,           0.75f },
                { ParamIDs::seedDiffusion,     0.45f },
                { ParamIDs::seedDelay,         0.6f },
                { ParamIDs::seedPostDiffusion, 0.2f },
            }
        },
        {
            "Long Plate",
            {
                { ParamIDs::inputMix, 0.22f },
                { ParamIDs::lowCut,   0.4f },
                { ParamIDs::highCut,  0.8f },

                { ParamIDs::predelay,  0.05f },
                { ParamIDs::size,      0.65f },
                { ParamIDs::decay,     0.85f },
                { ParamIDs::diffusion, 0.8f },

                { ParamIDs::modAmount, 0.3f },
                { ParamIDs::modRate,   0.15f },

                { ParamIDs::lowShelf,  0.75f },
                { ParamIDs::highShelf, 0.75f },
                { ParamIDs::damping,   0.35f },

                { ParamIDs::mix,      1.0f },
                { ParamIDs::width,    0.5f },
                { ParamIDs::earlyOut, 0.4f },
                { ParamIDs::lateOut,  0.75f },

                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },

                { ParamIDs::seedTap,           0.35f },
                { ParamIDs::seedDiffusion,     0.5f },
                { ParamIDs::seedDelay,         0.65f },
                { ParamIDs::seedPostDiffusion, 0.45f },
            }
        },
        {
            "Percussion Plate",
            {
                { ParamIDs::inputMix, 0.35f },
                { ParamIDs::lowCut,   0.5f },
                { ParamIDs::highCut,  0.9f },

                { ParamIDs::predelay,  0.0f },
                { ParamIDs::size,      0.15f },
                { ParamIDs::decay,     0.2f },
                { ParamIDs::diffusion, 0.95f },

                { ParamIDs::modAmount, 0.05f },
                { ParamIDs::modRate,   0.35f },

                { ParamIDs::lowShelf,  0.55f },
                { ParamIDs::highShelf, 0.9f },
                { ParamIDs::damping,   0.15f },

                { ParamIDs::mix,      1.0f },
                { ParamIDs::width,    0.4f },
                { ParamIDs::earlyOut, 0.65f },
                { ParamIDs::lateOut,  0.35f },

                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },

                { ParamIDs::seedTap,           0.85f },
                { ParamIDs::seedDiffusion,     0.25f },
                { ParamIDs::seedDelay,         0.9f },
                { ParamIDs::seedPostDiffusion, 0.1f },
            }
        },
        {
            "Ambient Plate",
            {
                { ParamIDs::inputMix, 0.25f },
                { ParamIDs::lowCut,   0.4f },
                { ParamIDs::highCut,  0.78f },

                { ParamIDs::predelay,  0.04f },
                { ParamIDs::size,      0.55f },
                { ParamIDs::decay,     0.7f },
                { ParamIDs::diffusion, 0.82f },

                { ParamIDs::modAmount, 0.4f },
                { ParamIDs::modRate,   0.3f },

                { ParamIDs::lowShelf,  0.7f },
                { ParamIDs::highShelf, 0.78f },
                { ParamIDs::damping,   0.4f },

                { ParamIDs::mix,      1.0f },
                { ParamIDs::width,    0.6f },
                { ParamIDs::earlyOut, 0.45f },
                { ParamIDs::lateOut,  0.7f },

                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },

                { ParamIDs::seedTap,           0.5f },
                { ParamIDs::seedDiffusion,     0.8f },
                { ParamIDs::seedDelay,         0.35f },
                { ParamIDs::seedPostDiffusion, 0.55f },
            }
        },
        {
            "Studio Plate",
            {
                { ParamIDs::inputMix, 0.25f },
                { ParamIDs::lowCut,   0.42f },
                { ParamIDs::highCut,  0.82f },

                { ParamIDs::predelay,  0.02f },
                { ParamIDs::size,      0.42f },
                { ParamIDs::decay,     0.5f },
                { ParamIDs::diffusion, 0.78f },

                { ParamIDs::modAmount, 0.2f },
                { ParamIDs::modRate,   0.25f },

                { ParamIDs::lowShelf,  0.75f },
                { ParamIDs::highShelf, 0.85f },
                { ParamIDs::damping,   0.3f },

                { ParamIDs::mix,      1.0f },
                { ParamIDs::width,    0.35f },
                { ParamIDs::earlyOut, 0.55f },
                { ParamIDs::lateOut,  0.62f },

                { ParamIDs::freeze, 0.0f },
                { ParamIDs::bypass, 0.0f },

                { ParamIDs::seedTap,           0.4f },
                { ParamIDs::seedDiffusion,     0.5f },
                { ParamIDs::seedDelay,         0.6f },
                { ParamIDs::seedPostDiffusion, 0.45f },
            }
        },
    };

    return presets;
}
