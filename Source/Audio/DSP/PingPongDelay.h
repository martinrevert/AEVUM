#pragma once

#include "DSPUtils.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <algorithm>
#include <cmath>

namespace aevum::dsp
{
    /**
     * Cross-Modulated Ping-Pong Delay with 4-point Hermite interpolation,
     * 1/8D dotted-eighth tempo sync, and >250 Hz feedback high-pass filter.
     */
    class PingPongDelay
    {
    public:
        void prepare(double sampleRate, int /*maxBlockSize*/)
        {
            sr = sampleRate > 0.0 ? sampleRate : 44100.0;
            // Pre-allocate 2.5 seconds of circular buffer per channel (zero allocations in processBlock)
            maxDelaySamples = static_cast<int>(sr * 2.5) + 8;
            delayL.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
            delayR.assign(static_cast<size_t>(maxDelaySamples), 0.0f);

            // 1-pole HPF at 250 Hz in feedback loop to keep sub-bass clean
            const float wc = kTwoPi * 250.0f / static_cast<float>(sr);
            hpCoeff = 1.0f / (1.0f + wc);

            lfoPhaseInc = kTwoPi * 0.45f / static_cast<float>(sr); // subtle 0.45 Hz tape drift
            smoothedDelaySamples.reset(sr, 0.04);
            reset();
        }

        void reset() noexcept
        {
            std::fill(delayL.begin(), delayL.end(), 0.0f);
            std::fill(delayR.begin(), delayR.end(), 0.0f);
            writePos = 0;
            hpPrevInL = hpPrevOutL = 0.0f;
            hpPrevInR = hpPrevOutR = 0.0f;
            lfoPhase = 0.0f;
        }

        void processBlock(juce::AudioBuffer<float>& buffer, float mix, double bpm) noexcept
        {
            const float wet = std::clamp(mix, 0.0f, 1.0f);
            if (wet <= 0.0001f || buffer.getNumChannels() < 2 || maxDelaySamples <= 8)
                return;

            const double safeBpm = std::clamp(bpm > 0.0 ? bpm : 126.0, 40.0, 240.0);
            // Dotted eighth note (1/8D) = 0.75 * quarter note
            const double delaySec = (60.0 / safeBpm) * 0.75;
            const float targetSamples = std::clamp(static_cast<float>(delaySec * sr),
                                                   16.0f,
                                                   static_cast<float>(maxDelaySamples - 6));
            smoothedDelaySamples.setTargetValue(targetSamples);

            const int numSamples = buffer.getNumSamples();
            float* outL = buffer.getWritePointer(0);
            float* outR = buffer.getWritePointer(1);

            constexpr float feedback = 0.48f;

            for (int i = 0; i < numSamples; ++i)
            {
                const float baseDelay = smoothedDelaySamples.getNextValue();
                const float mod = std::sin(lfoPhase) * 18.0f; // +/- ~0.4 ms analog chorus drift
                lfoPhase += lfoPhaseInc;
                if (lfoPhase >= kTwoPi)
                    lfoPhase -= kTwoPi;

                const float tapL = readHermite(delayL, baseDelay + mod);
                const float tapR = readHermite(delayR, baseDelay * 0.5f - mod); // 1/16D cross-tap rhythm

                // 250 Hz High-Pass in feedback path
                const float hpL = hpCoeff * (hpPrevOutL + tapL - hpPrevInL);
                hpPrevInL = tapL;
                hpPrevOutL = hpL;

                const float hpR = hpCoeff * (hpPrevOutR + tapR - hpPrevInR);
                hpPrevInR = tapR;
                hpPrevOutR = hpR;

                const float inL = outL[i];
                const float inR = outR[i];

                // Ping-pong cross-feedback
                delayL[static_cast<size_t>(writePos)] = inL * 0.7f + inR * 0.3f + hpR * feedback;
                delayR[static_cast<size_t>(writePos)] = hpL * feedback;

                writePos = (writePos + 1) % maxDelaySamples;

                outL[i] = inL + tapL * wet * 0.65f;
                outR[i] = inR + tapR * wet * 0.65f;
            }
        }

    private:
        double sr = 44100.0;
        int maxDelaySamples = 0;
        int writePos = 0;

        std::vector<float> delayL;
        std::vector<float> delayR;

        float hpCoeff = 0.96f;
        float hpPrevInL = 0.0f, hpPrevOutL = 0.0f;
        float hpPrevInR = 0.0f, hpPrevOutR = 0.0f;

        float lfoPhase = 0.0f;
        float lfoPhaseInc = 0.0f;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDelaySamples;

        [[nodiscard]] inline float readHermite(const std::vector<float>& buf, float delaySamples) const noexcept
        {
            const float readPos = static_cast<float>(writePos) - delaySamples;
            float wrapped = readPos;
            while (wrapped < 0.0f)
                wrapped += static_cast<float>(maxDelaySamples);

            const int i1 = static_cast<int>(wrapped) % maxDelaySamples;
            const int i0 = (i1 - 1 + maxDelaySamples) % maxDelaySamples;
            const int i2 = (i1 + 1) % maxDelaySamples;
            const int i3 = (i1 + 2) % maxDelaySamples;

            const float frac = wrapped - std::floor(wrapped);

            const float y0 = buf[static_cast<size_t>(i0)];
            const float y1 = buf[static_cast<size_t>(i1)];
            const float y2 = buf[static_cast<size_t>(i2)];
            const float y3 = buf[static_cast<size_t>(i3)];

            const float c0 = y1;
            const float c1 = 0.5f * (y2 - y0);
            const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
            const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

            return ((c3 * frac + c2) * frac + c1) * frac + c0;
        }
    };
} // namespace aevum::dsp
