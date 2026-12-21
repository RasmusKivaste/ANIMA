// ==================== Source/UI/MorphPadComponent.h ====================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <array>
#include <cmath>
#include "../Core/AnimaParameters.h"
#include "AnimaLookAndFeel.h"

namespace anima::ui
{

class MorphPadComponent : public juce::Component,
                          private juce::Timer
{
public:
    explicit MorphPadComponent(juce::AudioProcessorValueTreeState& state)
        : apvts(state)
    {
        setupCornerBox(cornerTLBox, ParamIDs::cornerTL, tlAttachment);
        setupCornerBox(cornerTRBox, ParamIDs::cornerTR, trAttachment);
        setupCornerBox(cornerBLBox, ParamIDs::cornerBL, blAttachment);
        setupCornerBox(cornerBRBox, ParamIDs::cornerBR, brAttachment);

        paramX = apvts.getParameter(ParamIDs::morphX);
        paramY = apvts.getParameter(ParamIDs::morphY);

        syncFromAPVTS();
        startTimerHz(30);
    }

    ~MorphPadComponent() override
    {
        stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        const auto fullBounds = getLocalBounds().toFloat();

        // Outer card container
        g.setColour(Palette::bgCard);
        g.fillRoundedRectangle(fullBounds, 8.0f);
        g.setColour(Palette::borderSubtle);
        g.drawRoundedRectangle(fullBounds.reduced(0.5f), 8.0f, 1.0f);

        const auto pad = padBounds.toFloat();
        if (pad.getWidth() < 20.0f || pad.getHeight() < 20.0f)
            return;

        // Recessed morph field
        g.saveState();
        juce::Path clipPath;
        clipPath.addRoundedRectangle(pad, 6.0f);
        g.reduceClipRegion(clipPath);

        g.setColour(Palette::bgControl);
        g.fillRect(pad);

        // 4-corner atmospheric color blooms scaled by character intensity
        const auto cTL = getCharacterColour(cornerTLIdx);
        const auto cTR = getCharacterColour(cornerTRIdx);
        const auto cBL = getCharacterColour(cornerBLIdx);
        const auto cBR = getCharacterColour(cornerBRIdx);

        const float bloomAlpha = 0.16f + 0.34f * intensity;
        const float gradRad    = juce::jmax(pad.getWidth(), pad.getHeight()) * 0.82f;

        auto drawCornerGlow = [&](juce::Point<float> pt, juce::Colour col)
        {
            juce::ColourGradient grad(col.withAlpha(bloomAlpha), pt.x, pt.y,
                                      col.withAlpha(0.0f),       pt.x + gradRad, pt.y,
                                      true);
            g.setGradientFill(grad);
            g.fillRect(pad);
        };

        drawCornerGlow(pad.getTopLeft(),     cTL);
        drawCornerGlow(pad.getTopRight(),    cTR);
        drawCornerGlow(pad.getBottomLeft(),  cBL);
        drawCornerGlow(pad.getBottomRight(), cBR);

        // Subtle 4x4 geometric grid
        g.setColour(Palette::textPrimary.withAlpha(0.055f));
        for (int i = 1; i < 4; ++i)
        {
            const float f = static_cast<float>(i) * 0.25f;
            const float gx = pad.getX() + pad.getWidth() * f;
            const float gy = pad.getY() + pad.getHeight() * f;
            g.drawVerticalLine(static_cast<int>(std::round(gx)), pad.getY(), pad.getBottom());
            g.drawHorizontalLine(static_cast<int>(std::round(gy)), pad.getX(), pad.getRight());
        }

        // Center crosshair
        g.setColour(Palette::textPrimary.withAlpha(0.09f));
        g.drawHorizontalLine(static_cast<int>(std::round(pad.getCentreY())), pad.getX(), pad.getRight());
        g.drawVerticalLine(static_cast<int>(std::round(pad.getCentreX())), pad.getY(), pad.getBottom());

        // Puck position & interpolated tint
        const float px = pad.getX() + morphX * pad.getWidth();
        const float py = pad.getY() + morphY * pad.getHeight();
        const juce::Point<float> puck(px, py);

        const float wTL = (1.0f - morphX) * (1.0f - morphY);
        const float wTR = morphX * (1.0f - morphY);
        const float wBL = (1.0f - morphX) * morphY;
        const float wBR = morphX * morphY;

        const auto blendedCol = juce::Colour::fromFloatRGBA(
            cTL.getFloatRed()   * wTL + cTR.getFloatRed()   * wTR + cBL.getFloatRed()   * wBL + cBR.getFloatRed()   * wBR,
            cTL.getFloatGreen() * wTL + cTR.getFloatGreen() * wTR + cBL.getFloatGreen() * wBL + cBR.getFloatGreen() * wBR,
            cTL.getFloatBlue()  * wTL + cTR.getFloatBlue()  * wTR + cBL.getFloatBlue()  * wBL + cBR.getFloatBlue()  * wBR,
            1.0f);

        // Weight tether lines from corners to puck
        auto drawTether = [&](juce::Point<float> cornerPt, juce::Colour col, float weight)
        {
            g.setColour(col.withAlpha(0.10f + 0.45f * weight));
            g.drawLine(cornerPt.x, cornerPt.y, puck.x, puck.y, 0.8f + 1.4f * weight);
        };
        drawTether(pad.getTopLeft(),     cTL, wTL);
        drawTether(pad.getTopRight(),    cTR, wTR);
        drawTether(pad.getBottomLeft(),  cBL, wBL);
        drawTether(pad.getBottomRight(), cBR, wBR);

        // Animated morph modulation orbit ring when morphModDepth > 0
        if (modDepth > 0.005f)
        {
            const float orbitRx = modDepth * pad.getWidth() * 0.22f;
            const float orbitRy = modDepth * pad.getHeight() * 0.22f;

            g.setColour(blendedCol.withAlpha(0.28f));
            g.drawEllipse(puck.x - orbitRx, puck.y - orbitRy, orbitRx * 2.0f, orbitRy * 2.0f, 1.1f);

            const float modPx = juce::jlimit(pad.getX(), pad.getRight(),  puck.x + std::cos(modPhase) * orbitRx);
            const float modPy = juce::jlimit(pad.getY(), pad.getBottom(), puck.y + std::sin(modPhase * 1.37f) * orbitRy);
            g.setColour(Palette::textPrimary.withAlpha(0.75f));
            g.fillEllipse(modPx - 3.0f, modPy - 3.0f, 6.0f, 6.0f);
        }

        // Puck outer halo
        const float haloR = isDragging ? 26.0f : 21.0f;
        juce::ColourGradient halo(blendedCol.withAlpha(0.55f), puck.x, puck.y,
                                  blendedCol.withAlpha(0.0f),  puck.x + haloR, puck.y,
                                  true);
        g.setGradientFill(halo);
        g.fillEllipse(puck.x - haloR, puck.y - haloR, haloR * 2.0f, haloR * 2.0f);

        // Puck core
        const float coreR = isDragging ? 8.5f : 7.0f;
        g.setColour(Palette::bgControl);
        g.fillEllipse(puck.x - coreR, puck.y - coreR, coreR * 2.0f, coreR * 2.0f);
        g.setColour(Palette::textPrimary);
        g.drawEllipse(puck.x - coreR, puck.y - coreR, coreR * 2.0f, coreR * 2.0f, 2.0f);
        g.setColour(blendedCol);
        g.fillEllipse(puck.x - 3.0f, puck.y - 3.0f, 6.0f, 6.0f);

        g.restoreState();

        // Pad frame border
        g.setColour(isDragging ? Palette::borderBright : Palette::borderSubtle);
        g.drawRoundedRectangle(pad, 6.0f, 1.0f);

        // Bottom live blend summary readout
        struct BlendEntry { int charIdx; float weight; };
        std::array<BlendEntry, 4> entries {{
            { cornerTLIdx, wTL },
            { cornerTRIdx, wTR },
            { cornerBLIdx, wBL },
            { cornerBRIdx, wBR }
        }};
        std::sort(entries.begin(), entries.end(),
                  [](const BlendEntry& a, const BlendEntry& b) { return a.weight > b.weight; });

        auto charName = [](int idx) -> juce::String
        {
            const auto safe = std::clamp(idx, 0, kNumFactoryCharacters - 1);
            return juce::String(kCharacterNames[static_cast<size_t>(safe)].data());
        };

        juce::String summary = charName(entries[0].charIdx) + " "
                             + juce::String(static_cast<int>(std::round(entries[0].weight * 100.0f))) + "%";
        if (entries[1].weight >= 0.04f)
        {
            summary += "  •  " + charName(entries[1].charIdx) + " "
                     + juce::String(static_cast<int>(std::round(entries[1].weight * 100.0f))) + "%";
        }

        g.setFont(AnimaLookAndFeel::makeFont(11.0f, true));
        g.setColour(Palette::textSecondary);
        g.drawFittedText(summary, readoutBounds, juce::Justification::centred, 1);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(8);

        // Header row: Top-Left & Top-Right corner character selectors
        auto topRow = area.removeFromTop(24);
        const int comboW = juce::jmin(126, (topRow.getWidth() - 8) / 2);
        cornerTLBox.setBounds(topRow.removeFromLeft(comboW));
        cornerTRBox.setBounds(topRow.removeFromRight(comboW));

        area.removeFromTop(5);

        // Readout row at very bottom
        readoutBounds = area.removeFromBottom(16);
        area.removeFromBottom(3);

        // Bottom row: Bottom-Left & Bottom-Right corner character selectors
        auto botRow = area.removeFromBottom(24);
        cornerBLBox.setBounds(botRow.removeFromLeft(comboW));
        cornerBRBox.setBounds(botRow.removeFromRight(comboW));

        area.removeFromBottom(5);
        padBounds = area;
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!padBounds.contains(e.getPosition()))
            return;

        isDragging    = true;
        dragStartPos  = e.position;
        dragStartX    = morphX;
        dragStartY    = morphY;

        if (paramX != nullptr) paramX->beginChangeGesture();
        if (paramY != nullptr) paramY->beginChangeGesture();

        if (!e.mods.isShiftDown())
            setMorphFromPoint(e.position);

        repaint();
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (!isDragging)
            return;

        if (e.mods.isShiftDown())
        {
            const float dx = (e.position.x - dragStartPos.x) / juce::jmax(1.0f, static_cast<float>(padBounds.getWidth())) * 0.25f;
            const float dy = (e.position.y - dragStartPos.y) / juce::jmax(1.0f, static_cast<float>(padBounds.getHeight())) * 0.25f;
            setMorphNormalized(dragStartX + dx, dragStartY + dy);
        }
        else
        {
            setMorphFromPoint(e.position);
        }
    }

