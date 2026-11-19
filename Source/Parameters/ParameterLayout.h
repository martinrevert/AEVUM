#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace aevum::params
{
    /**
     * Builds the complete APVTS parameter layout for AEVUM.
     * All parameters are automatable and safe for atomic audio-thread reads.
     */
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    /**
     * Pre-allocated smoothed values for zipper-free audio-thread parameter updates.
     */
    struct SmoothedParameterBank
    {
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterGain;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> filterCutoff;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> filterResonance;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> filterMorph;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> filterEnvAmount;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> kineticX;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> kineticY;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> stutterDepth;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> stutterRate;

        void prepare(double sampleRate, double rampTimeSeconds = 0.005) noexcept;
        void updateTargets(const juce::AudioProcessorValueTreeState& apvts) noexcept;
    };
} // namespace aevum::params
