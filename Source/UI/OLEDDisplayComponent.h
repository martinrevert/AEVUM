#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "../Parameters/ParameterIDs.h"
#include "CyberAnalogLookAndFeel.h"
#include <algorithm>
#include <cmath>

namespace aevum::ui
{
    /**
     * Sub-surface smoked-acrylic OLED HUD with real-time telemetry and
     * hybrid plasma peak meters.
     */
    class OLEDDisplayComponent final : public juce::Component,
                                       private juce::Timer
    {
    public:
        explicit OLEDDisplayComponent(AEVUMProcessor& processorRef)
            : processor(processorRef)
        {
            startTimerHz(30);
        }

        ~OLEDDisplayComponent() override
        {
            stopTimer();
        }

        void paint(juce::Graphics& g) override
        {
            const auto bounds = getLocalBounds().toFloat();

            // Smoked acrylic OLED glass
            g.setColour(juce::Colour(0xff05070b));
            g.fillRoundedRectangle(bounds, 5.0f);

            // Subtle scanline / sub-pixel grid
            g.setColour(CyberAnalogLookAndFeel::kCyanNeon.withAlpha(0.03f));
            for (int y = 2; y < getHeight() - 2; y += 2)
                g.drawHorizontalLine(y, 2.0f, static_cast<float>(getWidth() - 2));

            const auto& apvts = processor.getAPVTS();
            const float cutoff  = apvts.getRawParameterValue(params::filterCutoff)->load(std::memory_order_relaxed);
            const float res     = apvts.getRawParameterValue(params::filterResonance)->load(std::memory_order_relaxed);
            const float stutter = apvts.getRawParameterValue(params::stutterDepth)->load(std::memory_order_relaxed);
            const float puckX   = processor.getKineticSweeper().getPuckX();
            const float puckY   = processor.getKineticSweeper().getPuckY();

            auto inner = bounds.reduced(10.0f, 6.0f);
            auto meterArea = inner.removeFromRight(90.0f);

            // Telemetry text (Amber & Cyan OLED emission)
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.setColour(CyberAnalogLookAndFeel::kAmberOled);
            g.drawText(juce::String::formatted("FC: %.0f Hz  Q: %.1f  CHOP: %.0f%%", cutoff, res, stutter * 100.0f),
                       inner.removeFromTop(18.0f), juce::Justification::centredLeft);

            g.setFont(juce::FontOptions(11.0f));
            g.setColour(CyberAnalogLookAndFeel::kCyanNeon);
            g.drawText(juce::String::formatted("KINETIC ORBIT  X:%.2f  Y:%.2f", puckX, puckY),
                       inner, juce::Justification::centredLeft);

            // Stereo Plasma Peak Meters
            drawPlasmaBar(g, meterArea.removeFromTop(meterArea.getHeight() * 0.45f), smoothL, "L");
            meterArea.removeFromTop(3.0f);
            drawPlasmaBar(g, meterArea, smoothR, "R");

            g.setColour(CyberAnalogLookAndFeel::kBevelLight);
            g.drawRoundedRectangle(bounds.reduced(0.5f), 5.0f, 1.0f);
        }

    private:
        AEVUMProcessor& processor;
        float smoothL = 0.0f;
        float smoothR = 0.0f;

        void timerCallback() override
        {
            const float targetL = std::clamp(processor.getPeakLevelL(), 0.0f, 1.2f);
            const float targetR = std::clamp(processor.getPeakLevelR(), 0.0f, 1.2f);

            smoothL = (targetL > smoothL) ? targetL : (smoothL * 0.82f);
            smoothR = (targetR > smoothR) ? targetR : (smoothR * 0.82f);
            repaint();
        }

        static void drawPlasmaBar(juce::Graphics& g, juce::Rectangle<float> bar, float level, const char* label)
        {
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.setColour(CyberAnalogLookAndFeel::kTextMuted);
            g.drawText(label, bar.removeFromLeft(12.0f), juce::Justification::centredLeft);

            g.setColour(juce::Colour(0xff0d121a));
            g.fillRoundedRectangle(bar, 2.0f);

            const float norm = std::clamp(level, 0.0f, 1.0f);
            if (norm > 0.005f)
            {
                const auto fill = bar.withWidth(bar.getWidth() * norm);
                const auto col = (norm > 0.85f) ? CyberAnalogLookAndFeel::kAmberOled
                                                : CyberAnalogLookAndFeel::kCyanNeon;
                g.setColour(col.withAlpha(0.30f));
                g.fillRoundedRectangle(fill.expanded(1.0f), 2.0f);
                g.setColour(col);
                g.fillRoundedRectangle(fill, 2.0f);
            }
        }
    };
} // namespace aevum::ui