    void mouseUp(const juce::MouseEvent& /*e*/) override
    {
        if (!isDragging)
            return;

        isDragging = false;
        if (paramX != nullptr) paramX->endChangeGesture();
        if (paramY != nullptr) paramY->endChangeGesture();
        repaint();
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        if (!padBounds.contains(e.getPosition()))
            return;

        if (paramX != nullptr) paramX->beginChangeGesture();
        if (paramY != nullptr) paramY->beginChangeGesture();
        setMorphNormalized(0.5f, 0.5f);
        if (paramX != nullptr) paramX->endChangeGesture();
        if (paramY != nullptr) paramY->endChangeGesture();
    }

private:
    static juce::Colour getCharacterColour(int index)
    {
        static constexpr std::array<juce::uint32, kNumFactoryCharacters> kCharColours = {
            0xFFF59E42, // Warm
            0xFF5B63B8, // Dark
            0xFF38BDF8, // Bright
            0xFF7DD3FC, // Airy
            0xFFEF4444, // Aggressive
            0xFFC084FC, // Smooth
            0xFFD99B52, // Vintage
            0xFFE07A5F, // Analog
            0xFF94A3B8, // Metallic
            0xFFA3A847, // Radio
            0xFFE879F9, // Dreamy
            0xFFFDA4AF, // Intimate
            0xFFF97316, // Powerful
            0xFFDC2626, // Gritty
            0xFFCA8A04, // Lo-Fi
            0xFF2DD4BF, // Cinematic
            0xFF22D3EE, // Futuristic
            0xFF8B5CF6  // Hypnotic
        };

        const auto safe = std::clamp(index, 0, kNumFactoryCharacters - 1);
        return juce::Colour(kCharColours[static_cast<size_t>(safe)]);
    }

