#include "PresetManager.h"
#include "../Parameters/ParameterIDs.h"
#include <algorithm>
#include <cstring>

namespace aevum::presets
{
    namespace
    {
        struct EffectiveVoicing
        {
            int oscAWave;
            int oscBWave;
            int unisonVoices;
            float cutoffHz;
            float subLevel;
            float filterEnvAmount;
            float stutterDepth;
            float stutterRate;
            float ottAmount;
            float masterGain;
            MelodicTechnoVoice::VoiceFilterAndModParams voiceMod;
        };

        [[nodiscard]] bool hasTag(const char* tags, const char* needle) noexcept
        {
            return std::strstr(tags, needle) != nullptr;
        }

        /**
         * Maps each of the 120 canonical presets to its distinct synthesis engine model
         * (SuperSaw, Hard-Sync, Vowel Formant Choir, Acid Wavefolder, Inharmonic Bell FM, Ring Mod),
         * 1-to-16 voice unison stack, Pitch Drop/Riser/Punch envelope, and LFO/S&H motion.
         */
        EffectiveVoicing computeEffectiveVoicing(const PresetData& p) noexcept
        {
            EffectiveVoicing v {};
            v.oscAWave        = p.oscAWave;
            v.oscBWave        = p.oscBWave;
            v.unisonVoices    = (p.oscAUnison >= 7) ? std::min(16, p.oscAUnison * 2) : p.oscAUnison;
            v.masterGain      = std::max(p.masterGain + 1.0f, -3.0f);
            v.ottAmount       = std::clamp(p.ottAmount + 0.12f, 0.15f, 0.96f);

            // 1. Distinct Osc A Synthesis Models (0..5) based on preset identity
            if (hasTag(p.tags, "sync") || hasTag(p.tags, "screamer") || hasTag(p.tags, "scream")
                || hasTag(p.tags, "laser") || hasTag(p.tags, "reactor") || p.id == 99)
            {
                v.oscAWave = 3; // Hard-Sync Screamer
            }
            else if (hasTag(p.tags, "choral") || hasTag(p.tags, "formant") || hasTag(p.tags, "brass")
                     || hasTag(p.tags, "celestial") || hasTag(p.tags, "whisper") || p.id == 61)
            {
                v.oscAWave = 4; // Vocal Formant Choir
            }
            else if (hasTag(p.tags, "acid") || hasTag(p.tags, "bite") || hasTag(p.tags, "raw")
                     || hasTag(p.tags, "overdrive") || hasTag(p.tags, "distorted") || hasTag(p.tags, "seismic")
                     || hasTag(p.tags, "diode"))
            {
                v.oscAWave = 5; // Acid Wavefold
            }

            // 2. Distinct Osc B Synthesis Models (0..4)
            if (hasTag(p.tags, "metal") || hasTag(p.tags, "3:1") || hasTag(p.tags, "inharmonic")
                || hasTag(p.tags, "ice") || hasTag(p.tags, "splash") || p.id == 41 || p.id == 83)
            {
                v.oscBWave = 3; // Inharmonic Bell FM (1 : sqrt(2)+1)
            }
            else if (hasTag(p.tags, "industrial") || hasTag(p.tags, "apocalypse")
                     || hasTag(p.tags, "void-drop") || p.id == 12 || p.id == 19 || p.id == 64)
            {
                v.oscBWave = 4; // Ring Mod Industrial
            }

            // 3. Preserve wide cutoff dynamic contrast across presets (from 220 Hz deep subs to 9500 Hz razor leads)
            if (p.family == PresetFamily::RollingBass)
            {
                v.cutoffHz = (p.filterCutoff < 360.0f) ? (p.filterCutoff * 1.15f) : (p.filterCutoff * 1.45f);
                v.subLevel = (p.subLevel >= 0.0f) ? p.subLevel : ((p.oscAUnison == 1) ? 0.92f : 0.76f);
                v.filterEnvAmount = (p.filterEnvAmount > -1.5f)
                                        ? p.filterEnvAmount
                                        : (hasTag(p.tags, "acid") ? 0.92f : (p.ampDecay < 0.25f ? 0.80f : 0.55f));
            }
            else if (p.family == PresetFamily::LeadsPlucks)
            {
                v.cutoffHz = (p.filterCutoff < 1000.0f) ? (p.filterCutoff * 1.35f) : (p.filterCutoff * 1.65f);
                v.subLevel = (p.subLevel >= 0.0f) ? p.subLevel : ((p.ampSustain < 0.15f) ? 0.32f : 0.48f);
                v.filterEnvAmount = (p.filterEnvAmount > -1.5f)
                                        ? p.filterEnvAmount
                                        : ((p.ampSustain < 0.15f) ? 0.90f : 0.62f);
            }
            else if (p.family == PresetFamily::AtmosphericPads)
            {
                v.cutoffHz = p.filterCutoff * 1.55f;
                v.subLevel = (p.subLevel >= 0.0f) ? p.subLevel : (hasTag(p.tags, "drone") ? 0.62f : 0.36f);
                v.filterEnvAmount = (p.filterEnvAmount > -1.5f)
                                        ? p.filterEnvAmount
                                        : (hasTag(p.tags, "swell") ? 0.75f : 0.35f);
            }
            else // KineticSweeps
            {
                v.cutoffHz = p.filterCutoff * 1.55f;
                v.subLevel = (p.subLevel >= 0.0f) ? p.subLevel : (hasTag(p.tags, "drop") ? 0.85f : 0.45f);
                v.filterEnvAmount = (p.filterEnvAmount > -1.5f) ? p.filterEnvAmount : 0.70f;
            }
            v.cutoffHz = std::clamp(v.cutoffHz, 180.0f, 12000.0f);

            // 4. Stutter Chopper differentiation (only active on rhythmic/stutter/sweeps, varied rates!)
            if (p.stutterDepth >= 0.0f)
            {
                v.stutterDepth = p.stutterDepth;
                v.stutterRate  = (p.stutterRate >= 0.0f) ? p.stutterRate : 0.55f;
            }
            else if (hasTag(p.tags, "stutter") || hasTag(p.tags, "gate"))
            {
                v.stutterDepth = 0.82f;
                v.stutterRate  = 0.62f;
            }
            else if (hasTag(p.tags, "glitch") || hasTag(p.tags, "16th") && p.family == PresetFamily::KineticSweeps)
            {
                v.stutterDepth = 0.68f;
                v.stutterRate  = 0.72f;
            }
            else if (p.family == PresetFamily::KineticSweeps && (hasTag(p.tags, "orbital") || hasTag(p.tags, "spiral") || hasTag(p.tags, "buildup")))
            {
                v.stutterDepth = 0.52f;
                v.stutterRate  = 0.48f;
            }
            else
            {
                v.stutterDepth = 0.0f;
                v.stutterRate  = 0.50f;
            }

            // 5. Per-Voice Pitch Envelope Trajectory (Drops, Risers, Kick-Punch, Laser Transients)
            v.voiceMod.baseCutoffHz    = v.cutoffHz;
            v.voiceMod.baseResonanceQ  = p.filterRes;
            v.voiceMod.baseMorph       = p.filterMorph;
            v.voiceMod.filterEnvAmount = v.filterEnvAmount;
            v.voiceMod.pitchEnvStartSemis = 0.0f;
            v.voiceMod.pitchEnvDecaySec   = 0.012f;

            if (hasTag(p.tags, "drop") || hasTag(p.tags, "dive") || hasTag(p.tags, "impact") || hasTag(p.tags, "tapestop"))
            {
                // Dramatic Pitch Drop (+24st down to base note over 0.65 - 1.2s)
                v.voiceMod.pitchEnvStartSemis = 24.0f;
                v.voiceMod.pitchEnvDecaySec   = (p.id == 108 || p.id == 96) ? 0.45f : 0.85f;
            }
            else if (hasTag(p.tags, "riser") || hasTag(p.tags, "charge") || hasTag(p.tags, "reverse") || hasTag(p.tags, "swell"))
            {
                // Dramatic Pitch Riser (-24st climbing up to base note over 1.8 - 3.2s)
                v.voiceMod.pitchEnvStartSemis = -24.0f;
                v.voiceMod.pitchEnvDecaySec   = hasTag(p.tags, "16bars") ? 3.2f : 1.8f;
            }
            else if (hasTag(p.tags, "punch") || hasTag(p.tags, "click") || p.id == 12 || p.id == 29 || p.id == 43)
            {
                // Ultra-fast Kick/Laser transient snap (+18 to +24st in 8-14 ms)
                v.voiceMod.pitchEnvStartSemis = (p.id == 43) ? 24.0f : 16.0f;
                v.voiceMod.pitchEnvDecaySec   = 0.009f;
            }
            else if (p.ampAttack < 0.015f && p.family != PresetFamily::AtmosphericPads)
            {
                // Subtle analog transient snap (+4st in 6 ms)
                v.voiceMod.pitchEnvStartSemis = 4.0f;
                v.voiceMod.pitchEnvDecaySec   = 0.006f;
            }

            // 6. Per-Voice LFO & Sample-and-Hold Motion
            v.voiceMod.lfoRateHz         = 4.2f;
            v.voiceMod.lfoPitchSemis     = 0.0f;
            v.voiceMod.lfoFilterOctaves  = 0.0f;
            v.voiceMod.lfoSampleAndHold  = false;

            if (hasTag(p.tags, "glitch"))
            {
                v.voiceMod.lfoRateHz        = 8.4f; // 1/16 note @ 126 BPM
                v.voiceMod.lfoFilterOctaves = 2.2f;
                v.voiceMod.lfoPitchSemis    = (p.id == 98) ? 5.0f : 0.0f;
                v.voiceMod.lfoSampleAndHold = true;
            }
            else if (hasTag(p.tags, "siren"))
            {
                v.voiceMod.lfoRateHz        = 6.3f;
                v.voiceMod.lfoPitchSemis    = 4.5f;
                v.voiceMod.lfoFilterOctaves = 1.2f;
            }
            else if (hasTag(p.tags, "vibrato") || hasTag(p.tags, "floating") || p.id == 30)
            {
                v.voiceMod.lfoRateHz        = 5.2f;
                v.voiceMod.lfoPitchSemis    = 0.35f;
                v.voiceMod.lfoFilterOctaves = 0.65f;
            }
            else if (p.family == PresetFamily::AtmosphericPads)
            {
                v.voiceMod.lfoRateHz        = 0.35f + (static_cast<float>(p.id % 7) * 0.12f);
                v.voiceMod.lfoPitchSemis    = 0.12f;
                v.voiceMod.lfoFilterOctaves = 0.75f;
            }

            return v;
        }
    } // namespace

    PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvtsRef) noexcept
        : apvts(apvtsRef)
    {
    }

    const PresetData& PresetManager::getPresetData(int index) const noexcept
    {
        const auto& bank = getFactoryPresets();
        const int clamped = std::clamp(index, 0, kNumFactoryPresets - 1);
        return bank[static_cast<size_t>(clamped)];
    }

    juce::String PresetManager::getPresetName(int index) const
    {
        const auto& p = getPresetData(index);
        return juce::String(p.id).paddedLeft('0', 3) + " - " + juce::String(p.name);
    }

    void PresetManager::setParamValue(const char* paramId, float plainValue)
    {
        if (auto* param = apvts.getParameter(paramId))
        {
            const float norm = param->convertTo0to1(plainValue);
            param->setValueNotifyingHost(std::clamp(norm, 0.0f, 1.0f));
        }
    }

    void PresetManager::loadFactoryPreset(int index)
    {
        currentIndex = std::clamp(index, 0, kNumFactoryPresets - 1);
        const auto& p = getFactoryPresets()[static_cast<size_t>(currentIndex)];
        const auto v = computeEffectiveVoicing(p);

        currentVoiceModProfile = v.voiceMod;

        setParamValue(params::masterGain,       v.masterGain);
        setParamValue(params::oscAWaveform,     static_cast<float>(v.oscAWave));
        setParamValue(params::oscAUnisonVoices, static_cast<float>(v.unisonVoices));
        setParamValue(params::oscAUnisonDetune, p.oscADetune);
        setParamValue(params::oscAUnisonSpread, p.oscASpread);
        setParamValue(params::oscALevel,        p.oscALevel);

        setParamValue(params::oscBWaveform,     static_cast<float>(v.oscBWave));
        setParamValue(params::oscBSemitones,    static_cast<float>(p.oscBSemi));
        setParamValue(params::oscBFmAmount,     p.oscBFm);
        setParamValue(params::oscBLevel,        p.oscBLevel);
        setParamValue(params::subLevel,         v.subLevel);

        setParamValue(params::noiseLevel,       p.noiseLevel);
        setParamValue(params::noiseToFilter,    p.noiseToFilter);

        setParamValue(params::ampAttack,        p.ampAttack);
        setParamValue(params::ampDecay,         p.ampDecay);
        setParamValue(params::ampSustain,       p.ampSustain);
        setParamValue(params::ampRelease,       p.ampRelease);

        setParamValue(params::filterCutoff,     v.cutoffHz);
        setParamValue(params::filterResonance,  p.filterRes);
        setParamValue(params::filterMorph,      p.filterMorph);
        setParamValue(params::filterEnvAmount,  v.filterEnvAmount);

        setParamValue(params::kineticX,         p.kineticX);
        setParamValue(params::kineticY,         p.kineticY);
        setParamValue(params::kineticInertia,   p.kineticInertia);
        setParamValue(params::kineticReactive,  p.kineticReactive);
        setParamValue(params::kineticCurve,     p.kineticCurve);
        setParamValue(params::stutterDepth,     v.stutterDepth);
        setParamValue(params::stutterRate,      v.stutterRate);

        setParamValue(params::ottAmount,        v.ottAmount);
        setParamValue(params::satDrive,         p.satDrive);
        setParamValue(params::delayMix,         p.delayMix);
        setParamValue(params::reverbMix,        p.reverbMix);
        setParamValue(params::reverbDecay,      p.reverbDecay);
    }

    void PresetManager::loadNextPreset()
    {
        loadFactoryPreset((currentIndex + 1) % kNumFactoryPresets);
    }

    void PresetManager::loadPreviousPreset()
    {
        loadFactoryPreset((currentIndex - 1 + kNumFactoryPresets) % kNumFactoryPresets);
    }

    namespace
    {
        juce::var presetDataToJson(const PresetData& p)
        {
            const auto v = computeEffectiveVoicing(p);

            auto root = std::make_unique<juce::DynamicObject>();
            root->setProperty("schemaVersion", PresetManager::kSchemaVersion);
            root->setProperty("id", p.id);
            root->setProperty("name", juce::String(p.name));
            root->setProperty("author", "AEVUM Audio");
            root->setProperty("family", juce::String(familyDisplayName(p.family)));
            root->setProperty("tags", juce::String(p.tags));
            root->setProperty("suggestedBpm", p.suggestedBpm);
            root->setProperty("defaultKineticX", p.kineticX);
            root->setProperty("defaultKineticY", p.kineticY);

            auto paramsObj = std::make_unique<juce::DynamicObject>();
            paramsObj->setProperty(params::masterGain,       v.masterGain);
            paramsObj->setProperty(params::oscAWaveform,     v.oscAWave);
            paramsObj->setProperty(params::oscAUnisonVoices, v.unisonVoices);
            paramsObj->setProperty(params::oscAUnisonDetune, p.oscADetune);
            paramsObj->setProperty(params::oscAUnisonSpread, p.oscASpread);
            paramsObj->setProperty(params::oscALevel,        p.oscALevel);
            paramsObj->setProperty(params::oscBWaveform,     v.oscBWave);
            paramsObj->setProperty(params::oscBSemitones,    p.oscBSemi);
            paramsObj->setProperty(params::oscBFmAmount,     p.oscBFm);
            paramsObj->setProperty(params::oscBLevel,        p.oscBLevel);
            paramsObj->setProperty(params::subLevel,         v.subLevel);
            paramsObj->setProperty(params::noiseLevel,       p.noiseLevel);
            paramsObj->setProperty(params::noiseToFilter,    p.noiseToFilter);
            paramsObj->setProperty(params::ampAttack,        p.ampAttack);
            paramsObj->setProperty(params::ampDecay,         p.ampDecay);
            paramsObj->setProperty(params::ampSustain,       p.ampSustain);
            paramsObj->setProperty(params::ampRelease,       p.ampRelease);
            paramsObj->setProperty(params::filterCutoff,     v.cutoffHz);
            paramsObj->setProperty(params::filterResonance,  p.filterRes);
            paramsObj->setProperty(params::filterMorph,      p.filterMorph);
            paramsObj->setProperty(params::filterEnvAmount,  v.filterEnvAmount);
            paramsObj->setProperty(params::kineticX,         p.kineticX);
            paramsObj->setProperty(params::kineticY,         p.kineticY);
            paramsObj->setProperty(params::kineticInertia,   p.kineticInertia);
            paramsObj->setProperty(params::kineticReactive,  p.kineticReactive);
            paramsObj->setProperty(params::kineticCurve,     p.kineticCurve);
            paramsObj->setProperty(params::stutterDepth,     v.stutterDepth);
            paramsObj->setProperty(params::stutterRate,      v.stutterRate);
            paramsObj->setProperty(params::ottAmount,        v.ottAmount);
            paramsObj->setProperty(params::satDrive,         p.satDrive);
            paramsObj->setProperty(params::delayMix,         p.delayMix);
            paramsObj->setProperty(params::reverbMix,        p.reverbMix);
            paramsObj->setProperty(params::reverbDecay,      p.reverbDecay);

            root->setProperty("parameters", juce::var(paramsObj.release()));
            return juce::var(root.release());
        }
    } // namespace

    juce::var PresetManager::serializeCurrentStateToJson(const juce::String& name,
                                                         PresetFamily family,
                                                         const juce::String& tags,
                                                         float suggestedBpm) const
    {
        auto root = std::make_unique<juce::DynamicObject>();
        root->setProperty("schemaVersion", kSchemaVersion);
        root->setProperty("name", name);
        root->setProperty("author", "User");
        root->setProperty("family", juce::String(familyDisplayName(family)));
        root->setProperty("tags", tags);
        root->setProperty("suggestedBpm", suggestedBpm);
        root->setProperty("defaultKineticX", apvts.getRawParameterValue(params::kineticX)->load(std::memory_order_relaxed));
        root->setProperty("defaultKineticY", apvts.getRawParameterValue(params::kineticY)->load(std::memory_order_relaxed));

        auto paramsObj = std::make_unique<juce::DynamicObject>();
        const char* allIds[] = {
            params::masterGain, params::oscAWaveform, params::oscAUnisonVoices, params::oscAUnisonDetune,
            params::oscAUnisonSpread, params::oscALevel, params::oscBWaveform, params::oscBSemitones,
            params::oscBFmAmount, params::oscBLevel, params::subLevel, params::noiseLevel, params::noiseToFilter,
            params::ampAttack, params::ampDecay, params::ampSustain, params::ampRelease,
            params::filterCutoff, params::filterResonance, params::filterMorph, params::filterEnvAmount,
            params::kineticX, params::kineticY, params::kineticInertia, params::kineticReactive, params::kineticCurve,
            params::stutterDepth, params::stutterRate,
            params::ottAmount, params::satDrive, params::delayMix, params::reverbMix, params::reverbDecay
        };

        for (const char* id : allIds)
            paramsObj->setProperty(id, apvts.getRawParameterValue(id)->load(std::memory_order_relaxed));

        root->setProperty("parameters", juce::var(paramsObj.release()));
        return juce::var(root.release());
    }

    bool PresetManager::loadPresetFromJsonFile(const juce::File& file)
    {
        if (!file.existsAsFile())
            return false;

        const auto parsed = juce::JSON::parse(file);
        if (!parsed.isObject())
            return false;

        const auto paramsVar = parsed.getProperty("parameters", {});
        if (auto* obj = paramsVar.getDynamicObject())
        {
            for (const auto& prop : obj->getProperties())
                setParamValue(prop.name.toString().toRawUTF8(), static_cast<float>(prop.value));
            return true;
        }
        return false;
    }

    bool PresetManager::exportFactoryBankToDirectory(const juce::File& factoryRootDir) const
    {
        if (!factoryRootDir.createDirectory())
            return false;

        for (const auto& p : getFactoryPresets())
        {
            const auto familyDir = factoryRootDir.getChildFile(familyFolderName(p.family));
            if (!familyDir.createDirectory())
                return false;

            const auto safeName = juce::File::createLegalFileName(juce::String(p.name)).replaceCharacter(' ', '_');
            const auto fileName = juce::String(p.id).paddedLeft('0', 3) + "_" + safeName + ".json";
            const auto targetFile = familyDir.getChildFile(fileName);

            const auto jsonStr = juce::JSON::toString(presetDataToJson(p), true);
            if (!targetFile.replaceWithText(jsonStr))
                return false;
        }
        return true;
    }
} // namespace aevum::presets
