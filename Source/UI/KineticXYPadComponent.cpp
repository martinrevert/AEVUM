#include "KineticXYPadComponent.h"
#include "CyberAnalogLookAndFeel.h"
#include "../Parameters/ParameterIDs.h"
#include <algorithm>
#include <cmath>

namespace aevum::ui
{
    KineticXYPadComponent::KineticXYPadComponent(juce::AudioProcessorValueTreeState& apvtsRef,
                                                 sweeper::KineticSweeper& sweeperRef)
        : apvts(apvtsRef),
          sweeper(sweeperRef)
    {
        for (auto& pt : trail)
        {
            pt.x = sweeper.getPuckX();
            pt.y = sweeper.getPuckY();
        }

        openGLContext.setComponentPaintingEnabled(true);
        openGLContext.setContinuousRepainting(false);
        openGLContext.attachTo(*this);

        startTimerHz(60);
    }

    KineticXYPadComponent::~KineticXYPadComponent()
    {
        stopTimer();
        openGLContext.detach();
    }

    void KineticXYPadComponent::timerCallback()
    {
        const float px = sweeper.getPuckX();
        const float py = sweeper.getPuckY();

        trailHead = (trailHead + 1) % kTrailLength;
        trail[static_cast<size_t>(trailHead)] = { px, py };

        repaint();
    }

    juce::Point<float> KineticXYPadComponent::warpGridPoint(float nx, float ny,
                                                            float puckX, float puckY,
                                                            juce::Rectangle<float> area) const noexcept
    {
        // Subtle 3D perspective trapezoid + gravitational well toward (puckX, puckY)
        const float dx = nx - puckX;
        const float dy = ny - puckY;
        const float distSq = dx * dx + dy * dy + 0.018f;
        const float pull = 0.012f / distSq;
        const float clampedPull = std::min(pull, 0.35f);

        const float wx = nx - dx * clampedPull;
        const float wy = ny - dy * clampedPull;

        // Perspective foreshortening: top edge slightly narrower than bottom edge
        const float perspScale = 0.88f + 0.12f * (1.0f - wy);
        const float cx = 0.5f + (wx - 0.5f) * perspScale;

        return {
            area.getX() + cx * area.getWidth(),
            area.getY() + (1.0f - wy) * area.getHeight()
        };
    }

