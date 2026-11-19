#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_opengl/juce_opengl.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Sweeper/KineticSweeper.h"
#include <array>

namespace aevum::ui
{
    /**
     * Holographic Gravitational Confinement Chamber (Kinetic XY Pad).
     * Hardware-accelerated via juce::OpenGLContext.
     * Renders a 3D perspective coordinate grid warped by the puck's gravitational mass,
     * a glowing phosphor trail, and supports inertial puck throwing.
     */
    class KineticXYPadComponent final : public juce::Component,
                                        private juce::Timer
    {
    public:
        KineticXYPadComponent(juce::AudioProcessorValueTreeState& apvtsRef,
                              sweeper::KineticSweeper& sweeperRef);
        ~KineticXYPadComponent() override;

        void paint(juce::Graphics& g) override;
        void resized() override;

        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;

    private:
        struct TrailPoint
        {
            float x = 0.25f;
            float y = 0.35f;
        };

        juce::AudioProcessorValueTreeState& apvts;
        sweeper::KineticSweeper& sweeper;
        juce::OpenGLContext openGLContext;

        static constexpr int kTrailLength = 28;
        std::array<TrailPoint, kTrailLength> trail {};
        int trailHead = 0;

        bool isDragging = false;
        juce::Point<float> lastDragPos;
        juce::int64 lastDragTimeMs = 0;
        float lastVelX = 0.0f;
        float lastVelY = 0.0f;

        void timerCallback() override;
        void setTargetFromMouse(juce::Point<float> pos);
        [[nodiscard]] juce::Point<float> warpGridPoint(float nx, float ny,
                                                       float puckX, float puckY,
                                                       juce::Rectangle<float> area) const noexcept;
    };
} // namespace aevum::ui
