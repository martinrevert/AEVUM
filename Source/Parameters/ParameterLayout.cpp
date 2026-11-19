#include "ParameterLayout.h"
#include "ParameterIDs.h"
#include "../Audio/DSP/DSPUtils.h"
#include <vector>

namespace aevum::params
{
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> layout;

        // Master
        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { masterGain, 1 },
            "Master Gain",
            juce::NormalisableRange<float>(-60.0f, 6.0f, 0.01f),
            -1.5f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        // Oscillator A (6 distinct synthesis models, up to 16 unison voices)
        layout.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { oscAWaveform, 1 },
            "Osc A Synthesis Model",
            juce::StringArray {
                "Analog Saw (Diva VCO)",
                "MB SuperSaw (Anyma)",
                "Harmonic PWM Pulse",
                "Hard-Sync Screamer",
                "Vocal Formant Choir",
                "Acid Wavefold"
            },
            1));

        layout.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID { oscAUnisonVoices, 1 },
            "Osc A Unison Voices",
            1, 16, 8));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { oscAUnisonDetune, 1 },
            "Osc A Unison Detune",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.34f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { oscAUnisonSpread, 1 },
            "Osc A Stereo Spread",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.88f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { oscALevel, 1 },
            "Osc A Level",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.92f));

        // Oscillator B & Sub Body (5 distinct modulator/layer models)
        layout.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { oscBWaveform, 1 },
            "Osc B Synthesis Model",
            juce::StringArray {
                "MB Triangle Metal",
                "Pure Sub Sine",
                "Analog Saw",
                "Inharmonic Bell FM",
                "Ring Mod Industrial"
            },
            0));

        layout.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID { oscBSemitones, 1 },
            "Osc B Semitones",
            -36, 24, 0));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { oscBFmAmount, 1 },
            "Osc B Cross-FM",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.32f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { oscBLevel, 1 },
            "Osc B Level",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.35f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { subLevel, 1 },
            "Sub Body (-12st)",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.48f));

        // Noise
        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { noiseLevel, 1 },
            "Analog Noise Level",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.08f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { noiseToFilter, 1 },
            "Noise -> Filter Cutoff",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.08f));

        // Amp Envelope
        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ampAttack, 1 },
            "Amp Attack",
            juce::NormalisableRange<float>(0.001f, 5.0f, 0.001f, 0.35f),
            0.003f,
            juce::AudioParameterFloatAttributes().withLabel("s")));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ampDecay, 1 },
            "Amp Decay",
            juce::NormalisableRange<float>(0.005f, 8.0f, 0.001f, 0.35f),
            0.55f,
            juce::AudioParameterFloatAttributes().withLabel("s")));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ampSustain, 1 },
            "Amp Sustain",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.70f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ampRelease, 1 },
            "Amp Release",
            juce::NormalisableRange<float>(0.005f, 10.0f, 0.001f, 0.35f),
            0.40f,
            juce::AudioParameterFloatAttributes().withLabel("s")));

        // ZDF Filter
        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { filterCutoff, 1 },
            "Filter Cutoff",
            juce::NormalisableRange<float>(20.0f, 20000.0f, 0.1f, 0.28f),
            3400.0f,
            juce::AudioParameterFloatAttributes().withLabel("Hz")));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { filterResonance, 1 },
            "Filter Resonance",
            juce::NormalisableRange<float>(0.5f, 12.0f, 0.01f, 0.5f),
            1.6f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { filterMorph, 1 },
            "Filter Topology Morph",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.0f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { filterEnvAmount, 1 },
            "Filter Env Amount",
            juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f),
            0.65f));

        // Kinetic Spectral Sweep Engine & Stutter Chopper
        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { kineticX, 1 },
            "Kinetic Pad X",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.25f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { kineticY, 1 },
            "Kinetic Pad Y",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.48f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { kineticInertia, 1 },
            "Kinetic Inertia",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.65f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { kineticReactive, 1 },
            "Audio-Reactive Sweep",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.45f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { kineticCurve, 1 },
            "Sweep Curvature Morph",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.25f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { stutterDepth, 1 },
            "Stutter Chopper Gate",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.0f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { stutterRate, 1 },
            "Stutter Chopper Rate",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.55f));

        // Master FX Rack
        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ottAmount, 1 },
            "OTT Multiband",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.45f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { satDrive, 1 },
            "4x Oversampled Drive",
            juce::NormalisableRange<float>(1.0f, 10.0f, 0.01f),
            2.1f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { delayMix, 1 },
            "Ping-Pong Delay Mix",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.28f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { reverbMix, 1 },
            "Dattorro Reverb Mix",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
            0.42f));

        layout.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { reverbDecay, 1 },
            "Dattorro Reverb Decay",
            juce::NormalisableRange<float>(0.0f, 0.99f, 0.001f),
            0.82f));

        return { layout.begin(), layout.end() };
    }

    void SmoothedParameterBank::prepare(double sampleRate, double rampTimeSeconds) noexcept
    {
        masterGain.reset(sampleRate, rampTimeSeconds);
        filterCutoff.reset(sampleRate, rampTimeSeconds);
        filterResonance.reset(sampleRate, rampTimeSeconds);
        filterMorph.reset(sampleRate, rampTimeSeconds);
        filterEnvAmount.reset(sampleRate, rampTimeSeconds);
        kineticX.reset(sampleRate, rampTimeSeconds);
        kineticY.reset(sampleRate, rampTimeSeconds);
        stutterDepth.reset(sampleRate, rampTimeSeconds);
        stutterRate.reset(sampleRate, rampTimeSeconds);
    }

    void SmoothedParameterBank::updateTargets(const juce::AudioProcessorValueTreeState& apvts) noexcept
    {
        const float gainDb = apvts.getRawParameterValue(params::masterGain)->load(std::memory_order_relaxed);
        masterGain.setTargetValue(dsp::dbToGain(gainDb));

        filterCutoff.setTargetValue(apvts.getRawParameterValue(params::filterCutoff)->load(std::memory_order_relaxed));
        filterResonance.setTargetValue(apvts.getRawParameterValue(params::filterResonance)->load(std::memory_order_relaxed));
        filterMorph.setTargetValue(apvts.getRawParameterValue(params::filterMorph)->load(std::memory_order_relaxed));
        filterEnvAmount.setTargetValue(apvts.getRawParameterValue(params::filterEnvAmount)->load(std::memory_order_relaxed));
        kineticX.setTargetValue(apvts.getRawParameterValue(params::kineticX)->load(std::memory_order_relaxed));
        kineticY.setTargetValue(apvts.getRawParameterValue(params::kineticY)->load(std::memory_order_relaxed));
        stutterDepth.setTargetValue(apvts.getRawParameterValue(params::stutterDepth)->load(std::memory_order_relaxed));
        stutterRate.setTargetValue(apvts.getRawParameterValue(params::stutterRate)->load(std::memory_order_relaxed));
    }
} // namespace aevum::params