    void KineticXYPadComponent::paint(juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();

        // Smoked acrylic glass chamber background
        g.setColour(juce::Colour(0xff06090e));
        g.fillRoundedRectangle(bounds, 8.0f);

        const auto area = bounds.reduced(12.0f);
        const float puckX = std::clamp(sweeper.getPuckX(), 0.0f, 1.0f);
        const float puckY = std::clamp(sweeper.getPuckY(), 0.0f, 1.0f);

        // 1. Gravitational 3D Perspective Mesh
        constexpr int kGridCols = 14;
        constexpr int kGridRows = 10;

        for (int r = 0; r <= kGridRows; ++r)
        {
            const float ny = static_cast<float>(r) / static_cast<float>(kGridRows);
            juce::Path rowPath;
            for (int c = 0; c <= kGridCols; ++c)
            {
                const float nx = static_cast<float>(c) / static_cast<float>(kGridCols);
                const auto pt = warpGridPoint(nx, ny, puckX, puckY, area);
                if (c == 0) rowPath.startNewSubPath(pt);
                else rowPath.lineTo(pt);
            }
            g.setColour(CyberAnalogLookAndFeel::kCyanNeon.withAlpha(0.14f + 0.08f * (1.0f - ny)));
            g.strokePath(rowPath, juce::PathStrokeType(1.0f));
        }

        for (int c = 0; c <= kGridCols; ++c)
        {
            const float nx = static_cast<float>(c) / static_cast<float>(kGridCols);
            juce::Path colPath;
            for (int r = 0; r <= kGridRows; ++r)
            {
                const float ny = static_cast<float>(r) / static_cast<float>(kGridRows);
                const auto pt = warpGridPoint(nx, ny, puckX, puckY, area);
                if (r == 0) colPath.startNewSubPath(pt);
                else colPath.lineTo(pt);
            }
            g.setColour(CyberAnalogLookAndFeel::kCyanNeon.withAlpha(0.16f));
            g.strokePath(colPath, juce::PathStrokeType(1.0f));
        }

        // 2. Target Anchor Crosshair
        const float targetX = apvts.getRawParameterValue(params::kineticX)->load(std::memory_order_relaxed);
        const float targetY = apvts.getRawParameterValue(params::kineticY)->load(std::memory_order_relaxed);
        const auto targetScreen = warpGridPoint(targetX, targetY, puckX, puckY, area);

        g.setColour(CyberAnalogLookAndFeel::kAmberOled.withAlpha(0.55f));
        g.drawEllipse(targetScreen.x - 6.0f, targetScreen.y - 6.0f, 12.0f, 12.0f, 1.0f);

        // 3. Luminescent Phosphor Particle Trail
        for (int i = 1; i < kTrailLength; ++i)
        {
            const int idxPrev = (trailHead + i) % kTrailLength;
            const int idxCurr = (trailHead + i + 1) % kTrailLength;
            const float alpha = static_cast<float>(i) / static_cast<float>(kTrailLength);

            const auto p0 = warpGridPoint(trail[static_cast<size_t>(idxPrev)].x,
                                          trail[static_cast<size_t>(idxPrev)].y, puckX, puckY, area);
            const auto p1 = warpGridPoint(trail[static_cast<size_t>(idxCurr)].x,
                                          trail[static_cast<size_t>(idxCurr)].y, puckX, puckY, area);

            g.setColour(CyberAnalogLookAndFeel::kCyanNeon.withAlpha(alpha * 0.65f));
            g.drawLine(p0.x, p0.y, p1.x, p1.y, 1.2f + alpha * 2.2f);
        }

        // 4. Kinetic Puck (Gravitational Core + Bloom)
        const auto puckScreen = warpGridPoint(puckX, puckY, puckX, puckY, area);
        for (int r = 3; r >= 1; --r)
        {
            const float rad = static_cast<float>(r) * 7.5f;
            g.setColour(CyberAnalogLookAndFeel::kCyanNeon.withAlpha(0.14f / static_cast<float>(r)));
            g.fillEllipse(puckScreen.x - rad, puckScreen.y - rad, rad * 2.0f, rad * 2.0f);
        }
        g.setColour(juce::Colours::white);
        g.fillEllipse(puckScreen.x - 5.5f, puckScreen.y - 5.5f, 11.0f, 11.0f);
        g.setColour(CyberAnalogLookAndFeel::kCyanNeon);
        g.drawEllipse(puckScreen.x - 7.5f, puckScreen.y - 7.5f, 15.0f, 15.0f, 2.0f);

        // 5. Axis HUD Labels
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.setColour(CyberAnalogLookAndFeel::kTextMuted.withAlpha(0.8f));
        g.drawText("X: TOPOLOGY MORPH & Q", area.withHeight(14.0f), juce::Justification::topLeft);
        g.drawText("Y: HARMONIC ENERGY & EXCITATION", area.withTop(area.getBottom() - 14.0f), juce::Justification::bottomRight);

        // Bevel frame
        g.setColour(CyberAnalogLookAndFeel::kBevelLight);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 8.0f, 1.2f);
    }

    void KineticXYPadComponent::resized()
    {
    }

    void KineticXYPadComponent::setTargetFromMouse(juce::Point<float> pos)
    {
        const auto area = getLocalBounds().toFloat().reduced(12.0f);
        const float nx = std::clamp((pos.x - area.getX()) / std::max(1.0f, area.getWidth()), 0.0f, 1.0f);
        const float ny = std::clamp(1.0f - (pos.y - area.getY()) / std::max(1.0f, area.getHeight()), 0.0f, 1.0f);

        if (auto* pxParam = apvts.getParameter(params::kineticX))
            pxParam->setValueNotifyingHost(nx);
        if (auto* pyParam = apvts.getParameter(params::kineticY))
            pyParam->setValueNotifyingHost(ny);
    }

    void KineticXYPadComponent::mouseDown(const juce::MouseEvent& e)
    {
        isDragging = true;
        lastDragPos = e.position;
        lastDragTimeMs = juce::Time::currentTimeMillis();
        lastVelX = 0.0f;
        lastVelY = 0.0f;
        setTargetFromMouse(e.position);
    }

    void KineticXYPadComponent::mouseDrag(const juce::MouseEvent& e)
    {
        if (!isDragging)
            return;

        const juce::int64 now = juce::Time::currentTimeMillis();
        const float dtSec = std::max(0.004f, static_cast<float>(now - lastDragTimeMs) * 0.001f);
        const auto area = getLocalBounds().toFloat().reduced(12.0f);

        const float dxNorm = (e.position.x - lastDragPos.x) / std::max(1.0f, area.getWidth());
        const float dyNorm = -(e.position.y - lastDragPos.y) / std::max(1.0f, area.getHeight());

        lastVelX = std::clamp(dxNorm / dtSec, -6.0f, 6.0f);
        lastVelY = std::clamp(dyNorm / dtSec, -6.0f, 6.0f);

        lastDragPos = e.position;
        lastDragTimeMs = now;
        setTargetFromMouse(e.position);
    }

    void KineticXYPadComponent::mouseUp(const juce::MouseEvent& /*e*/)
    {
        if (isDragging)
        {
            isDragging = false;
            sweeper.applyImpulse(lastVelX * 0.75f, lastVelY * 0.75f);
        }
    }
} // namespace aevum::ui
