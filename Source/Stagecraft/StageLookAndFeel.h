#pragma once

#include <JuceHeader.h>
#include <cmath>

namespace mbp
{
    namespace StagePalette
    {
        inline const juce::Colour canvasBg     { 0xff0d1117 };
        inline const juce::Colour panelBg      { 0xff161b22 };
        inline const juce::Colour cardBg       { 0xff1f2630 };
        inline const juce::Colour cardHover    { 0xff283240 };
        inline const juce::Colour borderSubtle { 0xff30363d };
        inline const juce::Colour accentCyan   { 0xff2dd4bf };
        inline const juce::Colour accentAmber  { 0xfff59e0b };
        inline const juce::Colour accentCoral  { 0xfff43f5e };
        inline const juce::Colour textPrimary  { 0xfff0f6fc };
        inline const juce::Colour textMuted    { 0xff8b949e };
    } // namespace StagePalette

    class StageLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        StageLookAndFeel()
        {
            setColour(juce::ResizableWindow::backgroundColourId, StagePalette::canvasBg);
            setColour(juce::TextButton::buttonColourId, StagePalette::cardBg);
            setColour(juce::TextButton::buttonOnColourId, StagePalette::accentCyan);
            setColour(juce::TextButton::textColourOffId, StagePalette::textPrimary);
            setColour(juce::TextButton::textColourOnId, StagePalette::canvasBg);
            setColour(juce::ComboBox::backgroundColourId, StagePalette::cardBg);
            setColour(juce::ComboBox::textColourId, StagePalette::textPrimary);
            setColour(juce::ComboBox::outlineColourId, StagePalette::borderSubtle);
            setColour(juce::Slider::thumbColourId, StagePalette::accentCyan);
            setColour(juce::Slider::trackColourId, StagePalette::borderSubtle);
        }

        void drawRotarySlider(juce::Graphics& g,
                             int x, int y, int width, int height,
                             float sliderPosProportional,
                             const float rotaryStartAngle,
                             const float rotaryEndAngle,
                             juce::Slider& slider) override
        {
            const auto bounds = juce::Rectangle<float>(static_cast<float>(x),
                                                       static_cast<float>(y),
                                                       static_cast<float>(width),
                                                       static_cast<float>(height)).reduced(6.0f);

            const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto center = bounds.getCentre();
            const float arcRadius = juce::jmax(4.0f, radius - 4.0f);
            const float angle = rotaryStartAngle
                              + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

            juce::Path bgArc;
            bgArc.addCentredArc(center.x, center.y, arcRadius, arcRadius,
                               0.0f, rotaryStartAngle, rotaryEndAngle, true);
            g.setColour(StagePalette::borderSubtle);
            g.strokePath(bgArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));

            juce::Path valueArc;
            valueArc.addCentredArc(center.x, center.y, arcRadius, arcRadius,
                                  0.0f, rotaryStartAngle, angle, true);
            g.setColour(slider.isEnabled() ? StagePalette::accentCyan : StagePalette::textMuted);
            g.strokePath(valueArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved,
                                                          juce::PathStrokeType::rounded));

            const float bodyRadius = juce::jmax(3.0f, arcRadius * 0.68f);
            g.setColour(StagePalette::cardBg);
            g.fillEllipse(center.x - bodyRadius, center.y - bodyRadius,
                          bodyRadius * 2.0f, bodyRadius * 2.0f);

            g.setColour(StagePalette::borderSubtle);
            g.drawEllipse(center.x - bodyRadius, center.y - bodyRadius,
                          bodyRadius * 2.0f, bodyRadius * 2.0f, 1.2f);

            juce::Path pointer;
            const float pointerLength = bodyRadius * 0.72f;
            pointer.addRectangle(-1.5f, -bodyRadius + 3.0f, 3.0f, pointerLength);
            pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(center.x, center.y));
            g.setColour(StagePalette::accentAmber);
            g.fillPath(pointer);
        }

        void drawButtonBackground(juce::Graphics& g,
                                  juce::Button& button,
                                  const juce::Colour& backgroundColour,
                                  bool shouldDrawButtonAsHighlighted,
                                  bool shouldDrawButtonAsDown) override
        {
            auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
            juce::Colour base = backgroundColour;

            if (button.getToggleState())
                base = StagePalette::accentCyan.withAlpha(0.24f);
            else if (shouldDrawButtonAsDown)
                base = StagePalette::cardHover.brighter(0.15f);
            else if (shouldDrawButtonAsHighlighted)
                base = StagePalette::cardHover;

            g.setColour(base);
            g.fillRoundedRectangle(bounds, 6.0f);

            const juce::Colour borderCol = button.getToggleState()
                                             ? StagePalette::accentCyan
                                             : StagePalette::borderSubtle;
            g.setColour(borderCol);
            g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
        }
    };
} // namespace mbp
