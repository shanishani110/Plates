/*
    PlateDSPPrimitives.h
    ---------------------
    The small, reusable DSP building blocks Plates' Dattorro-topology
    engine (see DattorroPlate.h) is built from: a circular delay buffer,
    a one-pole lowpass (used for the input "bandwidth" filter and the
    tank's "damping" filters), and a Schroeder/Moorer one-multiply
    allpass filter (used for both the input diffusers and the tank's
    decay diffusers, with optional multi-tap reads and delay-length
    modulation for the tank's first allpass in each loop).

    This is original code written from first principles (the allpass
    difference equation and one-pole lowpass form here are standard,
    decades-old textbook DSP, not anyone's copyrightable expression) --
    it is NOT a port of any specific reference implementation's source.
    The numeric constants that make the finished engine sound like
    Jon Dattorro's specific 1997 plate design (delay lengths, diffusion
    coefficients, tap offsets) live in DattorroPlate.cpp, cross-checked
    against Dattorro's own paper ("Effect Design Part 1: Reverberator
    and Other Filters", J. Audio Eng. Soc., 1997) and a real open-source
    port of it, rather than guessed from memory -- see that file's own
    header comment for the verified numbers.

    Deliberately framework-light (plain C++, no JUCE types) so this
    stays easy to reason about and reuse -- same spirit as the vendored
    CloudSeedCore engine's own DSP/ folder (see Source/cloudseed-core/
    in CloudShade and Plates' own earlier CloudSeedCore-based build).
*/

#pragma once

#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>

//==============================================================================
// A circular buffer with explicit write/read/advance steps (rather than a
// single auto-advancing write()) so callers can control exactly when "now"
// moves forward -- the allpass filter below needs to READ the delayed
// sample using last block's write history before it WRITES this sample's
// new value, and getting that order right is what makes the feedback
// coefficient math correct.
class DelayLine
{
public:
    // sizeSamples should already include headroom for the largest delay
    // length AND modulation excursion this line will ever be asked for --
    // see DattorroPlate.cpp's prepare() for how that's computed. Rounds
    // up to the next power of two so read/write indices can wrap with a
    // cheap bitmask instead of a modulo.
    void prepare (int sizeSamples)
    {
        uint32_t size = 1;
        while ((int) size < sizeSamples + 4)
            size <<= 1;
        buffer.assign ((size_t) size, 0.0f);
        mask = size - 1;
        writeIndex = 0;
    }

    void reset()
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
    }

    // Stores x at the current write position -- does NOT move time
    // forward on its own; call advance() once every caller of write()/
    // read() for this sample has finished (see AllpassFilter::process()
    // and TappedDelay::process() for the exact order each needs).
    void write (float x)
    {
        buffer[writeIndex & mask] = x;
    }

    // offsetSamples == 0 returns the value most recently passed to
    // write() (even before advance() is called) -- offsetSamples == D
    // returns the value written D advance() calls ago. This is the
    // convention every wrapper below is built around.
    float read (int offsetSamples) const
    {
        return buffer[(writeIndex - (uint32_t) offsetSamples) & mask];
    }

    // Linearly-interpolated fractional-sample read, used for the tank's
    // modulated allpass (see AllpassFilter::setModulationExcursion()) --
    // its effective delay length wobbles continuously rather than sitting
    // on an exact integer sample count.
    float readInterpolated (float offsetSamples) const
    {
        const float clamped = std::max (0.0f, offsetSamples);
        const int i0 = (int) clamped;
        const float frac = clamped - (float) i0;
        const float y0 = read (i0);
        const float y1 = read (i0 + 1);
        return y0 + frac * (y1 - y0);
    }

    void advance()
    {
        ++writeIndex;
    }

private:
    std::vector<float> buffer;
    uint32_t mask = 0;
    uint32_t writeIndex = 0;
};

//==============================================================================
// Simple one-pole lowpass, y[n] = y[n-1] + c*(x[n] - y[n-1]) -- used for
// both the plate's input "Bandwidth" filter and its tank "Damping"
// filters, exactly as Dattorro's own paper specifies (both are described
// there as single-coefficient one-pole lowpass sections). c close to 1.0
// passes the signal through almost unchanged (bright); c close to 0.0
// heavily smooths it (dark).
class OnePoleFilter
{
public:
    void reset() { state = 0.0f; }
    void setCoefficient (float c) { coefficient = c; }