    void setupCornerBox(juce::ComboBox& box,
                        const char* paramID,
                        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& attachment)
    {
        box.setJustificationType(juce::Justification::centredLeft);
        for (int i = 0; i < kNumFactoryCharacters; ++i)
            box.addItem(juce::String(kCharacterNames[static_cast<size_t>(i)].data()), i + 1);

        addAndMakeVisible(box);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, paramID, box);
    }

    void setMorphFromPoint(juce::Point<float> pt)
    {
        const float nx = (pt.x - static_cast<float>(padBounds.getX())) / juce::jmax(1.0f, static_cast<float>(padBounds.getWidth()));
        const float ny = (pt.y - static_cast<float>(padBounds.getY())) / juce::jmax(1.0f, static_cast<float>(padBounds.getHeight()));
        setMorphNormalized(nx, ny);
    }

    void setMorphNormalized(float nx, float ny)
    {
        morphX = std::clamp(nx, 0.0f, 1.0f);
        morphY = std::clamp(ny, 0.0f, 1.0f);

        if (paramX != nullptr) paramX->setValueNotifyingHost(morphX);
        if (paramY != nullptr) paramY->setValueNotifyingHost(morphY);

        repaint();
    }

    void syncFromAPVTS()
    {
        auto readRaw = [this](const char* id, float def) -> float
        {
            if (auto* p = apvts.getRawParameterValue(id))
                return p->load(std::memory_order_relaxed);
            return def;
        };

        const float newX      = std::clamp(readRaw(ParamIDs::morphX, morphX), 0.0f, 1.0f);
        const float newY      = std::clamp(readRaw(ParamIDs::morphY, morphY), 0.0f, 1.0f);
        const float newInt    = std::clamp(readRaw(ParamIDs::characterIntensity, intensity), 0.0f, 1.0f);
        const float newModDep = std::clamp(readRaw(ParamIDs::morphModDepth, modDepth), 0.0f, 1.0f);
        const float newModHz  = std::clamp(readRaw(ParamIDs::morphModRateHz, modRateHz), 0.05f, 4.0f);

        const int newTL = static_cast<int>(std::round(readRaw(ParamIDs::cornerTL, 0.0f)));
        const int newTR = static_cast<int>(std::round(readRaw(ParamIDs::cornerTR, 2.0f)));
        const int newBL = static_cast<int>(std::round(readRaw(ParamIDs::cornerBL, 13.0f)));
        const int newBR = static_cast<int>(std::round(readRaw(ParamIDs::cornerBR, 10.0f)));

        bool changed = false;
        if (!isDragging)
        {
            changed |= (std::abs(newX - morphX) > 0.0005f) || (std::abs(newY - morphY) > 0.0005f);
            morphX = newX;
            morphY = newY;
        }

        changed |= (std::abs(newInt - intensity) > 0.001f);
        changed |= (std::abs(newModDep - modDepth) > 0.001f);
        changed |= (newTL != cornerTLIdx || newTR != cornerTRIdx || newBL != cornerBLIdx || newBR != cornerBRIdx);

        intensity   = newInt;
        modDepth    = newModDep;
        modRateHz   = newModHz;
        cornerTLIdx = newTL;
        cornerTRIdx = newTR;
        cornerBLIdx = newBL;
        cornerBRIdx = newBR;

        if (modDepth > 0.005f)
        {
            modPhase += juce::MathConstants<float>::twoPi * modRateHz / 30.0f;
            if (modPhase > juce::MathConstants<float>::twoPi * 100.0f)
                modPhase -= juce::MathConstants<float>::twoPi * 100.0f;
            changed = true;
        }

        if (changed)
            repaint();
    }

    void timerCallback() override
    {
        syncFromAPVTS();
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::RangedAudioParameter* paramX = nullptr;
    juce::RangedAudioParameter* paramY = nullptr;

    juce::ComboBox cornerTLBox, cornerTRBox, cornerBLBox, cornerBRBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> tlAttachment, trAttachment, blAttachment, brAttachment;

    juce::Rectangle<int> padBounds;
    juce::Rectangle<int> readoutBounds;

    float morphX      = 0.25f;
    float morphY      = 0.20f;
    float intensity   = 0.65f;
    float modDepth    = 0.0f;
    float modRateHz   = 0.35f;
    float modPhase    = 0.0f;

    int cornerTLIdx   = 0;
    int cornerTRIdx   = 2;
    int cornerBLIdx   = 13;
    int cornerBRIdx   = 10;

    bool isDragging   = false;
    juce::Point<float> dragStartPos;
    float dragStartX  = 0.0f;
    float dragStartY  = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MorphPadComponent)
};

} // namespace anima::ui
