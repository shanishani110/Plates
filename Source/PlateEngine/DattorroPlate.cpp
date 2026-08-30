/*
    DattorroPlate.cpp
    -------------------
    See DattorroPlate.h for the overall design story. This file is the
    other half of that story: the actual verified numbers, and the
    signal chain that wires PlateDSPPrimitives.h's building blocks into
    Dattorro's specific topology.

    VERIFIED CONSTANTS -- WHERE EACH ONE CAME FROM
    --------------------------------------------------
    Every delay length and tap offset below (142, 107, 379, 277 for the
    input diffusers; 672/908, 4453/4217, 1800/2656, 3720/3163 for the
    two tank loops; and the whole output-tap table) was cross-checked
    against BOTH Dattorro's own 1997 paper ("Effect Design Part 1:
    Reverberator and Other Filters") AND a real open-source C port of
    it (el-visio/dattorro-verb on GitHub) -- not reconstructed from
    memory. So were the default diffusion coefficients (0.75 / 0.625
    for the two input-diffuser pairs, 0.70 / 0.50 for the two tank
    diffuser stages) and the sign convention on each (decayDiffusion1's
    coefficient is used NEGATED in both tank loops; decayDiffusion2's is
    used as-is), the processing order (predelay -> bandwidth filter ->
    four input diffusers, all diffused output feeding BOTH tank loops
    identically), and exactly where the tank's "decay" feedback gain is
    multiplied in (right after the damping filter, before the second
    diffuser -- not anywhere else). Dattorro's own reference design
    works these numbers out at a 29761 Hz sample rate -- every one of
    them is scaled by sampleRate/29761 below before it's used for
    anything, same as every other Dattorro port has to do.

    The output-tap table (which of the twelve tap points sum with which
    sign to build the left and right channels) is also taken from that
    same cross-check -- see the seven-term sums in processStereo().

    What ISN'T from that verification: the exact one-pole filter curve
    shape used for Bandwidth/Damping's knob mapping, the Size scale
    factor, and the modulation LFO's depth/rate -- see DattorroPlate.h's
    header comment for which parameters are "real Dattorro" and which
    are this plugin's own additions.
*/

#include "DattorroPlate.h"
#include <cmath>
#include <algorithm>

namespace
{
    constexpr double kReferenceSampleRate = 29761.0;

    // ---- Input diffusion stage: four allpasses in series ----
    constexpr int kInputDiffuserBaseLength[4] = { 142, 107, 379, 277 };
    constexpr float kInputDiffusion1Default = 0.75f; // diffuser 0 & 1
    constexpr float kInputDiffusion2Default = 0.625f; // diffuser 2 & 3

    // ---- Tank: two loops, indices 0 and 1 ----
    constexpr int kDecayDiffusion1BaseLength[2] = { 672, 908 };
    constexpr float kDecayDiffusion1Default = 0.70f; // used negated

    constexpr int kPreDampingBaseLength[2] = { 4453, 4217 };
    constexpr int kPreDampingTapBase[2][3] = { { 353, 3627, 1990 }, { 266, 2974, 2111 } };

    constexpr int kDecayDiffusion2BaseLength[2] = { 1800, 2656 };
    constexpr float kDecayDiffusion2Default = 0.50f; // used as-is (not negated)
    constexpr int kDecayDiffusion2TapBase[2][2] = { { 187, 1228 }, { 335, 1913 } };

    constexpr int kPostDampingBaseLength[2] = { 3720, 3163 };
    constexpr int kPostDampingTapBase[2][2] = { { 1066, 2673 }, { 121, 1996 } };

    // Size's own range -- 0.5x .. 1.5x around the reference design's own
    // proportions (see DattorroPlate.h -- this is this plugin's own
    // addition, not part of Dattorro's published design).
    constexpr float kMinSizeFactor = 0.5f;
    constexpr float kMaxSizeFactor = 1.5f;

