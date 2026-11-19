#pragma once

#include "OversampledSaturator.h"
#include "MultibandOTT.h"
#include "PingPongDelay.h"
#include "DattorroReverb.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <algorithm>
#include <cmath>

namespace aevum::dsp
{
    /**
     * Integrated Stereo Master FX Rack (Serum / Diva / Anyma chain):
     * 1. 4x Oversampled Asymmetric Tanh Saturator
     * 2. Stereo Dimension Chorus Expander & High-Frequency Air Exciter (>5.5 kHz)
     * 3. 3-Band Upward/Downward Multiband OTT Compressor
     * 4. Cross-Modulated 1/8D Ping-Pong Delay
     * 5. Jon Dattorro Diffuse Plate Reverb (with 22ms Pre-Delay & 180Hz HPF)
     */
    class MasterFXRack
    {
    public:
        struct Parameters
        {
            float ottAmount = 0.45f;
            float satDrive = 2.1f;
            float delayMix = 0.28f;
            float reverbMix = 0.42f;
            float reverbDecay = 0.82f;
            double bpm = 126.0;
        };

        void prepare(double sampleRate, int maxBlockSize)
        {
            sr = sampleRate > 0.0 ? sampleRate : 44100.0;
            saturator.prepare(sr, maxBlockSize);
            ott.prepare(sr, maxBlockSize);
            delay.prepare(sr, maxBlockSize);
            reverb.prepare(sr, maxBlockSize);

            // Pre-allocate 30 ms stereo dimension chorus buffer (zero audio-thread allocations)
            dimBufSize = std::max(64, static_cast<int>(sr * 0.030));
            dimBufL.assign(static_cast<size_t>(dimBufSize), 0.0f);
            dimBufR.assign(static_cast<size_t>(dimBufSize), 0.0f);
            dimWritePos = 0;
            dimLfoPhase = 0.0f;
            dimLfoInc = kTwoPi * 0.55f / static_cast<float>(sr);

            // High-shelf air exciter split at 5.2 kHz
            airLpCoeff = 1.0f - std::exp(-kTwoPi * 5200.0f / static_cast<float>(sr));
            airLpL = airLpR = 0.0f;
        }

        void reset() noexcept
        {
            saturator.reset();
            ott.reset();
            delay.reset();
            reverb.reset();
            std::fill(dimBufL.begin(), dimBufL.end(), 0.0f);
            std::fill(dimBufR.begin(), dimBufR.end(), 0.0f);
            dimWritePos = 0;
            airLpL = airLpR = 0.0f;
        }

        void processBlock(juce::AudioBuffer<float>& buffer,
                          const Parameters& params,
                          float kineticSatDriveMod,
                          float kineticReverbSendMod) noexcept
        {
            if (buffer.getNumChannels() < 2 || buffer.getNumSamples() <= 0)
                return;

            const float effectiveDrive = std::clamp(params.satDrive + (kineticSatDriveMod - 1.0f) * 0.55f, 1.0f, 12.0f);
            const float effectiveRevMix = std::clamp(params.reverbMix + kineticReverbSendMod * 0.35f, 0.0f, 1.0f);

            // 1. 4x Oversampled Saturation
            saturator.processBlock(buffer, effectiveDrive);

            // 2. Serum-style Dimension Expander + Harmonic Air Exciter (>5.2 kHz)
            processDimensionAndAirExciter(buffer, params.ottAmount);

            // 3. Multiband OTT Upward/Downward Compression
            ott.processBlock(buffer, params.ottAmount);

            // 4. 1/8D Ping-Pong Delay
            delay.processBlock(buffer, params.delayMix, params.bpm);

            // 5. Dattorro Plate Reverb
            reverb.processBlock(buffer, effectiveRevMix, params.reverbDecay);
        }

    private:
        double sr = 44100.0;
        OversampledSaturator saturator;
        MultibandOTT ott;
        PingPongDelay delay;
        DattorroReverb reverb;

        std::vector<float> dimBufL;
        std::vector<float> dimBufR;
        int dimBufSize = 1024;
        int dimWritePos = 0;
        float dimLfoPhase = 0.0f;
        float dimLfoInc = 0.0001f;

        float airLpCoeff = 0.3f;
        float airLpL = 0.0f;
        float airLpR = 0.0f;

        void processDimensionAndAirExciter(juce::AudioBuffer<float>& buffer, float ottAmount) noexcept
        {
            const int numSamples = buffer.getNumSamples();
            float* outL = buffer.getWritePointer(0);
            float* outR = buffer.getWritePointer(1);

            const float baseDelayL = static_cast<float>(sr) * 0.0075f; // 7.5 ms
            const float baseDelayR = static_cast<float>(sr) * 0.0112f; // 11.2 ms
            const float modDepth   = static_cast<float>(sr) * 0.0014f; // +/- 1.4 ms
            const float airBoost   = 0.28f + 0.32f * std::clamp(ottAmount, 0.0f, 1.0f);

            for (int i = 0; i < numSamples; ++i)
            {
                const float inL = outL[i];
                const float inR = outR[i];

                // High-frequency Air Exciter (>5.2 kHz soft harmonic sheen)
                airLpL += airLpCoeff * (inL - airLpL);
                airLpR += airLpCoeff * (inR - airLpR);
                const float highL = inL - airLpL;
                const float highR = inR - airLpR;
                const float excitedL = inL + fastTanh(highL * 2.2f) * airBoost;
                const float excitedR = inR + fastTanh(highR * 2.2f) * airBoost;

                // Quadrature Stereo Dimension Expander (mono-compatible opposing phase taps)
                dimBufL[static_cast<size_t>(dimWritePos)] = excitedL;
                dimBufR[static_cast<size_t>(dimWritePos)] = excitedR;

                const float sinMod = std::sin(dimLfoPhase) * modDepth;
                const float cosMod = std::cos(dimLfoPhase) * modDepth;
                dimLfoPhase += dimLfoInc;
                if (dimLfoPhase >= kTwoPi)
                    dimLfoPhase -= kTwoPi;

                const int idxL = (dimWritePos - static_cast<int>(baseDelayL + sinMod) + dimBufSize) % dimBufSize;
                const int idxR = (dimWritePos - static_cast<int>(baseDelayR + cosMod) + dimBufSize) % dimBufSize;

                const float tapL = dimBufL[static_cast<size_t>(idxL)];
                const float tapR = dimBufR[static_cast<size_t>(idxR)];

                dimWritePos = (dimWritePos + 1) % dimBufSize;

                // Cross-coupled dimension width
                const float dimMix = 0.18f;
                outL[i] = excitedL + (tapR - tapL * 0.35f) * dimMix;
                outR[i] = excitedR + (tapL - tapR * 0.35f) * dimMix;
            }
        }
    };
} // namespace aevum::dsp
