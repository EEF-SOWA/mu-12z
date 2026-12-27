#include "TubeCompLookAndFeel.h"

#include <BinaryData.h>
#include <cmath>

namespace
{
    using namespace TubeCompTokens;

    struct PanelTypefaces
    {
        juce::Typeface::Ptr regular = juce::Typeface::createSystemTypefaceFor (
            BinaryData::JostMedium_ttf, BinaryData::JostMedium_ttfSize);
        juce::Typeface::Ptr strong = juce::Typeface::createSystemTypefaceFor (
            BinaryData::JostSemiBold_ttf, BinaryData::JostSemiBold_ttfSize);
    };

    juce::Rectangle<float> circle (juce::Point<float> centre, float radius)
    {
        return juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre);
    }

    /** Gradient across a round part from its lit edge to its shaded edge. */
    juce::ColourGradient lit (juce::Point<float> centre, float radius, juce::Colour light, juce::Colour shade)
    {
        const auto towardsLamp = centre.getPointOnCircumference (radius, lightAngleRadians) - centre;
        return { light, centre + towardsLamp, shade, centre - towardsLamp, false };
    }

    void fillLitCircle (juce::Graphics& g, juce::Point<float> centre, float radius,
                        juce::Colour light, juce::Colour shade)
    {
        g.setGradientFill (lit (centre, radius, light, shade));
        g.fillEllipse (circle (centre, radius));
    }

    /** Bevel: catches the lamp on the upper left, falls dark on the lower right. */
    void strokeBevel (juce::Graphics& g, const juce::Path& outline, juce::Point<float> centre,
                      float radius, float strength, float thickness)
    {
        auto bevel = lit (centre, radius, juce::Colours::white.withAlpha (strength),
                          juce::Colours::black.withAlpha (0.55f));
        bevel.addColour (0.42, juce::Colours::white.withAlpha (strength * 0.12f));
        g.setGradientFill (bevel);
        g.strokePath (outline, juce::PathStrokeType (thickness));
    }

    void strokeBevelCircle (juce::Graphics& g, juce::Point<float> centre, float radius,
                            float strength, float thickness)
    {
        juce::Path outline;
        outline.addEllipse (circle (centre, radius));
        strokeBevel (g, outline, centre, radius, strength, thickness);
    }

    void drawCastShadow (juce::Graphics& g, juce::Point<float> centre, float radius)
    {
        const auto away = centre.getPointOnCircumference (radius * 0.24f,
                                                          lightAngleRadians + juce::MathConstants<float>::pi);
        const float reach = radius * 1.30f;
        juce::ColourGradient shadow (juce::Colours::black.withAlpha (0.62f), away,
                                     juce::Colours::transparentBlack, away.translated (reach, 0.0f), true);
        shadow.addColour (0.70, juce::Colours::black.withAlpha (0.42f));
        g.setGradientFill (shadow);
        g.fillEllipse (circle (away, reach));
    }

    void drawHotRing (juce::Graphics& g, juce::Point<float> centre, float radius, const juce::Slider& slider)
    {
        if (! slider.isEnabled() || ! slider.isMouseOverOrDragging())
            return;
        g.setColour (legend.withAlpha (slider.isMouseButtonDown() ? 0.85f : 0.45f));
        g.drawEllipse (circle (centre, radius + 2.0f), 1.2f);
    }

    /** Fluted bakelite knob. Only the flutes and pointer turn; the shading stays
        with the lamp, which is what makes the body read as solid. */
    void drawBakeliteKnob (juce::Graphics& g, juce::Point<float> centre, float radius, float angle)
    {
        fillLitCircle (g, centre, radius, juce::Colour (0xff4b4c49), juce::Colour (0xff050505));
        strokeBevelCircle (g, centre, radius - 0.6f, 0.50f, 1.2f);

        const int flutes = radius > 44.0f ? 14 : (radius > 26.0f ? 12 : 10);
        const float gripRadius = radius * 0.87f;
        juce::Path grip;
        const int steps = flutes * 14;
        for (int i = 0; i < steps; ++i)
        {
            const float turn = juce::MathConstants<float>::twoPi * static_cast<float> (i) / static_cast<float> (steps);
            const float scallop = std::pow (0.5f - 0.5f * std::cos (turn * static_cast<float> (flutes)), 1.6f);
            const auto point = centre.getPointOnCircumference (gripRadius * (1.0f - 0.085f * scallop), angle + turn);
            if (i == 0)
                grip.startNewSubPath (point);
            else
                grip.lineTo (point);
        }
        grip.closeSubPath();
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillPath (grip, juce::AffineTransform::translation (radius * 0.025f, radius * 0.035f));
        g.setGradientFill (lit (centre, gripRadius, juce::Colour (0xff3d3e3b), juce::Colour (0xff0b0b0b)));
        g.fillPath (grip);
        strokeBevel (g, grip, centre, gripRadius, 0.42f, 1.1f);

        // Turned cap: raised rim around a dished centre, so its shading inverts.
        const float capRadius = radius * 0.62f;
        fillLitCircle (g, centre, capRadius, juce::Colour (0xff62635f), juce::Colour (0xff131313));
        fillLitCircle (g, centre, capRadius * 0.90f, juce::Colour (0xff161716), juce::Colour (0xff353633));
        strokeBevelCircle (g, centre, capRadius, 0.42f, 1.0f);

        // Broad gloss where the polished bakelite faces the lamp.
        const auto gloss = centre.getPointOnCircumference (radius * 0.66f, lightAngleRadians);
        g.setGradientFill ({ juce::Colours::white.withAlpha (0.20f), gloss, juce::Colours::transparentWhite,
                             gloss.translated (radius * 0.75f, 0.0f), true });
        g.fillEllipse (circle (centre, radius));

        juce::Path pointer;
        const float width = juce::jmax (2.0f, radius * 0.065f);
        pointer.addRoundedRectangle (-width * 0.5f, -radius * 0.97f, width, radius * 0.50f, width * 0.3f);
        g.setColour (legend);
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
    }

    /** Chicken-head selector: two facets meeting on a ridge that points at the legend. */
    void drawChickenHead (juce::Graphics& g, juce::Point<float> centre, float radius, float angle)
    {
        fillLitCircle (g, centre, radius * 0.80f, juce::Colour (0xff4b4c49), juce::Colour (0xff050505));
        strokeBevelCircle (g, centre, radius * 0.80f - 0.6f, 0.50f, 1.2f);
        strokeBevelCircle (g, centre, radius * 0.68f, 0.14f, 1.0f);

        const auto turned = juce::AffineTransform::rotation (angle).translated (centre);
        auto facet = [&] (float side)
        {
            juce::Path half;
            half.startNewSubPath (0.0f, -radius * 1.06f);
            half.lineTo (side * radius * 0.09f, -radius * 1.02f);
            half.quadraticTo (side * radius * 0.17f, -radius * 0.50f, side * radius * 0.32f, -radius * 0.12f);
            half.quadraticTo (side * radius * 0.36f, radius * 0.10f, side * radius * 0.27f, radius * 0.66f);
            half.quadraticTo (side * radius * 0.25f, radius * 0.80f, 0.0f, radius * 0.81f);
            half.closeSubPath();
            half.applyTransform (turned);

            // Lambert term of the facet's outward direction against the fixed lamp.
            const float facing = std::cos (angle + side * juce::MathConstants<float>::halfPi - lightAngleRadians);
            g.setColour (juce::Colour (0xff0c0c0c).interpolatedWith (juce::Colour (0xff555652), 0.5f + 0.5f * facing));
            g.fillPath (half);
            strokeBevel (g, half, centre, radius, 0.34f, 0.8f);
        };
        facet (-1.0f);
        facet (1.0f);

        juce::Path pointer;
        const float width = juce::jmax (2.0f, radius * 0.075f);
        pointer.addRoundedRectangle (-width * 0.5f, -radius * 1.0f, width, radius * 0.56f, width * 0.3f);
        g.setColour (legend);
        g.fillPath (pointer, turned);
    }

    /** Chrome bat lever on a hex bushing, thrown up or down. */
    void drawBatLever (juce::Graphics& g, juce::Point<float> centre, float size, bool up)
    {
        const float nut = size * 0.25f;
        drawCastShadow (g, centre, nut * 1.15f);

        juce::Path hex;
        hex.addPolygon (centre, 6, nut, 0.0f);
        g.setGradientFill (lit (centre, nut, juce::Colour (0xffe6e8e2), juce::Colour (0xff4b4f4c)));
        g.fillPath (hex);
        strokeBevel (g, hex, centre, nut, 0.80f, 0.9f);
        fillLitCircle (g, centre, nut * 0.66f, juce::Colour (0xff5b5f5b), juce::Colour (0xffc6c9c3));
        fillLitCircle (g, centre, nut * 0.50f, juce::Colour (0xff0b0c0b), juce::Colour (0xff343735));

        const float throwLength = size * 0.47f;
        const float base = nut * 0.24f;
        const float tip = nut * 0.44f;
        juce::Path bat;
        bat.startNewSubPath (-base, 0.0f);
        bat.lineTo (-tip, -throwLength + tip);
        bat.addCentredArc (0.0f, -throwLength + tip, tip, tip, 0.0f,
                           -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi);
        bat.lineTo (base, 0.0f);
        bat.closeSubPath();
        bat.applyTransform (juce::AffineTransform::scale (1.0f, up ? 1.0f : -1.0f).translated (centre));

        g.setColour (juce::Colours::black.withAlpha (0.38f));
        g.fillPath (bat, juce::AffineTransform::translation (nut * 0.26f, nut * 0.32f));

        juce::ColourGradient chrome (juce::Colour (0xff8d918d), centre.x - tip, 0.0f,
                                     juce::Colour (0xff3d413e), centre.x + tip, 0.0f, false);
        chrome.addColour (0.30, juce::Colour (0xfffbfbf7));
        chrome.addColour (0.55, juce::Colour (0xffa9ada8));
        g.setGradientFill (chrome);
        g.fillPath (bat);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.strokePath (bat, juce::PathStrokeType (0.7f));
    }

    void drawJewel (juce::Graphics& g, juce::Point<float> centre, float radius, bool on)
    {
        if (on)
        {
            juce::ColourGradient glow (jewelRed.withAlpha (0.55f), centre, jewelRed.withAlpha (0.0f),
                                       centre.translated (radius * 3.0f, 0.0f), true);
            g.setGradientFill (glow);
            g.fillEllipse (circle (centre, radius * 3.0f));
        }
        else
        {
            drawCastShadow (g, centre, radius * 1.4f);
        }

        fillLitCircle (g, centre, radius * 1.42f, juce::Colour (0xffe9ebe5), juce::Colour (0xff454946));
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.fillEllipse (circle (centre, radius * 1.08f));

        juce::ColourGradient glass (on ? juce::Colour (0xffff8a6a) : juce::Colour (0xff6e1d16), centre,
                                    on ? juce::Colour (0xffb51509) : juce::Colour (0xff2c0b08),
                                    centre.translated (radius, 0.0f), true);
        g.setGradientFill (glass);
        g.fillEllipse (circle (centre, radius));

        // Cut-glass facets.
        g.setColour (juce::Colours::black.withAlpha (on ? 0.16f : 0.30f));
        for (int i = 0; i < 8; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * static_cast<float> (i) / 8.0f;
            g.drawLine ({ centre.getPointOnCircumference (radius * 0.42f, a),
                          centre.getPointOnCircumference (radius * 0.96f, a) }, 0.8f);
        }
        g.setColour (juce::Colours::white.withAlpha (on ? 0.85f : 0.40f));
        g.fillEllipse (circle (centre.getPointOnCircumference (radius * 0.52f, lightAngleRadians), radius * 0.16f));
    }

    void drawLegend (juce::Graphics& g, const juce::String& text, juce::Point<float> centre)
    {
        g.drawText (text, juce::Rectangle<float> (90.0f, 16.0f).withCentre (centre),
                    juce::Justification::centred, false);
    }

    /** Legend just outside a tick; wide ones lean outwards instead of over it. */
    void drawDialLegend (juce::Graphics& g, const juce::String& text, juce::Point<float> centre,
                         float tickEnd, float angle)
    {
        const float halfWidth = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), text) * 0.5f;
        const float halfHeight = fontLabel * 0.36f;
        drawLegend (g, text, centre.getPointOnCircumference (tickEnd + 4.0f, angle)
                                 .translated (std::sin (angle) * halfWidth, -std::cos (angle) * halfHeight));
    }

    void drawTick (juce::Graphics& g, juce::Point<float> centre, float inner, float outer,
                   float angle, float thickness)
    {
        g.drawLine ({ centre.getPointOnCircumference (inner, angle),
                      centre.getPointOnCircumference (outer, angle) }, thickness);
    }

    void drawFocusRing (juce::Graphics& g, bool focused, juce::Rectangle<float> bounds)
    {
        if (! focused)
            return;
        g.setColour (legend.withAlpha (0.90f));
        g.drawRoundedRectangle (bounds.reduced (1.0f), radiusSmall, 1.5f);
    }

    juce::TextLayout layoutTooltip (const juce::String& text)
    {
        juce::AttributedString string;
        string.append (text, panelFont (fontValue, false), legend);
        juce::TextLayout layout;
        layout.createLayoutWithBalancedLineLengths (string, 320.0f);
        return layout;
    }
}