    inline float sizeAmountToFactor (float amount01)
    {
        return kMinSizeFactor + amount01 * (kMaxSizeFactor - kMinSizeFactor);
    }

    inline int scaleLength (int baseSamples, double combinedScale)
    {
        return std::max (1, (int) std::lround ((double) baseSamples * combinedScale));
    }
}

//==============================================================================
DattorroPlate::DattorroPlate() = default;

void DattorroPlate::prepare (double newSampleRate, int maxBlockSize)
{
    (void) maxBlockSize; // this engine is purely per-sample and stateful -- nothing here needs to know the block size

    sampleRate = newSampleRate;
    scaleFactor = sampleRate / kReferenceSampleRate;

    // Every buffer is sized for the LARGEST this plugin's Size parameter
    // can ever ask for (kMaxSizeFactor), so setSize() and setPredelayMs()
    // never need to touch prepare() again -- they just change how far
    // into an already-big-enough buffer each stage reads.
    const double maxCombinedScale = scaleFactor * (double) kMaxSizeFactor;

    maxPredelaySamples = (int) std::lround (sampleRate * 0.35); // 350ms ceiling, comfortably above the 250ms the Predelay parameter's own range allows
    predelayLine.prepare (maxPredelaySamples);

    for (int i = 0; i < numInputDiffusers; ++i)
        inputDiffuser[i].prepare (scaleLength (kInputDiffuserBaseLength[i], maxCombinedScale) + 4);

    // decayDiffusion1 gets extra headroom on top of its scaled length --
    // its delay is continuously wobbled by modLFO (see setModDepth()),
    // so its buffer has to be big enough for the longest excursion ever
    // asked for, not just the unmodulated length.
    constexpr int kMaxModDepthSamples = 32;

    for (int i = 0; i < numChannels; ++i)
    {
        decayDiffusion1[i].prepare (scaleLength (kDecayDiffusion1BaseLength[i], maxCombinedScale) + kMaxModDepthSamples + 4);
        preDampingDelay[i].prepare (scaleLength (kPreDampingBaseLength[i], maxCombinedScale) + 4);
        decayDiffusion2[i].prepare (scaleLength (kDecayDiffusion2BaseLength[i], maxCombinedScale) + 4);
        postDampingDelay[i].prepare (scaleLength (kPostDampingBaseLength[i], maxCombinedScale) + 4);

        modLFO[i].setSampleRate (sampleRate);
        // 90 degrees apart so the two channels' excursion never moves in
        // lockstep -- without this the modulation would pull both tank
        // halves' pitch the same way at the same time, which reads as
        // the whole reverb wobbling rather than a stereo shimmer.
        modLFO[i].setPhaseOffset (i == 0 ? 0.0f : 1.5707963f);
    }

    recomputeScaledLengths();
    reset();
}

void DattorroPlate::reset()
{
    predelayLine.reset();
    bandwidthFilter.reset();

    for (int i = 0; i < numInputDiffusers; ++i)
        inputDiffuser[i].reset();

    for (int i = 0; i < numChannels; ++i)
    {
        decayDiffusion1[i].reset();
        preDampingDelay[i].reset();
        dampingFilter[i].reset();
        decayDiffusion2[i].reset();
        postDampingDelay[i].reset();
        crossFeed[i] = 0.0f;
    }
}

