// ==================== Source/UI/AnimaLookAndFeel.h ====================
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace anima::ui
{

namespace Palette
{
    inline const juce::Colour bgCanvas      { 0xFF0C0E14 };
    inline const juce::Colour bgHeader      { 0xFF121620 };
    inline const juce::Colour bgCard        { 0xFF161B26 };
    inline const juce::Colour bgCardHeader  { 0xFF1C2331 };
    inline const juce::Colour bgControl     { 0xFF0F131C };
    inline const juce::Colour bgControlHov  { 0xFF1D2434 };

    inline const juce::Colour borderSubtle  { 0xFF252D3F };
    inline const juce::Colour borderBright  { 0xFF394662 };

    inline const juce::Colour textPrimary   { 0xFFEEF3FB };
    inline const juce::Colour textSecondary { 0xFF9AA7BE };
    inline const juce::Colour textMuted     { 0xFF63708A };

    inline const juce::Colour accentPrimary { 0xFF6E8BFF };
    inline const juce::Colour accentViolet  { 0xFFA870FF };
    inline const juce::Colour accentSat     { 0xFFF59E42 };
    inline const juce::Colour accentTone    { 0xFF38BDF8 };
    inline const juce::Colour accentFormant { 0xFFE879F9 };
    inline const juce::Colour accentDyn     { 0xFF34D399 };
    inline const juce::Colour accentWidth   { 0xFF818CF8 };
    inline const juce::Colour accentTexture { 0xFFEAB308 };
    inline const juce::Colour accentFx      { 0xFFFB7185 };
    inline const juce::Colour accentDanger  { 0xFFEF4444 };
    inline const juce::Colour accentWarn    { 0xFFF59E0B };
} // namespace Palette

class AnimaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AnimaLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, Palette::bgCanvas);
        setColour(juce::Label::textColourId,                 Palette::textPrimary);
        setColour(juce::Label::outlineColourId,              juce::Colours::transparentBlack);

        setColour(juce::Slider::rotarySliderFillColourId,    Palette::accentPrimary);
        setColour(juce::Slider::rotarySliderOutlineColourId, Palette::borderSubtle);
        setColour(juce::Slider::thumbColourId,               Palette::textPrimary);
        setColour(juce::Slider::textBoxTextColourId,         Palette::textSecondary);
        setColour(juce::Slider::textBoxBackgroundColourId,   juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxHighlightColourId,    Palette::accentPrimary.withAlpha(0.35f));

        setColour(juce::ComboBox::backgroundColourId,        Palette::bgControl);
        setColour(juce::ComboBox::textColourId,              Palette::textPrimary);
        setColour(juce::ComboBox::outlineColourId,           Palette::borderSubtle);
        setColour(juce::ComboBox::arrowColourId,             Palette::textSecondary);

        setColour(juce::PopupMenu::backgroundColourId,       Palette::bgCardHeader);
        setColour(juce::PopupMenu::textColourId,             Palette::textPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::accentPrimary.withAlpha(0.28f));
        setColour(juce::PopupMenu::highlightedTextColourId,  Palette::textPrimary);
        setColour(juce::PopupMenu::headerTextColourId,       Palette::accentPrimary);

        setColour(juce::TextButton::buttonColourId,          Palette::bgControl);
        setColour(juce::TextButton::buttonOnColourId,        Palette::accentPrimary.withAlpha(0.28f));
        setColour(juce::TextButton::textColourOffId,         Palette::textSecondary);
        setColour(juce::TextButton::textColourOnId,          Palette::textPrimary);

        setColour(juce::ToggleButton::textColourId,          Palette::textPrimary);
        setColour(juce::ToggleButton::tickColourId,          Palette::accentPrimary);

        setColour(juce::AlertWindow::backgroundColourId,     Palette::bgCard);
        setColour(juce::AlertWindow::textColourId,           Palette::textPrimary);
        setColour(juce::AlertWindow::outlineColourId,        Palette::borderBright);

        setColour(juce::TextEditor::backgroundColourId,      Palette::bgControl);
        setColour(juce::TextEditor::textColourId,            Palette::textPrimary);
        setColour(juce::TextEditor::outlineColourId,         Palette::borderSubtle);
        setColour(juce::TextEditor::focusedOutlineColourId,  Palette::accentPrimary);
    }

    static juce::Font makeFont(float height, bool bold = false)
    {
        return juce::Font(juce::FontOptions(height, bold ? juce::Font::bold : juce::Font::plain));
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const auto bounds   = juce::Rectangle<float>(static_cast<float>(x),
                                                     static_cast<float>(y),
                                                     static_cast<float>(width),
                                                     static_cast<float>(height)).reduced(3.0f);
        const auto diameter = juce::jmin(bounds.getWidth(), bounds.getHeight());
        if (diameter < 8.0f)
            return;

        const auto radius   = diameter * 0.5f;
        const auto centre   = bounds.getCentre();
        const auto arcRad   = radius - 3.0f;
        const auto knobRad  = radius - 7.5f;
        const auto trackW   = juce::jlimit(2.2f, 3.6f, diameter * 0.065f);

        const auto accent   = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const auto isEnabled = slider.isEnabled();
        const auto alpha     = isEnabled ? 1.0f : 0.40f;

        // Track background arc
        juce::Path trackPath;
        trackPath.addCentredArc(centre.x, centre.y, arcRad, arcRad,
                                0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(Palette::borderSubtle.withMultipliedAlpha(alpha));
        g.strokePath(trackPath, juce::PathStrokeType(trackW, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));

        // Active value arc (bipolar if min < 0 && max > 0)
        const auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        const bool isBipolar = (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0);
        const float zeroProp = isBipolar
            ? static_cast<float>((0.0 - slider.getMinimum()) / (slider.getMaximum() - slider.getMinimum()))
            : 0.0f;
        const float startArcAngle = isBipolar
            ? (rotaryStartAngle + zeroProp * (rotaryEndAngle - rotaryStartAngle))
            : rotaryStartAngle;

        if (std::abs(angle - startArcAngle) > 0.004f)
        {
            juce::Path valuePath;
            valuePath.addCentredArc(centre.x, centre.y, arcRad, arcRad,
                                    0.0f,
                                    juce::jmin(startArcAngle, angle),
                                    juce::jmax(startArcAngle, angle),
                                    true);

            // Subtle outer glow
            g.setColour(accent.withAlpha(0.22f * alpha));
            g.strokePath(valuePath, juce::PathStrokeType(trackW + 3.0f, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));

            g.setColour(accent.withMultipliedAlpha(alpha));
            g.strokePath(valuePath, juce::PathStrokeType(trackW, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
        }

        // Knob cap with recessed vertical shading
        if (knobRad > 3.0f)
        {
            const auto capBounds = juce::Rectangle<float>(knobRad * 2.0f, knobRad * 2.0f).withCentre(centre);
            juce::ColourGradient capGrad(Palette::bgCardHeader.brighter(0.12f), centre.x, capBounds.getY(),
                                         Palette::bgControl.darker(0.25f),    centre.x, capBounds.getBottom(),
                                         false);
            g.setGradientFill(capGrad);
            g.fillEllipse(capBounds);

            g.setColour((slider.isMouseOverOrDragging() ? Palette::borderBright : Palette::borderSubtle)
                            .withMultipliedAlpha(alpha));
            g.drawEllipse(capBounds, 1.0f);

            // Pointer line
            const float sinA = std::sin(angle);
            const float cosA = -std::cos(angle);
            const auto p1 = juce::Point<float>(centre.x + sinA * (knobRad * 0.28f),
                                               centre.y + cosA * (knobRad * 0.28f));
            const auto p2 = juce::Point<float>(centre.x + sinA * (knobRad * 0.86f),
                                               centre.y + cosA * (knobRad * 0.86f));

            g.setColour(Palette::textPrimary.withMultipliedAlpha(alpha));
            g.drawLine(p1.x, p1.y, p2.x, p2.y, 1.8f);
        }
    }

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced(0.75f);
        const float corner = juce::jmin(5.0f, bounds.getHeight() * 0.35f);

        auto baseCol = backgroundColour;
        if (button.getToggleState())
            baseCol = button.findColour(juce::TextButton::buttonOnColourId);
        if (shouldDrawButtonAsDown)
            baseCol = baseCol.brighter(0.16f);
        else if (shouldDrawButtonAsHighlighted)
            baseCol = baseCol.brighter(0.08f);

        g.setColour(baseCol);
        g.fillRoundedRectangle(bounds, corner);

        const auto borderCol = button.getToggleState()
            ? button.findColour(juce::TextButton::textColourOnId).withAlpha(0.55f)
            : (shouldDrawButtonAsHighlighted ? Palette::borderBright : Palette::borderSubtle);

        g.setColour(borderCol);
        g.drawRoundedRectangle(bounds, corner, 1.0f);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                      juce::ComboBox& box) override
    {
        const auto bounds = juce::Rectangle<float>(0.0f, 0.0f,
                                                   static_cast<float>(width),
                                                   static_cast<float>(height)).reduced(0.75f);
        const float corner = 4.5f;

        g.setColour(isButtonDown ? Palette::bgControlHov : box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(bounds, corner);

        g.setColour(box.isMouseOver() ? Palette::borderBright : box.findColour(juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle(bounds, corner, 1.0f);

        // Minimal chevron arrow
        const float arrowX = bounds.getRight() - 12.0f;
        const float arrowY = bounds.getCentreY();
        juce::Path chevron;
        chevron.startNewSubPath(arrowX - 3.2f, arrowY - 1.5f);
        chevron.lineTo(arrowX, arrowY + 2.0f);
        chevron.lineTo(arrowX + 3.2f, arrowY - 1.5f);

        g.setColour(box.findColour(juce::ComboBox::arrowColourId).withAlpha(box.isEnabled() ? 0.9f : 0.35f));
        g.strokePath(chevron, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/) override
    {
        const auto bounds   = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool isOn     = button.getToggleState();
        const auto accent   = button.findColour(juce::ToggleButton::tickColourId);
        const auto hasLabel = button.getButtonText().isNotEmpty();

        if (hasLabel)
        {
            // Pill toggle with label (e.g. "MB")
            const float radius = bounds.getHeight() * 0.45f;
            g.setColour(isOn ? accent.withAlpha(0.24f) : Palette::bgControl);
            g.fillRoundedRectangle(bounds, radius);

            g.setColour(isOn ? accent : (shouldDrawButtonAsHighlighted ? Palette::borderBright : Palette::borderSubtle));
            g.drawRoundedRectangle(bounds, radius, 1.0f);

            g.setFont(makeFont(10.5f, true));
            g.setColour(isOn ? Palette::textPrimary : Palette::textMuted);
            g.drawFittedText(button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
        }
        else
        {
            // Circular power LED icon
            const auto d = juce::jmin(bounds.getWidth(), bounds.getHeight());
            const auto c = bounds.getCentre();
            const auto r = d * 0.44f;

            if (isOn)
            {
                g.setColour(accent.withAlpha(0.22f));
                g.fillEllipse(c.x - r - 2.0f, c.y - r - 2.0f, (r + 2.0f) * 2.0f, (r + 2.0f) * 2.0f);
            }

            g.setColour(isOn ? accent.withAlpha(0.18f) : Palette::bgControl);
            g.fillEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f);

            const auto strokeCol = isOn ? accent
                                        : (shouldDrawButtonAsHighlighted ? Palette::textSecondary : Palette::textMuted);
            g.setColour(strokeCol);

            // Power symbol arc + stem
            const float pr = r * 0.56f;
            juce::Path arc;
            arc.addCentredArc(c.x, c.y, pr, pr, 0.0f, 0.55f, juce::MathConstants<float>::twoPi - 0.55f, true);
            g.strokePath(arc, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.drawLine(c.x, c.y - pr * 1.15f, c.x, c.y - pr * 0.1f, 1.5f);
        }
    }

    juce::Font getComboBoxFont(juce::ComboBox& box) override
    {
        return makeFont(juce::jlimit(10.5f, 12.5f, static_cast<float>(box.getHeight()) * 0.52f), false);
    }

    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override
    {
        juce::ignoreUnused(button);
        return makeFont(juce::jlimit(10.5f, 12.5f, static_cast<float>(buttonHeight) * 0.48f), true);
    }

    juce::Font getPopupMenuFont() override
    {
        return makeFont(12.5f, false);
    }

    juce::Font getLabelFont(juce::Label& label) override
    {
        return label.getFont();
    }
};

} // namespace anima::ui
