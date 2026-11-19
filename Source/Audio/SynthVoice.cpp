#include "SynthVoice.h"
#include <algorithm>
#include <cmath>

namespace aevum
{
    void MelodicTechnoVoice::prepare(double sampleRate, int /*samplesPerBlock*/)
    {
        currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
        oscBank.prepare(currentSampleRate, voiceSeed);
        voiceFilter.prepare(currentSampleRate);

        ampAdsr.setSampleRate(currentSampleRate);
        ampAdsr.setParameters(adsrParams);
        ampAdsr.reset();

        filterAdsr.setSampleRate(currentSampleRate);
        filterAdsr.setParameters(filterAdsrParams);
        filterAdsr.reset();

        lfoRng = 0x2468ACE1u ^ (voiceSeed * 0x9E3779B9u);
        pitchEnvState = 0.0f;
        lastFilterEnv = 0.0f;
    }

    bool MelodicTechnoVoice::canPlaySound(juce::SynthesiserSound* sound)
    {
        return dynamic_cast<MelodicTechnoSound*>(sound) != nullptr;
    }

    void MelodicTechnoVoice::startNote(int midiNoteNumber,
                                       float velocity,
                                       juce::SynthesiserSound* /*sound*/,
                                       int currentPitchWheelPosition)
    {
        currentMidiNote = midiNoteNumber;
        noteVelocity = std::clamp(velocity, 0.1f, 1.0f);
        keytrackOctaves = ((static_cast<float>(midiNoteNumber) - 60.0f) / 12.0f) * 0.70f
                        + (noteVelocity - 0.5f) * 0.65f;

        pitchWheelMoved(currentPitchWheelPosition);
        oscBank.noteOn();
        voiceFilter.reset();

        ampAdsr.setParameters(adsrParams);
        ampAdsr.noteOn();

        filterAdsr.setParameters(filterAdsrParams);
        filterAdsr.noteOn();

        pitchEnvState = 1.0f;
        const float tau = std::max(0.005f, modParams.pitchEnvDecaySec);
        pitchEnvCoeff = std::exp(-1.0f / (tau * static_cast<float>(currentSampleRate)));

        lfoPhase = 0.0f;
        lastFilterEnv = 1.0f;
    }

    void MelodicTechnoVoice::stopNote(float /*velocity*/, bool allowTailOff)
    {
        if (allowTailOff)
        {
            ampAdsr.noteOff();
            filterAdsr.noteOff();
        }
        else
        {
            ampAdsr.reset();
            filterAdsr.reset();
            lastFilterEnv = 0.0f;
            clearCurrentNote();
        }
    }

    void MelodicTechnoVoice::pitchWheelMoved(int newPitchWheelValue)
    {
        const float normalized = (static_cast<float>(newPitchWheelValue) - 8192.0f) / 8192.0f;
        pitchBendSemitones = normalized * 2.0f;
    }

    void MelodicTechnoVoice::controllerMoved(int /*controllerNumber*/, int /*newControllerValue*/)
    {
    }

    void MelodicTechnoVoice::setEnvelopeParameters(float attackSec,
                                                   float decaySec,
                                                   float sustainLevel,
                                                   float releaseSec) noexcept
    {
        adsrParams.attack = attackSec;
        adsrParams.decay = decaySec;
        adsrParams.sustain = sustainLevel;
        adsrParams.release = releaseSec;
        ampAdsr.setParameters(adsrParams);

        filterAdsrParams.attack  = std::min(attackSec, 0.035f);
        filterAdsrParams.decay   = std::clamp(decaySec * 0.68f, 0.035f, 4.0f);
        filterAdsrParams.sustain = sustainLevel * 0.25f;
        filterAdsrParams.release = std::clamp(releaseSec * 0.75f, 0.025f, 4.0f);
        filterAdsr.setParameters(filterAdsrParams);
    }