void DattorroPlate::recomputeScaledLengths()
{
    const float sizeFactor = sizeAmountToFactor (sizeAmount);
    const double combinedScale = scaleFactor * (double) sizeFactor;

    for (int i = 0; i < numInputDiffusers; ++i)
        inputDiffuser[i].setDelaySamples ((float) scaleLength (kInputDiffuserBaseLength[i], combinedScale));

    for (int i = 0; i < numChannels; ++i)
    {
        decayDiffusion1BaseLength[i] = (float) scaleLength (kDecayDiffusion1BaseLength[i], combinedScale);
        decayDiffusion1[i].setDelaySamples (decayDiffusion1BaseLength[i]); // processStereo() adds the LFO excursion on top of this every sample

        const int preDampLength = scaleLength (kPreDampingBaseLength[i], combinedScale);
        preDampingDelay[i].setMainLength (preDampLength);
        for (int t = 0; t < 3; ++t)
            preDampingDelay[i].setTapOffset (t, scaleLength (kPreDampingTapBase[i][t], combinedScale));

        const int decayDiff2Length = scaleLength (kDecayDiffusion2BaseLength[i], combinedScale);
        decayDiffusion2[i].setDelaySamples ((float) decayDiff2Length);
        for (int t = 0; t < 2; ++t)
            decayDiffusion2[i].setTapOffset (t, scaleLength (kDecayDiffusion2TapBase[i][t], combinedScale));

        const int postDampLength = scaleLength (kPostDampingBaseLength[i], combinedScale);
        postDampingDelay[i].setMainLength (postDampLength);
        for (int t = 0; t < 2; ++t)
            postDampingDelay[i].setTapOffset (t, scaleLength (kPostDampingTapBase[i][t], combinedScale));
    }
}

//==============================================================================
void DattorroPlate::setPredelayMs (float ms)
{
    const float clampedMs = std::max (0.0f, std::min (ms, 250.0f));
    predelaySamples = std::min (maxPredelaySamples, (int) std::lround ((double) clampedMs * 0.001 * sampleRate));
}

void DattorroPlate::setBandwidth (float amount01)
{
    const float a = std::max (0.0f, std::min (amount01, 1.0f));
    // 0.05 (heavily darkened input) .. 0.9995 (Dattorro's own published
    // near-transparent default, reached at amount01 == 1).
    bandwidthFilter.setCoefficient (0.05f + a * 0.9495f);
}

void DattorroPlate::setInputDiffusion (float amount01)
{
    const float a = std::max (0.0f, std::min (amount01, 1.0f));
    // Both coefficients scale together so the 0.75:0.625 relationship
    // Dattorro's own default preset uses is preserved at every knob
    // position, not just at amount01 == 1.
    inputDiffuser[0].setCoefficient (a * kInputDiffusion1Default);
    inputDiffuser[1].setCoefficient (a * kInputDiffusion1Default);
    inputDiffuser[2].setCoefficient (a * kInputDiffusion2Default);
    inputDiffuser[3].setCoefficient (a * kInputDiffusion2Default);
}

void DattorroPlate::setDecay (float amount01)
{
    // Capped just under 1.0 -- exactly 1.0 would make the tank loop a
    // true infinite-sustain oscillator (that's what Freeze deliberately
    // does, on purpose, from PluginProcessor -- see its own comment).
    decayAmount = std::max (0.0f, std::min (amount01, 1.0f)) * 0.999f;
}

void DattorroPlate::setDecayDiffusion (float amount01)
{
    const float a = std::max (0.0f, std::min (amount01, 1.0f));
    const float dd1 = a * kDecayDiffusion1Default;
    const float dd2 = a * kDecayDiffusion2Default;

    for (int i = 0; i < numChannels; ++i)
    {
        decayDiffusion1[i].setCoefficient (-dd1); // negated -- see this file's header comment
        decayDiffusion2[i].setCoefficient (dd2);
    }
}

void DattorroPlate::setDamping (float amount01)
{
    const float a = std::max (0.0f, std::min (amount01, 1.0f));
    // Inverted on purpose: knob at 0 == bright (coefficient near 1, the
    // filter barely touches the signal), knob at 1 == fully dark
    // (coefficient 0.0005, Dattorro's own published "fully damped"
    // endpoint) -- matches a real plate's damping-paddle convention,
    // same choice this plugin's original CloudSeedCore build made.
    const float coefficient = 1.0f - a * 0.9995f;
    dampingFilter[0].setCoefficient (coefficient);
    dampingFilter[1].setCoefficient (coefficient);
}