juce::Font TubeCompTokens::panelFont (float emHeight, bool strong)
{
    const juce::SharedResourcePointer<PanelTypefaces> typefaces;
    return juce::FontOptions (strong ? typefaces->strong : typefaces->regular)
        .withPointHeight (emHeight)
        .withKerningFactor (0.03f);
}

PanelSlider::PanelSlider()
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    // 7 o'clock to 5 o'clock, one turn up because JUCE wants positive angles.
    setRotaryParameters (juce::degreesToRadians (210.0f), juce::degreesToRadians (510.0f), true);
}

void PanelSlider::setSwitchPositions (const juce::StringArray& legends, float sweepDegrees)
{
    positions = legends;
    setRotaryParameters (juce::degreesToRadians (360.0f - sweepDegrees * 0.5f),
                         juce::degreesToRadians (360.0f + sweepDegrees * 0.5f), true);
    // Short throw: about one detent per 28 px of travel.
    setMouseDragSensitivity (28 * juce::jmax (1, positions.size() - 1));
}

int PanelSlider::positionAt (juce::Point<float> point) const
{
    if (isLever())
        return getValue() > 0.5 ? 0 : 1;

    const auto dial = getLookAndFeel().getSliderLayout (const_cast<PanelSlider&> (*this)).sliderBounds.toFloat();
    const auto offset = point - dial.getCentre();
    const float clicked = std::atan2 (offset.x, -offset.y) + juce::MathConstants<float>::twoPi;
    const auto sweep = getRotaryParameters();
    const float position = juce::jmap (clicked, sweep.startAngleRadians, sweep.endAngleRadians,
                                       0.0f, static_cast<float> (positions.size() - 1));
    return juce::jlimit (0, positions.size() - 1, juce::roundToInt (position));
}

