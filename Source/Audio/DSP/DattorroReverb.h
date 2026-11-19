#pragma once

#include "DSPUtils.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <algorithm>
#include <cmath>

namespace aevum::dsp
{
    /**
     * Jon Dattorro Diffuse Plate Reverb (Afterlife / Modern Melodic Techno Voicing).
     * Features:
     * - 22 ms Pre-Delay for upfront dry transient separation & 3D depth
     * - 180 Hz High-Pass Filter on wet return to keep sub-bass crystal clear
     * - Sample-rate scaled multi-tap stereo output & open HF shimmer damping
     * - Punch-preserving mix law so dry leads never lose front-of-speaker body
     */
    class DattorroReverb
    {
    public:
        void prepare(double sampleRate, int /*maxBlockSize*/)
        {
            sr = sampleRate > 0.0 ? sampleRate : 44100.0;
            rateScale = static_cast<float>(sr / 29761.0);

            auto alloc = [this](DelayLine& dl, int baseSamples)
            {
                const int len = std::max(16, static_cast<int>(std::ceil(baseSamples * rateScale)) + 8);
                dl.buf.assign(static_cast<size_t>(len), 0.0f);
                dl.size = len;
                dl.writeIdx = 0;
            };

            // 22 ms Pre-Delay (~655 samples at 29.761 kHz)
            alloc(preDelay, 655);

            // Octave-Up Shimmer Dual-Grain Pitch Buffer (~4096 samples)
            shimmerBufSize = 4096;
            shimmerBuf.assign(static_cast<size_t>(shimmerBufSize), 0.0f);
            shimmerWritePos = 0;
            shimmerPhase = 0.0f;
            shimmerPhaseInc = 1.0f / 2048.0f;

            // 4 Input All-Pass Diffusers
            alloc(inAp1, 142);
            alloc(inAp2, 107);
            alloc(inAp3, 379);
            alloc(inAp4, 277);

            // Tank Branch A
            alloc(tankApA1, 672);
            alloc(tankDelA1, 4453);
            alloc(tankApA2, 1800);
            alloc(tankDelA2, 3720);

            // Tank Branch B
            alloc(tankApB1, 908);
            alloc(tankDelB1, 4217);
            alloc(tankApB2, 2656);
            alloc(tankDelB2, 3163);

            // 180 Hz 1-pole HPF on wet return
            const float wc = kTwoPi * 180.0f / static_cast<float>(sr);
            wetHpCoeff = 1.0f / (1.0f + wc);

            reset();
        }

        void reset() noexcept
        {
            auto clear = [](DelayLine& dl)
            {
                std::fill(dl.buf.begin(), dl.buf.end(), 0.0f);
                dl.writeIdx = 0;
            };

            clear(preDelay);
            std::fill(shimmerBuf.begin(), shimmerBuf.end(), 0.0f);
            shimmerWritePos = 0;
            shimmerPhase = 0.0f;
            clear(inAp1); clear(inAp2); clear(inAp3); clear(inAp4);
            clear(tankApA1); clear(tankDelA1); clear(tankApA2); clear(tankDelA2);
            clear(tankApB1); clear(tankDelB1); clear(tankApB2); clear(tankDelB2);

            bwLpState = 0.0f;
            dampStateA = 0.0f;
            dampStateB = 0.0f;
            tankOutA = 0.0f;
            tankOutB = 0.0f;
            hpInL = hpOutL = 0.0f;
            hpInR = hpOutR = 0.0f;
        }

