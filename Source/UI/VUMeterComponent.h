#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

/**
    Analog-style VU meter: backlit cream dial face, black tapered needle with
    damped moving-coil ballistics, peak-hold marker, clip/overload jewel LED,
    and an engraved dark movement mask bar carrying the meter caption.
*/
class VUMeterComponent : public juce::Component,
                         public juce::SettableTooltipClient,
                         private juce::Timer
{
public:
    enum class DisplayMode
    {
        level,
        gainReduction
    };

    /** Reference alignment used by the level scale: 0 VU equals -18 dBFS. */
    static constexpr float zeroVuDbFs = -18.0f;

    explicit VUMeterComponent (juce::String meterLabel);
    ~VUMeterComponent() override;

    /** Supplies the level in dBFS (or GR in dB) to display; polled at 60Hz. */
    void setLevelProvider (std::function<float()> provider) { levelProvider = std::move (provider); }
    void setMeterLabel (juce::String newLabel) { label = std::move (newLabel); repaint(); }
    void setDisplayMode (DisplayMode newMode) noexcept;

    /** Pure scale conversions exposed for regression tests and consistent UI calibration. */
    static float levelDbFsToVuNormalised (float levelDbFs) noexcept;
    static float gainReductionDbToNormalised (float gainReductionDb) noexcept;
    /** Advances the damped needle spring by one display frame. */
    static void advanceNeedleState (float& position, float& velocity,
                                    float target, float dt) noexcept;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    juce::String label;
    std::function<float()> levelProvider;

    float displayedValue01 = 0.0f; // smoothed, normalised 0..1
    float needleVelocity = 0.0f;   // spring state for the VU ballistics
    float peakHold01 = 0.0f;       // peak-hold indicator along the arc
    float peakHoldTimerSec = 0.0f; // hold duration before smooth decay
    float clipLedAlpha = 0.0f;     // clip / heavy-GR jewel brightness
    double lastPhysicsTimeSeconds = 0.0;
    DisplayMode displayMode = DisplayMode::level;
};
