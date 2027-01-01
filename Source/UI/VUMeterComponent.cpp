#include "VUMeterComponent.h"
#include "TubeCompLookAndFeel.h"

#include <array>
#include <cmath>

namespace
{
    constexpr float needleMaxDeg = 44.0f;
    constexpr float minVu = -20.0f;
    constexpr float maxVu = 3.0f;
    constexpr float maxGainReductionDb = 24.0f;
    constexpr float redFromVu = 20.0f / 23.0f;

    struct ScaleMark
    {
        float normalised;
        const char* label; // empty for an unnumbered tick
    };

    constexpr float vuMark (float vu) { return (vu - minVu) / (maxVu - minVu); }
    float grMark (float db) { return std::log1p (db) / std::log1p (maxGainReductionDb); }

    constexpr std::array<ScaleMark, 9> vuScale {{
        { vuMark (-20.0f), "20" }, { vuMark (-10.0f), "10" }, { vuMark (-7.0f), "" },
        { vuMark (-5.0f), "5" }, { vuMark (-3.0f), "" }, { vuMark (0.0f), "0" },
        { vuMark (1.0f), "" }, { vuMark (2.0f), "" }, { vuMark (3.0f), "3" }
    }};

    const std::array<ScaleMark, 13> gainReductionScale {{
        { grMark (0.0f), "0" }, { grMark (0.5f), "" }, { grMark (1.0f), "1" },
        { grMark (1.5f), "" }, { grMark (2.0f), "2" }, { grMark (3.0f), "3" },
        { grMark (4.0f), "" }, { grMark (5.0f), "5" }, { grMark (7.0f), "" },
        { grMark (10.0f), "10" }, { grMark (15.0f), "" }, { grMark (20.0f), "20" },
        { grMark (24.0f), "" }
    }};
}

VUMeterComponent::VUMeterComponent (juce::String meterLabel) : label (std::move (meterLabel))
{
    startTimerHz (60);
    setTooltip ("Analog VU meter with peak hold and clip light (0 VU = -18 dBFS; GR = 0-24 dB).");
}

VUMeterComponent::~VUMeterComponent()
{
    stopTimer();
}

void VUMeterComponent::setDisplayMode (DisplayMode newMode) noexcept
{
    if (displayMode == newMode)
        return;

    displayMode = newMode;
    peakHold01 = 0.0f;
    peakHoldTimerSec = 0.0f;
    clipLedAlpha = 0.0f;
    repaint();
}

