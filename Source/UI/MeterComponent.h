// ==================== Source/UI/MeterComponent.h ====================
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <cmath>
#include "AnimaLookAndFeel.h"

namespace anima::ui
{

class StereoMeterComponent : public juce::Component,
                             public juce::SettableTooltipClient
{
public:
    explicit StereoMeterComponent(juce::String meterTitle)
        : title(std::move(meterTitle))
    {
        setTooltip("Click to reset peak clip indicator");
    }

    void setLevels(float linearPeakL, float linearPeakR, float dtSeconds = 1.0f / 30.0f)
    {
        const float targetDbL = linearToDb(linearPeakL);
        const float targetDbR = linearToDb(linearPeakR);

        if (targetDbL >= -0.05f || targetDbR >= -0.05f)
            clipped = true;

        updateChannel(displayDbL, peakHoldDbL, holdTimerL, targetDbL, dtSeconds);
        updateChannel(displayDbR, peakHoldDbR, holdTimerR, targetDbR, dtSeconds);
        repaint();
    }

    void resetClip() noexcept
    {
        clipped     = false;
        peakHoldDbL = kMinDb;
        peakHoldDbR = kMinDb;
        repaint();
    }

    void mouseDown(const juce::MouseEvent& /*e*/) override
    {
        resetClip();
    }

    void paint(juce::Graphics& g) override
    {
        auto area = getLocalBounds().toFloat();

        // Title at top
        auto titleArea = area.removeFromTop(14.0f);
        g.setFont(AnimaLookAndFeel::makeFont(9.5f, true));
        g.setColour(Palette::textMuted);
        g.drawFittedText(title, titleArea.toNearestInt(), juce::Justification::centred, 1);

        area.removeFromTop(2.0f);

        // Clip LED strip
        auto clipArea = area.removeFromTop(6.0f).reduced(6.0f, 0.5f);
        g.setColour(clipped ? Palette::accentDanger : Palette::bgControl);
        g.fillRoundedRectangle(clipArea, 2.0f);
        g.setColour(Palette::borderSubtle);
        g.drawRoundedRectangle(clipArea, 2.0f, 0.8f);

        area.removeFromTop(4.0f);

        // Peak dB readout at bottom
        auto readoutArea = area.removeFromBottom(14.0f);
        const float maxHold = juce::jmax(peakHoldDbL, peakHoldDbR);
        const juce::String dbStr = (maxHold <= kMinDb + 0.5f)
            ? "-inf"
            : juce::String(maxHold, 1);
        g.setFont(AnimaLookAndFeel::makeFont(9.5f, false));
        g.setColour(clipped ? Palette::accentDanger : Palette::textSecondary);
        g.drawFittedText(dbStr, readoutArea.toNearestInt(), juce::Justification::centred, 1);

        area.removeFromBottom(3.0f);

        // Stereo bars
        const auto barRegion = area.reduced(6.0f, 0.0f);
        const float gap      = 3.0f;
        const float barW     = juce::jmax(4.0f, (barRegion.getWidth() - gap) * 0.5f);

        const auto barL = juce::Rectangle<float>(barRegion.getX(), barRegion.getY(), barW, barRegion.getHeight());
        const auto barR = juce::Rectangle<float>(barRegion.getX() + barW + gap, barRegion.getY(), barW, barRegion.getHeight());

        drawBar(g, barL, displayDbL, peakHoldDbL);
        drawBar(g, barR, displayDbR, peakHoldDbR);
    }

private:
    static constexpr float kMinDb = -60.0f;
    static constexpr float kMaxDb = 3.0f;

    static float linearToDb(float lin) noexcept
    {
        if (lin <= 0.00001f)
            return kMinDb;
        return std::clamp(20.0f * std::log10(lin), kMinDb, kMaxDb);
    }

    static float dbToNorm(float db) noexcept
    {
        return std::clamp((db - kMinDb) / (kMaxDb - kMinDb), 0.0f, 1.0f);
    }

    static void updateChannel(float& dispDb, float& holdDb, float& holdTimer, float targetDb, float dt) noexcept
    {
        const float fallRate = 34.0f * dt; // dB/sec ballistic fall
        if (targetDb >= dispDb)
            dispDb = targetDb;
        else
            dispDb = juce::jmax(targetDb, dispDb - fallRate);

        if (targetDb >= holdDb)
        {
            holdDb    = targetDb;
            holdTimer = 1.4f;
        }
        else if (holdTimer > 0.0f)
        {
            holdTimer -= dt;
        }
        else
        {
            holdDb = juce::jmax(kMinDb, holdDb - 18.0f * dt);
        }
    }

    static void drawBar(juce::Graphics& g, juce::Rectangle<float> rect, float levelDb, float holdDb)
    {
        g.setColour(Palette::bgControl);
        g.fillRoundedRectangle(rect, 2.0f);

        const float norm = dbToNorm(levelDb);
        if (norm > 0.002f)
        {
            const float fillH = rect.getHeight() * norm;
            const auto fillRect = rect.withTop(rect.getBottom() - fillH);

            juce::ColourGradient grad(Palette::accentDyn,    rect.getX(), rect.getBottom(),
                                      Palette::accentDanger, rect.getX(), rect.getY(),
                                      false);
            grad.addColour(0.72, Palette::accentDyn);
            grad.addColour(0.86, Palette::accentWarn);
            grad.addColour(0.95, Palette::accentDanger);

            g.saveState();
            juce::Path clip;
            clip.addRoundedRectangle(rect, 2.0f);
            g.reduceClipRegion(clip);
            g.setGradientFill(grad);
            g.fillRect(fillRect);
            g.restoreState();
        }

        // Peak hold marker
        const float holdNorm = dbToNorm(holdDb);
        if (holdNorm > 0.01f)
        {
            const float holdY = rect.getBottom() - rect.getHeight() * holdNorm;
            g.setColour(holdDb >= -0.5f ? Palette::accentDanger : Palette::textPrimary.withAlpha(0.85f));
            g.fillRect(rect.getX(), holdY - 1.0f, rect.getWidth(), 1.6f);
        }

        // Subtle 0 dB & -12 dB ticks
        g.setColour(Palette::bgCanvas.withAlpha(0.65f));
        for (float tickDb : { 0.0f, -6.0f, -12.0f, -24.0f })
        {
            const float ty = rect.getBottom() - rect.getHeight() * dbToNorm(tickDb);
            g.fillRect(rect.getX(), ty, rect.getWidth(), 0.8f);
        }
    }

    juce::String title;
    float displayDbL  = kMinDb;
    float displayDbR  = kMinDb;
    float peakHoldDbL = kMinDb;
    float peakHoldDbR = kMinDb;
    float holdTimerL  = 0.0f;
    float holdTimerR  = 0.0f;
    bool  clipped     = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StereoMeterComponent)
};

