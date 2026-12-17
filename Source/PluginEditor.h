#pragma once
#include <JuceHeader.h>
#include <BinaryData.h>
#include "PluginProcessor.h"
#include "DSP/PresetBank.h"
#include "DSP/SetlistManager.h"
#include <array>
#include <deque>
#include <vector>

namespace HaloPalette
{
    inline const juce::Colour obsidian   { 0xff0E0E10 };
    inline const juce::Colour charcoal   { 0xff161619 };
    inline const juce::Colour recessed   { 0xff0A0A0C };
    inline const juce::Colour hairline   { 0xff26262B };
    inline const juce::Colour boneWhite  { 0xffF2EFE9 };
    inline const juce::Colour mutedText  { 0xff8E8C88 };
    inline const juce::Colour dimText    { 0xff5A5855 };
    inline const juce::Colour amberGold  { 0xffD99B52 };
    inline const juce::Colour amberSoft  { 0xffE6B87A };
}

class BoutiqueLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BoutiqueLookAndFeel()
    {
        setColour (juce::Slider::thumbColourId, HaloPalette::boneWhite);
        setColour (juce::Slider::rotarySliderFillColourId, HaloPalette::boneWhite);
        setColour (juce::Slider::rotarySliderOutlineColourId, HaloPalette::hairline);
        setColour (juce::TextButton::buttonColourId, HaloPalette::charcoal);
        setColour (juce::TextButton::buttonOnColourId, HaloPalette::boneWhite);
        setColour (juce::TextButton::textColourOffId, HaloPalette::mutedText);
        setColour (juce::TextButton::textColourOnId, HaloPalette::obsidian);
        setColour (juce::ComboBox::backgroundColourId, HaloPalette::charcoal);
        setColour (juce::ComboBox::textColourId, HaloPalette::boneWhite);
        setColour (juce::ComboBox::outlineColourId, HaloPalette::hairline);
        setColour (juce::PopupMenu::backgroundColourId, HaloPalette::charcoal);
        setColour (juce::PopupMenu::textColourId, HaloPalette::boneWhite);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, HaloPalette::amberGold);
        setColour (juce::PopupMenu::highlightedTextColourId, HaloPalette::obsidian);
        setColour (juce::ScrollBar::thumbColourId, HaloPalette::hairline);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
    {
        auto b = button.getLocalBounds().toFloat().reduced (0.5f);
        auto base = backgroundColour;
        if (shouldDrawButtonAsDown)
            base = base.brighter (0.14f);
        else if (shouldDrawButtonAsHighlighted)
            base = base.brighter (0.07f);

        g.setColour (base);
        g.fillRoundedRectangle (b, 2.0f);

        g.setColour (button.getToggleState() ? HaloPalette::boneWhite.withAlpha (0.45f) : HaloPalette::hairline);
        g.drawRoundedRectangle (b, 2.0f, 1.0f);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool,
                       int, int, int, int, juce::ComboBox& box) override
    {
        auto b = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (b, 2.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (b, 2.0f, 1.0f);

        juce::Path arrow;
        float cx = static_cast<float> (width) - 11.0f;
        float cy = static_cast<float> (height) * 0.5f;
        arrow.startNewSubPath (cx - 3.2f, cy - 1.5f);
        arrow.lineTo (cx, cy + 2.0f);
        arrow.lineTo (cx + 3.2f, cy - 1.5f);
        g.setColour (HaloPalette::mutedText);
        g.strokePath (arrow, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (3.5f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        if (radius < 6.0f)
            return;

        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float toAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        const float arcRadius = radius - 1.5f;
        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        const bool isPrimary = static_cast<bool> (slider.getProperties().getWithDefault ("isPrimaryMacro", false));

        // 270-degree crisp 1.5px open track arc
        juce::Path trackArc;
        trackArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f,
                                rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (HaloPalette::hairline.brighter (0.18f));
        g.strokePath (trackArc, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Crisp 1.5px bone-white / amber active arc
        if (slider.isEnabled() && sliderPosProportional > 0.002f)
        {
            juce::Path valueArc;
            valueArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f,
                                    rotaryStartAngle, toAngle, true);
            g.setColour (accent);
            g.strokePath (valueArc, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const float knobRadius = arcRadius - 4.2f;
        if (knobRadius > 3.5f)
        {
            const float dirAngle = toAngle - juce::MathConstants<float>::halfPi;
            const float dotX = cx + (knobRadius * 0.65f) * std::cos (dirAngle);
            const float dotY = cy + (knobRadius * 0.65f) * std::sin (dirAngle);

            if (isPrimary)
            {
                // Solid filled white/amber active hardware knob for primary macros
                juce::ColourGradient capGrad (accent.brighter (0.08f), cx, cy - knobRadius,
                                              accent.darker (0.16f), cx, cy + knobRadius, false);
                g.setGradientFill (capGrad);
                g.fillEllipse (cx - knobRadius, cy - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

                g.setColour (HaloPalette::obsidian.withAlpha (0.55f));
                g.drawEllipse (cx - knobRadius, cy - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.0f);

                // Subtle center dot & crisp radial position dot
                g.setColour (HaloPalette::obsidian.withAlpha (0.35f));
                g.fillEllipse (cx - 1.3f, cy - 1.3f, 2.6f, 2.6f);

                g.setColour (HaloPalette::obsidian);
                g.fillEllipse (dotX - 1.9f, dotY - 1.9f, 3.8f, 3.8f);
            }
            else
            {
                // Matte charcoal precision dial with subtle center dot & crisp position dot
                juce::ColourGradient capGrad (juce::Colour (0xff1E1E23), cx, cy - knobRadius,
                                              juce::Colour (0xff111114), cx, cy + knobRadius, false);
                g.setGradientFill (capGrad);
                g.fillEllipse (cx - knobRadius, cy - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

                g.setColour (HaloPalette::hairline.brighter (0.12f));
                g.drawEllipse (cx - knobRadius, cy - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.0f);

                g.setColour (HaloPalette::dimText);
                g.fillEllipse (cx - 1.2f, cy - 1.2f, 2.4f, 2.4f);

                g.setColour (accent);
                g.fillEllipse (dotX - 1.7f, dotY - 1.7f, 3.4f, 3.4f);
            }
        }
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float, float,
                           const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        auto accent = slider.findColour (juce::Slider::thumbColourId);
        if (style == juce::Slider::LinearVertical)
        {
            const float cx = x + width * 0.5f;
            const float trackW = 4.0f;

            // Vertical recessed fader track
            g.setColour (HaloPalette::recessed);
            g.fillRoundedRectangle (cx - trackW * 0.5f, static_cast<float> (y), trackW, static_cast<float> (height), 1.0f);
            g.setColour (HaloPalette::hairline);
            g.drawRoundedRectangle (cx - trackW * 0.5f, static_cast<float> (y), trackW, static_cast<float> (height), 1.0f, 0.8f);

            const float fillTop = sliderPos;
            const float fillH = (y + height) - fillTop;
            if (fillH > 0.0f)
            {
                g.setColour (accent.withAlpha (0.72f));
                g.fillRect (cx - 1.0f, fillTop, 2.0f, fillH);
            }

            // Crisp bone-white horizontal thumb bar
            g.setColour (HaloPalette::boneWhite);
            g.fillRoundedRectangle (cx - 9.0f, sliderPos - 2.5f, 18.0f, 5.0f, 1.0f);
            g.setColour (HaloPalette::obsidian);
            g.drawHorizontalLine (static_cast<int> (sliderPos), cx - 6.0f, cx + 6.0f);
        }
    }
};

class MidiLearnableSlider : public juce::Slider
{
public:
    std::function<void()> onRightClick;

    void setMidiLearnState (int newBoundCC, bool newIsLearning)
    {
        if (boundCC != newBoundCC || isLearning != newIsLearning)
        {
            boundCC = newBoundCC;
            isLearning = newIsLearning;
            repaint();
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
        {
            if (onRightClick)
                onRightClick();
            return;
        }
        juce::Slider::mouseDown (e);
    }

    void paint (juce::Graphics& g) override
    {
        juce::Slider::paint (g);

        if (isLearning)
        {
            auto b = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (HaloPalette::amberGold);
            g.drawRoundedRectangle (b, 2.0f, 1.2f);

            auto badge = juce::Rectangle<float> (b.getRight() - 32.0f, b.getY() + 1.0f, 31.0f, 11.0f);
            g.setColour (HaloPalette::amberGold);
            g.fillRoundedRectangle (badge, 1.5f);
            g.setColour (HaloPalette::obsidian);
            g.setFont (juce::FontOptions (7.8f, juce::Font::bold));
            g.drawText ("LRN", badge, juce::Justification::centred);
        }
        else if (boundCC >= 0)
        {
            auto b = getLocalBounds().toFloat();
            auto badge = juce::Rectangle<float> (b.getRight() - 32.0f, b.getY() + 1.0f, 31.0f, 11.0f);
            g.setColour (HaloPalette::charcoal);
            g.fillRoundedRectangle (badge, 1.5f);
            g.setColour (HaloPalette::hairline);
            g.drawRoundedRectangle (badge, 1.5f, 0.8f);
            g.setColour (HaloPalette::amberGold);
            g.setFont (juce::FontOptions (7.5f, juce::Font::bold));
            g.drawText ("CC" + juce::String (boundCC), badge, juce::Justification::centred);
        }
    }

private:
    int  boundCC = -1;
    bool isLearning = false;
};

class WavetablePreviewComponent : public juce::Component
{
public:
    WavetablePreviewComponent (const WavetableBank& bankRef, juce::Colour accentCol)
        : bank (bankRef), accent (accentCol) {}

    void updateState (int newTable, float newPos, float newWarp, int newWarpMode)
    {
        if (tableIdx != newTable || std::abs (wtPos - newPos) > 0.002f
            || std::abs (warpAmt - newWarp) > 0.002f || warpMode != newWarpMode)
        {
            tableIdx = newTable;
            wtPos = newPos;
            warpAmt = newWarp;
            warpMode = newWarpMode;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (HaloPalette::recessed);
        g.fillRoundedRectangle (b, 2.0f);
        g.setColour (HaloPalette::hairline);
        g.drawRoundedRectangle (b, 2.0f, 1.0f);

        g.setColour (HaloPalette::hairline.withAlpha (0.65f));
        g.drawHorizontalLine (static_cast<int> (b.getCentreY()), b.getX() + 4.0f, b.getRight() - 4.0f);

        for (int layer = 2; layer >= 1; --layer)
        {
            float ghostPos = juce::jlimit (0.0f, 1.0f, wtPos + layer * 0.08f);
            juce::Path ghostPath;
            const int pts = 64;
            for (int i = 0; i < pts; ++i)
            {
                float normX = static_cast<float> (i) / static_cast<float> (pts - 1);
                float sample = bank.getPreviewSample (tableIdx, ghostPos, normX);
                float px = b.getX() + 5.0f + normX * (b.getWidth() - 10.0f);
                float py = b.getCentreY() - sample * (b.getHeight() * 0.34f) - layer * 2.2f;
                if (i == 0) ghostPath.startNewSubPath (px, py);
                else ghostPath.lineTo (px, py);
            }
            g.setColour (accent.withAlpha (0.16f / static_cast<float> (layer)));
            g.strokePath (ghostPath, juce::PathStrokeType (1.0f));
        }

        juce::Path wavePath;
        const int steps = 96;
        for (int i = 0; i < steps; ++i)
        {
            double p = static_cast<double> (i) / static_cast<double> (steps - 1);
            double warpedP = p;
            if (warpAmt > 0.001f && warpMode == 1)
            {
                double pivot = 0.5 - warpAmt * 0.42;
                warpedP = (p < pivot) ? (0.5 * (p / pivot)) : (0.5 + 0.5 * ((p - pivot) / (1.0 - pivot)));
            }
            else if (warpAmt > 0.001f && warpMode == 2)
            {
                double synced = p * (1.0 + warpAmt * 2.5);
                warpedP = synced - std::floor (synced);
            }

            float sample = bank.getPreviewSample (tableIdx, wtPos, static_cast<float> (warpedP));
            float px = b.getX() + 5.0f + static_cast<float> (p) * (b.getWidth() - 10.0f);
            float py = b.getCentreY() - sample * (b.getHeight() * 0.38f);
            if (i == 0) wavePath.startNewSubPath (px, py);
            else wavePath.lineTo (px, py);
        }

        g.setColour (accent.withAlpha (0.20f));
        g.strokePath (wavePath, juce::PathStrokeType (3.0f));
        g.setColour (accent);
        g.strokePath (wavePath, juce::PathStrokeType (1.4f));
    }

private:
    const WavetableBank& bank;
    juce::Colour accent;
    int tableIdx = 0;
    float wtPos = 0.5f;
    float warpAmt = 0.0f;
    int warpMode = 0;
};

class MorphPadComponent : public juce::Component
{
public:
    MorphPadComponent (HaloEngineAudioProcessor& proc) : processor (proc), apvts (proc.apvts) {}

    void tickAnimation (float audioLevel, float modWheel, float expression)
    {
        animPhase += 0.042f;
        if (animPhase > juce::MathConstants<float>::twoPi * 100.0f)
            animPhase -= juce::MathConstants<float>::twoPi * 100.0f;

        float targetEnergy = juce::jlimit (0.0f, 1.0f, audioLevel * 2.6f);
        if (targetEnergy > reactiveEnergy)
            reactiveEnergy += 0.28f * (targetEnergy - reactiveEnergy);
        else
            reactiveEnergy += 0.08f * (targetEnergy - reactiveEnergy);

        liveModAmt  = modWheel;
        liveExprAmt = expression;

        float mx = *apvts.getRawParameterValue ("MORPH_X");
        float my = *apvts.getRawParameterValue ("MORPH_Y");

        auto pad = getLocalBounds().toFloat().reduced (28.0f);
        if (pad.getWidth() > 10.0f && pad.getHeight() > 10.0f)
        {
            float px = pad.getX() + mx * pad.getWidth();
            float py = pad.getBottom() - my * pad.getHeight();

            float distMoved = std::hypot (px - lastOrbX, py - lastOrbY);
            if (distMoved > 1.2f || isDragging)
            {
                trailPoints.push_back ({ px, py, 1.0f });
                if (trailPoints.size() > 36)
                    trailPoints.pop_front();
                lastOrbX = px;
                lastOrbY = py;
            }
            else if (trailPoints.empty())
            {
                lastOrbX = px;
                lastOrbY = py;
            }
        }

        for (auto it = trailPoints.begin(); it != trailPoints.end();)
        {
            it->life -= 0.032f;
            if (it->life <= 0.0f)
                it = trailPoints.erase (it);
            else
                ++it;
        }

        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        auto pad = b.reduced (28.0f);
        auto centre = b.getCentre();

        // Warm matte obsidian/charcoal atmospheric surface
        juce::ColourGradient fieldBg (juce::Colour (0xCC141312), centre.x, centre.y,
                                      juce::Colour (0xD80B0B0D), b.getBottomRight().x, b.getBottomRight().y, true);
        g.setGradientFill (fieldBg);
        g.fillRoundedRectangle (b, 3.0f);

        g.setColour (HaloPalette::hairline);
        g.drawRoundedRectangle (b.reduced (0.5f), 3.0f, 1.0f);

        // Subtle radial concentric rings
        float fieldRadius = juce::jmin (b.getWidth(), b.getHeight()) * 0.44f;
        for (float scale : { 0.36f, 0.68f, 1.00f })
        {
            float r = fieldRadius * scale;
            g.setColour (HaloPalette::boneWhite.withAlpha (0.055f));
            g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 1.0f);
        }

        // Static center reticle
        g.setColour (HaloPalette::boneWhite.withAlpha (0.06f));
        g.drawHorizontalLine (static_cast<int> (centre.y), b.getX() + 18.0f, b.getRight() - 18.0f);
        g.drawVerticalLine   (static_cast<int> (centre.x), b.getY() + 18.0f, b.getBottom() - 18.0f);

        float mx = *apvts.getRawParameterValue ("MORPH_X");
        float my = *apvts.getRawParameterValue ("MORPH_Y");
        float px = pad.getX() + mx * pad.getWidth();
        float py = pad.getBottom() - my * pad.getHeight();

        // Fine crosshair telemetry tracking orb
        g.setColour (HaloPalette::amberGold.withAlpha (0.14f));
        g.drawHorizontalLine (static_cast<int> (py), b.getX() + 10.0f, b.getRight() - 10.0f);
        g.drawVerticalLine   (static_cast<int> (px), b.getY() + 10.0f, b.getBottom() - 10.0f);

        // Corner axis labels
        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        g.setColour (HaloPalette::dimText);
        g.drawText ("BRIGHT",          b.reduced (12.0f), juce::Justification::topLeft);
        g.drawText ("CRYSTAL / CHIME", b.reduced (12.0f), juce::Justification::topRight);
        g.drawText ("SILK / WARM",     b.reduced (12.0f), juce::Justification::bottomLeft);
        g.drawText ("HALO SHIMMER",    b.reduced (12.0f), juce::Justification::bottomRight);

        // Top-left live telemetry readout
        g.setFont (juce::FontOptions (8.5f, juce::Font::plain));
        g.setColour (HaloPalette::mutedText);
        juce::String telemetry = "MORPHER  //  X " + juce::String (mx, 2) + "   Y " + juce::String (my, 2);
        g.drawText (telemetry, b.reduced (12.0f).withTrimmedTop (14.0f), juce::Justification::topLeft);

        // Fading luminescent bone-white / amber motion trails
        if (trailPoints.size() >= 2)
        {
            for (size_t i = 1; i < trailPoints.size(); ++i)
            {
                const auto& p0 = trailPoints[i - 1];
                const auto& p1 = trailPoints[i];
                float alpha = juce::jlimit (0.0f, 1.0f, p1.life);
                juce::Colour trailCol = HaloPalette::amberGold.interpolatedWith (HaloPalette::boneWhite, alpha);
                g.setColour (trailCol.withAlpha (alpha * 0.22f));
                g.drawLine (p0.x, p0.y, p1.x, p1.y, 1.2f + alpha * 6.0f);
                g.setColour (trailCol.withAlpha (alpha * 0.60f));
                g.drawLine (p0.x, p0.y, p1.x, p1.y, 0.8f + alpha * 1.6f);
            }
        }
        for (const auto& tp : trailPoints)
        {
            float r = 1.4f + tp.life * 3.4f;
            g.setColour (HaloPalette::amberSoft.withAlpha (tp.life * 0.30f));
            g.fillEllipse (tp.x - r, tp.y - r, r * 2.0f, r * 2.0f);
        }

        // Audio-reactive ambient radial halos (bone-white + warm amber-gold)
        float breathe = 0.5f + 0.5f * std::sin (animPhase * 0.9f);
        float outerR  = 72.0f + reactiveEnergy * 64.0f + breathe * 7.0f + liveModAmt * 16.0f;
        juce::ColourGradient outerHalo (HaloPalette::amberGold.withAlpha ((0.20f + reactiveEnergy * 0.24f) * (0.45f + 0.55f * liveExprAmt)),
                                        px, py,
                                        HaloPalette::amberGold.withAlpha (0.0f),
                                        px + outerR, py, true);
        g.setGradientFill (outerHalo);
        g.fillEllipse (px - outerR, py - outerR, outerR * 2.0f, outerR * 2.0f);

        float ring1R = 22.0f + reactiveEnergy * 30.0f + breathe * 4.5f;
        float ring2R = 38.0f + reactiveEnergy * 48.0f + (1.0f - breathe) * 5.0f;
        g.setColour (HaloPalette::amberGold.withAlpha (0.18f + reactiveEnergy * 0.26f));
        g.drawEllipse (px - ring2R, py - ring2R, ring2R * 2.0f, ring2R * 2.0f, 1.0f);
        g.setColour (HaloPalette::boneWhite.withAlpha (0.28f + reactiveEnergy * 0.32f));
        g.drawEllipse (px - ring1R, py - ring1R, ring1R * 2.0f, ring1R * 2.0f, 1.2f);

        float coronaR = 20.0f + reactiveEnergy * 12.0f;
        juce::ColourGradient corona (HaloPalette::boneWhite.withAlpha (0.50f), px, py,
                                     HaloPalette::amberGold.withAlpha (0.0f), px + coronaR, py, true);
        g.setGradientFill (corona);
        g.fillEllipse (px - coronaR, py - coronaR, coronaR * 2.0f, coronaR * 2.0f);

        // Luminous Bone-White / Amber Morph Orb
        float orbR = 8.0f + reactiveEnergy * 2.2f;
        juce::ColourGradient sphereGrad (HaloPalette::boneWhite, px - orbR * 0.3f, py - orbR * 0.3f,
                                         HaloPalette::amberGold, px + orbR, py + orbR, true);
        g.setGradientFill (sphereGrad);
        g.fillEllipse (px - orbR, py - orbR, orbR * 2.0f, orbR * 2.0f);

        g.setColour (HaloPalette::boneWhite);
        g.drawEllipse (px - orbR, py - orbR, orbR * 2.0f, orbR * 2.0f, 1.0f);

        // MIDI Learn / CC Binding indicators
        bool learningX = processor.isLearningParam ("MORPH_X");
        bool learningY = processor.isLearningParam ("MORPH_Y");
        int ccX = processor.getMidiCCForParam ("MORPH_X");
        int ccY = processor.getMidiCCForParam ("MORPH_Y");

        if (learningX || learningY)
        {
            g.setColour (HaloPalette::amberGold);
            g.drawEllipse (px - (orbR + 6.0f), py - (orbR + 6.0f), (orbR + 6.0f) * 2.0f, (orbR + 6.0f) * 2.0f, 1.5f);
            juce::String msg = learningX ? "MIDI LEARN: MOVE CC FOR MORPH X..." : "MIDI LEARN: MOVE CC FOR MORPH Y...";
            g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
            g.setColour (HaloPalette::amberGold);
            g.drawText (msg, b.reduced (12.0f), juce::Justification::centredBottom);
        }
        else if (ccX >= 0 || ccY >= 0)
        {
            juce::String tag;
            if (ccX >= 0) tag += "X:CC" + juce::String (ccX);
            if (ccX >= 0 && ccY >= 0) tag += "  ·  ";
            if (ccY >= 0) tag += "Y:CC" + juce::String (ccY);
            g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
            g.setColour (HaloPalette::amberGold.withAlpha (0.85f));
            g.drawText (tag, b.reduced (12.0f), juce::Justification::centredBottom);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
        {
            showAxisContextMenu();
            return;
        }
        isDragging = true;
        updateFromMouse (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return;
        updateFromMouse (e);
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        isDragging = false;
    }

private:
    struct TrailPoint
    {
        float x = 0.0f;
        float y = 0.0f;
        float life = 0.0f;
    };

    void showAxisContextMenu()
    {
        int  ccX = processor.getMidiCCForParam ("MORPH_X");
        int  ccY = processor.getMidiCCForParam ("MORPH_Y");
        bool lrnX = processor.isLearningParam ("MORPH_X");
        bool lrnY = processor.isLearningParam ("MORPH_Y");

        juce::PopupMenu menu;
        menu.addSectionHeader ("MORPH X (TIMBRE)" + (ccX >= 0 ? " - CC " + juce::String (ccX) : juce::String()));
        menu.addItem (1, lrnX ? "Cancel MIDI Learn (Morph X)" : "MIDI Learn Morph X");
        menu.addItem (2, "Clear MIDI CC (Morph X)", ccX >= 0);
        menu.addSeparator();
        menu.addSectionHeader ("MORPH Y (BRIGHTNESS)" + (ccY >= 0 ? " - CC " + juce::String (ccY) : juce::String()));
        menu.addItem (3, lrnY ? "Cancel MIDI Learn (Morph Y)" : "MIDI Learn Morph Y");
        menu.addItem (4, "Clear MIDI CC (Morph Y)", ccY >= 0);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [this, lrnX, lrnY] (int result)
        {
            if (result == 1)
            {
                if (lrnX) processor.cancelMidiLearn();
                else      processor.startMidiLearn ("MORPH_X");
            }
            else if (result == 2)
            {
                processor.clearMidiCC ("MORPH_X");
            }
            else if (result == 3)
            {
                if (lrnY) processor.cancelMidiLearn();
                else      processor.startMidiLearn ("MORPH_Y");
            }
            else if (result == 4)
            {
                processor.clearMidiCC ("MORPH_Y");
            }
            repaint();
        });
    }

    void updateFromMouse (const juce::MouseEvent& e)
    {
        auto pad = getLocalBounds().toFloat().reduced (28.0f);
        float nx = juce::jlimit (0.0f, 1.0f, (e.position.x - pad.getX()) / pad.getWidth());
        float ny = juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - pad.getY()) / pad.getHeight());

        if (auto* px = apvts.getParameter ("MORPH_X"))
            px->setValueNotifyingHost (nx);
        if (auto* py = apvts.getParameter ("MORPH_Y"))
            py->setValueNotifyingHost (ny);

        repaint();
    }

    HaloEngineAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;

    std::deque<TrailPoint> trailPoints;
    float animPhase = 0.0f;
    float reactiveEnergy = 0.0f;
    float liveModAmt = 0.0f;
    float liveExprAmt = 1.0f;
    float lastOrbX = -1.0f;
    float lastOrbY = -1.0f;
    bool  isDragging = false;
};

// FLEX-Style Sound Pack Artwork & Clickable Preset Browser Card
class FlexPackBrowserComponent : public juce::Component,
                                 private juce::ListBoxModel
{
public:
    std::function<void (int)> onPresetSelected;

    FlexPackBrowserComponent()
    {
        artworks[0] = juce::ImageCache::getFromMemory (BinaryData::art_crystal_halo_png,     BinaryData::art_crystal_halo_pngSize);
        artworks[1] = juce::ImageCache::getFromMemory (BinaryData::art_cathedral_choir_png,  BinaryData::art_cathedral_choir_pngSize);
        artworks[2] = juce::ImageCache::getFromMemory (BinaryData::art_supersaw_horizon_png, BinaryData::art_supersaw_horizon_pngSize);
        artworks[3] = juce::ImageCache::getFromMemory (BinaryData::art_bowed_cello_png,      BinaryData::art_bowed_cello_pngSize);
        artworks[4] = juce::ImageCache::getFromMemory (BinaryData::art_celestial_harp_png,   BinaryData::art_celestial_harp_pngSize);
        artworks[5] = juce::ImageCache::getFromMemory (BinaryData::art_velvet_sanctuary_png, BinaryData::art_velvet_sanctuary_pngSize);

        presetListBox.setModel (this);
        presetListBox.setRowHeight (25);
        presetListBox.setColour (juce::ListBox::backgroundColourId, HaloPalette::charcoal);
        presetListBox.setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        presetListBox.setOutlineThickness (0);
        addAndMakeVisible (presetListBox);
    }

    void refreshPresets (const std::vector<HaloPreset>& newPresets, int selectedIdx)
    {
        presets = newPresets;
        selectedIndex = presets.empty() ? -1 : juce::jlimit (0, static_cast<int> (presets.size()) - 1, selectedIdx);
        presetListBox.updateContent();
        if (selectedIndex >= 0)
            presetListBox.selectRow (selectedIndex, true, false);
        repaint();
    }

    void setSelectedPresetIndex (int idx)
    {
        if (presets.empty())
            return;
        selectedIndex = juce::jlimit (0, static_cast<int> (presets.size()) - 1, idx);
        presetListBox.selectRow (selectedIndex, true, false);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (HaloPalette::charcoal);
        g.fillRoundedRectangle (b, 3.0f);
        g.setColour (HaloPalette::hairline);
        g.drawRoundedRectangle (b.reduced (0.5f), 3.0f, 1.0f);

        // Top FLEX-style preset-reactive cover artwork header
        auto artRect = b.withHeight (142.0f).reduced (1.0f);
        const int artIdx = (selectedIndex >= 0) ? (selectedIndex % 6) : 0;
        const auto& artImg = artworks[static_cast<size_t> (artIdx)];

        if (artImg.isValid())
        {
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (artRect.toNearestInt());
            g.drawImage (artImg, artRect, juce::RectanglePlacement::fillDestination);
        }

        // Dark editorial gradient scrim over artwork bottom
        juce::ColourGradient scrim (juce::Colour (0x180E0E10), artRect.getX(), artRect.getY(),
                                    HaloPalette::charcoal,     artRect.getX(), artRect.getBottom(), false);
        g.setGradientFill (scrim);
        g.fillRect (artRect);

        // Pack & active patch typography
        g.setFont (juce::FontOptions (8.0f, juce::Font::bold));
        g.setColour (HaloPalette::amberGold);
        g.drawText ("HALO  //  SCORING COLLECTION", 12, 92, getWidth() - 24, 12, juce::Justification::left);

        juce::String activeName = (selectedIndex >= 0 && selectedIndex < static_cast<int> (presets.size()))
                                    ? presets[static_cast<size_t> (selectedIndex)].name
                                    : "INIT // RAW SAW";
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.setColour (HaloPalette::boneWhite);
        g.drawText (activeName, 12, 106, getWidth() - 24, 18, juce::Justification::left);

        g.setFont (juce::FontOptions (8.0f, juce::Font::plain));
        g.setColour (HaloPalette::mutedText);
        g.drawText ("DUAL WAVETABLE  ·  FDN SHIMMER CLOUD", 12, 124, getWidth() - 24, 12, juce::Justification::left);

        // Hairline & Browser Header
        g.setColour (HaloPalette::hairline);
        g.drawHorizontalLine (143, 1.0f, static_cast<float> (getWidth() - 1));

        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        g.setColour (HaloPalette::mutedText);
        g.drawText ("PRESETS", 12, 149, 120, 14, juce::Justification::left);
        g.setColour (HaloPalette::dimText);
        g.drawText (juce::String (presets.size()) + " PATCHES", getWidth() - 102, 149, 90, 14, juce::Justification::right);

        g.setColour (HaloPalette::hairline.withAlpha (0.7f));
        g.drawHorizontalLine (167, 1.0f, static_cast<float> (getWidth() - 1));
    }

    void resized() override
    {
        presetListBox.setBounds (2, 169, getWidth() - 4, getHeight() - 172);
    }

private:
    int getNumRows() override { return static_cast<int> (presets.size()); }

    void paintListBoxItem (int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override
    {
        if (rowNumber < 0 || rowNumber >= static_cast<int> (presets.size()))
            return;

        auto r = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
        if (rowIsSelected)
        {
            g.setColour (juce::Colour (0xff211F1B));
            g.fillRect (r);
            g.setColour (HaloPalette::amberGold);
            g.fillRect (0.0f, 2.0f, 2.5f, static_cast<float> (height - 4));
        }

        const auto& preset = presets[static_cast<size_t> (rowNumber)];
        g.setFont (juce::FontOptions (10.0f, rowIsSelected ? juce::Font::bold : juce::Font::plain));
        g.setColour (rowIsSelected ? HaloPalette::boneWhite : HaloPalette::mutedText);
        g.drawText (preset.name, 12, 0, width - 64, height, juce::Justification::centredLeft, true);

        g.setFont (juce::FontOptions (7.5f, juce::Font::bold));
        g.setColour (rowIsSelected ? HaloPalette::amberGold : HaloPalette::dimText);
        g.drawText (preset.bank, width - 56, 0, 46, height, juce::Justification::centredRight);
    }

    void listBoxItemClicked (int row, const juce::MouseEvent&) override
    {
        if (row >= 0 && row < static_cast<int> (presets.size()))
        {
            selectedIndex = row;
            if (onPresetSelected)
                onPresetSelected (row);
            repaint();
        }
    }

    std::array<juce::Image, 6> artworks;
    std::vector<HaloPreset> presets;
    int selectedIndex = 0;
    juce::ListBox presetListBox;
};

class PluginEditor : public juce::AudioProcessorEditor,
                     private juce::Timer
{
public:
    PluginEditor (HaloEngineAudioProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setActiveTab (int tabIndex);
    void refreshPresetList (int selectIndex);
    void loadPresetIndex (int newIndex);
    void triggerSavePresetDialog();
    void triggerAddSetlistSlotDialog();
    void showMidiLearnMenuForParam (juce::Component* target, const juce::String& paramID, const juce::String& displayName);

    HaloEngineAudioProcessor& audioProcessor;
    BoutiqueLookAndFeel customLookAndFeel;
    HaloSetlistManager setlistManager;

    juce::Image bgImage;
    juce::Image grainImage;

    int currentTab = 0;
    int currentPresetIdx = 0;

    // Header Navigation & Preset Bar
    juce::TextButton stageTabButton { "STAGE" };
    juce::TextButton synthTabButton { "ENGINE" };
    juce::TextButton prevPresetButton { "<" };
    juce::TextButton nextPresetButton { ">" };
    juce::ComboBox   presetSelector;
    juce::TextButton initPresetButton { "INIT" };
    juce::TextButton savePresetButton { "SAVE" };
    MidiLearnableSlider masterVolSlider;
    juce::Label         masterVolLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterVolAtt;

    // Global Performance Root Key + Octave + Drone / Swell
    std::array<juce::TextButton, 12> globalKeyButtons;
    std::array<juce::TextButton, 3>  octaveButtons;
    juce::TextButton dronePowerButton  { "DRONE" };
    juce::TextButton prayerMacroButton { "SWELL" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dronePowerAtt, prayerMacroAtt;

    // TAB 0: 3-Zone STAGE VIEW (Hero Morph Field + FLEX Pack Browser + 8-Macro Row + Setlist)
    MorphPadComponent        morphPad;
    FlexPackBrowserComponent packBrowser;

    juce::TextButton prevSongButton   { "< PREV" };
    juce::TextButton nextSongButton   { "NEXT >" };
    juce::TextButton addSongButton    { "+ PIN" };
    juce::TextButton removeSongButton { "DEL" };

    MidiLearnableSlider droneLevelSlider, timbreMacroSlider, shimmerSlider, spaceMixSlider;
    MidiLearnableSlider spaceWarpSlider,  spaceModSlider,    spaceDampSlider, airMacroSlider;
    juce::Label         droneLevelLabel,  timbreMacroLabel,  shimmerLabel,  spaceMixLabel;
    juce::Label         spaceWarpLabel,   spaceModLabel,     spaceDampLabel, airMacroLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> droneLevelAtt, timbreMacroAtt, shimmerAtt, spaceMixAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> spaceWarpAtt,  spaceModAtt,    spaceDampAtt, airMacroAtt;

    // TAB 1: SYNTH ENGINE
    WavetablePreviewComponent oscAPreview;
    WavetablePreviewComponent oscBPreview;

    juce::ComboBox oscATableBox, oscAWarpModeBox;
    juce::Slider   oscAPosSlider, oscAWarpSlider, oscALevelSlider;
    juce::Label    oscAPosLabel, oscAWarpLabel, oscALevelLabel;

    juce::ComboBox oscBTableBox;
    juce::Slider   oscBPosSlider, oscBOctSlider, oscBLevelSlider, airNoiseSlider;
    juce::Label    oscBPosLabel, oscBOctLabel, oscBLevelLabel, airNoiseLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> oscATableAtt, oscAWarpModeAtt, oscBTableAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   oscAPosAtt, oscAWarpAtt, oscALevelAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   oscBPosAtt, oscBOctAtt, oscBLevelAtt, airNoiseAtt;

    juce::ComboBox filterModeBox, lfo1ShapeBox, lfo2ShapeBox;
    juce::Slider   filterResSlider, filterEnvSlider, driveSlider;
    juce::Slider   lfo1RateSlider, lfo1WtSlider, lfo2RateSlider, lfo2CutSlider;
    juce::Label    filterResLabel, filterEnvLabel, driveLabel;
    juce::Label    lfo1RateLabel, lfo1WtLabel, lfo2RateLabel, lfo2CutLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterModeAtt, lfo1ShapeAtt, lfo2ShapeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   filterResAtt, filterEnvAtt, driveAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   lfo1RateAtt, lfo1WtAtt, lfo2RateAtt, lfo2CutAtt;

    std::array<juce::Slider, 6> voiceFaders;
    std::array<juce::Label, 6>  voiceLabels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 6> voiceAtts;

    juce::Slider detuneSlider, widthSlider, glideSlider, attackSlider, releaseSlider;
    juce::Label  detuneLabel, widthLabel, glideLabel, attackLabel, releaseLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> detuneAtt, widthAtt, glideAtt, attackAtt, releaseAtt;

    juce::MidiKeyboardComponent midiKeyboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
