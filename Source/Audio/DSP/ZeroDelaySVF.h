#pragma once

#include "DSPUtils.h"
#include <cmath>
#include <algorithm>

namespace aevum::dsp
{
    /**
     * Andy Simper (Cytomic) Zero-Delay Feedback State Variable Filter (TPT).
     * Includes internal non-linear state saturation for Diva-grade analog character.
     */
    template <typename SampleType = float>
    class ZeroDelaySVF
    {
    public:
        struct Coefficients
        {
            SampleType g  = SampleType(0);
            SampleType k  = SampleType(1);
            SampleType a1 = SampleType(0);
            SampleType a2 = SampleType(0);
            SampleType a3 = SampleType(0);
        };

        void prepare(double sampleRate) noexcept
        {
            sr = sampleRate > 0.0 ? sampleRate : 44100.0;
            reset();
        }

        void reset() noexcept
        {
            s1 = SampleType(0);
            s2 = SampleType(0);
        }

        [[nodiscard]] Coefficients computeCoefficients(SampleType cutoffHz, SampleType resonanceQ) const noexcept
        {
            const SampleType fc = static_cast<SampleType>(clampFrequency(static_cast<float>(cutoffHz), sr));
            const SampleType q  = std::max(resonanceQ, SampleType(0.5));

            Coefficients c;
            c.g  = std::tan(static_cast<SampleType>(kPi) * fc / static_cast<SampleType>(sr));
            c.k  = SampleType(1) / q;
            c.a1 = SampleType(1) / (SampleType(1) + c.g * (c.g + c.k));
            c.a2 = c.g * c.a1;
            c.a3 = c.g * c.a2;
            return c;
        }

        [[nodiscard]] inline SampleType processSample(SampleType input,
                                                      const Coefficients& c,
                                                      SampleType morph) noexcept
        {
            // Non-linear feedback saturation inside ZDF loop (Diva/Moog style)
            const SampleType satS1 = static_cast<SampleType>(fastTanh(static_cast<float>(s1)));
            const SampleType v3 = input - s2;
            const SampleType v1 = c.a1 * satS1 + c.a2 * v3;
            const SampleType v2 = s2 + c.a2 * satS1 + c.a3 * v3;

            s1 = SampleType(2) * v1 - satS1;
            s2 = SampleType(2) * v2 - s2;

            const SampleType lp = v2;
            const SampleType bp = static_cast<SampleType>(fastTanh(static_cast<float>(v1) * (1.15f + 0.25f * static_cast<float>(c.k))));
            const SampleType hp = input - c.k * v1 - v2;

            const SampleType m = std::clamp(morph, SampleType(0), SampleType(1));
            if (m <= SampleType(0.5))
            {
                const SampleType t = m * SampleType(2);
                return lp + t * (bp - lp);
            }
            const SampleType t = (m - SampleType(0.5)) * SampleType(2);
            return bp + t * (hp - bp);
        }

    private:
        double sr = 44100.0;
        SampleType s1 = SampleType(0);
        SampleType s2 = SampleType(0);
    };

    /**
     * Stereo ZDF SVF (2-pole, 12 dB/oct) for master bus sculpting.
     */
    class StereoZeroDelaySVF
    {
    public:
        void prepare(double sampleRate) noexcept
        {
            filterL.prepare(sampleRate);
            filterR.prepare(sampleRate);
        }

        void reset() noexcept
        {
            filterL.reset();
            filterR.reset();
        }

        inline void processStereoSample(float& left,
                                        float& right,
                                        float cutoffHz,
                                        float resonanceQ,
                                        float morph) noexcept
        {
            const auto coeffs = filterL.computeCoefficients(cutoffHz, resonanceQ);
            left  = filterL.processSample(left, coeffs, morph);
            right = filterR.processSample(right, coeffs, morph);
        }

    private:
        ZeroDelaySVF<float> filterL;
        ZeroDelaySVF<float> filterR;
    };

    /**
     * Per-Voice 24 dB/oct (4-Pole Cascaded) Non-Linear ZDF Filter.
     * Cascades two 2-pole ZDF stages per voice with internal drive and
     * dual-peak formant spread when morph is active.
     */
    class PerVoiceZDF24Filter
    {
    public:
        void prepare(double sampleRate) noexcept
        {
            stage1L.prepare(sampleRate);
            stage1R.prepare(sampleRate);
            stage2L.prepare(sampleRate);
            stage2R.prepare(sampleRate);
        }

        void reset() noexcept
        {
            stage1L.reset();
            stage1R.reset();
            stage2L.reset();
            stage2R.reset();
            subSampleCounter = 0;
        }

        inline void processStereoSample(float& left,
                                        float& right,
                                        float cutoffHz,
                                        float resonanceQ,
                                        float morph,
                                        float drive = 1.25f) noexcept
        {
            // Update tan() coefficients every 2 samples per voice for ultra-high precision with low overhead
            if ((subSampleCounter++ & 1) == 0)
            {
                const float qStage1 = std::clamp(resonanceQ * 0.85f, 0.5f, 10.0f);
                const float qStage2 = std::clamp(resonanceQ * 1.05f, 0.5f, 12.0f);
                // Dual-peak formant spread when morph is in the midrange
                const float formantSpread = 1.0f + std::sin(std::clamp(morph, 0.0f, 1.0f) * kPi) * 0.45f;
                c1 = stage1L.computeCoefficients(cutoffHz, qStage1);
                c2 = stage2L.computeCoefficients(cutoffHz * formantSpread, qStage2);
            }

            left  = fastTanh(left * drive);
            right = fastTanh(right * drive);

            left  = stage1L.processSample(left,  c1, morph);
            right = stage1R.processSample(right, c1, morph);

            left  = stage2L.processSample(left,  c2, morph * 0.75f);
            right = stage2R.processSample(right, c2, morph * 0.75f);
        }

    private:
        ZeroDelaySVF<float> stage1L, stage1R;
        ZeroDelaySVF<float> stage2L, stage2R;
        ZeroDelaySVF<float>::Coefficients c1 {}, c2 {};
        int subSampleCounter = 0;
    };
} // namespace aevum::dsp