class GainReductionMeterComponent : public juce::Component
{
public:
    GainReductionMeterComponent() = default;

    void setGainReductionDb(float grDb, float dtSeconds = 1.0f / 30.0f)
    {
        // Accepts positive or negative GR dB (e.g., 6.0 or -6.0 both represent 6 dB reduction)
        const float mag = std::clamp(std::abs(grDb), 0.0f, kMaxGrDb);
        if (mag >= displayGrDb)
            displayGrDb = mag;
        else
            displayGrDb = juce::jmax(mag, displayGrDb - 26.0f * dtSeconds);

        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto area = getLocalBounds().toFloat();

        auto titleArea = area.removeFromTop(14.0f);
        g.setFont(AnimaLookAndFeel::makeFont(9.5f, true));
        g.setColour(Palette::textMuted);
        g.drawFittedText("GR", titleArea.toNearestInt(), juce::Justification::centred, 1);

        area.removeFromTop(2.0f);

        auto readoutArea = area.removeFromBottom(14.0f);
        g.setFont(AnimaLookAndFeel::makeFont(9.5f, false));
        g.setColour(displayGrDb > 0.2f ? Palette::accentSat : Palette::textMuted);
        const juce::String text = (displayGrDb > 0.05f) ? ("-" + juce::String(displayGrDb, 1)) : "0.0";
        g.drawFittedText(text, readoutArea.toNearestInt(), juce::Justification::centred, 1);

        area.removeFromBottom(3.0f);

        const auto bar = area.reduced(4.0f, 0.0f);
        g.setColour(Palette::bgControl);
        g.fillRoundedRectangle(bar, 2.0f);

        const float norm = std::clamp(displayGrDb / kMaxGrDb, 0.0f, 1.0f);
        if (norm > 0.005f)
        {
            const float fillH = bar.getHeight() * norm;
            const auto fillRect = bar.withHeight(fillH);

            juce::ColourGradient grad(Palette::accentDyn, bar.getX(), bar.getY(),
                                      Palette::accentSat, bar.getX(), bar.getBottom(),
                                      false);
            g.saveState();
            juce::Path clip;
            clip.addRoundedRectangle(bar, 2.0f);
            g.reduceClipRegion(clip);
            g.setGradientFill(grad);
            g.fillRect(fillRect);
            g.restoreState();
        }
    }

private:
    static constexpr float kMaxGrDb = 24.0f;
    float displayGrDb = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GainReductionMeterComponent)
};

} // namespace anima::ui
