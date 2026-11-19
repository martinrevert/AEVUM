#pragma once

#include <atomic>

namespace aevum::sweeper
{
    /**
     * Kinetic Spectral Sweep Engine ("Sweeps Dinámicos y Vivos").
     * Combines 2D inertial/gravitational physics, audio-reactive spectral centroid
     * tracking, non-linear curvature morphing (Exponential -> Sigmoid -> Lorenz),
     * and a tempo-synced / accelerating Rhythmic Stutter Chopper Gate.
     */
    class KineticSweeper
    {
    public:
        struct Parameters
        {
            float targetX = 0.25f;
            float targetY = 0.48f;
            float inertia = 0.65f;
            float reactiveAmount = 0.45f;
            float curveMorph = 0.25f;
            float filterEnvAmount = 0.65f;
            float stutterDepth = 0.0f;
            float stutterRate = 0.55f;
            double bpm = 126.0;
        };

        struct ModulationOutput
        {
            float cutoffHz = 3400.0f;
            float resonanceQ = 1.6f;
            float filterMorph = 0.0f;
            float saturationDrive = 1.0f;
            float reverbSend = 0.0f;
            float stutterGain = 1.0f;
        };

        void prepare(double sampleRate) noexcept;
        void reset() noexcept;

        /** Thread-safe velocity impulse from UI/OpenGL puck throw (lock-free). */
        void applyImpulse(float vx, float vy) noexcept;

        /**
         * Advances physics, audio-reactive centroid follower, Lorenz attractor,
         * and rhythmic stutter chopper for one stereo sample.
         */
        [[nodiscard]] ModulationOutput processSample(float leftSample,
                                                     float rightSample,
                                                     float baseCutoffHz,
                                                     float baseQ,
                                                     float baseMorph,
                                                     float noiseMod,
                                                     float voiceFilterEnv,
                                                     float voiceKeytrackOct,
                                                     const Parameters& params) noexcept;

        [[nodiscard]] float getPuckX() const noexcept { return publishedX.load(std::memory_order_relaxed); }
        [[nodiscard]] float getPuckY() const noexcept { return publishedY.load(std::memory_order_relaxed); }

    private:
        double sr = 44100.0;
        float dt = 1.0f / 44100.0f;

        // 2D Particle state
        float posX = 0.25f;
        float posY = 0.48f;
        float velX = 0.0f;
        float velY = 0.0f;

        // Lock-free UI impulse & position state
        std::atomic<float> pendingImpulseX { 0.0f };
        std::atomic<float> pendingImpulseY { 0.0f };
        std::atomic<float> publishedX { 0.25f };
        std::atomic<float> publishedY { 0.48f };
        int publishCounter = 0;

        // Audio-reactive envelope & spectral centroid proxy
        float envFollower = 0.0f;
        float centroidLp = 0.0f;
        float centroidHpEnv = 0.0f;
        float envAttackCoeff = 0.01f;
        float envReleaseCoeff = 0.0005f;
        float centroidSplitCoeff = 0.2f;

        // Lorenz chaotic attractor state
        float lorenzX = 0.1f;
        float lorenzY = 0.0f;
        float lorenzZ = 0.0f;

        // Rhythmic Stutter Chopper state
        double stutterPhase = 0.0;
        float smoothGate = 1.0f;
        float gateSmoothCoeff = 0.02f;
    };
} // namespace aevum::sweeper