void PanelSlider::mouseDown (const juce::MouseEvent& e)
{
    gestureActive = true;
    dragStart = e.position;
    juce::Slider::mouseDown (e);
}

void PanelSlider::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isShiftDown() && gestureActive && ! isSwitch())
    {
        constexpr float fineFactor = 0.15f;
        juce::Slider::mouseDrag (e.withNewPosition (dragStart + (e.position - dragStart) * fineFactor));
        return;
    }
    juce::Slider::mouseDrag (e);
}

void PanelSlider::mouseUp (const juce::MouseEvent& e)
{
    gestureActive = false;
    juce::Slider::mouseUp (e);

    // Thrown on release, so the editor's mouse-down snapshot is still the old state.
    if (isSwitch() && isEnabled() && e.mouseWasClicked() && ! e.mods.isPopupMenu())
    {
        const ScopedDragNotification gesture (*this);
        setValue (positionAt (e.position), juce::sendNotificationSync);
    }
}

void PanelSlider::focusGained (FocusChangeType cause)
{
    focusFromKeyboard = cause != focusChangedByMouseClick;
    juce::Slider::focusGained (cause);
    repaint();
}

TubeCompLookAndFeel::TubeCompLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, legend);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, legend.withAlpha (0.30f));

    setColour (juce::Label::textColourId, legend);
    setColour (juce::Label::outlineWhenEditingColourId, legend);
    setColour (juce::Label::backgroundWhenEditingColourId, phenolic);
    setColour (juce::Label::textWhenEditingColourId, legend);

    setColour (juce::TextEditor::backgroundColourId, phenolic);
    setColour (juce::TextEditor::textColourId, legend);
    setColour (juce::TextEditor::highlightColourId, legend.withAlpha (0.30f));
    setColour (juce::TextEditor::outlineColourId, controlFillOn);
    setColour (juce::TextEditor::focusedOutlineColourId, legend);
    setColour (juce::CaretComponent::caretColourId, legend);

    setColour (juce::ComboBox::textColourId, legend);

    setColour (juce::PopupMenu::backgroundColourId, chassis);
    setColour (juce::PopupMenu::textColourId, legend);
    setColour (juce::PopupMenu::headerTextColourId, legend.withAlpha (0.70f));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, controlFillOn);
    setColour (juce::PopupMenu::highlightedTextColourId, legend);

    setColour (juce::AlertWindow::backgroundColourId, chassis);
    setColour (juce::AlertWindow::textColourId, legend);
    setColour (juce::AlertWindow::outlineColourId, controlFillOn);
}

void TubeCompLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto centre = bounds.getCentre();
    const float dialRadius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float angle = juce::jmap (sliderPosProportional, rotaryStartAngle, rotaryEndAngle);
    const auto* panel = dynamic_cast<const PanelSlider*> (&slider);
    if (panel == nullptr || dialRadius < 8.0f)
        return;

    if (! slider.isEnabled())
        g.beginTransparencyLayer (0.42f);

    g.setColour (legend);
    g.setFont (panelFont (fontLabel, false));

    if (panel->isLever())
    {
        drawLegend (g, panel->getPositions()[1], { centre.x, bounds.getY() + 8.0f });
        drawLegend (g, panel->getPositions()[0], { centre.x, bounds.getBottom() - 8.0f });
        const float size = bounds.getHeight() - 32.0f;
        drawBatLever (g, centre, size, slider.getValue() > 0.5);
        drawHotRing (g, centre, size * 0.27f, slider);
    }
    else if (panel->isSwitch())
    {
        const auto& legends = panel->getPositions();
        const float radius = (bounds.getHeight() * 0.5f - 18.0f) / 1.12f;
        const float tickInner = radius * 1.12f;
        drawCastShadow (g, centre, radius * 0.86f);
        g.setColour (legend);
        for (int i = 0; i < legends.size(); ++i)
        {
            const float at = juce::jmap (static_cast<float> (i), 0.0f, static_cast<float> (legends.size() - 1),
                                         rotaryStartAngle, rotaryEndAngle);
            drawTick (g, centre, tickInner, tickInner + 4.0f, at, 1.4f);
            drawDialLegend (g, legends[i], centre, tickInner + 4.0f, at);
        }
        drawChickenHead (g, centre, radius, angle);
        drawHotRing (g, centre, radius * 0.80f, slider);
    }
    else
    {
        const auto& printed = panel->getScaleValues();
        const float radius = printed.empty() ? dialRadius * knobBodyRatio
                                             : (bounds.getHeight() * 0.5f - numeralHeight) / heroTickRatio;
        const float tickInner = radius * 1.10f;
        const float tickOuter = radius * heroTickRatio;
        drawCastShadow (g, centre, radius);
        g.setColour (legend);
        if (printed.empty())
        {
            for (int i = 0; i <= 10; ++i)
                drawTick (g, centre, tickInner, i % 5 == 0 ? tickOuter + 2.0f : tickOuter - 1.0f,
                          juce::jmap (static_cast<float> (i), 0.0f, 10.0f, rotaryStartAngle, rotaryEndAngle),
                          i % 5 == 0 ? 1.6f : 1.0f);
        }
        else
        {
            constexpr int divisions = 5;
            auto angleOf = [&] (double value)
            {
                return juce::jmap (static_cast<float> (slider.valueToProportionOfLength (value)),
                                   rotaryStartAngle, rotaryEndAngle);
            };
            for (size_t i = 0; i < printed.size(); ++i)
            {
                const float at = angleOf (printed[i]);
                drawTick (g, centre, tickInner, tickOuter, at, 1.6f);
                const int value = juce::roundToInt (std::abs (printed[i]));
                const auto sign = printed[i] < 0.0 ? juce::String::charToString (0x2212) : juce::String();
                drawDialLegend (g, sign + juce::String (value), centre, tickOuter, at);
                if (i + 1 < printed.size())
                    for (int d = 1; d < divisions; ++d)
                        drawTick (g, centre, tickInner, tickInner + (tickOuter - tickInner) * 0.6f,
                                  juce::jmap (static_cast<float> (d), 0.0f, static_cast<float> (divisions),
                                              at, angleOf (printed[i + 1])), 1.0f);
            }
        }
        drawBakeliteKnob (g, centre, radius, angle);
        drawHotRing (g, centre, radius, slider);
    }

    if (! slider.isEnabled())
        g.endTransparencyLayer();

    drawFocusRing (g, panel->showsFocusRing(), bounds);
}

