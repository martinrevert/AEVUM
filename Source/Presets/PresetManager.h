#pragma once

#include "FactoryPresets.h"
#include "../Audio/SynthVoice.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

namespace aevum::presets
{
    /**
     * Manages the 120-preset canonical factory bank, per-preset synthesis/modulation DNA,
     * and JSON preset serialization.
     */
    class PresetManager
    {
    public:
        static constexpr int kNumFactoryPresets = 120;
        static constexpr int kSchemaVersion = 2;

        explicit PresetManager(juce::AudioProcessorValueTreeState& apvtsRef) noexcept;

        [[nodiscard]] int getNumPresets() const noexcept { return kNumFactoryPresets; }
        [[nodiscard]] int getCurrentPresetIndex() const noexcept { return currentIndex; }
        [[nodiscard]] juce::String getPresetName(int index) const;
        [[nodiscard]] const PresetData& getPresetData(int index) const noexcept;

        /** Returns the active preset's per-voice pitch trajectory & LFO profile (lock-free read). */
        [[nodiscard]] MelodicTechnoVoice::VoiceFilterAndModParams getCurrentVoiceModProfile() const noexcept
        {
            return currentVoiceModProfile;
        }

        void loadFactoryPreset(int index);
        void loadNextPreset();
        void loadPreviousPreset();

        [[nodiscard]] juce::var serializeCurrentStateToJson(const juce::String& name,
                                                            PresetFamily family,
                                                            const juce::String& tags,
                                                            float suggestedBpm) const;

        bool loadPresetFromJsonFile(const juce::File& file);
        bool exportFactoryBankToDirectory(const juce::File& factoryRootDir) const;

    private:
        juce::AudioProcessorValueTreeState& apvts;
        int currentIndex = 0;
        MelodicTechnoVoice::VoiceFilterAndModParams currentVoiceModProfile {};

        void setParamValue(const char* paramId, float plainValue);
    };
} // namespace aevum::presets
