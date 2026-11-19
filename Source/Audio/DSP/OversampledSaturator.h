#pragma once

#include "DSPUtils.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <cmath>

namespace aevum::dsp
{
    /**
     * 4x Oversampled Non-Linear Asymmetric Tanh Saturator.
     * Prevents high-frequency aliasing harmonics from folding back into the audible band.
     */
    class OversampledSaturator
    {
    public:
        void prepare(double sampleRate, int maxBlockSize)
        {
            oversampling.initProcessing(static_cast<size_t>(std::max(1, maxBlockSize)));
            oversampling.reset();
            (void)sampleRate;
        }

        void reset() noexcept
        {
            oversampling.reset();
        }

        void processBlock(juce::AudioBuffer<float>& buffer, float drive) noexcept
        {
            const float d = std::clamp(drive, 1.0f, 12.0f);
            if (d <= 1.01f)
                return;

            juce::dsp::AudioBlock<float> block(buffer);
            auto osBlock = oversampling.processSamplesUp(block);

            constexpr float bias = 0.08f;
            const float biasOffset = std::tanh(d * bias);
            const float makeup = 1.0f / std::sqrt(d);

            const size_t numChannels = osBlock.getNumChannels();
            const size_t numSamples  = osBlock.getNumSamples();

            for (size_t ch = 0; ch < numChannels; ++ch)
            {
                float* data = osBlock.getChannelPointer(ch);
                for (size_t i = 0; i < numSamples; ++i)
                {
                    const float shaped = std::tanh(d * (data[i] + bias)) - biasOffset;
                    data[i] = shaped * makeup;
                }
            }

            oversampling.processSamplesDown(block);
        }

    private:
        // 2 channels, factor = 2^2 = 4x oversampling
        juce::dsp::Oversampling<float> oversampling {
            2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true
        };
    };
} // namespace aevum::dsp
