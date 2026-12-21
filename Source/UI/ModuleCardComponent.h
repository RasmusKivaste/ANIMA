// ==================== Source/UI/ModuleCardComponent.h ====================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>
#include "AnimaLookAndFeel.h"

namespace anima::ui
{

class LabeledKnob : public juce::Component
{
public:
    LabeledKnob(juce::AudioProcessorValueTreeState& apvts,
                const char* paramID,
                const juce::String& labelText,
                juce::Colour accentColour,
                const juce::String& suffix = {})
    {
        nameLabel.setText(labelText, juce::dontSendNotification);
        nameLabel.setJustificationType(juce::Justification::centred);
        nameLabel.setFont(AnimaLookAndFeel::makeFont(10.5f, false));
        nameLabel.setColour(juce::Label::textColourId, Palette::textSecondary);
        addAndMakeVisible(nameLabel);

        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 14);
        slider.setColour(juce::Slider::rotarySliderFillColourId, accentColour);
        slider.setColour(juce::Slider::textBoxTextColourId, Palette::textPrimary);
        slider.setPopupDisplayEnabled(false, false, nullptr);
        if (suffix.isNotEmpty())
            slider.setTextValueSuffix(suffix);

        if (auto* param = apvts.getParameter(paramID))
            slider.setDoubleClickReturnValue(true, static_cast<double>(param->convertFrom0to1(param->getDefaultValue())));

        addAndMakeVisible(slider);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramID, slider);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        nameLabel.setBounds(area.removeFromTop(14));
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, juce::jmin(62, area.getWidth()), 14);
        slider.setBounds(area);
    }

    juce::Slider& getSlider() noexcept { return slider; }

private:
    juce::Label  nameLabel;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LabeledKnob)
};

class ModuleCardComponent : public juce::Component
{
public:
    ModuleCardComponent(juce::AudioProcessorValueTreeState& state,
                        juce::String moduleTitle,
                        juce::Colour moduleAccent,
                        const char* enableParamID = nullptr,
                        int maxColumns = 4)
        : apvts(state),
          title(std::move(moduleTitle)),
          accent(moduleAccent),
          columns(juce::jmax(1, maxColumns))
    {
        if (enableParamID != nullptr)
        {
            powerButton = std::make_unique<juce::ToggleButton>();
            powerButton->setColour(juce::ToggleButton::tickColourId, accent);
            powerButton->setTooltip("Enable / Bypass " + title);
            powerButton->onClick = [this] { updateBypassVisualState(); };
            addAndMakeVisible(*powerButton);

            powerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
                apvts, enableParamID, *powerButton);
        }

