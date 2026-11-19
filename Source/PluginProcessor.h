#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters/ParameterLayout.h"
#include "Audio/DSP/ZeroDelaySVF.h"
#include "Audio/DSP/OscillatorEngine.h"
#include "Audio/DSP/MasterFXRack.h"
#include "Sweeper/KineticSweeper.h"
#include "Presets/PresetManager.h"
#include <atomic>

namespace aevum
{
    class AEVUMProcessor final : public juce::AudioProcessor
    {
    public:
        AEVUMProcessor();
        ~AEVUMProcessor() override = default;

        void prepareToPlay(double sampleRate, int samplesPerBlock) override;
        void releaseResources() override;

        bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

        void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
        using AudioProcessor::processBlock;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override { return true; }

        const juce::String getName() const override { return JucePlugin_Name; }

        bool acceptsMidi() const override { return true; }
        bool producesMidi() const override { return false; }
        bool isMidiEffect() const override { return false; }
        double getTailLengthSeconds() const override { return 0.0; }

        int getNumPrograms() override { return presetManager.getNumPresets(); }
        int getCurrentProgram() override { return presetManager.getCurrentPresetIndex(); }
        void setCurrentProgram(int index) override;
        const juce::String getProgramName(int index) override;
        void changeProgramName(int index, const juce::String& newName) override;

        void getStateInformation(juce::MemoryBlock& destData) override;
        void setStateInformation(const void* data, int sizeInBytes) override;

        juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
        sweeper::KineticSweeper& getKineticSweeper() noexcept { return kineticSweeper; }
        presets::PresetManager& getPresetManager() noexcept { return presetManager; }

        [[nodiscard]] float getPeakLevelL() const noexcept { return peakLevelL.load(std::memory_order_relaxed); }
        [[nodiscard]] float getPeakLevelR() const noexcept { return peakLevelR.load(std::memory_order_relaxed); }

    private:
        static constexpr int kNumVoices = 16;

        juce::AudioProcessorValueTreeState apvts;
        presets::PresetManager presetManager;
        juce::Synthesiser synthesiser;
        params::SmoothedParameterBank smoothedParams;
        dsp::StereoZeroDelaySVF mainFilter;
        dsp::JunoNoiseGenerator filterNoiseModGen;
        dsp::MasterFXRack masterFxRack;
        sweeper::KineticSweeper kineticSweeper;

        std::atomic<float> peakLevelL { 0.0f };
        std::atomic<float> peakLevelR { 0.0f };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AEVUMProcessor)
    };
} // namespace aevum