void VUMeterComponent::setPeakReadoutVisible (bool shouldShow)
{
    showPeakReadout = shouldShow;
    setMouseCursor (shouldShow ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void VUMeterComponent::mouseUp (const juce::MouseEvent&)
{
    peakDb = 0.0f;
    repaint();
}

void VUMeterComponent::advanceNeedleState (float& position, float& velocity,
                                           float target, float dt) noexcept
{
    dt = juce::jlimit (1.0f / 240.0f, 1.0f / 20.0f, dt);
    const float safeTarget = std::isfinite (target) ? target : 0.0f;
    constexpr float riseStiffness = 336.0f;
    constexpr float fallStiffness = 252.0f;
    constexpr float damping = 26.0f;
    const float error = safeTarget - position;
    const float stiffness = error >= 0.0f ? riseStiffness : fallStiffness;
    velocity += (error * stiffness - velocity * damping) * dt;
    position += velocity * dt;
    if (! std::isfinite (position) || ! std::isfinite (velocity))
    {
        position = safeTarget;
        velocity = 0.0f;
        return;
    }
    position = juce::jlimit (-0.03f, 1.03f, position);
    velocity = juce::jlimit (-20.0f, 20.0f, velocity);
}

float VUMeterComponent::levelDbFsToVuNormalised (float levelDbFs) noexcept
{
    const float vu = levelDbFs - zeroVuDbFs;
    return juce::jlimit (0.0f, 1.0f, juce::jmap (vu, minVu, maxVu, 0.0f, 1.0f));
}

float VUMeterComponent::gainReductionDbToNormalised (float gainReductionDb) noexcept
{
    const float bounded = juce::jlimit (0.0f, maxGainReductionDb, gainReductionDb);
    return std::log1p (bounded) / std::log1p (maxGainReductionDb);
}

void VUMeterComponent::timerCallback()
{
    const float valueDb = levelProvider ? levelProvider() : -100.0f;
    const float target01 = displayMode == DisplayMode::level
        ? levelDbFsToVuNormalised (valueDb)
        : gainReductionDbToNormalised (valueDb);

    const double nowSeconds = juce::Time::getMillisecondCounterHiRes() * 0.001;
    float dt = lastPhysicsTimeSeconds > 0.0
        ? static_cast<float> (nowSeconds - lastPhysicsTimeSeconds)
        : 1.0f / 60.0f;
    lastPhysicsTimeSeconds = nowSeconds;
    dt = juce::jlimit (1.0f / 240.0f, 1.0f / 20.0f, dt);

    advanceNeedleState (displayedValue01, needleVelocity, target01, dt);

    if (std::abs (target01 - displayedValue01) < 0.0005f
        && std::abs (needleVelocity) < 0.01f)
    {
        displayedValue01 = target01;
        needleVelocity = 0.0f;
    }

    // Peak-hold marker: holds for 1.2 s, then decays smoothly over ~1 s.
    if (target01 >= peakHold01)
    {
        peakHold01 = target01;
        peakHoldTimerSec = 1.2f;
    }
    else if (peakHoldTimerSec > 0.0f)
    {
        peakHoldTimerSec = juce::jmax (0.0f, peakHoldTimerSec - dt);
    }
    else
    {
        peakHold01 = juce::jmax (target01, peakHold01 - dt * 0.45f);
    }

    // Clip / overload dot: lights at >= -0.3 dBFS in level mode or >= 16 dB GR.
    const bool clipped = displayMode == DisplayMode::level
        ? (valueDb >= -0.3f)
        : (valueDb >= 16.0f);
    if (clipped)
        clipLedAlpha = 1.0f;
    else
        clipLedAlpha = juce::jmax (0.0f, clipLedAlpha - dt * 0.85f);

    if (displayMode == DisplayMode::gainReduction)
        peakDb = juce::jmax (peakDb, valueDb);

    repaint();
}

void VUMeterComponent::paint (juce::Graphics& g)
{
    using namespace TubeCompTokens;

    const auto bounds = getLocalBounds().toFloat().withTrimmedRight (4.0f).withTrimmedBottom (5.0f);
    if (bounds.getWidth() < 16.0f || bounds.getHeight() < 16.0f)
        return;

    // Contact shadow, down-right of the one panel lamp.
    for (int i = 0; i < 4; ++i)
    {
        const float spread = static_cast<float> (i);
        g.setColour (juce::Colours::black.withAlpha (0.16f));
        g.fillRoundedRectangle (bounds.translated (1.0f + spread, 1.4f + spread * 1.2f), radiusMedium);
    }

    // Black bakelite bezel.
    juce::ColourGradient bezel (juce::Colour (0xff3b3c39), bounds.getTopLeft(),
                                juce::Colour (0xff070707), bounds.getBottomRight(), false);
    bezel.addColour (0.35, juce::Colour (0xff181917));
    g.setGradientFill (bezel);
    g.fillRoundedRectangle (bounds, radiusMedium);
    g.setGradientFill ({ juce::Colours::white.withAlpha (0.45f), bounds.getTopLeft(),
                         juce::Colours::transparentWhite, bounds.getCentre(), false });
    g.drawRoundedRectangle (bounds.reduced (0.8f), radiusMedium, 1.2f);

    const float margin = juce::jmax (6.0f, bounds.getWidth() * 0.035f);
    auto inner = bounds.reduced (margin);
    const auto mask = inner.removeFromBottom (juce::jlimit (18.0f, 34.0f, inner.getHeight() * 0.14f));
    inner.removeFromBottom (margin * 0.5f);
    const auto face = inner;

    // The window's arched top is concentric with the needle, so the scale
    // follows its edge at every size.
    const auto pivot = juce::Point<float> (face.getCentreX(), face.getBottom() + face.getHeight() * 0.10f);
    const float archRadius = pivot.y - face.getY();
    const float shoulder = std::asin (juce::jmin (1.0f, face.getWidth() * 0.5f / archRadius));
    juce::Path window;
    window.addCentredArc (pivot.x, pivot.y, archRadius, archRadius, 0.0f, -shoulder, shoulder, true);
    window.lineTo (face.getBottomRight());
    window.lineTo (face.getBottomLeft());
    window.closeSubPath();

    juce::ColourGradient dial (meterFace, face.getCentreX(), face.getY() + face.getHeight() * 0.30f,
                               meterFaceShade, face.getX(), face.getBottom(), true);
    g.setGradientFill (dial);
    g.fillPath (window);

    const float scaleFont = juce::jlimit (fontLabel, 19.0f, face.getHeight() * 0.085f);
    const float numeralRadius = juce::jmin (archRadius - scaleFont * 1.05f,
                                            (face.getWidth() * 0.5f - scaleFont * 0.95f)
                                                / std::sin (juce::degreesToRadians (needleMaxDeg)));
    const float tickOuter = numeralRadius - scaleFont * 0.75f;
    const float arcRadius = tickOuter - scaleFont * 0.70f;
    const float line = juce::jlimit (1.0f, 2.0f, scaleFont * 0.10f);

    const auto angleFor = [] (float normalised)
    {
        return juce::degreesToRadians (juce::jmap (normalised, -needleMaxDeg, needleMaxDeg));
    };
    const bool isLevel = displayMode == DisplayMode::level;
    const float redFrom = isLevel ? redFromVu : gainReductionDbToNormalised (10.0f);

    {
        juce::Path arc, redArc;
        arc.addCentredArc (pivot.x, pivot.y, arcRadius, arcRadius, 0.0f, angleFor (0.0f), angleFor (redFrom), true);
        redArc.addCentredArc (pivot.x, pivot.y, arcRadius, arcRadius, 0.0f, angleFor (redFrom), angleFor (1.0f), true);
        g.setColour (meterInk);
        g.strokePath (arc, juce::PathStrokeType (line));
        g.setColour (meterRed);
        g.strokePath (redArc, juce::PathStrokeType (line * 2.0f));
    }

    const auto drawScale = [&] (const auto& marks)
    {
        const auto font = panelFont (scaleFont);
        g.setFont (font);
        float freeFrom = -juce::MathConstants<float>::pi;
        for (const auto& mark : marks)
        {
            juce::String text (mark.label);
            const float a = angleFor (mark.normalised);
            // A small dial has no room for every numeral; keep the tick only.
            const float halfAngle = juce::GlyphArrangement::getStringWidth (font, text) * 0.5f / numeralRadius;
            if (a - halfAngle < freeFrom)
                text.clear();
            else if (text.isNotEmpty())
                freeFrom = a + halfAngle + 0.03f;
            g.setColour (mark.normalised >= redFrom ? meterRed : meterInk);
            g.drawLine ({ pivot.getPointOnCircumference (arcRadius, a),
                          pivot.getPointOnCircumference (text.isNotEmpty() ? tickOuter : (arcRadius + tickOuter) * 0.5f, a) },
                        text.isNotEmpty() ? line * 1.3f : line);
            g.drawText (text, juce::Rectangle<float> (scaleFont * 3.0f, scaleFont * 1.5f)
                                  .withCentre (pivot.getPointOnCircumference (numeralRadius, a)),
                        juce::Justification::centred, false);
        }
    };

    if (isLevel)
        drawScale (vuScale);
    else
        drawScale (gainReductionScale);

    // Printed quantity, in the middle of any dial with room above the needle.
    if (arcRadius > 40.0f)
    {
        const auto print = juce::Rectangle<float> (face.getWidth(), scaleFont * 1.5f)
                               .withCentre ({ pivot.x, pivot.y - arcRadius * 0.70f });
        g.setColour (meterInk);
        g.setFont (panelFont (scaleFont));
        g.drawText (isLevel ? "VU" : "dB", print, juce::Justification::centred, false);
        if (showPeakReadout)
        {
            g.setFont (panelFont (fontLabel).withExtraKerningFactor (0.14f));
            g.drawText ("GAIN REDUCTION", print.translated (0.0f, scaleFont * 1.3f),
                        juce::Justification::centred, false);
        }
    }

    {
        const juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (window);

        if (peakHold01 > 0.02f)
        {
            const float a = angleFor (juce::jlimit (0.0f, 1.0f, peakHold01));
            g.setColour (meterRed.withAlpha (0.88f));
            g.drawLine ({ pivot.getPointOnCircumference (arcRadius * 0.95f, a),
                          pivot.getPointOnCircumference (tickOuter, a) }, line * 1.6f);
        }

        // Tapered moving-coil needle over its own soft shadow.
        const float width = juce::jlimit (1.4f, 3.0f, archRadius * 0.011f);
        juce::Path needle;
        needle.startNewSubPath (-width, 0.0f);
        needle.lineTo (-width * 0.30f, -tickOuter);
        needle.lineTo (width * 0.30f, -tickOuter);
        needle.lineTo (width, 0.0f);
        needle.closeSubPath();
        needle.applyTransform (juce::AffineTransform::rotation (angleFor (displayedValue01)).translated (pivot));
        g.setColour (juce::Colours::black.withAlpha (0.20f));
        g.fillPath (needle, juce::AffineTransform::translation (width * 1.6f, width * 1.8f));
        g.setColour (meterInk);
        g.fillPath (needle);

        // Pivot cover rising out of the mask.
        g.setColour (phenolic);
        const float cover = (pivot.y - face.getBottom()) * 1.9f;
        g.fillEllipse (juce::Rectangle<float> (cover * 2.0f, cover * 2.0f).withCentre (pivot));

        // The bezel shades the top of the recessed dial; the glass takes one
        // broad reflection from the lamp.
        g.setColour (juce::Colours::black.withAlpha (0.16f));
        g.strokePath (window, juce::PathStrokeType (margin * 0.9f),
                      juce::AffineTransform::translation (margin * 0.12f, margin * 0.18f));
        juce::Path reflection;
        reflection.addQuadrilateral (face.getX(), face.getY(), face.getX() + face.getWidth() * 0.44f, face.getY(),
                                     face.getX() + face.getWidth() * 0.20f, face.getBottom(), face.getX(), face.getBottom());
        g.setGradientFill ({ juce::Colours::white.withAlpha (0.22f), face.getTopLeft(),
                             juce::Colours::white.withAlpha (0.03f), face.getBottomLeft(), false });
        g.fillPath (reflection);
    }
    g.setColour (juce::Colours::black);
    g.strokePath (window, juce::PathStrokeType (1.2f));

    // Mask bar: caption, clip dot, and the resettable peak on the large meter.
    g.setColour (legend);
    if (showPeakReadout)
    {
        const auto peakText = "PEAK  " + juce::String (juce::jmax (0.0f, peakDb), 1) + " dB";
        g.setFont (panelFont (fontSection));
        g.drawText (peakText, mask, juce::Justification::centred, false);
    }
    else
    {
        g.setFont (panelFont (fontLabel));
        g.drawText (label, mask, juce::Justification::centred, false);
    }

    if (clipLedAlpha > 0.01f)
    {
        g.setColour (jewelRed.withAlpha (clipLedAlpha));
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f)
                           .withCentre ({ mask.getRight() - 5.0f, mask.getCentreY() }));
    }
}
