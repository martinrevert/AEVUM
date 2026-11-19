#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "SynthSound.h"
#include "DSP/OscillatorEngine.h"
#include "DSP/ZeroDelaySVF.h"

namespace aevum
{
    /**
     * Flagship Polyphonic Synthesizer Voice for AEVUM.
     * Includes:
     * - 16-Voice SuperSaw Unison + 6 Osc A Models + Stereo Osc B + Dual Sub-Body
     * - Dedicated Per-Voice 24 dB/oct (4-Pole Cascaded) Non-Linear ZDF Filter
     * - Per-Voice Snappy Filter ADSR + Keyboard Tracking + Velocity Tracking
     * - Per-Voice Pitch Envelope (Kick Punch / Laser Attack / Pitch Dive Drop / Riser)
     * - Per-Voice LFO (Sine Vibrato / Triangle Siren / Sample & Hold Random Glitch)
     */
    class MelodicTechnoVoice final : public juce::SynthesiserVoice
    {
    public:
        struct VoiceFilterAndModParams
        {
            float baseCutoffHz = 3400.0f;
            float baseResonanceQ = 1.6f;
            float baseMorph = 0.0f;
            float filterEnvAmount = 0.65f;

            // Per-preset expressive pitch trajectory & LFO profile
            float pitchEnvStartSemis = 0.0f;  // e.g. +18st punch, +24st drop start, -24st riser start
            float pitchEnvDecaySec = 0.012f;  // 0.008s transient up to 3.5s riser/drop
            float lfoRateHz = 4.5f;
            float lfoPitchSemis = 0.0f;       // Vibrato / Siren depth
            float lfoFilterOctaves = 0.0f;    // LFO / S&H filter modulation
            bool  lfoSampleAndHold = false;
        };

        explicit MelodicTechnoVoice(uint32_t voiceIndex = 0) noexcept
            : voiceSeed(voiceIndex + 1u)
        {
        }

        void prepare(double sampleRate, int samplesPerBlock);

        bool canPlaySound(juce::SynthesiserSound* sound) override;

        void startNote(int midiNoteNumber,
                       float velocity,
                       juce::SynthesiserSound* sound,
                       int currentPitchWheelPosition) override;

        void stopNote(float velocity, bool allowTailOff) override;
        void pitchWheelMoved(int newPitchWheelValue) override;
        void controllerMoved(int controllerNumber, int newControllerValue) override;

        void renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                             int startSample,
                             int numSamples) override;

        void setEnvelopeParameters(float attackSec, float decaySec, float sustainLevel, float releaseSec) noexcept;
        void setOscillatorParameters(const dsp::VoiceOscillatorBank::Params& newParams) noexcept;
        void setFilterAndModParameters(const VoiceFilterAndModParams& newMod) noexcept;

        [[nodiscard]] float getCurrentFilterEnvValue() const noexcept { return isVoiceActive() ? lastFilterEnv : 0.0f; }
        [[nodiscard]] float getCurrentKeytrackOctaves() const noexcept { return isVoiceActive() ? keytrackOctaves : 0.0f; }

    private:
        uint32_t voiceSeed = 1u;
        uint32_t lfoRng = 0x2468ACE1u;
        double currentSampleRate = 44100.0;
        float noteVelocity = 0.0f;
        float pitchBendSemitones = 0.0f;
        int currentMidiNote = 60;
        float keytrackOctaves = 0.0f;

        dsp::VoiceOscillatorBank oscBank;
        dsp::VoiceOscillatorBank::Params oscParams {};
        dsp::PerVoiceZDF24Filter voiceFilter;
        VoiceFilterAndModParams modParams {};

        juce::ADSR ampAdsr;
        juce::ADSR::Parameters adsrParams { 0.003f, 0.55f, 0.70f, 0.40f };

        juce::ADSR filterAdsr;
        juce::ADSR::Parameters filterAdsrParams { 0.001f, 0.35f, 0.20f, 0.25f };
        float lastFilterEnv = 0.0f;

        float pitchEnvState = 0.0f;
        float pitchEnvCoeff = 0.995f;

        float lfoPhase = 0.0f;
        float lfoHoldValue = 0.0f;
    };
} // namespace aevum