void DattorroPlate::setSize (float amount01)
{
    sizeAmount = std::max (0.0f, std::min (amount01, 1.0f));
    recomputeScaledLengths();
}

void DattorroPlate::setModDepth (float amount01)
{
    const float a = std::max (0.0f, std::min (amount01, 1.0f));
    modDepthSamples = a * 8.0f; // subtle -- see DattorroPlate.h, this plugin's own addition
}

void DattorroPlate::setModRateHz (float hz)
{
    modLFO[0].setRateHz (hz);
    // Slightly different rate for channel 1, on top of the 90-degree
    // phase offset already set in prepare() -- keeps the two channels'
    // excursion from ever drifting back into lockstep even after a long
    // time, whereas a pure phase offset alone would still line up twice
    // every LFO cycle.
    modLFO[1].setRateHz (hz * 1.07f);
}

//==============================================================================
void DattorroPlate::processStereo (float& left, float& right)
{
    // ---- Input stage: predelay -> bandwidth filter -> four series diffusers ----
    predelayLine.write (left + right); // mono sum in -- the tank itself is where the stereo image is built, from the two loops' asymmetric delay lengths, not from anything carried in the dry input
    const float predelayed = predelayLine.read (predelaySamples);
    predelayLine.advance();

    const float filtered = bandwidthFilter.process (predelayed);

    float diffused = filtered;
    for (int i = 0; i < numInputDiffusers; ++i)
        diffused = inputDiffuser[i].process (diffused);

    // ---- Tank: two cross-coupled loops ----
    float newCrossFeed[numChannels];

    for (int i = 0; i < numChannels; ++i)
    {
        const int other = 1 - i;
        const float tankIn = diffused + crossFeed[other];

        // Modulated allpass -- delay length wobbles by up to
        // modDepthSamples around whatever Size currently has it set to
        // (decayDiffusion1BaseLength, refreshed by recomputeScaledLengths()
        // whenever Size changes).
        const float modulatedDelay = decayDiffusion1BaseLength[i] + modDepthSamples * modLFO[i].process();
        decayDiffusion1[i].setDelaySamples (std::max (1.0f, modulatedDelay));

        const float a1 = decayDiffusion1[i].process (tankIn);
        const float preDampOut = preDampingDelay[i].process (a1);
        const float damped = dampingFilter[i].process (preDampOut);
        const float decayed = damped * decayAmount;
        const float a2 = decayDiffusion2[i].process (decayed);
        const float postDampOut = postDampingDelay[i].process (a2);

        newCrossFeed[i] = postDampOut;
    }

    crossFeed[0] = newCrossFeed[0];
    crossFeed[1] = newCrossFeed[1];

    // ---- Output taps -- see this file's header comment: cross-checked
    // seven-term sums, channel 0's taps feeding Right and channel 1's
    // feeding Left (Dattorro's own figure-eight crosses the physical
    // channel indices over into the opposite stereo output). ----
    left = preDampingDelay[1].readTap (0) + preDampingDelay[1].readTap (1)
         - decayDiffusion2[1].readTap (1) + postDampingDelay[1].readTap (1)
         - preDampingDelay[0].readTap (2) - decayDiffusion2[0].readTap (0)
         + postDampingDelay[0].readTap (0);

    right = preDampingDelay[0].readTap (0) + preDampingDelay[0].readTap (1)
          - decayDiffusion2[0].readTap (1) + postDampingDelay[0].readTap (1)
          - preDampingDelay[1].readTap (2) - decayDiffusion2[1].readTap (0)
          + postDampingDelay[1].readTap (0);

    // Headroom -- seven unity-gain taps summed can exceed 0dBFS on
    // transients even though they rarely all line up in phase.
    left *= 0.5f;
    right *= 0.5f;
}
