#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace aevum
{
    /**
     * Represents the playable sound target for all MelodicTechnoVoice instances.
     */
    class MelodicTechnoSound final : public juce::SynthesiserSound
    {
    public:
        MelodicTechnoSound() = default;

        bool appliesToNote(int /*midiNoteNumber*/) override { return true; }
        bool appliesToChannel(int /*midiChannel*/) override { return true; }
    };
} // namespace aevum
