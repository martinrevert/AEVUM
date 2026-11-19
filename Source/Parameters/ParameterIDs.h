#pragma once

namespace aevum::params
{
    // Master
    inline constexpr const char* masterGain      = "master_gain";

    // Oscillator A (Carrier)
    inline constexpr const char* oscAWaveform    = "osc_a_waveform";
    inline constexpr const char* oscAUnisonVoices= "osc_a_unison_voices";
    inline constexpr const char* oscAUnisonDetune= "osc_a_unison_detune";
    inline constexpr const char* oscAUnisonSpread= "osc_a_unison_spread";
    inline constexpr const char* oscALevel       = "osc_a_level";

    // Oscillator B (Modulator / Sub) & Dedicated Sub-Body
    inline constexpr const char* oscBWaveform    = "osc_b_waveform";
    inline constexpr const char* oscBSemitones   = "osc_b_semitones";
    inline constexpr const char* oscBFmAmount    = "osc_b_fm_amount";
    inline constexpr const char* oscBLevel       = "osc_b_level";
    inline constexpr const char* subLevel        = "sub_level";

    // Analog Noise (Juno-106 Profile)
    inline constexpr const char* noiseLevel      = "noise_level";
    inline constexpr const char* noiseToFilter   = "noise_to_filter";

    // Amp Envelope
    inline constexpr const char* ampAttack       = "amp_attack";
    inline constexpr const char* ampDecay        = "amp_decay";
    inline constexpr const char* ampSustain      = "amp_sustain";
    inline constexpr const char* ampRelease      = "amp_release";

    // ZDF SVF Filter
    inline constexpr const char* filterCutoff    = "filter_cutoff";
    inline constexpr const char* filterResonance = "filter_resonance";
    inline constexpr const char* filterMorph     = "filter_morph";
    inline constexpr const char* filterEnvAmount = "filter_env_amount";

    // Kinetic Spectral Sweep Engine & Rhythmic Stutter Chopper
    inline constexpr const char* kineticX        = "kinetic_x";
    inline constexpr const char* kineticY        = "kinetic_y";
    inline constexpr const char* kineticInertia  = "kinetic_inertia";
    inline constexpr const char* kineticReactive = "kinetic_reactive";
    inline constexpr const char* kineticCurve    = "kinetic_curve";
    inline constexpr const char* stutterDepth    = "kinetic_stutter_depth";
    inline constexpr const char* stutterRate     = "kinetic_stutter_rate";

    // Master FX Rack
    inline constexpr const char* ottAmount       = "fx_ott_amount";
    inline constexpr const char* satDrive        = "fx_sat_drive";
    inline constexpr const char* delayMix        = "fx_delay_mix";
    inline constexpr const char* reverbMix       = "fx_reverb_mix";
    inline constexpr const char* reverbDecay     = "fx_reverb_decay";
} // namespace aevum::params
