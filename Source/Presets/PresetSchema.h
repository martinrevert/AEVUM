#pragma once

#include <juce_core/juce_core.h>
#include <array>

namespace aevum::presets
{
    enum class PresetFamily : int
    {
        LeadsPlucks = 0,
        RollingBass = 1,
        AtmosphericPads = 2,
        KineticSweeps = 3
    };

    inline const char* familyFolderName(PresetFamily f) noexcept
    {
        switch (f)
        {
            case PresetFamily::LeadsPlucks:     return "01_Leads_Plucks";
            case PresetFamily::RollingBass:     return "02_Rolling_Bass";
            case PresetFamily::AtmosphericPads: return "03_Atmospheric_Pads";
            case PresetFamily::KineticSweeps:   return "04_Kinetic_Sweeps_Drops";
        }
        return "01_Leads_Plucks";
    }

    inline const char* familyDisplayName(PresetFamily f) noexcept
    {
        switch (f)
        {
            case PresetFamily::LeadsPlucks:     return "Leads & Plucks";
            case PresetFamily::RollingBass:     return "Rolling Bass";
            case PresetFamily::AtmosphericPads: return "Atmospheric Pads";
            case PresetFamily::KineticSweeps:   return "Kinetic Sweeps & Drops";
        }
        return "Leads & Plucks";
    }

    struct PresetData
    {
        int id = 1;
        const char* name = "Init";
        PresetFamily family = PresetFamily::LeadsPlucks;
        const char* tags = "";
        float suggestedBpm = 126.0f;

        // Parameter snapshot
        float masterGain = -1.5f;

        int oscAWave = 1;       // 0: Analog Saw, 1: MB SuperSaw, 2: Harmonic Pulse
        int oscAUnison = 7;     // 1..8
        float oscADetune = 0.34f;
        float oscASpread = 0.88f;
        float oscALevel = 0.92f;

        int oscBWave = 0;       // 0: MB Triangle Metal, 1: Pure Sine, 2: Analog Saw
        int oscBSemi = 0;       // -36..24
        float oscBFm = 0.32f;
        float oscBLevel = 0.35f;

        float noiseLevel = 0.08f;
        float noiseToFilter = 0.08f;

        float ampAttack = 0.003f;
        float ampDecay = 0.55f;
        float ampSustain = 0.70f;
        float ampRelease = 0.40f;

        float filterCutoff = 3400.0f;
        float filterRes = 1.6f;
        float filterMorph = 0.0f;

        float kineticX = 0.25f;
        float kineticY = 0.48f;
        float kineticInertia = 0.65f;
        float kineticReactive = 0.45f;
        float kineticCurve = 0.25f;

        float ottAmount = 0.45f;
        float satDrive = 2.1f;
        float delayMix = 0.28f;
        float reverbMix = 0.42f;
        float reverbDecay = 0.82f;

        // Extended Serum/Diva/Anyma parameters (with family-aware defaults if omitted)
        float subLevel = -1.0f;
        float filterEnvAmount = -2.0f;
        float stutterDepth = -1.0f;
        float stutterRate = -1.0f;
    };
} // namespace aevum::presets
