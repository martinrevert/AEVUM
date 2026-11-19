#include "KineticSweeper.h"
#include "../Audio/DSP/DSPUtils.h"
#include <algorithm>
#include <cmath>

namespace aevum::sweeper
{
    void KineticSweeper::prepare(double sampleRate) noexcept
    {
        sr = sampleRate > 0.0 ? sampleRate : 44100.0;
        dt = 1.0f / static_cast<float>(sr);

        envAttackCoeff     = 1.0f - std::exp(-1.0f / (0.0025f * static_cast<float>(sr)));
        envReleaseCoeff    = 1.0f - std::exp(-1.0f / (0.095f * static_cast<float>(sr)));
        centroidSplitCoeff = 1.0f - std::exp(-dsp::kTwoPi * 1800.0f * dt);
        // 1.8 ms anti-click smoothing for razor-sharp stutter gating
        gateSmoothCoeff    = 1.0f - std::exp(-1.0f / (0.0018f * static_cast<float>(sr)));

        reset();
    }

    void KineticSweeper::reset() noexcept
    {
        posX = 0.25f;
        posY = 0.48f;
        velX = 0.0f;
        velY = 0.0f;

        envFollower = 0.0f;
        centroidLp = 0.0f;
        centroidHpEnv = 0.0f;

        lorenzX = 0.1f;
        lorenzY = 0.0f;
        lorenzZ = 0.0f;

        stutterPhase = 0.0;
        smoothGate = 1.0f;

        publishedX.store(posX, std::memory_order_relaxed);
        publishedY.store(posY, std::memory_order_relaxed);
        publishCounter = 0;
    }

    void KineticSweeper::applyImpulse(float vx, float vy) noexcept
    {
        pendingImpulseX.store(vx, std::memory_order_relaxed);
        pendingImpulseY.store(vy, std::memory_order_relaxed);
    }

