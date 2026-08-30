/*
    DattorroPlate.h
    ----------------
    A real, from-scratch implementation of Jon Dattorro's classic plate
    reverberator topology (J. Dattorro, "Effect Design Part 1:
    Reverberator and Other Filters", J. Audio Eng. Soc., vol. 45, no. 9,
    1997) -- four series input-diffusion allpasses feeding a "figure-
    eight" tank of two cross-coupled loops, each loop built from a
    modulated allpass, a long delay with several fixed-offset output
    taps, a one-pole damping filter, a second allpass (also tapped), and
    another long tapped delay, with the two loops' tail ends feeding
    each other's start.

    This replaces the CloudSeedCore-engine-retuned-for-plate-character
    approach Plates originally shipped with -- that was a general-
    purpose FDN reverb tuned to behave plate-ish; this is the specific,
    fixed topology real plate/hall emulations (including the classic
    Lexicon-style plate algorithms) are actually built on.

    WHERE THE NUMBERS CAME FROM
    -----------------------------
    The delay lengths, diffusion coefficients, and output-tap table in
    DattorroPlate.cpp are Dattorro's own published design constants --
    cross-checked directly against his 1997 paper AND a real open-source
    C port of it (el-visio/dattorro-verb on GitHub, which itself cites
    the same paper) rather than reconstructed from memory. The DSP
    *code* here is original, written from the standard, decades-old
    allpass/one-pole-lowpass difference equations (see
    PlateDSPPrimitives.h) -- it is not a translation of anyone else's
    source. See DattorroPlate.cpp's own header comment for the exact
    verified numbers and where each one sits in the signal chain.

    WHAT'S "REAL DATTORRO" VS. THIS PLUGIN'S OWN ADDITIONS
    ---------------------------------------------------------
    Predelay, Bandwidth, Input Diffusion, Decay, Decay Diffusion, and
    Damping are Dattorro's own controllable parameters. Size (a uniform
    scale factor over every delay length, on top of the sample-rate
    scaling every implementation already needs) and the Mod Depth/Rate
    LFO (Dattorro's own paper modulates the tank's first allpass too,
    but doesn't publish exact excursion numbers -- this plugin uses its
    own proper sine LFO with independent per-channel phase instead of
    guessing at unpublished values) are this plugin's own, clearly-
    separate extensions layered on top of the real topology. Mix, Width,
    and the post-tank Low Cut/High Cut trim are ordinary plugin-level
    conveniences, same as any reverb would have, and aren't part of
    Dattorro's design at all.
*/

#pragma once

#include "PlateDSPPrimitives.h"

class DattorroPlate
{
public:
    DattorroPlate();

    // Allocates every delay buffer at its maximum possible length (the
    // largest the Size parameter can ever ask for, at this sample rate)
    // so nothing here ever allocates again after this call -- every
    // setter below is just a handful of float/int field writes, safe to
    // call from the audio thread every block (or even every sample).
    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    // ---- Real Dattorro parameters ----
    void setPredelayMs (float ms);
    void setBandwidth (float amount01);        // 0 = fully dark input filter .. 1 = Dattorro's own near-transparent default
    void setInputDiffusion (float amount01);   // scales both input-diffuser stages together, preserving Dattorro's own ratio between them
    void setDecay (float amount01);            // tank sustain / feedback amount
    void setDecayDiffusion (float amount01);   // scales both tank decay-diffuser stages together, same ratio-preserving approach as input diffusion
    void setDamping (float amount01);          // 0 = bright tank .. 1 = fully dark -- inverted internally so the knob matches a real plate's damping-paddle convention (same choice this plugin's original CloudSeedCore build made)

    // ---- This plugin's own additions on top of the real topology ----
    void setSize (float amount01);             // scales every delay length (input diffusers + whole tank) together, around the reference design's own proportions
    void setModDepth (float amount01);
    void setModRateHz (float hz);

    // Runs one stereo sample through the full topology in place --
    // completely replaces whatever's in left/right with the 100% wet
    // output; the crossfade back to dry happens one layer up, in
    // PluginProcessor::processBlock(), exactly like this plugin's
    // original Mix knob always has.
    void processStereo (float& left, float& right);

private:
    static constexpr int numChannels = 2;
    static constexpr int numInputDiffusers = 4;

    double sampleRate = 48000.0;

    // sampleRate / kReferenceSampleRate (see DattorroPlate.cpp) -- every
    // published Dattorro delay length has to be scaled by this before it
    // means anything at a real-world sample rate; cached here in
    // prepare() so recomputeScaledLengths() doesn't redo the division
    // every time Size changes.
    double scaleFactor = 1.0;

    // Sample-rate- (and Size-) scaled lengths, recomputed by
    // recomputeScaledLengths() whenever the sample rate or the Size
    // parameter changes -- everything else (coefficients, filter
    // states) is independent of this.
    void recomputeScaledLengths();
    float sizeAmount = 0.5f; // 0..1, see setSize()

    DelayLine predelayLine;
    int predelaySamples = 0;
    int maxPredelaySamples = 0;

    OnePoleFilter bandwidthFilter;
    AllpassFilter inputDiffuser[numInputDiffusers];

    AllpassFilter decayDiffusion1[numChannels];   // modulated -- the tank's first allpass in each loop
    // The unmodulated (Size-scaled) delay length for each channel's
    // decayDiffusion1, set by recomputeScaledLengths() -- processStereo()
    // adds the LFO excursion on top of this every sample before calling
    // setDelaySamples(), rather than trying to read back whatever the
    // allpass is currently set to.
    float decayDiffusion1BaseLength[numChannels] = { 0.0f, 0.0f };
    TappedDelay   preDampingDelay[numChannels];
    OnePoleFilter dampingFilter[numChannels];
    AllpassFilter decayDiffusion2[numChannels];   // tapped, not modulated
    TappedDelay   postDampingDelay[numChannels];

    SineLFO modLFO[numChannels];
    float modDepthSamples = 0.0f;

    float decayAmount = 0.5f;

    // Last sample's tank-loop output from each channel, fed into the
    // OTHER channel's next-sample input -- this is the "figure eight"
    // cross-coupling. One sample of extra latency at this single join
    // point is inaudible against delay lines already thousands of
    // samples long.
    float crossFeed[numChannels] = { 0.0f, 0.0f };

    // Kept framework-light (see this file's header comment) rather than
    // pulling in juce_core just for JUCE_DECLARE_NON_COPYABLE -- the
    // effect is the same: PluginProcessor owns exactly one of these in
    // a std::unique_ptr, so it should never be copied.
    DattorroPlate (const DattorroPlate&) = delete;
    DattorroPlate& operator= (const DattorroPlate&) = delete;
};