    void MelodicTechnoVoice::setOscillatorParameters(const dsp::VoiceOscillatorBank::Params& newParams) noexcept
    {
        oscParams = newParams;
    }

    void MelodicTechnoVoice::setFilterAndModParameters(const VoiceFilterAndModParams& newMod) noexcept
    {
        modParams = newMod;
        const float tau = std::max(0.005f, modParams.pitchEnvDecaySec);
        pitchEnvCoeff = std::exp(-1.0f / (tau * static_cast<float>(currentSampleRate)));
    }

    void MelodicTechnoVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                                             int startSample,
                                             int numSamples)
    {
        if (!isVoiceActive())
            return;

        const int numChannels = outputBuffer.getNumChannels();
        const float baseNote = static_cast<float>(currentMidiNote) + pitchBendSemitones;
        const float voiceGain = (0.38f + 0.62f * noteVelocity) * 0.42f;
        const float lfoInc = std::max(0.05f, modParams.lfoRateHz) / static_cast<float>(currentSampleRate);

        float* outL = outputBuffer.getWritePointer(0);
        float* outR = (numChannels >= 2) ? outputBuffer.getWritePointer(1) : nullptr;

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const float env = ampAdsr.getNextSample();
            const float fEnv = filterAdsr.getNextSample();
            lastFilterEnv = fEnv * (0.40f + 0.60f * fEnv);

            if (!ampAdsr.isActive())
            {
                lastFilterEnv = 0.0f;
                clearCurrentNote();
                break;
            }

            // 1. Per-Voice LFO (Sine/Triangle or Sample & Hold Random Glitch)
            lfoPhase += lfoInc;
            if (lfoPhase >= 1.0f)
            {
                lfoPhase -= 1.0f;
                lfoRng ^= lfoRng << 13;
                lfoRng ^= lfoRng >> 17;
                lfoRng ^= lfoRng << 5;
                lfoHoldValue = static_cast<float>(static_cast<int32_t>(lfoRng)) * 4.6566128730773926e-10f;
            }
            const float lfoVal = modParams.lfoSampleAndHold
                                     ? lfoHoldValue
                                     : std::sin(lfoPhase * dsp::kTwoPi);

            // 2. Per-Voice Pitch Envelope (Riser / Drop / Kick-Punch / Laser Attack)
            const float pitchOffsetSemis = modParams.pitchEnvStartSemis * pitchEnvState
                                         + lfoVal * modParams.lfoPitchSemis;
            pitchEnvState *= pitchEnvCoeff;

            // 3. Evaluate 3-Oscillator + 16-Voice SuperSaw Unison Bank
            auto oscOut = oscBank.processSample(baseNote + pitchOffsetSemis, oscParams, lastFilterEnv);

            // 4. Per-Voice 24 dB/oct Cascaded Non-Linear ZDF Filter
            const float envOct = lastFilterEnv * modParams.filterEnvAmount * 4.8f;
            const float lfoOct = lfoVal * modParams.lfoFilterOctaves;
            const float noiseOct = oscOut.noiseMod * 0.85f;
            // Open per-voice ceiling slightly (+0.85 oct) so the master Kinetic Sweeper can sculpt on top without double-darkening
            const float voiceCutoff = dsp::clampFrequency(
                modParams.baseCutoffHz * std::exp2(0.85f + envOct + keytrackOctaves + lfoOct + noiseOct),
                currentSampleRate);

            voiceFilter.processStereoSample(oscOut.left,
                                            oscOut.right,
                                            voiceCutoff,
                                            modParams.baseResonanceQ,
                                            modParams.baseMorph,
                                            1.18f + 0.35f * lastFilterEnv);

            const float scale = env * voiceGain;
            if (outR != nullptr)
            {
                outL[startSample + sample] += oscOut.left * scale;
                outR[startSample + sample] += oscOut.right * scale;
            }
            else
            {
                outL[startSample + sample] += 0.5f * (oscOut.left + oscOut.right) * scale;
            }
        }
    }
} // namespace aevum
