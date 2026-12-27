#include "VUMeterComponent.h"
#include "TubeCompLookAndFeel.h"

#include <array>
#include <cmath>

namespace
{
    // Slightly narrower sweep (-42..+42 deg) keeps -20 and +3 cleanly inside
    // the dial window at every supported window size with zero edge clipping.
    constexpr float needleMinDeg = -42.0f;
    constexpr float needleMaxDeg = 42.0f;
    constexpr float minVu = -20.0f;
    constexpr float maxVu = 3.0f;
    constexpr float maxGainReductionDb = 24.0f;

    struct ScaleMark
    {
        float normalised;
        const char* label;
    };

    const std::array<ScaleMark, 5> vuScale {{
        { 0.0f, "-20" },
        { 10.0f / 23.0f, "-10" },
        { 15.0f / 23.0f, "-5" },
        { 20.0f / 23.0f, "0" },
        { 1.0f, "+3" }
    }};

    const std::array<ScaleMark, 6> gainReductionScale {{
        { 0.0f, "0" },
        { std::log1p (1.0f) / std::log1p (maxGainReductionDb), "1" },
        { std::log1p (2.0f) / std::log1p (maxGainReductionDb), "2" },
        { std::log1p (4.0f) / std::log1p (maxGainReductionDb), "4" },
        { std::log1p (8.0f) / std::log1p (maxGainReductionDb), "8" },
        { std::log1p (20.0f) / std::log1p (maxGainReductionDb), "20" }
    }};
}

VUMeterComponent::VUMeterComponent (juce::String meterLabel) : label (std::move (meterLabel))
{
    startTimerHz (60);
    setTooltip ("Analog VU meter with peak hold and clip LED (0 VU = -18 dBFS; GR = 0-24 dB).");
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

    // Clip / overload LED: lights at >= -0.3 dBFS in level mode or >= 16 dB GR.
    const bool clipped = displayMode == DisplayMode::level
        ? (valueDb >= -0.3f)
        : (valueDb >= 16.0f);
    if (clipped)
        clipLedAlpha = 1.0f;
    else
        clipLedAlpha = juce::jmax (0.0f, clipLedAlpha - dt * 0.85f);

    repaint();
}

