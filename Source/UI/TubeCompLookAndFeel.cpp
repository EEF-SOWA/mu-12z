#include "TubeCompLookAndFeel.h"

#include <algorithm>
#include <cmath>

namespace
{
    using namespace TubeCompTokens;
}

TubeCompLookAndFeel::TubeCompLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, dimText);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, accentBrass.withAlpha (0.28f));

    setColour (juce::Label::textColourId, creamText);
    setColour (juce::Label::outlineWhenEditingColourId, accentBrass);
    setColour (juce::Label::backgroundWhenEditingColourId, controlFillActive);
    setColour (juce::Label::textWhenEditingColourId, creamText);

    setColour (juce::TextButton::buttonColourId, controlFill);
    setColour (juce::TextButton::buttonOnColourId, controlFillActive);
    setColour (juce::TextButton::textColourOffId, creamText);
    setColour (juce::TextButton::textColourOnId, accentBrass);

    setColour (juce::ComboBox::backgroundColourId, controlFill);
    setColour (juce::ComboBox::textColourId, creamText);
    setColour (juce::ComboBox::outlineColourId, controlBorder);
    setColour (juce::ComboBox::arrowColourId, creamText);

    setColour (juce::PopupMenu::backgroundColourId, panelBottom);
    setColour (juce::PopupMenu::textColourId, creamText);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, controlFillActive);
    setColour (juce::PopupMenu::highlightedTextColourId, accentBrass);
}

void TubeCompLookAndFeel::setRingDialStyle (juce::Slider* slider, bool shouldBeRingDial)
{
    if (slider == nullptr)
        return;

    if (! shouldBeRingDial)
    {
        for (auto& slot : ringDials)
            if (slot == slider)
                slot = nullptr;
        return;
    }

    juce::Slider** freeSlot = nullptr;
    for (auto& slot : ringDials)
    {
        if (slot == slider)
            return;
        if (slot == nullptr && freeSlot == nullptr)
            freeSlot = &slot;
    }

    if (freeSlot != nullptr)
        *freeSlot = slider;
}

void TubeCompLookAndFeel::setPrintedSweep (juce::Slider* slider, float startDegrees, float endDegrees)
{
    if (slider == nullptr)
        return;

    const float startRad = juce::degreesToRadians (startDegrees);
    const float endRad = juce::degreesToRadians (endDegrees);

    Sweep* freeSlot = nullptr;
    for (auto& entry : sweeps)
    {
        if (entry.slider == slider)
        {
            entry.start = startRad;
            entry.end = endRad;
            return;
        }
        if (entry.slider == nullptr && freeSlot == nullptr)
            freeSlot = &entry;
    }

    if (freeSlot != nullptr)
    {
        freeSlot->slider = slider;
        freeSlot->start = startRad;
        freeSlot->end = endRad;
    }
}

void TubeCompLookAndFeel::getSweep (const juce::Slider& slider, float rotaryStartAngle,
                                    float rotaryEndAngle, float& startRadians,
                                    float& endRadians) const
{
    for (const auto& entry : sweeps)
    {
        if (entry.slider == &slider)
        {
            startRadians = entry.start;
            endRadians = entry.end;
            return;
        }
    }

    startRadians = rotaryStartAngle;
    endRadians = rotaryEndAngle;
}

