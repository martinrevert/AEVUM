#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Audio/SynthSound.h"
#include "Audio/SynthVoice.h"
#include "Parameters/ParameterIDs.h"
#include <algorithm>
#include <cmath>

namespace aevum
{
    AEVUMProcessor::AEVUMProcessor()
        : AudioProcessor(BusesProperties()
                             .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
          apvts(*this, nullptr, "AEVUM_STATE", params::createParameterLayout()),
          presetManager(apvts)
    {
        synthesiser.addSound(new MelodicTechnoSound());
        for (int i = 0; i < kNumVoices; ++i)
            synthesiser.addVoice(new MelodicTechnoVoice(static_cast<uint32_t>(i)));

        presetManager.loadFactoryPreset(0);
    }

    void AEVUMProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
    {
        synthesiser.setCurrentPlaybackSampleRate(sampleRate);
        smoothedParams.prepare(sampleRate, 0.005);
        smoothedParams.updateTargets(apvts);

        mainFilter.prepare(sampleRate);
        filterNoiseModGen.prepare(sampleRate, 0xCAFEBABEu);
        masterFxRack.prepare(sampleRate, samplesPerBlock);
        kineticSweeper.prepare(sampleRate);

        for (int i = 0; i < synthesiser.getNumVoices(); ++i)
        {
            if (auto* voice = dynamic_cast<MelodicTechnoVoice*>(synthesiser.getVoice(i)))
                voice->prepare(sampleRate, samplesPerBlock);
        }
    }

    void AEVUMProcessor::releaseResources()
    {
    }

    bool AEVUMProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
    {
        return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
    }

    void AEVUMProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
    {
        juce::ScopedNoDenormals noDenormals;

        const int totalNumOutputChannels = getTotalNumOutputChannels();
        const int numSamples = buffer.getNumSamples();

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            buffer.clear(ch, 0, numSamples);

        smoothedParams.updateTargets(apvts);

        const float attack  = apvts.getRawParameterValue(params::ampAttack)->load(std::memory_order_relaxed);
        const float decay   = apvts.getRawParameterValue(params::ampDecay)->load(std::memory_order_relaxed);
        const float sustain = apvts.getRawParameterValue(params::ampSustain)->load(std::memory_order_relaxed);
        const float release = apvts.getRawParameterValue(params::ampRelease)->load(std::memory_order_relaxed);

        dsp::VoiceOscillatorBank::Params oscParams;
        oscParams.oscAWave      = static_cast<dsp::OscAWaveform>(static_cast<int>(apvts.getRawParameterValue(params::oscAWaveform)->load(std::memory_order_relaxed)));
        oscParams.unisonVoices  = static_cast<int>(apvts.getRawParameterValue(params::oscAUnisonVoices)->load(std::memory_order_relaxed));
        oscParams.unisonDetune  = apvts.getRawParameterValue(params::oscAUnisonDetune)->load(std::memory_order_relaxed);
        oscParams.unisonSpread  = apvts.getRawParameterValue(params::oscAUnisonSpread)->load(std::memory_order_relaxed);
        oscParams.oscALevel     = apvts.getRawParameterValue(params::oscALevel)->load(std::memory_order_relaxed);

        oscParams.oscBWave      = static_cast<dsp::OscBWaveform>(static_cast<int>(apvts.getRawParameterValue(params::oscBWaveform)->load(std::memory_order_relaxed)));
        oscParams.oscBSemitones = static_cast<int>(apvts.getRawParameterValue(params::oscBSemitones)->load(std::memory_order_relaxed));
        oscParams.oscBFmAmount  = apvts.getRawParameterValue(params::oscBFmAmount)->load(std::memory_order_relaxed);
        oscParams.oscBLevel     = apvts.getRawParameterValue(params::oscBLevel)->load(std::memory_order_relaxed);
        oscParams.subLevel      = apvts.getRawParameterValue(params::subLevel)->load(std::memory_order_relaxed);

        oscParams.noiseLevel    = apvts.getRawParameterValue(params::noiseLevel)->load(std::memory_order_relaxed);
        oscParams.noiseToFilter = apvts.getRawParameterValue(params::noiseToFilter)->load(std::memory_order_relaxed);

        auto voiceMod = presetManager.getCurrentVoiceModProfile();
        voiceMod.baseCutoffHz    = apvts.getRawParameterValue(params::filterCutoff)->load(std::memory_order_relaxed);
        voiceMod.baseResonanceQ  = apvts.getRawParameterValue(params::filterResonance)->load(std::memory_order_relaxed);
        voiceMod.baseMorph       = apvts.getRawParameterValue(params::filterMorph)->load(std::memory_order_relaxed);
        voiceMod.filterEnvAmount = apvts.getRawParameterValue(params::filterEnvAmount)->load(std::memory_order_relaxed);

        for (int i = 0; i < synthesiser.getNumVoices(); ++i)
        {
            if (auto* voice = dynamic_cast<MelodicTechnoVoice*>(synthesiser.getVoice(i)))
            {
                voice->setEnvelopeParameters(attack, decay, sustain, release);
                voice->setOscillatorParameters(oscParams);
                voice->setFilterAndModParameters(voiceMod);
            }
        }

        synthesiser.renderNextBlock(buffer, midiMessages, 0, numSamples);

        // Aggregate peak Filter Envelope & Keytracking across active voices
        float activeVoiceFilterEnv = 0.0f;
        float activeVoiceKeytrack  = 0.0f;
        int activeCount = 0;
        for (int i = 0; i < synthesiser.getNumVoices(); ++i)
        {
            if (auto* voice = dynamic_cast<MelodicTechnoVoice*>(synthesiser.getVoice(i)))
            {
                if (voice->isVoiceActive())
                {
                    activeVoiceFilterEnv = std::max(activeVoiceFilterEnv, voice->getCurrentFilterEnvValue());
                    activeVoiceKeytrack += voice->getCurrentKeytrackOctaves();
                    ++activeCount;
                }
            }
        }
        if (activeCount > 1)
            activeVoiceKeytrack /= static_cast<float>(activeCount);

        double currentBpm = 126.0;
        if (auto* ph = getPlayHead())
        {
            if (auto pos = ph->getPosition())
            {
                if (auto hostBpm = pos->getBpm())
                    currentBpm = *hostBpm;
            }
        }

        sweeper::KineticSweeper::Parameters sweepParams;
        sweepParams.inertia        = apvts.getRawParameterValue(params::kineticInertia)->load(std::memory_order_relaxed);
        sweepParams.reactiveAmount = apvts.getRawParameterValue(params::kineticReactive)->load(std::memory_order_relaxed);
        sweepParams.curveMorph     = apvts.getRawParameterValue(params::kineticCurve)->load(std::memory_order_relaxed);
        sweepParams.bpm            = currentBpm;

        float avgKineticSatDrive = 1.0f;
        float avgKineticRevSend  = 0.0f;

        if (totalNumOutputChannels >= 2)
        {
            float* outL = buffer.getWritePointer(0);
            float* outR = buffer.getWritePointer(1);

            float sumSat = 0.0f;
            float sumRev = 0.0f;

            for (int sample = 0; sample < numSamples; ++sample)
            {
                const float baseCutoff        = smoothedParams.filterCutoff.getNextValue();
                const float baseQ             = smoothedParams.filterResonance.getNextValue();
                const float baseMorph         = smoothedParams.filterMorph.getNextValue();
                sweepParams.filterEnvAmount   = smoothedParams.filterEnvAmount.getNextValue();
                sweepParams.targetX           = smoothedParams.kineticX.getNextValue();
                sweepParams.targetY           = smoothedParams.kineticY.getNextValue();
                sweepParams.stutterDepth      = smoothedParams.stutterDepth.getNextValue();
                sweepParams.stutterRate       = smoothedParams.stutterRate.getNextValue();

                const float noiseMod = filterNoiseModGen.processSample() * oscParams.noiseToFilter;

                float sL = outL[sample];
                float sR = outR[sample];

                const auto mod = kineticSweeper.processSample(
                    sL, sR, baseCutoff, baseQ, baseMorph, noiseMod,
                    activeVoiceFilterEnv, activeVoiceKeytrack, sweepParams);

                mainFilter.processStereoSample(sL, sR, mod.cutoffHz, mod.resonanceQ, mod.filterMorph);

                outL[sample] = sL * mod.stutterGain;
                outR[sample] = sR * mod.stutterGain;
                sumSat += mod.saturationDrive;
                sumRev += mod.reverbSend;
            }

            if (numSamples > 0)
            {
                const float invN = 1.0f / static_cast<float>(numSamples);
                avgKineticSatDrive = sumSat * invN;
                avgKineticRevSend  = sumRev * invN;
            }

            dsp::MasterFXRack::Parameters fxParams;
            fxParams.ottAmount   = apvts.getRawParameterValue(params::ottAmount)->load(std::memory_order_relaxed);
            fxParams.satDrive    = apvts.getRawParameterValue(params::satDrive)->load(std::memory_order_relaxed);
            fxParams.delayMix    = apvts.getRawParameterValue(params::delayMix)->load(std::memory_order_relaxed);
            fxParams.reverbMix   = apvts.getRawParameterValue(params::reverbMix)->load(std::memory_order_relaxed);
            fxParams.reverbDecay = apvts.getRawParameterValue(params::reverbDecay)->load(std::memory_order_relaxed);
            fxParams.bpm         = currentBpm;

            masterFxRack.processBlock(buffer, fxParams, avgKineticSatDrive, avgKineticRevSend);

            float maxL = 0.0f;
            float maxR = 0.0f;
            for (int sample = 0; sample < numSamples; ++sample)
            {
                const float gain = smoothedParams.masterGain.getNextValue();
                outL[sample] *= gain;
                outR[sample] *= gain;
                maxL = std::max(maxL, std::abs(outL[sample]));
                maxR = std::max(maxR, std::abs(outR[sample]));
            }
            peakLevelL.store(maxL, std::memory_order_relaxed);
            peakLevelR.store(maxR, std::memory_order_relaxed);
        }
        else if (totalNumOutputChannels == 1)
        {
            float* outM = buffer.getWritePointer(0);

            for (int sample = 0; sample < numSamples; ++sample)
            {
                const float baseCutoff        = smoothedParams.filterCutoff.getNextValue();
                const float baseQ             = smoothedParams.filterResonance.getNextValue();
                const float baseMorph         = smoothedParams.filterMorph.getNextValue();
                sweepParams.filterEnvAmount   = smoothedParams.filterEnvAmount.getNextValue();
                sweepParams.targetX           = smoothedParams.kineticX.getNextValue();
                sweepParams.targetY           = smoothedParams.kineticY.getNextValue();
                sweepParams.stutterDepth      = smoothedParams.stutterDepth.getNextValue();
                sweepParams.stutterRate       = smoothedParams.stutterRate.getNextValue();

                const float noiseMod = filterNoiseModGen.processSample() * oscParams.noiseToFilter;

                float sL = outM[sample];
                float sR = sL;

                const auto mod = kineticSweeper.processSample(
                    sL, sR, baseCutoff, baseQ, baseMorph, noiseMod,
                    activeVoiceFilterEnv, activeVoiceKeytrack, sweepParams);

                mainFilter.processStereoSample(sL, sR, mod.cutoffHz, mod.resonanceQ, mod.filterMorph);

                const float gain = smoothedParams.masterGain.getNextValue();
                outM[sample] = 0.5f * (sL + sR) * mod.stutterGain * gain;
            }
        }
    }

    juce::AudioProcessorEditor* AEVUMProcessor::createEditor()
    {
        return new AEVUMEditor(*this);
    }

    void AEVUMProcessor::setCurrentProgram(int index)
    {
        presetManager.loadFactoryPreset(index);
    }

    const juce::String AEVUMProcessor::getProgramName(int index)
    {
        return presetManager.getPresetName(index);
    }

    void AEVUMProcessor::changeProgramName(int /*index*/, const juce::String& /*newName*/) {}

    void AEVUMProcessor::getStateInformation(juce::MemoryBlock& destData)
    {
        auto state = apvts.copyState();
        std::unique_ptr<juce::XmlElement> xml(state.createXml());
        copyXmlToBinary(*xml, destData);
    }

    void AEVUMProcessor::setStateInformation(const void* data, int sizeInBytes)
    {
        std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
        if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
} // namespace aevum

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new aevum::AEVUMProcessor();
}