juce::Slider::SliderLayout TubeCompLookAndFeel::getSliderLayout (juce::Slider& slider)
{
    juce::Slider::SliderLayout layout;
    layout.sliderBounds = slider.getLocalBounds();
    if (slider.getTextBoxPosition() == juce::Slider::TextBoxBelow)
    {
        layout.textBoxBounds = layout.sliderBounds.removeFromBottom (slider.getTextBoxHeight());
        layout.sliderBounds.removeFromBottom (labelGap);
    }
    return layout;
}

juce::Label* TubeCompLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* label = juce::LookAndFeel_V4::createSliderTextBox (slider);
    label->setJustificationType (juce::Justification::centred);
    label->setFont (panelFont (fontValue, false));
    label->setBorderSize (juce::BorderSize<int> (0));
    return label;
}

void TubeCompLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                const juce::Colour&,
                                                bool shouldDrawButtonAsHighlighted,
                                                bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const bool lift = button.isEnabled() && (shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown);
    g.setColour (button.getToggleState() ? controlFillOn : lift ? controlFillHover : controlFill);
    g.fillRoundedRectangle (bounds, radiusSmall);
    drawFocusRing (g, button.hasKeyboardFocus (true), bounds);
}

void TubeCompLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    auto bounds = button.getLocalBounds().reduced (space8, 0);
    g.setColour (button.isEnabled() ? legend : controlDisabled);
    g.setFont (panelFont (fontValue));

    if (button.getProperties().contains ("opensMenu"))
    {
        const auto arrow = bounds.removeFromRight (space12).toFloat().getCentre();
        juce::Path triangle;
        triangle.addTriangle (arrow.x - 4.0f, arrow.y - 2.0f, arrow.x + 4.0f, arrow.y - 2.0f,
                              arrow.x, arrow.y + 3.0f);
        g.fillPath (triangle);
        g.drawFittedText (button.getButtonText(), bounds, juce::Justification::centredLeft, 1);
        return;
    }
    g.drawFittedText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
}

void TubeCompLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                            bool shouldDrawButtonAsHighlighted, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    // Param semantics: toggleState == true means BYPASSED.
    const bool processing = ! button.getToggleState();

    const auto leverSide = bounds.withTrimmedRight (bounds.getWidth() * 0.46f);
    const auto centre = leverSide.getCentre();
    g.setColour (legend);
    g.setFont (panelFont (fontLabel, false));
    drawLegend (g, "IN", { centre.x, bounds.getY() + 8.0f });
    drawLegend (g, "OUT", { centre.x, bounds.getBottom() - 8.0f });

    const float size = bounds.getHeight() - 32.0f;
    drawBatLever (g, centre, size, processing);
    if (shouldDrawButtonAsHighlighted)
    {
        g.setColour (legend.withAlpha (0.45f));
        g.drawEllipse (circle (centre, size * 0.27f + 2.0f), 1.2f);
    }
    drawJewel (g, { bounds.getX() + bounds.getWidth() * 0.75f, centre.y }, size * 0.15f, processing);
    drawFocusRing (g, button.hasKeyboardFocus (true), bounds);
}

void TubeCompLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                        int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<int> (width, height).toFloat();
    g.setColour (isButtonDown || box.isMouseOver (true) ? controlFillHover : controlFill);
    g.fillRoundedRectangle (bounds, radiusSmall);
    drawFocusRing (g, box.hasKeyboardFocus (true), bounds);

    const auto c = bounds.removeFromRight (24.0f).getCentre();
    juce::Path arrow;
    arrow.addTriangle (c.x - 4.0f, c.y - 2.0f, c.x + 4.0f, c.y - 2.0f, c.x, c.y + 3.0f);
    g.setColour (legend);
    g.fillPath (arrow);
}

void TubeCompLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (box.getLocalBounds().withTrimmedLeft (space4).withTrimmedRight (space24));
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void TubeCompLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area,
                                                      const juce::String& sectionName)
{
    g.setFont (panelFont (fontLabel).withExtraKerningFactor (0.10f));
    g.setColour (findColour (juce::PopupMenu::headerTextColourId));
    g.drawFittedText (sectionName, area.reduced (space12, 0), juce::Justification::centredLeft, 1);
}

juce::Font TubeCompLookAndFeel::getComboBoxFont (juce::ComboBox&) { return panelFont (fontValue); }
juce::Font TubeCompLookAndFeel::getPopupMenuFont()                { return panelFont (fontSection, false); }
juce::Font TubeCompLookAndFeel::getAlertWindowTitleFont()         { return panelFont (fontSection); }
juce::Font TubeCompLookAndFeel::getAlertWindowMessageFont()       { return panelFont (fontValue, false); }
juce::Font TubeCompLookAndFeel::getAlertWindowFont()              { return panelFont (fontValue, false); }

juce::Rectangle<int> TubeCompLookAndFeel::getTooltipBounds (const juce::String& text, juce::Point<int> screenPos,
                                                            juce::Rectangle<int> parentArea)
{
    const auto layout = layoutTooltip (text);
    const auto size = juce::Rectangle<float> (layout.getWidth() + static_cast<float> (space16),
                                              layout.getHeight() + static_cast<float> (space12))
                          .getSmallestIntegerContainer();
    return size.withPosition (screenPos.translated (space12, space16)).constrainedWithin (parentArea);
}

void TubeCompLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
{
    const auto bounds = juce::Rectangle<int> (width, height).toFloat();
    g.fillAll (phenolic);
    g.setColour (controlFillOn);
    g.drawRect (bounds, 1.0f);
    layoutTooltip (text).draw (g, bounds.reduced (static_cast<float> (space8), 6.0f));
}
