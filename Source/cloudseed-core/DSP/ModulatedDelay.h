/*
Copyright (c) 2024 Ghost Note Engineering Ltd

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
*/

#pragma once

#include "ModulatedDelay.h"
#include "Utils.h"
#include <stdint.h>
#include <cmath>

namespace Cloudseed
{
	class ModulatedDelay
	{
	private:

		static const int ModulationUpdateRate = 8;
		static const int DelayBufferSize = 192000 * 2;

		// How long a full change to SampleDelay takes to actually reach the
		// read pointer -- see currentDelay/delayGlideCoeff below. 20ms is
		// short enough that turning a knob still feels immediate, but long
		// enough that the ear hears a brief, smooth glide instead of a
		// click.
		static constexpr float delayGlideSeconds = 0.02f;

		float delayBuffer[DelayBufferSize] = { 0 };
		int writeIndex;
		int readIndexA;
		int readIndexB;
		uint64_t samplesProcessed;

		float modPhase;
		float gainA;
		float gainB;

		int samplerate;

		// The delay length actually being read from right now -- glides
		// towards SampleDelay a little at a time in Update() rather than
		// snapping straight to it. This is what makes a delay-length
		// CHANGE click-free: readIndexA/readIndexB below are derived from
		// this, not from SampleDelay directly, so the read pointer always
		// slides smoothly through delayBuffer instead of jumping straight
		// to a completely different (unrelated) point in it -- which is
		// what a raw, instant SampleDelay change used to do, and is what
		// was causing the audible clicks whenever the Morph Pad moved.
		float currentDelay;

		// One-pole smoothing coefficient applied to currentDelay once per
		// Update() call -- recomputed only when the sample rate changes
		// (see SetSamplerate()), not on every call, since it doesn't
		// depend on anything else. Update() itself only runs once every
		// ModulationUpdateRate samples, not every sample, which is why
		// this is derived from (samplerate / ModulationUpdateRate) -- the
		// real rate Update() is actually being called at -- rather than
		// from samplerate directly.
		float delayGlideCoeff;

	public:
		int SampleDelay;

		float ModAmount;
		float ModRate;

		ModulatedDelay()
		{
			writeIndex = 0;
			readIndexA = 0;
			readIndexB = 0;
			samplesProcessed = 0;

			modPhase = 0.01 + 0.98 * (std::rand() / (float)RAND_MAX);
			gainA = 0;
			gainB = 0;

			SampleDelay = 100;
			ModAmount = 0.0;
			ModRate = 0.0;

			currentDelay = (float) SampleDelay;
			SetSamplerate(48000); // sets samplerate and delayGlideCoeff to a sane default; DelayLine::SetSamplerate() below corrects this to the real rate as soon as it's known

			Update();
		}

		void SetSamplerate(int newSamplerate)
		{
			samplerate = newSamplerate;

			// Update() runs once every ModulationUpdateRate samples, so
			// that's the actual rate the one-pole coefficient needs to be
			// derived against, not samplerate itself -- otherwise the
			// glide would take ModulationUpdateRate times longer than
			// delayGlideSeconds actually says.
			const float updatesPerSecond = (float) samplerate / (float) ModulationUpdateRate;
			delayGlideCoeff = 1.0f - std::exp (-1.0f / (delayGlideSeconds * updatesPerSecond));
		}

		void Process(float* input, float* output, int bufSize)
		{
			for (int i = 0; i < bufSize; i++)
			{
				if (samplesProcessed >= ModulationUpdateRate)
				{
					Update();
					samplesProcessed = 0;
				}

				delayBuffer[writeIndex] = input[i];
				output[i] = delayBuffer[readIndexA] * gainA + delayBuffer[readIndexB] * gainB;

				writeIndex++;
				readIndexA++;
				readIndexB++;
				if (writeIndex >= DelayBufferSize) writeIndex -= DelayBufferSize;
				if (readIndexA >= DelayBufferSize) readIndexA -= DelayBufferSize;
				if (readIndexB >= DelayBufferSize) readIndexB -= DelayBufferSize;
				samplesProcessed++;
			}
		}

		void ClearBuffers()
		{
			Utils::ZeroBuffer(delayBuffer, DelayBufferSize);

			// Snap straight to the target rather than carrying a
			// half-finished glide into a freshly-cleared (silent) buffer
			// -- there's nothing audible to click against at this point
			// anyway, so there's no reason to glide through it.
			currentDelay = (float) SampleDelay;
		}


	private:
		void Update()
		{
			modPhase += ModRate * ModulationUpdateRate;
			if (modPhase > 1)
				modPhase = std::fmod(modPhase, 1.0);

			auto mod = std::sinf(modPhase * 2 * M_PI);

			// Glide toward whatever SetDelay() (via DelayLine::SetDelay())
			// most recently asked for, instead of jumping straight to it
			// -- see currentDelay's own comment above for why.
			currentDelay += (SampleDelay - currentDelay) * delayGlideCoeff;

			auto totalDelay = currentDelay + ModAmount * mod;

			auto delayA = (int)totalDelay;
			auto delayB = (int)totalDelay + 1;

			auto partial = totalDelay - delayA;

			gainA = 1 - partial;
			gainB = partial;

			readIndexA = writeIndex - delayA;
			readIndexB = writeIndex - delayB;
			if (readIndexA < 0) readIndexA += DelayBufferSize;
			if (readIndexB < 0) readIndexB += DelayBufferSize;
		}
	};
}
