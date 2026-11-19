#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace aevum::ui
{
    /**
     * Cyber-Analog Cockpit LookAndFeel_V4:
     * - Brushed dark charcoal / titanium chassis & 45-deg bevels
     * - CNC-machined PBR rotary knobs with diamond knurling, directional specular lighting,
     *   multi-layer drop shadows, and fiber-optic glowing position slot
     * - Smoked acrylic OLED ComboBoxes & tactile sliders
     */
    class CyberAnalogLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        static inline const juce::Colour kChassisDark    { 0xff0d1015 };
        static inline const juce::Colour kPanelMetal     { 0xff161b23 };
        static inline const juce::Colour kBevelLight     { 0xff2b3340 };
        static inline const juce::Colour kBevelDark      { 0xff07090c };
        static inline const juce::Colour kCyanNeon       { 0xff00e5ff };
        static inline const juce::Colour kAmberOled      { 0xffffb300 };
        static inline const juce::Colour kTextPrimary    { 0xffe4ecf5 };
        static inline const juce::Colour kTextMuted      { 0xff7f8ea3 };

        CyberAnalogLookAndFeel();

        void drawRotarySlider(juce::Graphics& g,
                              int x, int y, int width, int height,
                              float sliderPosProportional,
                              float rotaryStartAngle,
                              float rotaryEndAngle,
                              juce::Slider& slider) override;

        void drawLinearSlider(juce::Graphics& g,
                              int x, int y, int width, int height,
                              float sliderPos,
                              float minSliderPos,
                              float maxSliderPos,
                              juce::Slider::SliderStyle style,
                              juce::Slider& slider) override;

        void drawComboBox(juce::Graphics& g,
                          int width, int height,
                          bool isButtonDown,
                          int buttonX, int buttonY, int buttonW, int buttonH,
                          juce::ComboBox& box) override;

        void drawButtonBackground(juce::Graphics& g,
                                  juce::Button& button,
                                  const juce::Colour& backgroundColour,
                                  bool shouldDrawButtonAsHighlighted,
                                  bool shouldDrawButtonAsDown) override;

        void drawLabel(juce::Graphics& g, juce::Label& label) override;

        static void drawBrushedChassis(juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius = 6.0f);
        static void drawHexScrew(juce::Graphics& g, float cx, float cy, float radius = 4.5f);
    };
} // namespace aevum::ui
