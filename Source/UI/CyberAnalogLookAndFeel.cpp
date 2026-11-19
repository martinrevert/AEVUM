#include "CyberAnalogLookAndFeel.h"
#include <cmath>

namespace aevum::ui
{
    CyberAnalogLookAndFeel::CyberAnalogLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, kTextPrimary);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff090c10));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff232a35));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0a0d12));
        setColour(juce::ComboBox::textColourId, kCyanNeon);
        setColour(juce::ComboBox::outlineColourId, kBevelLight);
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff10141b));
        setColour(juce::PopupMenu::textColourId, kTextPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, kCyanNeon.withAlpha(0.22f));
        setColour(juce::PopupMenu::highlightedTextColourId, kCyanNeon);
        setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0b0f15));
        setColour(juce::TextButton::textColourOffId, kCyanNeon);
        setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    }

    void CyberAnalogLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                                  int x, int y, int width, int height,
                                                  float sliderPosProportional,
                                                  float rotaryStartAngle,
                                                  float rotaryEndAngle,
                                                  juce::Slider& slider)
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId).isTransparent()
                                ? kCyanNeon
                                : slider.findColour(juce::Slider::rotarySliderFillColourId);

        // 1. Recessed LED Track Arc
        const float arcRadius = radius * 0.90f;
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff07090d));
        g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (sliderPosProportional > 0.001f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(accent.withAlpha(0.25f));
            g.strokePath(valArc, juce::PathStrokeType(5.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(accent);
            g.strokePath(valArc, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 2. Multi-layer Elevation Drop Shadow (overhead studio lighting)
        const float knobR = radius * 0.72f;
        for (int s = 3; s >= 1; --s)
        {
            const float expand = static_cast<float>(s) * 1.4f;
            g.setColour(juce::Colours::black.withAlpha(0.26f));
            g.fillEllipse(cx - knobR - expand * 0.4f, cy - knobR + expand * 0.9f,
                          (knobR + expand) * 2.0f, (knobR + expand) * 2.0f);
        }

        // 3. CNC Diamond Knurled Outer Skirt
        const int numKnurls = 28;
        for (int i = 0; i < numKnurls; ++i)
        {
            const float kAngle = angle + (static_cast<float>(i) / static_cast<float>(numKnurls)) * juce::MathConstants<float>::twoPi;
            const float light = 0.5f + 0.5f * std::cos(kAngle + 0.8f); // Overhead directional specular
            const auto knurlCol = juce::Colour(0xff141820).interpolatedWith(juce::Colour(0xff3e4858), light);
            const float px = cx + std::cos(kAngle) * knobR;
            const float py = cy + std::sin(kAngle) * knobR;
            g.setColour(knurlCol);
            g.fillEllipse(px - 1.2f, py - 1.2f, 2.4f, 2.4f);
        }

        // 4. Mirrored Aluminum Top Cap with Directional Specular Gradient
        const float capR = knobR * 0.86f;
        juce::ColourGradient capGrad(juce::Colour(0xff3b4454), cx - capR * 0.5f, cy - capR * 0.7f,
                                     juce::Colour(0xff12161d), cx + capR * 0.6f, cy + capR * 0.8f, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        // 45-degree chamfered rim highlight
        g.setColour(juce::Colour(0xff525e73).withAlpha(0.55f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // 5. Fiber-Optic Milled Position Indicator Slot
        const float sinA = std::sin(angle);
        const float cosA = -std::cos(angle);
        const float rInner = capR * 0.25f;
        const float rOuter = capR * 0.88f;

        g.setColour(accent.withAlpha(0.40f));
        g.drawLine(cx + sinA * rInner, cy + cosA * rInner,
                   cx + sinA * rOuter, cy + cosA * rOuter, 4.0f);
        g.setColour(accent);
        g.drawLine(cx + sinA * rInner, cy + cosA * rInner,
                   cx + sinA * rOuter, cy + cosA * rOuter, 1.8f);
    }

    void CyberAnalogLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                                  int x, int y, int width, int height,
                                                  float sliderPos,
                                                  float /*minSliderPos*/,
                                                  float /*maxSliderPos*/,
                                                  juce::Slider::SliderStyle style,
                                                  juce::Slider& slider)
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height));
        const bool isVertical = (style == juce::Slider::LinearVertical || style == juce::Slider::LinearBarVertical);

        const auto accent = kCyanNeon;

        if (isVertical)
        {
            const float trackW = 5.0f;
            const float cx = bounds.getCentreX();
            const auto track = juce::Rectangle<float>(cx - trackW * 0.5f, bounds.getY() + 6.0f,
                                                      trackW, bounds.getHeight() - 12.0f);
            g.setColour(juce::Colour(0xff06080b));
            g.fillRoundedRectangle(track, 2.5f);

            const auto fill = track.withTop(sliderPos);
            g.setColour(accent.withAlpha(0.85f));
            g.fillRoundedRectangle(fill, 2.5f);

            // Machined fader cap
            const auto cap = juce::Rectangle<float>(cx - 10.0f, sliderPos - 5.0f, 20.0f, 10.0f);
            g.setColour(juce::Colour(0xff2c3340));
            g.fillRoundedRectangle(cap, 2.0f);
            g.setColour(accent);
            g.drawLine(cap.getX() + 2.0f, cap.getCentreY(), cap.getRight() - 2.0f, cap.getCentreY(), 1.5f);
        }
        else
        {
            const float trackH = 5.0f;
            const float cy = bounds.getCentreY();
            const auto track = juce::Rectangle<float>(bounds.getX() + 6.0f, cy - trackH * 0.5f,
                                                      bounds.getWidth() - 12.0f, trackH);
            g.setColour(juce::Colour(0xff06080b));
            g.fillRoundedRectangle(track, 2.5f);

            const auto fill = track.withRight(sliderPos);
            g.setColour(accent.withAlpha(0.85f));
            g.fillRoundedRectangle(fill, 2.5f);

            const auto cap = juce::Rectangle<float>(sliderPos - 5.0f, cy - 9.0f, 10.0f, 18.0f);
            g.setColour(juce::Colour(0xff2c3340));
            g.fillRoundedRectangle(cap, 2.0f);
            g.setColour(accent);
            g.drawLine(cap.getCentreX(), cap.getY() + 2.0f, cap.getCentreX(), cap.getBottom() - 2.0f, 1.5f);
        }

        (void)slider;
    }

    void CyberAnalogLookAndFeel::drawComboBox(juce::Graphics& g,
                                              int width, int height,
                                              bool /*isButtonDown*/,
                                              int buttonX, int buttonY, int buttonW, int buttonH,
                                              juce::ComboBox& box)
    {
        const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
        g.setColour(juce::Colour(0xff090c11));
        g.fillRoundedRectangle(bounds, 4.0f);

        g.setColour(box.hasKeyboardFocus(true) ? kCyanNeon : kBevelLight);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

        juce::Path arrow;
        const float cx = static_cast<float>(buttonX) + static_cast<float>(buttonW) * 0.5f;
        const float cy = static_cast<float>(buttonY) + static_cast<float>(buttonH) * 0.5f;
        arrow.addTriangle(cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
        g.setColour(kCyanNeon.withAlpha(0.85f));
        g.fillPath(arrow);
    }

    void CyberAnalogLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                                      juce::Button& button,
                                                      const juce::Colour& /*backgroundColour*/,
                                                      bool shouldDrawButtonAsHighlighted,
                                                      bool shouldDrawButtonAsDown)
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        auto fill = juce::Colour(0xff0b0f15);
        if (shouldDrawButtonAsDown)
            fill = kCyanNeon.withAlpha(0.28f);
        else if (shouldDrawButtonAsHighlighted)
            fill = juce::Colour(0xff17202c);

        g.setColour(fill);
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(shouldDrawButtonAsHighlighted ? kCyanNeon : kBevelLight);
        g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
    }

    void CyberAnalogLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
    {
        g.fillAll(label.findColour(juce::Label::backgroundColourId));

        if (!label.isBeingEdited())
        {
            const auto textArea = getLabelBorderSize(label).subtractedFrom(label.getLocalBounds());
            g.setColour(label.findColour(juce::Label::textColourId));
            g.setFont(label.getFont());
            g.drawFittedText(label.getText(), textArea, label.getJustificationType(),
                             juce::jmax(1, static_cast<int>(static_cast<float>(textArea.getHeight()) / label.getFont().getHeight())),
                             label.getMinimumHorizontalScale());
        }
    }

    void CyberAnalogLookAndFeel::drawBrushedChassis(juce::Graphics& g,
                                                    juce::Rectangle<float> bounds,
                                                    float cornerRadius)
    {
        juce::ColourGradient grad(juce::Colour(0xff1a2029), bounds.getX(), bounds.getY(),
                                  juce::Colour(0xff0f1319), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(bounds, cornerRadius);

        // Subtle horizontal brushed-aluminum micro-lines
        g.setColour(juce::Colours::white.withAlpha(0.018f));
        for (float py = bounds.getY() + 2.0f; py < bounds.getBottom() - 2.0f; py += 3.0f)
            g.drawHorizontalLine(static_cast<int>(py), bounds.getX() + 2.0f, bounds.getRight() - 2.0f);

        // 45-degree chamfered bevel border
        g.setColour(kBevelLight.withAlpha(0.55f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), cornerRadius, 1.0f);
    }

    void CyberAnalogLookAndFeel::drawHexScrew(juce::Graphics& g, float cx, float cy, float radius)
    {
        // Ambient occlusion recess
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillEllipse(cx - radius - 1.2f, cy - radius - 1.2f, (radius + 1.2f) * 2.0f, (radius + 1.2f) * 2.0f);

        // Machined titanium screw head
        juce::ColourGradient headGrad(juce::Colour(0xff4c5668), cx - radius * 0.5f, cy - radius * 0.5f,
                                      juce::Colour(0xff1a1f28), cx + radius * 0.6f, cy + radius * 0.6f, false);
        g.setGradientFill(headGrad);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // Inner hex socket
        juce::Path hex;
        const float hr = radius * 0.52f;
        for (int i = 0; i < 6; ++i)
        {
            const float a = static_cast<float>(i) * juce::MathConstants<float>::pi / 3.0f;
            const float px = cx + std::cos(a) * hr;
            const float py = cy + std::sin(a) * hr;
            if (i == 0) hex.startNewSubPath(px, py);
            else hex.lineTo(px, py);
        }
        hex.closeSubPath();
        g.setColour(juce::Colour(0xff090b0f));
        g.fillPath(hex);
    }
} // namespace aevum::ui
