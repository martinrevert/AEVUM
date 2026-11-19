#pragma once

#include "DSPUtils.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <cmath>

namespace aevum::dsp
{
    /**
     * 3-Band Upward/Downward Multiband Compressor (Xfer / Serum OTT style).
     * Uses 4th-order Linkwitz-Riley crossovers at 120 Hz and 2500 Hz
     * with dedicated High-Band Air Sheen (+5.8 dB) and Mid/Low body punch.
     */
    class MultibandOTT
    {
    public:
        void prepare(double sampleRate, int maxBlockSize)
        {
            sr = sampleRate > 0.0 ? sampleRate : 44100.0;

            juce::dsp::ProcessSpec spec { sr, static_cast<juce::uint32>(std::max(1, maxBlockSize)), 2 };

            lowSplit.prepare(spec);
            lowSplit.setType(juce::dsp::LinkwitzRileyFilterType::lowpass);
            lowSplit.setCutoffFrequency(120.0f);

            highSplit.prepare(spec);
            highSplit.setType(juce::dsp::LinkwitzRileyFilterType::highpass);
            highSplit.setCutoffFrequency(120.0f);

            midHighSplitLow.prepare(spec);
            midHighSplitLow.setType(juce::dsp::LinkwitzRileyFilterType::lowpass);
            midHighSplitLow.setCutoffFrequency(2500.0f);

            midHighSplitHigh.prepare(spec);
            midHighSplitHigh.setType(juce::dsp::LinkwitzRileyFilterType::highpass);
            midHighSplitHigh.setCutoffFrequency(2500.0f);

            bandLow.setSize(2, maxBlockSize, false, true, false);
            bandMid.setSize(2, maxBlockSize, false, true, false);
            bandHigh.setSize(2, maxBlockSize, false, true, false);

            attackCoeff  = 1.0f - std::exp(-1.0f / (0.0035f * static_cast<float>(sr)));
            releaseCoeff = 1.0f - std::exp(-1.0f / (0.075f * static_cast<float>(sr)));

            reset();
        }

        void reset() noexcept
        {
            lowSplit.reset();
            highSplit.reset();
            midHighSplitLow.reset();
            midHighSplitHigh.reset();
            envLow = envMid = envHigh = 0.0f;
        }

        void processBlock(juce::AudioBuffer<float>& buffer, float amount) noexcept
        {
            const float wet = std::clamp(amount, 0.0f, 1.0f);
            if (wet <= 0.0001f)
                return;

            const int numSamples = buffer.getNumSamples();
            const int numChannels = std::min(2, buffer.getNumChannels());
            if (numChannels < 2 || numSamples <= 0 || numSamples > bandLow.getNumSamples())
                return;

            for (int ch = 0; ch < 2; ++ch)
            {
                const float* src = buffer.getReadPointer(ch);
                float* lPtr = bandLow.getWritePointer(ch);
                float* mPtr = bandMid.getWritePointer(ch);
                float* hPtr = bandHigh.getWritePointer(ch);

                for (int i = 0; i < numSamples; ++i)
                {
                    const float x = src[i];
                    lPtr[i] = lowSplit.processSample(ch, x);
                    const float midHigh = highSplit.processSample(ch, x);
                    mPtr[i] = midHighSplitLow.processSample(ch, midHigh);
                    hPtr[i] = midHighSplitHigh.processSample(ch, midHigh);
                }
            }

            float* outL = buffer.getWritePointer(0);
            float* outR = buffer.getWritePointer(1);

            const float* lowL  = bandLow.getReadPointer(0);
            const float* lowR  = bandLow.getReadPointer(1);
            const float* midL  = bandMid.getReadPointer(0);
            const float* midR  = bandMid.getReadPointer(1);
            const float* highL = bandHigh.getReadPointer(0);
            const float* highR = bandHigh.getReadPointer(1);

            for (int i = 0; i < numSamples; ++i)
            {
                // Low (<120 Hz): tight sub punch (+3.0 dB makeup)
                // Mid (120-2500 Hz): forward lead chest body (+3.5 dB makeup)
                // High (>2500 Hz): bright Serum/Anyma air sheen (+5.8 dB makeup, high downward threshold)
                const float gLow  = computeOttGain(lowL[i],  lowR[i],  envLow,  -11.0f, -32.0f, 3.0f);
                const float gMid  = computeOttGain(midL[i],  midR[i],  envMid,  -13.0f, -34.0f, 3.5f);
                const float gHigh = computeOttGain(highL[i], highR[i], envHigh, -10.0f, -38.0f, 5.8f);

                const float wetL = lowL[i] * gLow + midL[i] * gMid + highL[i] * gHigh;
                const float wetR = lowR[i] * gLow + midR[i] * gMid + highR[i] * gHigh;

                outL[i] = lerp(outL[i], wetL, wet);
                outR[i] = lerp(outR[i], wetR, wet);
            }
        }

    private:
        double sr = 44100.0;
        float attackCoeff = 0.01f;
        float releaseCoeff = 0.001f;

        float envLow = 0.0f;
        float envMid = 0.0f;
        float envHigh = 0.0f;

        juce::dsp::LinkwitzRileyFilter<float> lowSplit;
        juce::dsp::LinkwitzRileyFilter<float> highSplit;
        juce::dsp::LinkwitzRileyFilter<float> midHighSplitLow;
        juce::dsp::LinkwitzRileyFilter<float> midHighSplitHigh;

        juce::AudioBuffer<float> bandLow;
        juce::AudioBuffer<float> bandMid;
        juce::AudioBuffer<float> bandHigh;

        [[nodiscard]] inline float computeOttGain(float sL, float sR, float& env,
                                                  float downThreshDb, float upThreshDb,
                                                  float makeupDb) noexcept
        {
            const float peak = std::max(std::abs(sL), std::abs(sR));
            const float coeff = (peak > env) ? attackCoeff : releaseCoeff;
            env += coeff * (peak - env);

            const float levelDb = 20.0f * std::log10(std::max(env, 1.0e-5f));
            float gainDb = 0.0f;

            if (levelDb > downThreshDb)
            {
                gainDb = -(levelDb - downThreshDb) * 0.72f;
            }
            else if (levelDb < upThreshDb && levelDb > -70.0f)
            {
                gainDb = std::min((upThreshDb - levelDb) * 0.68f, 13.5f);
            }

            return dbToGain(gainDb + makeupDb);
        }
    };
} // namespace aevum::dsp