        void processBlock(juce::AudioBuffer<float>& buffer, float mix, float decay) noexcept
        {
            const float wet = std::clamp(mix, 0.0f, 1.0f);
            if (wet <= 0.0001f || buffer.getNumChannels() < 2)
                return;

            const float d = std::clamp(decay, 0.15f, 0.988f);
            // Bright, airy bandwidth and HF sustain for lush Afterlife tails
            constexpr float bwCoeff = 0.92f;
            constexpr float dampCoeff = 0.78f;
            constexpr float inDiff1 = 0.75f;
            constexpr float inDiff2 = 0.625f;
            constexpr float decDiff1 = 0.70f;
            constexpr float decDiff2 = 0.50f;

            // Punch-preserving dry/wet law: dry stays near 100% so lead body is never pushed back
            const float dryGain = 1.0f - 0.22f * wet * wet;
            const float wetGain = wet * 0.88f;

            const int tB1_1 = scaleTap(266),  tB1_2 = scaleTap(2974), tApB2_1 = scaleTap(1913);
            const int tB2_1 = scaleTap(1996), tA1_1 = scaleTap(1990), tApA2_1 = scaleTap(187);
            const int tA1_2 = scaleTap(353),  tA1_3 = scaleTap(3627), tApA2_2 = scaleTap(1228);
            const int tA2_1 = scaleTap(2673), tB1_3 = scaleTap(2111), tApB2_2 = scaleTap(335);

            const int numSamples = buffer.getNumSamples();
            float* outL = buffer.getWritePointer(0);
            float* outR = buffer.getWritePointer(1);

            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = outL[i];
                const float dryR = outR[i];
                const float monoIn = 0.5f * (dryL + dryR);

                // 22 ms Pre-Delay + Input Bandwidth Lowpass
                const float preDelayed = processDelay(preDelay, monoIn);
                bwLpState += bwCoeff * (preDelayed - bwLpState);

                // 4 Series Input All-Pass Diffusers
                float x = processAllPass(inAp1, bwLpState, inDiff1);
                x = processAllPass(inAp2, x, inDiff1);
                x = processAllPass(inAp3, x, inDiff2);
                x = processAllPass(inAp4, x, inDiff2);

                // Tank Branch A
                float branchA = x + d * tankOutB;
                branchA = processAllPass(tankApA1, branchA, -decDiff1);
                branchA = processDelay(tankDelA1, branchA);
                dampStateA += dampCoeff * (branchA - dampStateA);
                branchA = dampStateA * d;
                branchA = processAllPass(tankApA2, branchA, decDiff2);
                tankOutA = processDelay(tankDelA2, branchA);

                // Octave-Up Crystalline Shimmer injection for long Afterlife tails (decay > 0.78)
                const float shimmerAmount = std::clamp((d - 0.78f) * 2.2f, 0.0f, 0.38f);
                if (shimmerAmount > 0.001f)
                {
                    shimmerBuf[static_cast<size_t>(shimmerWritePos)] = 0.5f * (tankOutA + tankOutB);
                    const float p1 = shimmerPhase;
                    const float p2 = (p1 >= 0.5f) ? (p1 - 0.5f) : (p1 + 0.5f);
                    const float w1 = std::sin(p1 * kPi);
                    const float w2 = std::sin(p2 * kPi);
                    const int d1 = static_cast<int>((1.0f - p1) * 1800.0f) + 16;
                    const int d2 = static_cast<int>((1.0f - p2) * 1800.0f) + 16;
                    const float g1 = shimmerBuf[static_cast<size_t>((shimmerWritePos - d1 + shimmerBufSize) & (shimmerBufSize - 1))];
                    const float g2 = shimmerBuf[static_cast<size_t>((shimmerWritePos - d2 + shimmerBufSize) & (shimmerBufSize - 1))];
                    const float octaveUp = (g1 * w1 + g2 * w2) * shimmerAmount;
                    tankOutA += octaveUp;
                    shimmerWritePos = (shimmerWritePos + 1) & (shimmerBufSize - 1);
                    shimmerPhase += shimmerPhaseInc;
                    if (shimmerPhase >= 1.0f)
                        shimmerPhase -= 1.0f;
                }

                // Tank Branch B
                float branchB = x + d * tankOutA;
                branchB = processAllPass(tankApB1, branchB, -decDiff1);
                branchB = processDelay(tankDelB1, branchB);
                dampStateB += dampCoeff * (branchB - dampStateB);
                branchB = dampStateB * d;
                branchB = processAllPass(tankApB2, branchB, decDiff2);
                tankOutB = processDelay(tankDelB2, branchB);

                // Multi-tap stereo plate output with sample-rate scaled offsets
                const float rawWetL = 0.62f * (tankDelB1.readOffset(tB1_1)
                                             + tankDelB1.readOffset(tB1_2)
                                             - tankApB2.readOffset(tApB2_1)
                                             + tankDelB2.readOffset(tB2_1)
                                             - tankDelA1.readOffset(tA1_1)
                                             - tankApA2.readOffset(tApA2_1));

                const float rawWetR = 0.62f * (tankDelA1.readOffset(tA1_2)
                                             + tankDelA1.readOffset(tA1_3)
                                             - tankApA2.readOffset(tApA2_2)
                                             + tankDelA2.readOffset(tA2_1)
                                             - tankDelB1.readOffset(tB1_3)
                                             - tankApB2.readOffset(tApB2_2));

                // 180 Hz High-Pass on wet return to protect sub/low-mid clarity
                const float wetL = wetHpCoeff * (hpOutL + rawWetL - hpInL);
                hpInL = rawWetL;
                hpOutL = wetL;

                const float wetR = wetHpCoeff * (hpOutR + rawWetR - hpInR);
                hpInR = rawWetR;
                hpOutR = wetR;

                outL[i] = dryL * dryGain + wetL * wetGain;
                outR[i] = dryR * dryGain + wetR * wetGain;
            }
        }