void TubeCompLookAndFeel::drawPrintedScale (juce::Graphics& g, juce::Point<float> centre,
                                            float innerRadius, float outerRadius, int numFences,
                                            float startRadians, float endRadians,
                                            bool numbered, float alpha)
{
    if (numFences < 2)
        return;

    for (int i = 0; i < numFences; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (numFences - 1);
        const float fenceAngle = startRadians + t * (endRadians - startRadians);
        const bool major = numbered ? (i % 2 == 0) : (i == 0 || i == numFences - 1 || i == numFences / 2);
        const float tickInner = major ? innerRadius : innerRadius + (outerRadius - innerRadius) * 0.28f;
        g.setColour (dimText.withAlpha ((major ? 0.85f : 0.52f) * alpha));
        g.drawLine (juce::Line<float> (centre.getPointOnCircumference (tickInner, fenceAngle),
                                       centre.getPointOnCircumference (outerRadius, fenceAngle)),
                    major ? 1.3f : 1.0f);
    }

    if (! numbered)
        return;

    // Decorative scale engraving stays compact so numbers sit cleanly inside
    // the dial square without crowding the neighboring control.
    g.setFont (juce::FontOptions (8.0f, juce::Font::bold));
    g.setColour (dimText.withAlpha (0.88f * alpha));
    const float labelRadius = outerRadius + 7.5f;
    for (int i = 0; i < numFences; i += 2)
    {
        const float t = static_cast<float> (i) / static_cast<float> (numFences - 1);
        const float fenceAngle = startRadians + t * (endRadians - startRadians);
        const auto labelCentre = centre.getPointOnCircumference (labelRadius, fenceAngle);
        g.drawText (juce::String (i / 2),
                    juce::roundToInt (labelCentre.x) - 7,
                    juce::roundToInt (labelCentre.y) - 5, 14, 10,
                    juce::Justification::centred);
    }
}

