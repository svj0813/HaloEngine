#pragma once
#include <JuceHeader.h>
#include <BinaryData.h>
#include "PluginProcessor.h"
#include "DSP/PresetBank.h"
#include "DSP/SetlistManager.h"
#include <array>
#include <deque>

class HaloLookAndFeel : public juce::LookAndFeel_V4
{
public:
    HaloLookAndFeel()
    {
        setColour (juce::Slider::thumbColourId, juce::Colour (0xff5EEAD4));
        setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff5EEAD4));
        setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0x22FFFFFF));
        setColour (juce::TextButton::buttonColourId, juce::Colour (0x70111622));
        setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff5EEAD4));
        setColour (juce::TextButton::textColourOffId, juce::Colour (0xff94A3B8));
        setColour (juce::TextButton::textColourOnId, juce::Colour (0xff07090E));
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0x8010141F));
        setColour (juce::ComboBox::textColourId, juce::Colour (0xffE2E8F0));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0x1EFFFFFF));
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0D111A));
        setColour (juce::PopupMenu::textColourId, juce::Colour (0xffE2E8F0));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff5EEAD4));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xff07090E));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
    {
        auto b = button.getLocalBounds().toFloat().reduced (0.5f);
        auto base = backgroundColour;
        if (shouldDrawButtonAsDown)
            base = base.brighter (0.18f);
        else if (shouldDrawButtonAsHighlighted)
            base = base.brighter (0.10f);

        g.setColour (base);
        g.fillRoundedRectangle (b, 5.0f);

        g.setColour (button.getToggleState()
                         ? juce::Colour (0x44FFFFFF)
                         : juce::Colour (0x14FFFFFF));
        g.drawRoundedRectangle (b, 5.0f, 0.8f);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool,
                       int, int, int, int, juce::ComboBox& box) override
    {
        auto b = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (b, 5.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (b, 5.0f, 0.8f);

        juce::Path arrow;
        float cx = static_cast<float> (width) - 12.0f;
        float cy = static_cast<float> (height) * 0.5f;
        arrow.startNewSubPath (cx - 3.5f, cy - 1.5f);
        arrow.lineTo (cx, cy + 2.2f);
        arrow.lineTo (cx + 3.5f, cy - 1.5f);
        g.setColour (juce::Colour (0xff94A3B8));
        g.strokePath (arrow, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto cx = bounds.getCentreX();
        auto cy = bounds.getCentreY();
        auto toAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        auto lineW = juce::jlimit (1.8f, 2.8f, radius * 0.11f);
        auto arcRadius = radius - lineW * 0.8f;

        auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

        // Minimalist muted track arc
        juce::Path backgroundArc;
        backgroundArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f,
                                     rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0x1CFFFFFF));
        g.strokePath (backgroundArc, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Soft luminescent outer arc halo + crisp active arc
        if (slider.isEnabled() && sliderPosProportional > 0.002f)
        {
            juce::Path valueArc;
            valueArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f,
                                    rotaryStartAngle, toAngle, true);
            g.setColour (accent.withAlpha (0.16f));
            g.strokePath (valueArc, juce::PathStrokeType (lineW * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (accent);
            g.strokePath (valueArc, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Matte obsidian hardware dial cap with hairline rim & radial indicator pip
        auto knobRadius = arcRadius - lineW * 1.9f;
        if (knobRadius > 4.0f)
        {
            juce::ColourGradient grad (juce::Colour (0xff1A202C), cx, cy - knobRadius,
                                       juce::Colour (0xff0B0E14), cx, cy + knobRadius, false);
            g.setGradientFill (grad);
            g.fillEllipse (cx - knobRadius, cy - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

            g.setColour (juce::Colour (0x18FFFFFF));
            g.drawEllipse (cx - knobRadius, cy - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 0.9f);

            float dirAngle = toAngle - juce::MathConstants<float>::halfPi;
            juce::Point<float> innerPt (cx + (knobRadius * 0.36f) * std::cos (dirAngle),
                                        cy + (knobRadius * 0.36f) * std::sin (dirAngle));
            juce::Point<float> outerPt (cx + (knobRadius * 0.78f) * std::cos (dirAngle),
                                        cy + (knobRadius * 0.78f) * std::sin (dirAngle));
            g.setColour (accent.brighter (0.25f));
            g.drawLine (innerPt.x, innerPt.y, outerPt.x, outerPt.y, 1.6f);
        }
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float, float,
                           const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        auto accent = slider.findColour (juce::Slider::thumbColourId);
        if (style == juce::Slider::LinearVertical)
        {
            float trackW = 5.0f;
            float cx = x + width * 0.5f;
            g.setColour (juce::Colour (0xff171E2B));
            g.fillRoundedRectangle (cx - trackW * 0.5f, static_cast<float> (y), trackW, static_cast<float> (height), 2.5f);

            float fillTop = sliderPos;
            float fillH = (y + height) - fillTop;
            if (fillH > 0.0f)
            {
                g.setColour (accent.withAlpha (0.85f));
                g.fillRoundedRectangle (cx - trackW * 0.5f, fillTop, trackW, fillH, 2.5f);
            }

            g.setColour (juce::Colour (0xffE2E8F0));
            g.fillRoundedRectangle (cx - 9.0f, sliderPos - 3.5f, 18.0f, 7.0f, 2.5f);
            g.setColour (accent);
            g.drawRoundedRectangle (cx - 9.0f, sliderPos - 3.5f, 18.0f, 7.0f, 2.5f, 1.1f);
        }
    }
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
        g.setColour (juce::Colour (0xff0B0F17));
        g.fillRoundedRectangle (b, 6.0f);
        g.setColour (juce::Colour (0xff232D3F));
        g.drawRoundedRectangle (b, 6.0f, 1.0f);

        g.setColour (juce::Colour (0xff1A2232));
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
                float py = b.getCentreY() - sample * (b.getHeight() * 0.34f) - layer * 2.5f;
                if (i == 0) ghostPath.startNewSubPath (px, py);
                else ghostPath.lineTo (px, py);
            }
            g.setColour (accent.withAlpha (0.14f / static_cast<float> (layer)));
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

        g.setColour (accent.withAlpha (0.28f));
        g.strokePath (wavePath, juce::PathStrokeType (3.5f));
        g.setColour (accent);
        g.strokePath (wavePath, juce::PathStrokeType (1.6f));
    }

private:
    const WavetableBank& bank;
    juce::Colour accent;
    int tableIdx = 0;
    float wtPos = 0.5f;
    float warpAmt = 0.0f;
    int warpMode = 0;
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
            auto b = getLocalBounds().toFloat().reduced (1.5f);
            g.setColour (juce::Colour (0xffF59E0B).withAlpha (0.85f));
            g.drawRoundedRectangle (b, 6.0f, 1.4f);

            auto badge = juce::Rectangle<float> (b.getRight() - 36.0f, b.getY() + 1.0f, 35.0f, 12.0f);
            g.setColour (juce::Colour (0xffF59E0B));
            g.fillRoundedRectangle (badge, 3.0f);
            g.setColour (juce::Colour (0xff0B0F17));
            g.setFont (juce::FontOptions (8.0f, juce::Font::bold));
            g.drawText ("LRN", badge, juce::Justification::centred);
        }
        else if (boundCC >= 0)
        {
            auto b = getLocalBounds().toFloat();
            auto badge = juce::Rectangle<float> (b.getRight() - 34.0f, b.getY() + 1.0f, 33.0f, 11.0f);
            g.setColour (juce::Colour (0xff1E293B).withAlpha (0.92f));
            g.fillRoundedRectangle (badge, 3.0f);
            g.setColour (juce::Colour (0xff4FD1C5));
            g.drawRoundedRectangle (badge, 3.0f, 0.8f);
            g.setFont (juce::FontOptions (7.5f, juce::Font::bold));
            g.drawText ("CC" + juce::String (boundCC), badge, juce::Justification::centred);
        }
    }

private:
    int  boundCC = -1;
    bool isLearning = false;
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

        auto b = getLocalBounds().toFloat().reduced (28.0f);
        if (b.getWidth() > 10.0f && b.getHeight() > 10.0f)
        {
            float px = b.getX() + mx * b.getWidth();
            float py = b.getBottom() - my * b.getHeight();

            float distMoved = std::hypot (px - lastOrbX, py - lastOrbY);
            if (distMoved > 1.2f || isDragging)
            {
                trailPoints.push_back ({ px, py, 1.0f });
                if (trailPoints.size() > 34)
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

        // Subtle atmospheric glass dish (borderless, no harsh dev box)
        float fieldRadius = juce::jmin (b.getWidth(), b.getHeight()) * 0.48f;
        juce::ColourGradient fieldWash (juce::Colour (0x18304452), centre.x, centre.y,
                                        juce::Colour (0x00080A0F), centre.x + fieldRadius, centre.y + fieldRadius, true);
        g.setGradientFill (fieldWash);
        g.fillEllipse (centre.x - fieldRadius, centre.y - fieldRadius, fieldRadius * 2.0f, fieldRadius * 2.0f);

        // Delicate celestial guide rings & center reticle
        g.setColour (juce::Colour (0x0CFFFFFF));
        g.drawEllipse (centre.x - fieldRadius * 0.92f, centre.y - fieldRadius * 0.92f,
                       fieldRadius * 1.84f, fieldRadius * 1.84f, 0.9f);
        g.drawEllipse (centre.x - fieldRadius * 0.50f, centre.y - fieldRadius * 0.50f,
                       fieldRadius * 1.00f, fieldRadius * 1.00f, 0.8f);

        g.setColour (juce::Colour (0x0EFFFFFF));
        g.drawHorizontalLine (static_cast<int> (centre.y), centre.x - 14.0f, centre.x + 14.0f);
        g.drawVerticalLine   (static_cast<int> (centre.x), centre.y - 14.0f, centre.y + 14.0f);

        // Understated boutique corner whispers
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (juce::Colour (0x64CBD5E1));
        g.drawText ("BRIGHT",          b.reduced (14.0f), juce::Justification::topLeft);
        g.drawText ("CRYSTAL / CHIME", b.reduced (14.0f), juce::Justification::topRight);
        g.drawText ("SILK / WARM",     b.reduced (14.0f), juce::Justification::bottomLeft);
        g.drawText ("HALO SHIMMER",    b.reduced (14.0f), juce::Justification::bottomRight);

        float mx = *apvts.getRawParameterValue ("MORPH_X");
        float my = *apvts.getRawParameterValue ("MORPH_Y");
        float effY = juce::jlimit (0.0f, 1.0f, my + liveModAmt * 0.25f);

        float px = pad.getX() + mx * pad.getWidth();
        float py = pad.getBottom() - my * pad.getHeight();

        // Palette blends from warm silk/teal -> celestial violet/ivory with brightness & shimmer
        juce::Colour orbTeal   (0xff5EEAD4);
        juce::Colour orbViolet (0xffA78BFA);
        juce::Colour orbWarm   (0xffFDE68A);
        juce::Colour primaryCol = orbTeal.interpolatedWith (orbViolet, mx * 0.55f + effY * 0.25f);
        juce::Colour coreCol    = primaryCol.interpolatedWith (orbWarm, 0.35f + reactiveEnergy * 0.35f);

        // Fading luminescent motion trail
        if (trailPoints.size() >= 2)
        {
            for (size_t i = 1; i < trailPoints.size(); ++i)
            {
                const auto& p0 = trailPoints[i - 1];
                const auto& p1 = trailPoints[i];
                float alpha = juce::jlimit (0.0f, 1.0f, p1.life);
                juce::Colour trailCol = orbViolet.interpolatedWith (orbTeal, alpha);
                g.setColour (trailCol.withAlpha (alpha * 0.22f));
                g.drawLine (p0.x, p0.y, p1.x, p1.y, 1.5f + alpha * 7.5f);
                g.setColour (trailCol.brighter (0.4f).withAlpha (alpha * 0.52f));
                g.drawLine (p0.x, p0.y, p1.x, p1.y, 0.8f + alpha * 2.2f);
            }
        }
        for (const auto& tp : trailPoints)
        {
            float r = 1.8f + tp.life * 4.5f;
            g.setColour (coreCol.withAlpha (tp.life * 0.32f));
            g.fillEllipse (tp.x - r, tp.y - r, r * 2.0f, r * 2.0f);
        }

        // Audio-reactive ambient radial halos
        float breathe = 0.5f + 0.5f * std::sin (animPhase * 0.9f);
        float outerR  = 78.0f + reactiveEnergy * 68.0f + breathe * 8.0f + liveModAmt * 18.0f;
        juce::ColourGradient outerHalo (primaryCol.withAlpha ((0.20f + reactiveEnergy * 0.22f) * (0.45f + 0.55f * liveExprAmt)),
                                        px, py,
                                        primaryCol.withAlpha (0.0f),
                                        px + outerR, py, true);
        g.setGradientFill (outerHalo);
        g.fillEllipse (px - outerR, py - outerR, outerR * 2.0f, outerR * 2.0f);

        // Expanding pulse resonance rings
        float ring1R = 24.0f + reactiveEnergy * 34.0f + breathe * 5.0f;
        float ring2R = 40.0f + reactiveEnergy * 54.0f + (1.0f - breathe) * 6.0f;
        g.setColour (primaryCol.withAlpha (0.14f + reactiveEnergy * 0.24f));
        g.drawEllipse (px - ring2R, py - ring2R, ring2R * 2.0f, ring2R * 2.0f, 1.0f);
        g.setColour (coreCol.withAlpha (0.28f + reactiveEnergy * 0.34f));
        g.drawEllipse (px - ring1R, py - ring1R, ring1R * 2.0f, ring1R * 2.0f, 1.25f);

        // Inner luminescent corona
        float coronaR = 24.0f + reactiveEnergy * 14.0f;
        juce::ColourGradient corona (coreCol.withAlpha (0.55f), px, py,
                                     primaryCol.withAlpha (0.0f), px + coronaR, py, true);
        g.setGradientFill (corona);
        g.fillEllipse (px - coronaR, py - coronaR, coronaR * 2.0f, coronaR * 2.0f);

        // Hero Morph Orb
        float orbR = 8.5f + reactiveEnergy * 2.5f;
        juce::ColourGradient sphereGrad (juce::Colour (0xffFFFFFF), px - orbR * 0.32f, py - orbR * 0.32f,
                                         primaryCol.darker (0.15f), px + orbR, py + orbR, true);
        g.setGradientFill (sphereGrad);
        g.fillEllipse (px - orbR, py - orbR, orbR * 2.0f, orbR * 2.0f);

        g.setColour (juce::Colour (0xCCFFFFFF));
        g.drawEllipse (px - orbR, py - orbR, orbR * 2.0f, orbR * 2.0f, 1.0f);

        // MIDI Learn / CC Binding status on Morph Field
        bool learningX = processor.isLearningParam ("MORPH_X");
        bool learningY = processor.isLearningParam ("MORPH_Y");
        int ccX = processor.getMidiCCForParam ("MORPH_X");
        int ccY = processor.getMidiCCForParam ("MORPH_Y");

        if (learningX || learningY)
        {
            g.setColour (juce::Colour (0xffF59E0B).withAlpha (0.85f));
            g.drawEllipse (px - (orbR + 7.0f), py - (orbR + 7.0f), (orbR + 7.0f) * 2.0f, (orbR + 7.0f) * 2.0f, 1.6f);
            juce::String msg = learningX ? "MIDI LEARN: MOVE CC FOR MORPH X..." : "MIDI LEARN: MOVE CC FOR MORPH Y...";
            g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
            g.setColour (juce::Colour (0xffF59E0B));
            g.drawText (msg, b.reduced (14.0f), juce::Justification::centredBottom);
        }
        else if (ccX >= 0 || ccY >= 0)
        {
            juce::String tag;
            if (ccX >= 0) tag += "X:CC" + juce::String (ccX);
            if (ccX >= 0 && ccY >= 0) tag += "  ·  ";
            if (ccY >= 0) tag += "Y:CC" + juce::String (ccY);
            g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
            g.setColour (juce::Colour (0xff5EEAD4).withAlpha (0.80f));
            g.drawText (tag, b.reduced (14.0f), juce::Justification::centredBottom);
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
    HaloLookAndFeel customLookAndFeel;
    HaloSetlistManager setlistManager;

    juce::Image bgImage;
    juce::Image grainImage;

    int currentTab = 0;
    int currentPresetIdx = 0;

    // Header & Always-Visible Global Root Key + Octave Bar
    juce::TextButton stageTabButton { "STAGE" };
    juce::TextButton synthTabButton { "SYNTH ENGINE" };
    juce::TextButton prevPresetButton { "<" };
    juce::TextButton nextPresetButton { ">" };
    juce::ComboBox   presetSelector;
    juce::TextButton initPresetButton { "INIT" };
    juce::TextButton savePresetButton { "SAVE" };
    MidiLearnableSlider masterVolSlider;
    juce::Label  masterVolLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterVolAtt;

    std::array<juce::TextButton, 12> globalKeyButtons;
    std::array<juce::TextButton, 3>  octaveButtons;
    juce::TextButton dronePowerButton  { "DRONE: ON" };
    juce::TextButton prayerMacroButton { "SWELL" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dronePowerAtt, prayerMacroAtt;

    // TAB 0: STAGE VIEW
    MorphPadComponent morphPad;
    juce::TextButton prevSongButton { "< PREV SONG" };
    juce::TextButton nextSongButton { "NEXT SONG >" };
    juce::TextButton addSongButton { "+ PIN SONG" };
    juce::TextButton removeSongButton { "DEL" };

    MidiLearnableSlider droneLevelSlider, shimmerSlider, decaySlider, mixSlider;
    MidiLearnableSlider spaceWarpSlider, spaceModSlider, spaceDampSlider;
    juce::Label  droneLevelLabel, shimmerLabel, decayLabel, mixLabel;
    juce::Label  spaceWarpLabel, spaceModLabel, spaceDampLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> droneLevelAtt, shimmerAtt, decayAtt, mixAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> spaceWarpAtt, spaceModAtt, spaceDampAtt;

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