    private:
        struct DelayLine
        {
            std::vector<float> buf;
            int size = 1;
            int writeIdx = 0;

            [[nodiscard]] inline float readOffset(int offsetSamples) const noexcept
            {
                const int idx = (writeIdx - std::min(offsetSamples, size - 1) + size) % size;
                return buf[static_cast<size_t>(idx)];
            }
        };

        double sr = 44100.0;
        float rateScale = 1.0f;
        DelayLine preDelay;
        DelayLine inAp1, inAp2, inAp3, inAp4;
        DelayLine tankApA1, tankDelA1, tankApA2, tankDelA2;
        DelayLine tankApB1, tankDelB1, tankApB2, tankDelB2;

        float bwLpState = 0.0f;
        float dampStateA = 0.0f;
        float dampStateB = 0.0f;
        float tankOutA = 0.0f;
        float tankOutB = 0.0f;

        float wetHpCoeff = 0.97f;
        float hpInL = 0.0f, hpOutL = 0.0f;
        float hpInR = 0.0f, hpOutR = 0.0f;

        std::vector<float> shimmerBuf;
        int shimmerBufSize = 4096;
        int shimmerWritePos = 0;
        float shimmerPhase = 0.0f;
        float shimmerPhaseInc = 1.0f / 2048.0f;

        [[nodiscard]] inline int scaleTap(int baseTap) const noexcept
        {
            return std::max(1, static_cast<int>(baseTap * rateScale));
        }

        static inline float processDelay(DelayLine& dl, float input) noexcept
        {
            const float out = dl.buf[static_cast<size_t>(dl.writeIdx)];
            dl.buf[static_cast<size_t>(dl.writeIdx)] = input;
            dl.writeIdx = (dl.writeIdx + 1) % dl.size;
            return out;
        }

        static inline float processAllPass(DelayLine& dl, float input, float coeff) noexcept
        {
            const float delayed = dl.buf[static_cast<size_t>(dl.writeIdx)];
            const float v = input - coeff * delayed;
            dl.buf[static_cast<size_t>(dl.writeIdx)] = v;
            dl.writeIdx = (dl.writeIdx + 1) % dl.size;
            return delayed + coeff * v;
        }
    };
} // namespace aevum::dsp