void TubeCompLookAndFeel::drawTurnedKnob (juce::Graphics& g, juce::Point<float> centre,
                                          float radius, float pointerAngle,
                                          float lightAngle, float rimRatio,
                                          bool tallBody, bool highlighted,
                                          bool active, bool enabled)
{
    const float alpha = enabled ? 1.0f : 0.42f;
    const auto light = centre.getPointOnCircumference (radius, lightAngle);
    const auto shadowDir = centre.getPointOnCircumference (radius, lightAngle + juce::MathConstants<float>::pi);
    const auto shadowOffset = (shadowDir - centre) * 0.14f;

    const float rimRadius = radius * rimRatio;
    const float domeRadius = rimRadius * 0.76f;

    // Contact shadow + soft penumbra falling strictly down-right (opposite 45-deg top-left light).
    g.setColour (juce::Colours::black.withAlpha (0.46f * alpha));
    g.fillEllipse (centre.x - radius * 0.98f + shadowOffset.x,
                   centre.y - radius * 0.98f + shadowOffset.y,
                   radius * 1.96f, radius * 1.96f);
    g.setColour (juce::Colours::black.withAlpha (0.18f * alpha));
    g.fillEllipse (centre.x - radius * 1.10f + shadowOffset.x * 1.35f,
                   centre.y - radius * 1.10f + shadowOffset.y * 1.35f,
                   radius * 2.20f, radius * 2.20f);

    // Tapered bakelite skirt.
    {
        juce::ColourGradient rimGrad (juce::Colour (0xff56524a).withAlpha (alpha),
                                      centre.x - radius * 0.60f, centre.y - radius * 0.65f,
                                      juce::Colour (0xff060605).withAlpha (alpha),
                                      centre.x + radius * 0.62f, centre.y + radius * 0.62f, false);
        g.setGradientFill (rimGrad);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        auto arc = [&] (float fromDeg, float toDeg, juce::Colour colour, float thickness)
        {
            juce::Path p;
            constexpr int steps = 16;
            for (int i = 0; i <= steps; ++i)
            {
                const float a = juce::degreesToRadians (juce::jmap (static_cast<float> (i), 0.0f,
                                                                    static_cast<float> (steps),
                                                                    fromDeg, toDeg));
                const auto pt = centre.getPointOnCircumference (radius * 0.985f, a);
                if (i == 0)
                    p.startNewSubPath (pt);
                else
                    p.lineTo (pt);
            }
            g.setColour (colour);
            g.strokePath (p, juce::PathStrokeType (thickness));
        };

        // Top-left lit arc (-105..+15 deg) and bottom-right shaded arc (+85..+185 deg).
        arc (-105.0f, 15.0f, juce::Colours::white.withAlpha (0.34f * alpha), 1.5f);
        arc (85.0f, 185.0f, juce::Colours::black.withAlpha (0.72f * alpha), 2.4f);

        // Knurled grip ridges, scaled to radius so utility knobs never alias.
        const int ridges = juce::jlimit (40, 180, juce::roundToInt (radius * 2.4f));
        for (int i = 0; i < ridges; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * static_cast<float> (i)
                            / static_cast<float> (ridges);
            const auto inner = centre.getPointOnCircumference (radius * 0.935f, a);
            const auto outer = centre.getPointOnCircumference (radius * 0.996f, a);
            const bool lit = std::cos (a - lightAngle) > 0.0f;
            g.setColour (lit ? juce::Colours::white.withAlpha (0.16f * alpha)
                             : juce::Colours::black.withAlpha (0.45f * alpha));
            g.drawLine ({ inner, outer }, 0.85f);
        }

        // Inner step down to the top face.
        g.setColour (juce::Colours::black.withAlpha (0.74f * alpha));
        g.fillEllipse (centre.x - rimRadius, centre.y - rimRadius,
                       rimRadius * 2.0f, rimRadius * 2.0f);
    }

    // Polished domed bakelite top face.
    {
        juce::ColourGradient faceGrad (juce::Colour (0xff3e3b35).withAlpha (alpha),
                                       centre.x - domeRadius * 0.55f, centre.y - domeRadius * 0.65f,
                                       juce::Colour (0xff060605).withAlpha (alpha),
                                       centre.x + domeRadius * 0.58f, centre.y + domeRadius * 0.62f, true);
        g.setGradientFill (faceGrad);
        g.fillEllipse (centre.x - domeRadius, centre.y - domeRadius,
                       domeRadius * 2.0f, domeRadius * 2.0f);

        const auto glossCentre = centre + (light - centre) * 0.42f;
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.14f * alpha),
                                    glossCentre.x, glossCentre.y,
                                    juce::Colours::transparentWhite, centre.x, centre.y, true);
        g.setGradientFill (gloss);
        g.fillEllipse (centre.x - domeRadius, centre.y - domeRadius,
                       domeRadius * 2.0f, domeRadius * 2.0f);
    }

    // Subtle concentric lathe marks.
    g.setColour (juce::Colours::white.withAlpha (0.05f * alpha));
    for (float ring = 0.36f; ring < 0.90f; ring += 0.16f)
    {
        const float r = domeRadius * ring;
        g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 0.7f);
    }

    // Hard top-left specular streak on bakelite dome.
    {
        juce::Path spec;
        constexpr int steps = 12;
        for (int i = 0; i <= steps; ++i)
        {
            const float a = lightAngle + juce::jmap (static_cast<float> (i), 0.0f,
                                                     static_cast<float> (steps), -0.58f, 0.36f);
            const auto pt = centre.getPointOnCircumference (domeRadius * 0.80f, a);
            if (i == 0)
                spec.startNewSubPath (pt);
            else
                spec.lineTo (pt);
        }
        g.setColour (juce::Colours::white.withAlpha (0.48f * alpha));
        g.strokePath (spec, juce::PathStrokeType (1.5f));
        g.setColour (juce::Colours::white.withAlpha (0.07f * alpha));
        g.strokePath (spec, juce::PathStrokeType (4.5f));
    }

    // Outer silhouette + hover/active brass accent ring.
    g.setColour (juce::Colours::black.withAlpha (0.85f * alpha));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.1f);

    if (enabled && (highlighted || active))
    {
        g.setColour (accentBrass.withAlpha (active ? 0.85f : 0.48f));
        g.drawEllipse (centre.x - radius - 1.5f, centre.y - radius - 1.5f,
                       (radius + 1.5f) * 2.0f, (radius + 1.5f) * 2.0f, active ? 1.8f : 1.2f);
    }

    // Engraved pointer line: warm brass on hero/active/hover, ivory at rest.
    const auto tip = centre.getPointOnCircumference (domeRadius * 0.92f, pointerAngle);
    const auto grooveStart = centre.getPointOnCircumference (domeRadius * 0.22f, pointerAngle);
    g.setColour (juce::Colours::black.withAlpha (0.65f * alpha));
    g.drawLine (juce::Line<float> (grooveStart, tip), tallBody ? 4.0f : 3.2f);
    const auto pointerColour = (! enabled) ? mutedText
                             : (active || highlighted || tallBody) ? accentBrass : creamText;
    g.setColour (pointerColour.withAlpha (alpha));
    g.drawLine (juce::Line<float> (grooveStart, tip), tallBody ? 2.6f : 2.0f);

    // Centre hub cap lit from the same upper-left angle.
    const float hubRadius = domeRadius * 0.23f;
    const auto hubLight = centre + (light - centre) * 0.10f;
    juce::ColourGradient hubGrad (juce::Colour (0xff3c3934).withAlpha (alpha),
                                  hubLight.x, hubLight.y,
                                  juce::Colour (0xff0a0a09).withAlpha (alpha),
                                  centre.x - (hubLight.x - centre.x),
                                  centre.y - (hubLight.y - centre.y), true);
    g.setGradientFill (hubGrad);
    g.fillEllipse (centre.x - hubRadius, centre.y - hubRadius, hubRadius * 2.0f, hubRadius * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.72f * alpha));
    g.drawEllipse (centre.x - hubRadius, centre.y - hubRadius, hubRadius * 2.0f,
                   hubRadius * 2.0f, 0.9f);

    // Deeper stepped collar on hero ring dials only.
    if (tallBody)
    {
        const float wallRadius = rimRadius * 0.90f;
        g.setColour (juce::Colours::black.withAlpha (0.55f * alpha));
        g.drawEllipse (centre.x - wallRadius, centre.y - wallRadius,
                       wallRadius * 2.0f, wallRadius * 2.0f, 1.5f);
        g.setColour (accentBrass.withAlpha (0.22f * alpha));
        g.drawEllipse (centre.x - domeRadius * 0.98f, centre.y - domeRadius * 0.98f,
                       domeRadius * 1.96f, domeRadius * 1.96f, 0.9f);
    }
}