    KineticSweeper::ModulationOutput KineticSweeper::processSample(float leftSample,
                                                                   float rightSample,
                                                                   float baseCutoffHz,
                                                                   float baseQ,
                                                                   float baseMorph,
                                                                   float noiseMod,
                                                                   float voiceFilterEnv,
                                                                   float voiceKeytrackOct,
                                                                   const Parameters& params) noexcept
    {
        // 1. Consume any lock-free UI throw impulse
        const float impX = pendingImpulseX.exchange(0.0f, std::memory_order_relaxed);
        const float impY = pendingImpulseY.exchange(0.0f, std::memory_order_relaxed);
        velX += impX;
        velY += impY;

        // 2. Audio-reactive envelope & spectral centroid proxy (O(1), zero FFT)
        const float mono = 0.5f * (leftSample + rightSample);
        const float absMono = std::abs(mono);
        const float envCoeff = (absMono > envFollower) ? envAttackCoeff : envReleaseCoeff;
        envFollower += envCoeff * (absMono - envFollower);

        centroidLp += centroidSplitCoeff * (mono - centroidLp);
        const float absHp = std::abs(mono - centroidLp);
        const float hpCoeff = (absHp > centroidHpEnv) ? envAttackCoeff : envReleaseCoeff;
        centroidHpEnv += hpCoeff * (absHp - centroidHpEnv);

        const float centroidRatio = std::clamp(centroidHpEnv / (envFollower + 1.0e-5f), 0.0f, 1.0f);
        const float reactiveEnergy = std::clamp((envFollower * 2.4f + centroidRatio * 0.55f) * params.reactiveAmount, 0.0f, 1.0f);

        // 3. 2D Orbital Gravitational Physics
        const float inertia = std::clamp(params.inertia, 0.0f, 1.0f);
        const float dx = std::clamp(params.targetX, 0.0f, 1.0f) - posX;
        const float dy = std::clamp(params.targetY, 0.0f, 1.0f) - posY;

        const float stiffness = dsp::lerp(180.0f, 28.0f, inertia);
        const float damping   = dsp::lerp(28.0f, 2.2f, inertia);
        const float orbitalCurl = inertia * 14.0f;

        const float ax = stiffness * dx - orbitalCurl * dy - damping * velX;
        const float ay = stiffness * dy + orbitalCurl * dx - damping * velY + reactiveEnergy * 12.0f;

        velX += ax * dt;
        velY += ay * dt;
        posX += velX * dt;
        posY += velY * dt;

        if (posX < 0.0f) { posX = 0.0f; velX = -velX * 0.65f; }
        else if (posX > 1.0f) { posX = 1.0f; velX = -velX * 0.65f; }

        if (posY < 0.0f) { posY = 0.0f; velY = -velY * 0.65f; }
        else if (posY > 1.0f) { posY = 1.0f; velY = -velY * 0.65f; }

        if (++publishCounter >= 48)
        {
            publishCounter = 0;
            publishedX.store(posX, std::memory_order_relaxed);
            publishedY.store(posY, std::memory_order_relaxed);
        }

        // 4. Lorenz Chaotic Attractor (sigma=10, rho=28, beta=8/3)
        constexpr float sigma = 10.0f;
        constexpr float rho   = 28.0f;
        constexpr float beta  = 8.0f / 3.0f;
        const float lorenzDt  = dt * 1.4f;

        const float ldx = sigma * (lorenzY - lorenzX);
        const float ldy = lorenzX * (rho - lorenzZ) - lorenzY;
        const float ldz = lorenzX * lorenzY - beta * lorenzZ;
        lorenzX = std::clamp(lorenzX + ldx * lorenzDt, -30.0f, 30.0f);
        lorenzY = std::clamp(lorenzY + ldy * lorenzDt, -30.0f, 30.0f);
        lorenzZ = std::clamp(lorenzZ + ldz * lorenzDt, 0.0f, 60.0f);

        const float lorenzNormX = std::clamp(lorenzX / 22.0f * 0.5f + 0.5f, 0.0f, 1.0f);
        const float lorenzNormY = std::clamp(lorenzZ / 45.0f, 0.0f, 1.0f);

        // 5. Non-linear Curvature Morph: Exponential (0.0) -> Sigmoid (0.5) -> Lorenz (1.0)
        // Use a brighter curve (posY^1.25) so mid-pad positions don't darken the sound
        const float yExp = std::pow(posY, 1.25f);
        const float sigRaw = 1.0f / (1.0f + std::exp(-8.0f * (posY - 0.45f)));
        constexpr float sigMin = 0.0179862f;
        constexpr float sigMax = 0.9820138f;
        const float ySig = std::clamp((sigRaw - sigMin) / (sigMax - sigMin), 0.0f, 1.0f);

        const float curve = std::clamp(params.curveMorph, 0.0f, 1.0f);
        float curvedX = posX;
        float curvedY = yExp;

        if (curve <= 0.5f)
        {
            curvedY = dsp::lerp(yExp, ySig, curve * 2.0f);
        }
        else
        {
            const float chaosBlend = (curve - 0.5f) * 2.0f;
            curvedX = dsp::lerp(posX, lorenzNormX, chaosBlend * 0.55f);
            curvedY = dsp::lerp(ySig, lorenzNormY, chaosBlend * 0.65f);
        }

        // 6. Rhythmic Stutter / Trance-Gate Chopper Engine (Anyma / Afterlife signature sweep chop)
        const double safeBpm = std::clamp(params.bpm > 0.0 ? params.bpm : 126.0, 60.0, 220.0);
        const float quarterHz = static_cast<float>(safeBpm / 60.0);

        // Rate morphs smoothly from 1/4 note (1x) -> 1/8 (2x) -> 1/16 (4x) -> 1/32 (8x) -> 1/64 (14x),
        // and accelerates dynamically as Kinetic Y rises!
        const float rateNorm = std::clamp(params.stutterRate + std::max(0.0f, curvedY - 0.5f) * 0.45f, 0.0f, 1.0f);
        const float mult = std::pow(2.0f, rateNorm * 3.6f); // 1x up to ~12.1x quarter note rate
        const float stutterHz = quarterHz * mult;

        stutterPhase += static_cast<double>(stutterHz) * static_cast<double>(dt);
        stutterPhase -= std::floor(stutterPhase);

        // Sharp percussive gate pulse with exponential decay slope inside each cycle
        const float duty = 0.52f - 0.18f * rateNorm;
        const float rawGate = (stutterPhase < static_cast<double>(duty))
                                  ? (1.0f - 0.35f * static_cast<float>(stutterPhase / static_cast<double>(duty)))
                                  : 0.0f;
        smoothGate += gateSmoothCoeff * (rawGate - smoothGate);

        const float effStutterDepth = std::clamp(params.stutterDepth, 0.0f, 1.0f);
        const float stutterGain = 1.0f - effStutterDepth * (1.0f - smoothGate);
        const float stutterFilterBoostOct = effStutterDepth * (smoothGate - 0.3f) * 2.4f;

        // 7. Multidimensional Mapping -> Open, Bright Cutoff + Filter Envelope + Keytracking + Stutter
        const float envOctaves = voiceFilterEnv * params.filterEnvAmount * 4.6f;
        const float sweepOctaves = (curvedY - 0.22f) * 4.4f;
        const float octaveOffset = envOctaves
                                 + voiceKeytrackOct
                                 + sweepOctaves
                                 + reactiveEnergy * 1.8f
                                 + noiseMod * 0.90f
                                 + stutterFilterBoostOct;

        const float effectiveCutoff = dsp::clampFrequency(baseCutoffHz * std::exp2(octaveOffset), sr);
        const float effectiveQ = std::clamp(baseQ + curvedX * 3.2f + reactiveEnergy * 1.8f, 0.5f, 13.0f);
        const float effectiveMorph = std::clamp(baseMorph * 0.65f + curvedX * 0.55f, 0.0f, 1.0f);

        ModulationOutput out;
        out.cutoffHz        = effectiveCutoff;
        out.resonanceQ      = effectiveQ;
        out.filterMorph     = effectiveMorph;
        out.saturationDrive = 1.0f + curvedY * 4.2f + voiceFilterEnv * 1.2f;
        out.reverbSend      = std::clamp(curvedY * 0.55f, 0.0f, 1.0f);
        out.stutterGain     = stutterGain;
        return out;
    }
} // namespace aevum::sweeper
