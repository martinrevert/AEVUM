#pragma once

#include "DSPUtils.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace aevum::dsp
{
    enum class OscAWaveform : int
    {
        AnalogSaw = 0,
        MBSaw = 1,
        HarmonicSquare = 2,
        HardSyncScreamer = 3,
        VocalFormantChoir = 4,
        AcidWavefold = 5
    };

    enum class OscBWaveform : int
    {
        MBTriangleMetal = 0,
        PureSine = 1,
        AnalogSaw = 2,
        InharmonicBellFM = 3,
        RingModIndustrial = 4
    };

    /**
     * Fast, real-time safe Juno-106 / White-Air analog noise generator.
     */
    class JunoNoiseGenerator
    {
    public:
        void prepare(double sampleRate, uint32_t seed = 0x13579BDFu) noexcept
        {
            rngState = seed != 0u ? seed : 0x13579BDFu;
            const float fc = 14800.0f;
            const float wc = kTwoPi * std::min(fc, static_cast<float>(sampleRate) * 0.46f);
            const float dt = 1.0f / static_cast<float>(std::max(sampleRate, 1.0));
            lpCoeff = (wc * dt) / (1.0f + wc * dt);
            lpState = 0.0f;
        }

        void reset() noexcept
        {
            lpState = 0.0f;
        }

        [[nodiscard]] inline float processSample() noexcept
        {
            uint32_t x = rngState;
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            rngState = x;

            const float white = static_cast<float>(static_cast<int32_t>(x)) * 4.6566128730773926e-10f;
            lpState += lpCoeff * (white - lpState);
            return 0.60f * lpState + 0.40f * white;
        }

    private:
        uint32_t rngState = 0x13579BDFu;
        float lpCoeff = 0.65f;
        float lpState = 0.0f;
    };

    [[nodiscard]] inline float polyBlep(double t, double dt) noexcept
    {
        if (dt <= 0.0 || dt >= 0.5)
            return 0.0f;

        if (t < dt)
        {
            const double x = t / dt;
            return static_cast<float>(x + x - x * x - 1.0);
        }
        if (t > 1.0 - dt)
        {
            const double x = (t - 1.0) / dt;
            return static_cast<float>(x * x + x + x + 1.0);
        }
        return 0.0f;
    }

    /**
     * Flagship 3-Oscillator + 16-Voice SuperSaw Unison + Hard-Sync + Vowel Formant +
     * Wavefolder + Inharmonic Bell FM + Ring-Mod + Dual Sub-Body Engine.
     * Zero dynamic allocations; all state is fixed-size per voice.
     */
    class VoiceOscillatorBank
    {
    public:
        static constexpr int kMaxUnisonVoices = 16;

        struct Params
        {
            OscAWaveform oscAWave = OscAWaveform::MBSaw;
            int unisonVoices = 8;
            float unisonDetune = 0.34f;
            float unisonSpread = 0.88f;
            float oscALevel = 0.92f;

            OscBWaveform oscBWave = OscBWaveform::MBTriangleMetal;
            int oscBSemitones = 0;
            float oscBFmAmount = 0.32f;
            float oscBLevel = 0.35f;
            float subLevel = 0.48f;

            float noiseLevel = 0.08f;
            float noiseToFilter = 0.08f;
        };

        struct Output
        {
            float left = 0.0f;
            float right = 0.0f;
            float noiseMod = 0.0f;
        };

        void prepare(double sampleRate, uint32_t voiceSeed = 1u) noexcept
        {
            sr = sampleRate > 0.0 ? sampleRate : 44100.0;
            seedState = 0x9E3779B9u ^ (voiceSeed * 0x85EBCA6Bu);
            noise.prepare(sr, seedState);
            driftInc = kTwoPi * 0.38f / static_cast<float>(sr);
            reset();
        }

        void reset() noexcept
        {
            oscAPhases.fill(0.0);
            oscBPhaseL = 0.0;
            oscBPhaseR = 0.25;
            oscBInharmPhase = 0.0;
            subPhase1 = 0.0;
            subPhase2 = 0.0;
            driftPhase = static_cast<float>(seedState & 0xFFFFu) * 0.0001f;
            noise.reset();
        }

        void noteOn() noexcept
        {
            oscAPhases[0] = 0.0;
            for (int v = 1; v < kMaxUnisonVoices; ++v)
            {
                seedState ^= seedState << 13;
                seedState ^= seedState >> 17;
                seedState ^= seedState << 5;
                const double randPhase = static_cast<double>(seedState & 0xFFFFFFu) / static_cast<double>(0x1000000u);
                oscAPhases[static_cast<size_t>(v)] = randPhase;
            }
            oscBPhaseL = 0.0;
            oscBPhaseR = 0.37;
            oscBInharmPhase = 0.0;
            subPhase1 = 0.0;
            subPhase2 = 0.0;
        }

        [[nodiscard]] inline Output processSample(float baseMidiNote,
                                                  const Params& p,
                                                  float filterEnvTransient = 0.0f) noexcept
        {
            const int activeVoices = std::clamp(p.unisonVoices, 1, kMaxUnisonVoices);
            updateUnisonCacheIfNeeded(activeVoices, p.unisonDetune, p.unisonSpread);

            const double invSr = 1.0 / sr;
            const float maxHz = static_cast<float>(sr) * 0.46f;
            const float baseHz = std::clamp(midiNoteToHz(baseMidiNote), 20.0f, maxHz);

            // 1. Diva-style Analog VCO Drift & PWM LFO
            driftPhase += driftInc;
            if (driftPhase >= kTwoPi)
                driftPhase -= kTwoPi;
            const float sinDrift = std::sin(driftPhase);
            const float cosDrift = std::cos(driftPhase);
            const float analogDrift = sinDrift * 0.0018f; // +/- ~3.1 cents organic movement

            // 2. Evaluate Stereo Oscillator B (Cross-FM / Inharmonic Bell / Ring Mod / Layer)
            const float oscBNote = baseMidiNote + static_cast<float>(p.oscBSemitones);
            const float oscBHz = std::clamp(midiNoteToHz(oscBNote), 20.0f, maxHz);
            const double oscBDtL = static_cast<double>(oscBHz * (1.0f - 0.0022f * p.unisonSpread)) * invSr;
            const double oscBDtR = static_cast<double>(oscBHz * (1.0f + 0.0022f * p.unisonSpread)) * invSr;
            const double oscBInharmDt = std::min(oscBDtL * 2.41421356, 0.46); // sqrt(2)+1 metallic bell ratio

            const float oscBSampleL = evaluateOscB(oscBPhaseL, oscBInharmPhase, oscBDtL, p.oscBWave);
            const float oscBSampleR = evaluateOscB(oscBPhaseR, oscBInharmPhase, oscBDtR, p.oscBWave);
            const float oscBMono = 0.5f * (oscBSampleL + oscBSampleR);

            oscBPhaseL += oscBDtL;
            if (oscBPhaseL >= 1.0) oscBPhaseL -= 1.0;
            oscBPhaseR += oscBDtR;
            if (oscBPhaseR >= 1.0) oscBPhaseR -= 1.0;
            oscBInharmPhase += oscBInharmDt;
            if (oscBInharmPhase >= 1.0) oscBInharmPhase -= 1.0;

            // 3. Oscillator C: Dual Sub-Body (-12st & -24st) + Harmonic Fifth/Octave Reinforcement
            const float subHz1 = std::clamp(baseHz * 0.5f, 18.0f, maxHz);
            const float subHz2 = std::clamp(baseHz * 0.25f, 16.0f, maxHz);
            const double subDt1 = static_cast<double>(subHz1) * invSr;
            const double subDt2 = static_cast<double>(subHz2) * invSr;

            const float subSaw1 = static_cast<float>(2.0 * subPhase1 - 1.0) - polyBlep(subPhase1, subDt1);
            const float subSine1 = std::sin(static_cast<float>(subPhase1) * kTwoPi);
            const float subSine2 = std::sin(static_cast<float>(subPhase2) * kTwoPi);
            const float subSample = (0.52f * subSine1 + 0.30f * subSaw1 + 0.22f * subSine2) * p.subLevel;

            subPhase1 += subDt1;
            if (subPhase1 >= 1.0) subPhase1 -= 1.0;
            subPhase2 += subDt2;
            if (subPhase2 >= 1.0) subPhase2 -= 1.0;

            // 4. Analog Air Noise
            const float noiseSample = noise.processSample();

            // 5. Dynamic Cross-FM Index
            const float dynamicFmIndex = p.oscBFmAmount * (0.45f + 0.28f * filterEnvTransient);
            const double fmPhaseOffset = static_cast<double>(oscBMono * dynamicFmIndex);

            // Dynamic timbre parameter for Sync Ratio, Vowel Formant Morph, PWM & Wavefold
            const float timbreMod = std::clamp(0.25f + 0.55f * filterEnvTransient + 0.35f * p.oscBFmAmount + 0.15f * sinDrift, 0.0f, 1.0f);
            const float pw = std::clamp(0.32f + 0.16f * cosDrift + 0.15f * filterEnvTransient, 0.12f, 0.88f);

            // 6. Evaluate Oscillator A with up to 16-Voice SuperSaw Stereo Unison
            float sumL = 0.0f;
            float sumR = 0.0f;

            for (int v = 0; v < activeVoices; ++v)
            {
                const float driftSign = ((v & 1) == 0) ? 1.0f : -1.0f;
                const float ratio = cachedDetuneRatio[static_cast<size_t>(v)] * (1.0f + analogDrift * driftSign);
                const float voiceHz = std::clamp(baseHz * ratio, 20.0f, maxHz);
                const double voiceDt = static_cast<double>(voiceHz) * invSr;

                double& ph = oscAPhases[static_cast<size_t>(v)];
                double modPhase = ph + fmPhaseOffset;
                modPhase -= std::floor(modPhase);

                float sampleA = evaluateOscA(modPhase, voiceDt, p.oscAWave, pw, timbreMod);

                // If Osc B is in RingModIndustrial mode, blend analog ring modulation
                if (p.oscBWave == OscBWaveform::RingModIndustrial)
                {
                    const float ring = sampleA * oscBMono;
                    sampleA = lerp(sampleA, ring * 1.45f, 0.45f + 0.45f * p.oscBFmAmount);
                }

                sumL += sampleA * cachedGainL[static_cast<size_t>(v)];
                sumR += sampleA * cachedGainR[static_cast<size_t>(v)];

                ph += voiceDt;
                if (ph >= 1.0)
                    ph -= 1.0;
            }

            const float oscAL = sumL * cachedNormGain * p.oscALevel;
            const float oscAR = sumR * cachedNormGain * p.oscALevel;

            const float noiseAirL = noiseSample * p.noiseLevel * 0.55f;
            const float noiseAirR = -noiseSample * p.noiseLevel * 0.45f;

            Output out;
            out.left  = oscAL + subSample + (oscBSampleL * p.oscBLevel) + noiseAirL;
            out.right = oscAR + subSample + (oscBSampleR * p.oscBLevel) + noiseAirR;
            out.noiseMod = noiseSample * p.noiseToFilter;
            return out;
        }

    private:
        double sr = 44100.0;
        uint32_t seedState = 0x13579BDFu;
        std::array<double, kMaxUnisonVoices> oscAPhases {};
        double oscBPhaseL = 0.0;
        double oscBPhaseR = 0.37;
        double oscBInharmPhase = 0.0;
        double subPhase1 = 0.0;
        double subPhase2 = 0.0;
        float driftPhase = 0.0f;
        float driftInc = 0.00004f;
        JunoNoiseGenerator noise;

        int cachedVoices = -1;
        float cachedDetune = -1.0f;
        float cachedSpread = -1.0f;
        float cachedNormGain = 1.0f;
        std::array<float, kMaxUnisonVoices> cachedDetuneRatio {};
        std::array<float, kMaxUnisonVoices> cachedGainL {};
        std::array<float, kMaxUnisonVoices> cachedGainR {};

        inline void updateUnisonCacheIfNeeded(int activeVoices, float detune, float spread) noexcept
        {
            if (activeVoices == cachedVoices && detune == cachedDetune && spread == cachedSpread)
                return;

            cachedVoices = activeVoices;
            cachedDetune = detune;
            cachedSpread = spread;
            cachedNormGain = 1.28f / std::pow(static_cast<float>(activeVoices), 0.43f);

            const float maxDetuneSemitones = detune * 0.68f; // up to +/- 68 cents
            for (int v = 0; v < activeVoices; ++v)
            {
                const float normPos = (activeVoices > 1)
                                          ? ((2.0f * static_cast<float>(v) / static_cast<float>(activeVoices - 1)) - 1.0f)
                                          : 0.0f;
                const float shapedPos = std::copysign(std::pow(std::abs(normPos), 1.35f), normPos);
                const float detuneSemis = shapedPos * maxDetuneSemitones;
                cachedDetuneRatio[static_cast<size_t>(v)] = std::exp2(detuneSemis * (1.0f / 12.0f));

                const float panSign = (v % 2 == 0) ? -1.0f : 1.0f;
                const float panAmount = (activeVoices == 1) ? 0.0f : (panSign * std::pow(std::abs(normPos), 0.85f) * spread);
                const float angle = (panAmount * 0.5f + 0.5f) * (kPi * 0.5f);
                cachedGainL[static_cast<size_t>(v)] = std::cos(angle);
                cachedGainR[static_cast<size_t>(v)] = std::sin(angle);
            }
        }

        [[nodiscard]] static inline float evaluateOscA(double phase,
                                                       double dt,
                                                       OscAWaveform wave,
                                                       float pw,
                                                       float timbreMod) noexcept
        {
            switch (wave)
            {
                case OscAWaveform::AnalogSaw:
                {
                    const float saw = static_cast<float>(2.0 * phase - 1.0) - polyBlep(phase, dt);
                    const float body = std::sin(static_cast<float>(phase) * kTwoPi) * 0.20f;
                    return saw + body;
                }
                case OscAWaveform::MBSaw:
                {
                    // Triple-Harmonic SuperSaw (1x + 2x + 3x PolyBLEP saws) for Anyma/Serum festival sheen
                    const float saw1 = static_cast<float>(2.0 * phase - 1.0) - polyBlep(phase, dt);

                    double p2 = phase * 2.0; p2 -= std::floor(p2);
                    const double dt2 = std::min(dt * 2.0, 0.48);
                    const float saw2 = static_cast<float>(2.0 * p2 - 1.0) - polyBlep(p2, dt2);

                    double p3 = phase * 3.0; p3 -= std::floor(p3);
                    const double dt3 = std::min(dt * 3.0, 0.48);
                    const float saw3 = static_cast<float>(2.0 * p3 - 1.0) - polyBlep(p3, dt3);

                    return 0.72f * saw1 + 0.32f * saw2 + 0.16f * saw3;
                }
                case OscAWaveform::HarmonicSquare:
                {
                    float sq = (phase < static_cast<double>(pw)) ? 1.0f : -1.0f;
                    sq += polyBlep(phase, dt);
                    double p2 = phase + (1.0 - static_cast<double>(pw));
                    if (p2 >= 1.0) p2 -= 1.0;
                    sq -= polyBlep(p2, dt);
                    const float sawEdge = static_cast<float>(2.0 * phase - 1.0) - polyBlep(phase, dt);
                    return 0.78f * sq + 0.22f * sawEdge;
                }
                case OscAWaveform::HardSyncScreamer:
                {
                    // Master-Slave Windowed Hard Sync (sweeps harmonic slave ratio 1.8x -> 5.8x)
                    const double syncRatio = 1.8 + static_cast<double>(timbreMod) * 4.0;
                    double slavePhase = phase * syncRatio;
                    slavePhase -= std::floor(slavePhase);
                    const double slaveDt = std::min(dt * syncRatio, 0.48);
                    const float slaveSaw = static_cast<float>(2.0 * slavePhase - 1.0) - polyBlep(slavePhase, slaveDt);
                    const float masterWin = std::sin(static_cast<float>(phase) * kPi);
                    const float fundSaw = static_cast<float>(2.0 * phase - 1.0) - polyBlep(phase, dt);
                    return 0.75f * (slaveSaw * masterWin) + 0.35f * fundSaw;
                }
                case OscAWaveform::VocalFormantChoir:
                {
                    // Multi-Formant Vowel Synthesizer (morphs A -> E -> O choir formants)
                    const float win = 0.5f * (1.0f - std::cos(static_cast<float>(phase) * kTwoPi));
                    const float f1 = std::sin(static_cast<float>(phase) * kTwoPi * (2.0f + timbreMod * 1.5f));
                    const float f2 = std::sin(static_cast<float>(phase) * kTwoPi * (4.0f + timbreMod * 3.0f));
                    const float f3 = std::sin(static_cast<float>(phase) * kTwoPi * 9.0f);
                    const float fund = static_cast<float>(2.0 * phase - 1.0) - polyBlep(phase, dt);
                    return (0.55f * f1 + 0.35f * f2 + 0.18f * f3) * win + 0.28f * fund;
                }
                case OscAWaveform::AcidWavefold:
                {
                    // West-Coast Multi-Stage Wavefolder + Acid Diode Edge
                    const float base = std::sin(static_cast<float>(phase) * kTwoPi);
                    const float foldDrive = 1.6f + timbreMod * 3.6f;
                    const float folded = std::sin(base * foldDrive * kPi * 0.75f);
                    const float saw = static_cast<float>(2.0 * phase - 1.0) - polyBlep(phase, dt);
                    return 0.68f * folded + 0.38f * saw;
                }
            }
            return 0.0f;
        }

        [[nodiscard]] static inline float evaluateOscB(double phase,
                                                       double inharmPhase,
                                                       double dt,
                                                       OscBWaveform wave) noexcept
        {
            switch (wave)
            {
                case OscBWaveform::MBTriangleMetal:
                {
                    const float tri = 1.0f - 4.0f * static_cast<float>(std::abs(phase - 0.5));
                    const float metal = std::sin(static_cast<float>(phase) * kTwoPi * 3.0f) * 0.34f
                                      + std::sin(static_cast<float>(phase) * kTwoPi * 5.0f) * 0.18f;
                    return 0.76f * tri + metal;
                }
                case OscBWaveform::PureSine:
                {
                    return std::sin(static_cast<float>(phase) * kTwoPi);
                }
                case OscBWaveform::AnalogSaw:
                {
                    const float saw = static_cast<float>(2.0 * phase - 1.0);
                    return saw - polyBlep(phase, dt);
                }
                case OscBWaveform::InharmonicBellFM:
                {
                    // Metallic Bell / Gong FM pair (1 : sqrt(2)+1 ratio)
                    const float mod = std::sin(static_cast<float>(inharmPhase) * kTwoPi);
                    return std::sin(static_cast<float>(phase) * kTwoPi + mod * 2.1f);
                }
                case OscBWaveform::RingModIndustrial:
                {
                    const float sq = (phase < 0.5) ? 1.0f : -1.0f;
                    const float inharm = std::sin(static_cast<float>(inharmPhase) * kTwoPi);
                    return 0.65f * sq + 0.45f * inharm;
                }
            }
            return 0.0f;
        }
    };
} // namespace aevum::dsp