void TubeCompLookAndFeel::drawRingDial (juce::Graphics& g, juce::Rectangle<float> bounds,
                                        juce::Point<float> centre, float outerRadius, float angle,
                                        float rotaryStartAngle, float rotaryEndAngle,
                                        juce::Slider& slider)
{
    const bool enabled = slider.isEnabled();
    const bool highlighted = slider.isMouseOver();
    const bool active = slider.isMouseButtonDown();
    const float alpha = enabled ? 1.0f : 0.40f;

    // Large bakelite body (0.68 of outerRadius) with tight engraved 0..5 fence
    // ring so the dial feels authoritative and leaves no empty moat around it.
    const float knobRadius = outerRadius * 0.67f;
    const float tickInner = knobRadius * 1.12f;
    const float tickOuter = outerRadius * 0.85f;

    // Subtle engraved brass-tinted base ring behind the hero dial.
    g.setColour (controlBorder.withAlpha (0.40f * alpha));
    g.drawEllipse (centre.x - tickInner * 0.97f, centre.y - tickInner * 0.97f,
                   tickInner * 1.94f, tickInner * 1.94f, 1.0f);

    // Active progress arc when hovered or dragged (<= 10% accent budget).
    if (enabled && (active || highlighted))
    {
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, tickInner * 0.97f, tickInner * 0.97f,
                           0.0f, rotaryStartAngle, angle, true);
        g.setColour (accentBrass.withAlpha (active ? 0.90f : 0.45f));
        g.strokePath (arc, juce::PathStrokeType (active ? 2.2f : 1.5f));
    }

    drawPrintedScale (g, centre, tickInner, tickOuter, 11,
                      rotaryStartAngle, rotaryEndAngle, true, alpha);

    drawTurnedKnob (g, centre, knobRadius, angle, lightAngleRadians, 0.90f, true,
                    highlighted, active, enabled);

    if (slider.hasKeyboardFocus (true))
    {
        g.setColour (accentBrass.withAlpha (0.85f));
        g.drawRoundedRectangle (bounds.reduced (1.0f), radiusSmall, 1.5f);
    }
}

void TubeCompLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                          static_cast<float> (width), static_cast<float> (height)).reduced (2.0f);
    const auto centre = bounds.getCentre();
    const float outerRadius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    if (outerRadius < 8.0f)
        return;

    float sweepStart = 0.0f, sweepEnd = 0.0f;
    getSweep (slider, rotaryStartAngle, rotaryEndAngle, sweepStart, sweepEnd);
    const float angle = sweepStart + sliderPosProportional * (sweepEnd - sweepStart);

    const bool isRingDial = std::find (ringDials.begin(), ringDials.end(), &slider) != ringDials.end();
    if (isRingDial)
    {
        drawRingDial (g, bounds, centre, outerRadius, angle, sweepStart, sweepEnd, slider);
        return;
    }

    const bool enabled = slider.isEnabled();
    const bool highlighted = slider.isMouseOver();
    const bool active = slider.isMouseButtonDown();
    const float alpha = enabled ? 1.0f : 0.40f;

    // Tighter ratio (0.74 vs old 0.67) eliminates empty moats between labels
    // and knob bodies while keeping the printed ticks crisp and readable.
    const float bodyRadius = outerRadius * 0.74f;
    const int fences = outerRadius < 40.0f ? 7 : 11;
    drawPrintedScale (g, centre, outerRadius * 0.85f, outerRadius * 0.98f, fences,
                      sweepStart, sweepEnd, false, alpha);

    if (enabled && (active || highlighted))
    {
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, outerRadius * 0.82f, outerRadius * 0.82f,
                           0.0f, sweepStart, angle, true);
        g.setColour (accentBrass.withAlpha (active ? 0.85f : 0.42f));
        g.strokePath (arc, juce::PathStrokeType (active ? 2.0f : 1.3f));
    }

    drawTurnedKnob (g, centre, bodyRadius, angle, lightAngleRadians, 0.88f, false,
                    highlighted, active, enabled);

    if (slider.hasKeyboardFocus (true))
    {
        g.setColour (accentBrass.withAlpha (0.85f));
        g.drawRoundedRectangle (bounds.reduced (1.0f), radiusSmall, 1.5f);
    }
}

juce::Slider::SliderLayout TubeCompLookAndFeel::getSliderLayout (juce::Slider& slider)
{
    auto localBounds = slider.getLocalBounds();
    juce::Slider::SliderLayout layout;

    const auto textBoxPos = slider.getTextBoxPosition();
    if (textBoxPos == juce::Slider::TextBoxBelow)
    {
        const int textBoxHeight = juce::jmax (16, slider.getTextBoxHeight());
        layout.textBoxBounds = localBounds.removeFromBottom (textBoxHeight);
        localBounds.removeFromBottom (labelGap);
        layout.sliderBounds = localBounds;
        return layout;
    }

    return juce::LookAndFeel_V4::getSliderLayout (slider);
}

juce::Label* TubeCompLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* label = juce::LookAndFeel_V4::createSliderTextBox (slider);
    label->setJustificationType (juce::Justification::centred);
    label->setFont (juce::FontOptions (fontCaption, juce::Font::bold));
    label->setMinimumHorizontalScale (0.78f);
    label->setBorderSize (juce::BorderSize<int> (0, 2, 0, 2));
    label->setColour (juce::Label::textColourId, dimText);
    label->setColour (juce::Label::backgroundColourId, juce::Colour (0x50090807));
    label->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    return label;
}

void TubeCompLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                const juce::Colour&,
                                                bool shouldDrawButtonAsHighlighted,
                                                bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool enabled = button.isEnabled();
    const bool toggled = button.getToggleState();
    const float alpha = enabled ? 1.0f : 0.42f;

    // Subtle down-right cast shadow matching panel light source.
    if (enabled && ! shouldDrawButtonAsDown)
    {
        g.setColour (juce::Colours::black.withAlpha (0.48f));
        g.fillRoundedRectangle (bounds.translated (1.0f, 1.5f), radiusSmall);
    }

    const auto fillTop = toggled
        ? controlFillActive.brighter (0.08f)
        : (shouldDrawButtonAsDown ? controlFill.darker (0.15f)
                                  : (shouldDrawButtonAsHighlighted ? controlFillHover : controlFill));
    const auto fillBottom = fillTop.darker (0.28f);

    juce::ColourGradient grad (fillTop.withAlpha (alpha), bounds.getX(), bounds.getY(),
                               fillBottom.withAlpha (alpha), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (bounds, radiusSmall);

    // Top-left bevel highlight.
    if (! shouldDrawButtonAsDown)
    {
        g.setColour (juce::Colours::white.withAlpha (0.12f * alpha));
        g.drawLine (bounds.getX() + radiusSmall, bounds.getY() + 1.0f,
                    bounds.getRight() - radiusSmall, bounds.getY() + 1.0f, 1.0f);
    }

    // Warm bronze border; brass when active/toggled/focused.
    const auto borderColour = (! enabled) ? controlBorder.withAlpha (0.35f)
                            : (button.hasKeyboardFocus (true) || toggled) ? accentBrass
                            : (shouldDrawButtonAsHighlighted ? controlBorderHover : controlBorder);
    g.setColour (borderColour);
    g.drawRoundedRectangle (bounds, radiusSmall,
                            (button.hasKeyboardFocus (true) || toggled) ? 1.5f : 1.0f);
}

void TubeCompLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                          bool shouldDrawButtonAsHighlighted,
                                          bool shouldDrawButtonAsDown)
{
    const bool enabled = button.isEnabled();
    const bool toggled = button.getToggleState();
    const auto colour = (! enabled) ? mutedText.withAlpha (0.60f)
                      : (toggled || shouldDrawButtonAsDown) ? accentBrass
                      : (shouldDrawButtonAsHighlighted ? creamText : dimText.brighter (0.14f));
    g.setColour (colour);
    g.setFont (juce::FontOptions (fontLabel, juce::Font::bold));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (4, 0),
                      juce::Justification::centred, 1);
}

void TubeCompLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                            bool shouldDrawButtonAsHighlighted,
                                            bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    // Param semantics: toggleState == true means BYPASSED, false means ACTIVE.
    const bool bypassed = button.getToggleState();
    const bool focused = button.hasKeyboardFocus (true);

    // Recessed switch mounting plate so the bypass control reads as an
    // unmistakable hardware toggle block with full >= 40px click target.
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (bounds.translated (1.0f, 1.5f), radiusSmall);

    const auto plateFill = bypassed
        ? juce::Colour (0xff2b1714)
        : (shouldDrawButtonAsHighlighted ? controlFillHover : controlFill);
    g.setColour (plateFill);
    g.fillRoundedRectangle (bounds, radiusSmall);

    const auto borderColour = focused ? accentBrass
                            : bypassed ? semanticAlert.withAlpha (0.90f)
                            : (shouldDrawButtonAsHighlighted ? controlBorderHover : controlBorder);
    g.setColour (borderColour);
    g.drawRoundedRectangle (bounds, radiusSmall, (bypassed || focused) ? 1.5f : 1.0f);

    // Chrome collar + bat-handle toggle on the left.
    const float collar = juce::jmin (bounds.getHeight() - 10.0f, 22.0f);
    const auto collarCentre = juce::Point<float> (bounds.getX() + 10.0f + collar * 0.5f,
                                                  bounds.getCentreY());

    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (collarCentre.x - collar * 0.5f + 1.0f, collarCentre.y - collar * 0.5f + 1.5f,
                   collar, collar);
    {
        juce::ColourGradient collarGrad (juce::Colour (0xffdfd5c0),
                                         collarCentre.x - collar * 0.45f,
                                         collarCentre.y - collar * 0.45f,
                                         juce::Colour (0xff524b41),
                                         collarCentre.x + collar * 0.45f,
                                         collarCentre.y + collar * 0.45f, true);
        g.setGradientFill (collarGrad);
        g.fillEllipse (collarCentre.x - collar * 0.5f, collarCentre.y - collar * 0.5f, collar, collar);
    }

    const float tip = collar * 0.24f * (bypassed ? 1.0f : -1.0f);
    const float pressShift = shouldDrawButtonAsDown ? 0.5f : 0.0f;
    g.setColour (juce::Colours::black.withAlpha (0.72f));
    g.drawLine (juce::Line<float> (juce::Point<float> (collarCentre.x, collarCentre.y + tip * 0.35f),
                                   juce::Point<float> (collarCentre.x, collarCentre.y - collar * 0.42f + tip + pressShift)),
                3.6f);
    g.setColour (bypassed ? switchCream.darker (0.28f) : switchCream);
    g.drawLine (juce::Line<float> (juce::Point<float> (collarCentre.x, collarCentre.y + tip * 0.35f),
                                   juce::Point<float> (collarCentre.x, collarCentre.y - collar * 0.42f + tip + pressShift)),
                2.2f);

    // Status jewel LED on the right (warm brass = active, red = bypassed).
    const float ledRadius = 4.5f;
    const auto ledCentre = juce::Point<float> (bounds.getRight() - 14.0f, bounds.getCentreY());
    const auto ledColour = bypassed ? semanticAlert : accentBrass;
    g.setColour (ledColour.withAlpha (0.28f));
    g.fillEllipse (ledCentre.x - ledRadius * 1.9f, ledCentre.y - ledRadius * 1.9f,
                   ledRadius * 3.8f, ledRadius * 3.8f);
    g.setColour (ledColour);
    g.fillEllipse (ledCentre.x - ledRadius, ledCentre.y - ledRadius,
                   ledRadius * 2.0f, ledRadius * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.65f));
    g.fillEllipse (ledCentre.x - ledRadius * 0.45f, ledCentre.y - ledRadius * 0.55f,
                   ledRadius * 0.65f, ledRadius * 0.55f);

    // Label in the center.
    auto textArea = bounds.withTrimmedLeft (collar + 18.0f).withTrimmedRight (24.0f);
    g.setColour (creamText);
    g.setFont (juce::FontOptions (fontLabel, juce::Font::bold));
    g.drawFittedText (bypassed ? "BYPASSED" : button.getButtonText(),
                      textArea.toNearestInt(), juce::Justification::centredLeft, 1);
}

void TubeCompLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                        int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float> (0.0f, 0.0f,
                                          static_cast<float> (width),
                                          static_cast<float> (height)).reduced (0.5f);
    const bool hovered = box.isMouseOver();
    const bool focused = box.hasKeyboardFocus (true);

    g.setColour (juce::Colours::black.withAlpha (0.50f));
    g.fillRoundedRectangle (bounds.translated (1.0f, 1.5f), radiusSmall);

    const auto fill = isButtonDown ? controlFillActive
                    : (hovered ? controlFillHover : knobBodyDark.interpolatedWith (controlFill, 0.55f));
    juce::ColourGradient grad (fill.brighter (0.06f), bounds.getX(), bounds.getY(),
                               fill.darker (0.22f), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (bounds, radiusSmall);

    g.setColour (focused ? accentBrass : (hovered ? controlBorderHover : controlBorder));
    g.drawRoundedRectangle (bounds, radiusSmall, focused ? 1.5f : 1.1f);

    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawLine (bounds.getX() + radiusSmall, bounds.getY() + 1.0f,
                bounds.getRight() - radiusSmall, bounds.getY() + 1.0f, 1.0f);

    const auto arrowZone = bounds.removeFromRight (juce::jmin (bounds.getHeight(), 22.0f));
    juce::Path arrow;
    const auto c = arrowZone.getCentre();
    arrow.addTriangle (c.x - 4.0f, c.y - 2.0f, c.x + 4.0f, c.y - 2.0f, c.x, c.y + 3.0f);
    g.setColour (hovered || isButtonDown ? accentBrass : dimText);
    g.fillPath (arrow);
}

juce::Font TubeCompLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::FontOptions (fontLabel, juce::Font::bold);
}

void TubeCompLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    const int arrowWidth = juce::jmin (box.getHeight(), 22);
    label.setBounds (8, 1, juce::jmax (1, box.getWidth() - arrowWidth - 10), box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
    label.setMinimumHorizontalScale (0.70f);
}

juce::Font TubeCompLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::FontOptions (fontLabel, juce::Font::bold);
}

juce::Font TubeCompLookAndFeel::getPopupMenuFont()
{
    return juce::FontOptions (fontSection);
}