void VUMeterComponent::paint (juce::Graphics& g)
{
    using namespace TubeCompTokens;

    auto bounds = getLocalBounds().toFloat().reduced (1.5f);
    if (bounds.getWidth() < 16.0f || bounds.getHeight() < 16.0f)
        return;

    const float corner = radiusMedium;

    // Cast shadow down-right matching the panel's 45-degree upper-left light.
    for (int i = 0; i < 4; ++i)
    {
        const float t = static_cast<float> (i) / 3.0f;
        g.setColour (juce::Colours::black.withAlpha (0.18f * (1.0f - t)));
        g.fillRoundedRectangle (bounds.translated (1.2f + static_cast<float> (i) * 0.8f,
                                                   1.8f + static_cast<float> (i) * 0.9f)
                                      .expanded (static_cast<float> (i) * 0.5f),
                                corner);
    }

    // Black bakelite instrument bezel.
    {
        juce::ColourGradient bezel (juce::Colour (0xff494640), bounds.getX(), bounds.getY(),
                                    juce::Colour (0xff070706), bounds.getRight(),
                                    bounds.getBottom(), true);
        g.setGradientFill (bezel);
        g.fillRoundedRectangle (bounds, corner);
    }
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawRoundedRectangle (bounds.reduced (1.0f), corner, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.88f));
    g.drawRoundedRectangle (bounds, corner, 1.0f);

    // Dial window: backlit cream face on top, dark mask bar at the bottom
    // carrying the pivot cap and the legible >= 10.5px caption.
    const float insetX = juce::jmax (6.0f, bounds.getWidth() * 0.045f);
    const float insetY = juce::jmax (5.0f, bounds.getHeight() * 0.055f);
    auto inner = bounds.reduced (insetX, insetY);
    const float maskHeight = juce::jlimit (20.0f, 28.0f, inner.getHeight() * 0.23f);
    auto mask = inner.removeFromBottom (maskHeight);
    inner.removeFromBottom (1.0f);
    auto face = inner;

    {
        juce::ColourGradient dial (juce::Colour (0xfff7f0da), face.getCentreX(),
                                   face.getY() - face.getHeight() * 0.20f,
                                   juce::Colour (0xffe0d3b0), face.getCentreX(),
                                   face.getBottom(), true);
        g.setGradientFill (dial);
        g.fillRoundedRectangle (face, 3.0f);

        // Warm incandescent lamp wash from top centre.
        juce::ColourGradient bloom (juce::Colour (0xffffda8a).withAlpha (0.24f),
                                    face.getCentreX(), face.getY() + face.getHeight() * 0.12f,
                                    juce::Colours::transparentBlack, face.getCentreX(),
                                    face.getBottom(), true);
        g.setGradientFill (bloom);
        g.fillRoundedRectangle (face, 3.0f);

        g.setColour (juce::Colour (0xff8a7040).withAlpha (0.12f));
        g.drawRoundedRectangle (face.reduced (1.0f), 2.5f, 2.5f);
    }

    // Bottom dark movement mask bar.
    g.setColour (juce::Colour (0xff0c0b0a));
    g.fillRoundedRectangle (mask.expanded (0.0f, 0.5f), 2.0f);
    g.setColour (juce::Colour (0xff3a3730));
    g.drawLine (mask.getX(), mask.getY(), mask.getRight(), mask.getY(), 1.0f);

    // Pivot and radius sized so numerals sitting OUTSIDE the arc (at 1.00 * r)
    // keep generous margin inside the dial window at every size, and the
    // needle sweeps cleanly underneath the arc without crossing any digit.
    const auto pivot = juce::Point<float> (face.getCentreX(),
                                           face.getBottom() + mask.getHeight() * 0.24f);
    const float maxVertRadius = (pivot.y - face.getY() - 10.0f) / 1.02f;
    const float maxHorizRadius = (face.getWidth() * 0.44f - 10.0f)
                                 / std::sin (juce::degreesToRadians (needleMaxDeg));
    const float needleLength = juce::jmax (24.0f, juce::jmin (maxVertRadius, maxHorizRadius));
    const float arcRadius = needleLength * 0.82f;
    const float needleTipRadius = needleLength * 0.79f;

    const auto angleFor = [] (float normalised)
    {
        return juce::degreesToRadians (juce::jmap (normalised, 0.0f, 1.0f,
                                                   needleMinDeg, needleMaxDeg) - 90.0f);
    };

    // Continuous printed scale arc + red overload sector.
    {
        juce::Path arc;
        constexpr int steps = 40;
        for (int i = 0; i <= steps; ++i)
        {
            const float a = angleFor (static_cast<float> (i) / static_cast<float> (steps));
            const auto pt = juce::Point<float> (pivot.x + arcRadius * std::cos (a),
                                                pivot.y + arcRadius * std::sin (a));
            if (i == 0)
                arc.startNewSubPath (pt);
            else
                arc.lineTo (pt);
        }
        g.setColour (juce::Colour (0xff3c3527));
        g.strokePath (arc, juce::PathStrokeType (1.0f));

        juce::Path redArc;
        const float redFrom = displayMode == DisplayMode::level ? 20.0f / 23.0f : 0.62f;
        for (int i = 0; i <= 12; ++i)
        {
            const float t = juce::jmap (static_cast<float> (i), 0.0f, 12.0f, redFrom, 1.0f);
            const float a = angleFor (t);
            const auto pt = juce::Point<float> (pivot.x + arcRadius * std::cos (a),
                                                pivot.y + arcRadius * std::sin (a));
            if (i == 0)
                redArc.startNewSubPath (pt);
            else
                redArc.lineTo (pt);
        }
        g.setColour (semanticAlert);
        g.strokePath (redArc, juce::PathStrokeType (1.8f));
    }

    const auto drawScale = [&] (const auto& marks)
    {
        const float scaleFont = juce::jlimit (8.5f, 10.5f, face.getHeight() * 0.105f);
        g.setFont (juce::FontOptions (scaleFont, juce::Font::bold));
        for (const auto& mark : marks)
        {
            const float a = angleFor (mark.normalised);
            const auto tickOuter = juce::Point<float> (pivot.x + needleLength * 0.88f * std::cos (a),
                                                       pivot.y + needleLength * 0.88f * std::sin (a));
            const auto tickInner = juce::Point<float> (pivot.x + needleLength * 0.77f * std::cos (a),
                                                       pivot.y + needleLength * 0.77f * std::sin (a));
            const bool hot = displayMode == DisplayMode::level
                                 ? mark.normalised >= 20.0f / 23.0f
                                 : mark.normalised >= 0.62f;
            g.setColour (hot ? juce::Colour (0xffa63022) : juce::Colour (0xff2a251d));
            g.drawLine ({ tickInner, tickOuter }, 1.25f);

            const float labelRadius = needleLength * 1.00f;
            const auto labelCentre = juce::Point<float> (pivot.x + labelRadius * std::cos (a),
                                                         pivot.y + labelRadius * std::sin (a));
            auto labelBounds = juce::Rectangle<float> (labelCentre.x - 14.0f,
                                                       labelCentre.y - 6.0f, 28.0f, 12.0f);
            g.drawFittedText (mark.label, labelBounds.toNearestInt(),
                              juce::Justification::centred, 1);
        }
    };

    if (displayMode == DisplayMode::level)
        drawScale (vuScale);
    else
        drawScale (gainReductionScale);

    // Subtle unit watermark inside the dial face (clear of the needle sweep).
    {
        auto unitArea = juce::Rectangle<float> (face.getCentreX() - 26.0f,
                                                face.getBottom() - 22.0f,
                                                52.0f, 14.0f);
        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        g.setColour (juce::Colour (0xff635a47));
        g.drawFittedText (displayMode == DisplayMode::level ? "VU" : "GR dB",
                          unitArea.toNearestInt(), juce::Justification::centred, 1);
    }

    // Peak-hold hairline indicator along the scale arc when active.
    if (peakHold01 > 0.02f)
    {
        const float pa = angleFor (juce::jlimit (0.0f, 1.0f, peakHold01));
        const auto pInner = juce::Point<float> (pivot.x + needleLength * 0.74f * std::cos (pa),
                                                pivot.y + needleLength * 0.74f * std::sin (pa));
        const auto pOuter = juce::Point<float> (pivot.x + needleLength * 0.90f * std::cos (pa),
                                                pivot.y + needleLength * 0.90f * std::sin (pa));
        g.setColour (semanticAlert.withAlpha (0.88f));
        g.drawLine ({ pInner, pOuter }, 2.0f);
    }

    // Tapered moving-coil needle.
    {
        const float needleDeg = juce::jmap (displayedValue01, 0.0f, 1.0f,
                                            needleMinDeg, needleMaxDeg);
        const float rad = juce::degreesToRadians (needleDeg - 90.0f);
        const auto direction = juce::Point<float> (std::cos (rad), std::sin (rad));
        const auto normal = juce::Point<float> (-direction.y, direction.x);
        const auto tip = pivot + direction * needleTipRadius;
        const auto tail = pivot - direction * (needleLength * 0.06f);

        juce::Path needlePath;
        needlePath.startNewSubPath (tail + normal * 1.0f);
        needlePath.lineTo (pivot + normal * 2.2f);
        needlePath.lineTo (tip + normal * 0.40f);
        needlePath.lineTo (tip - normal * 0.40f);
        needlePath.lineTo (pivot - normal * 2.2f);
        needlePath.lineTo (tail - normal * 1.0f);
        needlePath.closeSubPath();

        juce::Graphics::ScopedSaveState clipState (g);
        g.reduceClipRegion (face.toNearestInt());

        auto shadowPath = needlePath;
        shadowPath.applyTransform (juce::AffineTransform::translation (1.4f, 1.2f));
        g.setColour (juce::Colour (0xff5a5140).withAlpha (0.28f));
        g.fillPath (shadowPath);

        g.setColour (juce::Colour (0xff1a1611));
        g.fillPath (needlePath);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawLine ({ pivot + normal * 0.9f, tip + normal * 0.15f }, 0.55f);
    }

    // Pivot cap on the mask edge.
    {
        g.setColour (juce::Colour (0xff050505));
        g.fillEllipse (pivot.x - 4.5f, pivot.y - 4.5f, 9.0f, 9.0f);
        g.setColour (juce::Colour (0xff4a4740));
        g.drawEllipse (pivot.x - 4.0f, pivot.y - 4.0f, 8.0f, 8.0f, 0.9f);
    }

    // Engraved legible meter caption (>= 10.5px) on the dark lower mask bar,
    // plus clip/peak LED jewel in the right side of the mask bar.
    {
        auto maskText = mask.reduced (8.0f, 0.0f);
        const float ledRadius = 3.5f;
        const auto ledCentre = juce::Point<float> (mask.getRight() - 12.0f, mask.getCentreY());

        // Recessed jewel housing (dim dark red at rest, glowing red on clip/peak).
        g.setColour (juce::Colour (0xff241210));
        g.fillEllipse (ledCentre.x - ledRadius - 1.0f, ledCentre.y - ledRadius - 1.0f,
                       (ledRadius + 1.0f) * 2.0f, (ledRadius + 1.0f) * 2.0f);
        if (clipLedAlpha > 0.01f)
        {
            g.setColour (semanticAlert.withAlpha (0.35f * clipLedAlpha));
            g.fillEllipse (ledCentre.x - ledRadius * 2.0f, ledCentre.y - ledRadius * 2.0f,
                           ledRadius * 4.0f, ledRadius * 4.0f);
        }
        g.setColour (juce::Colour (0xff451d18).interpolatedWith (semanticAlert, clipLedAlpha));
        g.fillEllipse (ledCentre.x - ledRadius, ledCentre.y - ledRadius,
                       ledRadius * 2.0f, ledRadius * 2.0f);

        g.setFont (juce::FontOptions (fontCaption, juce::Font::bold));
        g.setColour (creamText);
        g.drawFittedText (label, maskText.withTrimmedRight (18.0f).toNearestInt(),
                          juce::Justification::centredLeft, 1);
    }

    // Glass reflection clipped strictly to the dial window.
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (face.toNearestInt());
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.14f), face.getX(),
                                    face.getY(), juce::Colours::transparentWhite,
                                    face.getX() + face.getWidth() * 0.55f,
                                    face.getY() + face.getHeight() * 0.55f, true);
        g.setGradientFill (sheen);
        g.fillRect (face);

        juce::Path band;
        band.addQuadrilateral (face.getX() + face.getWidth() * 0.10f, face.getY(),
                               face.getX() + face.getWidth() * 0.24f, face.getY(),
                               face.getX() + face.getWidth() * 0.38f, face.getBottom(),
                               face.getX() + face.getWidth() * 0.24f, face.getBottom());
        g.setColour (juce::Colours::white.withAlpha (0.035f));
        g.fillPath (band);
    }
}