        addAndMakeVisible(contentContainer);
        updateBypassVisualState();
    }

    void addKnob(const char* paramID, const juce::String& labelText, const juce::String& suffix = {})
    {
        auto knob = std::make_unique<LabeledKnob>(apvts, paramID, labelText, accent, suffix);
        contentContainer.addAndMakeVisible(*knob);
        knobs.push_back(std::move(knob));
        resized();
    }

    void addHeaderCombo(const char* paramID, const juce::StringArray& items)
    {
        headerCombo = std::make_unique<juce::ComboBox>();
        headerCombo->setJustificationType(juce::Justification::centredLeft);
        for (int i = 0; i < items.size(); ++i)
            headerCombo->addItem(items[i], i + 1);

        addAndMakeVisible(*headerCombo);
        headerComboAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, paramID, *headerCombo);
        resized();
    }

    void addHeaderToggle(const char* paramID, const juce::String& buttonText, const juce::String& tooltip = {})
    {
        headerToggle = std::make_unique<juce::ToggleButton>(buttonText);
        headerToggle->setColour(juce::ToggleButton::tickColourId, accent);
        if (tooltip.isNotEmpty())
            headerToggle->setTooltip(tooltip);

        addAndMakeVisible(*headerToggle);
        headerToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            apvts, paramID, *headerToggle);
        resized();
    }

    void refreshBypassState()
    {
        updateBypassVisualState();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        const bool isActive = (powerButton == nullptr) || powerButton->getToggleState();

        // Card base
        g.setColour(Palette::bgCard);
        g.fillRoundedRectangle(bounds, 7.0f);

        // Header bar background
        auto headerRect = bounds.withHeight(static_cast<float>(kHeaderHeight));
        {
            g.saveState();
            juce::Path clip;
            clip.addRoundedRectangle(bounds, 7.0f);
            g.reduceClipRegion(clip);

            g.setColour(Palette::bgCardHeader);
            g.fillRect(headerRect);

            // Top accent hairline
            g.setColour(accent.withAlpha(isActive ? 0.85f : 0.22f));
            g.fillRect(bounds.getX(), bounds.getY(), bounds.getWidth(), 2.0f);
            g.restoreState();
        }

        // Divider below header
        g.setColour(Palette::borderSubtle);
        g.drawHorizontalLine(kHeaderHeight, bounds.getX() + 1.0f, bounds.getRight() - 1.0f);

        // Card outline
        g.setColour(isActive ? Palette::borderSubtle : Palette::borderSubtle.withAlpha(0.55f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 7.0f, 1.0f);

        // Title text
        const int titleLeft = (powerButton != nullptr) ? 30 : 10;
        const int titleRight = getHeaderControlsLeftEdge() - 4;
        if (titleRight > titleLeft)
        {
            g.setFont(AnimaLookAndFeel::makeFont(11.5f, true));
            g.setColour(isActive ? Palette::textPrimary : Palette::textMuted);
            g.drawFittedText(title.toUpperCase(),
                             juce::Rectangle<int>(titleLeft, 3, titleRight - titleLeft, kHeaderHeight - 4),
                             juce::Justification::centredLeft, 1);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds();
        auto header = area.removeFromTop(kHeaderHeight);

        if (powerButton != nullptr)
            powerButton->setBounds(header.getX() + 6, header.getY() + 6, 20, 20);

        int rightCursor = header.getRight() - 6;

        if (headerCombo != nullptr)
        {
            const int comboW = juce::jmin(108, juce::jmax(76, header.getWidth() / 3));
            headerCombo->setBounds(rightCursor - comboW, header.getY() + 5, comboW, kHeaderHeight - 9);
            rightCursor -= (comboW + 5);
        }

        if (headerToggle != nullptr)
        {
            const int toggleW = 34;
            headerToggle->setBounds(rightCursor - toggleW, header.getY() + 6, toggleW, kHeaderHeight - 11);
        }

        contentContainer.setBounds(area.reduced(6, 5));
        layoutKnobs();
    }

private:
    static constexpr int kHeaderHeight = 31;

    int getHeaderControlsLeftEdge() const noexcept
    {
        if (headerToggle != nullptr)
            return headerToggle->getX();
        if (headerCombo != nullptr)
            return headerCombo->getX();
        return getWidth() - 6;
    }

    void updateBypassVisualState()
    {
        const bool isActive = (powerButton == nullptr) || powerButton->getToggleState();
        contentContainer.setAlpha(isActive ? 1.0f : 0.36f);
        if (headerCombo != nullptr)
            headerCombo->setAlpha(isActive ? 1.0f : 0.45f);
        if (headerToggle != nullptr)
            headerToggle->setAlpha(isActive ? 1.0f : 0.45f);
        repaint();
    }

    void layoutKnobs()
    {
        const int count = static_cast<int>(knobs.size());
        if (count == 0)
            return;

        const auto area = contentContainer.getLocalBounds();
        const int cols  = juce::jmin(columns, count);
        const int rows  = (count + cols - 1) / cols;

        const int cellH = area.getHeight() / juce::jmax(1, rows);

        int idx = 0;
        for (int r = 0; r < rows; ++r)
        {
            const int remaining = count - idx;
            const int itemsInRow = (r == rows - 1) ? remaining : cols;
            const int cellW = area.getWidth() / juce::jmax(1, itemsInRow);

            for (int c = 0; c < itemsInRow; ++c)
            {
                const int x = area.getX() + c * cellW;
                const int y = area.getY() + r * cellH;
                knobs[static_cast<size_t>(idx)]->setBounds(x + 1, y + 1, cellW - 2, cellH - 2);
                ++idx;
            }
        }
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::String title;
    juce::Colour accent;
    int columns = 4;

    std::unique_ptr<juce::ToggleButton> powerButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttachment;

    std::unique_ptr<juce::ComboBox> headerCombo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> headerComboAttachment;

    std::unique_ptr<juce::ToggleButton> headerToggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> headerToggleAttachment;

    juce::Component contentContainer;
    std::vector<std::unique_ptr<LabeledKnob>> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModuleCardComponent)
};

} // namespace anima::ui