    float process (float x)
    {
        state += coefficient * (x - state);
        return state;
    }

private:
    float state = 0.0f;
    float coefficient = 1.0f;
};

//==============================================================================
// A plain multi-tap delay (no feedback/allpass math) -- used for Dattorro's
// preDampingDelay and postDampingDelay stages, each of which feeds the
// next stage in the tank from its full length (readMain()) while ALSO
// contributing a couple of much shorter fixed-offset taps into the
// stereo output mix (readTap()) -- see DattorroPlate.cpp's output-tap
// table for the actual offsets used.
class TappedDelay
{
public:
    static constexpr int maxExtraTaps = 3;

    void prepare (int maxSizeSamples)
    {
        line.prepare (maxSizeSamples);
    }

    void reset() { line.reset(); }

    void setMainLength (int samples) { mainLength = samples; }
    void setTapOffset (int index, int samples) { tapOffsets[(size_t) index] = samples; }

    // Pushes x in and returns the tap at mainLength -- call this once per
    // sample; call readTap() afterwards (same sample) to pick up the
    // short taps for the stereo mix.
    float process (float x)
    {
        line.write (x);
        const float mainOut = line.read (mainLength);
        line.advance();
        return mainOut;
    }

    float readTap (int index) const
    {
        return line.read (tapOffsets[(size_t) index]);
    }

private:
    DelayLine line;
    int mainLength = 0;
    int tapOffsets[maxExtraTaps] = { 0, 0, 0 };
};

//==============================================================================
// The Schroeder/Moorer "one multiply" allpass -- the workhorse used four
// times in series for Dattorro's input diffuser stage, and twice per tank
// loop (decayDiffusion1, modulated, and decayDiffusion2, which also
// exposes extra taps the same way TappedDelay does -- see
// DattorroPlate.cpp).
//
//   w[n] = x[n] + g*w[n-D]
//   y[n] = -g*w[n] + w[n-D]
//
// implemented with a single delay buffer storing w rather than separate
// feedforward/feedback lines.
class AllpassFilter
{
public:
    static constexpr int maxExtraTaps = 2;

    void prepare (int maxSizeSamples)
    {
        line.prepare (maxSizeSamples);
    }

    void reset() { line.reset(); }

    void setDelaySamples (float samples) { delaySamples = samples; }
    void setCoefficient (float g) { coefficient = g; }
    void setTapOffset (int index, int samples) { tapOffsets[(size_t) index] = samples; }

    float process (float x)
    {
        const float wD = line.readInterpolated (delaySamples);
        const float w = x + coefficient * wD;
        const float y = -coefficient * w + wD;
        line.write (w);
        line.advance();
        return y;
    }

    float readTap (int index) const
    {
        return line.read (tapOffsets[(size_t) index]);
    }

private:
    DelayLine line;
    float delaySamples = 0.0f;
    float coefficient = 0.0f;
    int tapOffsets[maxExtraTaps] = { 0, 0 };
};

//==============================================================================
// A slow sine LFO, used to wobble the tank's first (modulated) allpass in
// each loop -- Dattorro's paper calls this "excursion". Plain phase
// accumulator, wrapped every cycle rather than calling std::sin on an
// ever-growing angle.
class SineLFO
{
public:
    void setSampleRate (double sr) { sampleRate = sr; }
    void setPhaseOffset (float radians) { phase = radians; }

    void setRateHz (float hz)
    {
        phaseIncrement = (float) (2.0 * kPi * (double) hz / sampleRate);
    }

    float process()
    {
        const float y = std::sin (phase);
        phase += phaseIncrement;
        if (phase > 2.0f * (float) kPi)
            phase -= 2.0f * (float) kPi;
        return y;
    }

private:
    static constexpr double kPi = 3.14159265358979323846;
    double sampleRate = 48000.0;
    float phase = 0.0f;
    float phaseIncrement = 0.0f;
};
