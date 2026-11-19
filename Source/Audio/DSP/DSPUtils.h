#pragma once

#include <cmath>
#include <algorithm>
#include <juce_core/juce_core.h>

namespace aevum::dsp
{
    inline constexpr float kPi = juce::MathConstants<float>::pi;
    inline constexpr float kTwoPi = juce::MathConstants<float>::twoPi;

    /** Real-time safe MIDI note (with fractional pitch offset) to Hz conversion. */
    [[nodiscard]] inline float midiNoteToHz(float midiNote) noexcept
    {
        return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
    }

    /** Real-time safe dB to linear gain conversion. */
    [[nodiscard]] inline float dbToGain(float dB) noexcept
    {
        return std::pow(10.0f, dB * 0.05f);
    }

    /** Fast branchless soft-clipper approximation for audio-rate saturation. */
    [[nodiscard]] inline float fastTanh(float x) noexcept
    {
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    /** Linear interpolation helper. */
    [[nodiscard]] inline float lerp(float a, float b, float t) noexcept
    {
        return a + t * (b - a);
    }

    /** Clamps frequency safely below Nyquist to preserve ZDF filter stability. */
    [[nodiscard]] inline float clampFrequency(float hz, double sampleRate) noexcept
    {
        const float maxHz = static_cast<float>(sampleRate) * 0.45f;
        return std::clamp(hz, 20.0f, maxHz);
    }
} // namespace aevum::dsp
