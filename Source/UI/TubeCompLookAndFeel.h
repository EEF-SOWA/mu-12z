#pragma once

#include <array>
#include <juce_gui_basics/juce_gui_basics.h>

namespace TubeCompTokens
{
    // Spacing tokens (strict 4px multiples; labelGap <= 6px).
    constexpr int space4   = 4;
    constexpr int space8   = 8;
    constexpr int space12  = 12;
    constexpr int space16  = 16;
    constexpr int space24  = 24;
    constexpr int space32  = 32;
    constexpr int labelGap = 4;

    // Corner radii (small controls, medium bays/meters, large faceplate).
    constexpr float radiusSmall  = 4.0f;
    constexpr float radiusMedium = 8.0f;
    constexpr float radiusLarge  = 12.0f;

    // Type scale (4 steps; all key labels and values >= 10.5 px).
    constexpr float fontCaption = 10.5f;
    constexpr float fontLabel   = 11.5f;
    constexpr float fontSection = 13.0f;
    constexpr float fontTitle   = 20.0f;

    // Unified 45-degree top-left light direction (JUCE angle: 0 = 12 o'clock,
    // clockwise positive, so -pi/4 = 10:30 / upper-left).
    constexpr float lightAngleRadians = -0.78539816f;

    // Warm vintage tube-panel color family.
    inline const juce::Colour chassisDark        { 0xff100f0d };
    inline const juce::Colour panelTop           { 0xff2b2926 };
    inline const juce::Colour panelBottom        { 0xff171614 };
    inline const juce::Colour heroBayTop         { 0xff22201d };
    inline const juce::Colour heroBayBottom      { 0xff181614 };
    inline const juce::Colour recessTop          { 0xff131210 };
    inline const juce::Colour recessBottom       { 0xff0d0c0b };

    inline const juce::Colour controlFill        { 0xff1f1d1a };
    inline const juce::Colour controlFillHover   { 0xff2c2823 };
    inline const juce::Colour controlFillActive  { 0xff332c22 };
    inline const juce::Colour controlBorder      { 0xff524b41 };
    inline const juce::Colour controlBorderHover { 0xff8f7c5e };
    inline const juce::Colour knobBodyDark       { 0xff080807 };
    inline const juce::Colour plateCream         { 0xffe8dec4 };
    inline const juce::Colour switchCream        { 0xffd9cfb8 };

    inline const juce::Colour creamText          { 0xfff4ead0 };
    inline const juce::Colour dimText            { 0xffc6b89e };
    inline const juce::Colour mutedText          { 0xff8d8373 };
    inline const juce::Colour plateInk           { 0xff241e1a };
    inline const juce::Colour plateSubInk        { 0xff493f36 };

    // Single accent (warm brass, <= 10% screen area) + semantic alert (red).
    inline const juce::Colour accentBrass        { 0xffd8ad5e };
    inline const juce::Colour semanticAlert      { 0xffc94c38 };
}

/**
    Hardware-panel look, styled after Fairchild-670-class hybrid tube gear:
    warm graphite-bakelite faceplate, turned black knurled knobs in three
    hierarchy tiers (hero ring dial, standard, utility), warm charcoal hardware
    toolbar controls, and a cream bat-handle bypass switch with status LED.

    The surface is an original EON design that borrows the era's visual
    grammar without reproducing a commercial product's faceplate, logo, or
    artwork.
*/
class TubeCompLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TubeCompLookAndFeel();

    /** Hero ring-dial style used for primary controls (THRESHOLD, RATIO). */
    void setRingDialStyle (juce::Slider* slider, bool shouldBeRingDial);

    /** Sets the printed sweep for a control in degrees (0 = 12 o'clock). */
    void setPrintedSweep (juce::Slider* slider, float startDegrees, float endDegrees);

    void drawRingDial (juce::Graphics&, juce::Rectangle<float> bounds,
                       juce::Point<float> centre, float outerRadius, float angle,
                       float rotaryStartAngle, float rotaryEndAngle, juce::Slider&);

    /** Resolves the sweep for a slider, falling back to the host-provided
        rotary angles when no printed sweep was registered. */
    void getSweep (const juce::Slider&, float rotaryStartAngle, float rotaryEndAngle,
                   float& startRadians, float& endRadians) const;

    void drawPrintedScale (juce::Graphics&, juce::Point<float> centre, float innerRadius,
                           float outerRadius, int numFences, float startRadians,
                           float endRadians, bool numbered, float alpha);

    /** Draws a turned cylindrical bakelite knob sharing the panel's single
        45-degree upper-left light source. */
    void drawTurnedKnob (juce::Graphics&, juce::Point<float> centre, float radius,
                         float pointerAngle, float lightAngle, float rimRatio,
                         bool tallBody, bool highlighted, bool active, bool enabled);

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;

private:
    struct Sweep
    {
        juce::Slider* slider = nullptr;
        float start = 0.0f;
        float end = 0.0f;
    };

    std::array<juce::Slider*, 8> ringDials {};
    std::array<Sweep, 32> sweeps {};
};
