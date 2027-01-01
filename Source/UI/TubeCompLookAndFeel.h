#pragma once

#include <vector>
#include <juce_gui_basics/juce_gui_basics.h>

namespace TubeCompTokens
{
    // Spacing tokens (strict 4px multiples).
    constexpr int space4   = 4;
    constexpr int space8   = 8;
    constexpr int space12  = 12;
    constexpr int space16  = 16;
    constexpr int space24  = 24;
    constexpr int space32  = 32;
    constexpr int labelGap = 4;

    // Corner radii (small controls, meter bezel, faceplate).
    constexpr float radiusSmall  = 3.0f;
    constexpr float radiusMedium = 8.0f;
    constexpr float radiusLarge  = 5.0f;

    // Type scale, in em pixels (nothing on the panel is printed below 12 px).
    constexpr float fontLabel   = 12.0f;
    constexpr float fontValue   = 13.0f;
    constexpr float fontSection = 14.0f;
    constexpr float fontTitle   = 28.0f;

    // Knob body diameters relative to the hero row, and the share of its dial a
    // standard or trim body fills inside the printed ticks.
    constexpr float tierStandard  = 0.62f;
    constexpr float tierTrim      = 0.42f;
    constexpr float knobBodyRatio = 0.72f;
    // A hero dial is its body times heroTickRatio plus room for the numerals.
    constexpr float heroTickRatio = 1.20f;
    constexpr int numeralHeight   = 15;
    constexpr int numeralWidth    = 28;

    // One lamp above and to the left (JUCE angle: 0 = 12 o'clock, clockwise).
    constexpr float lightAngleRadians = -0.78539816f;

    // Rack surround and toolbar.
    inline const juce::Colour chassis          { 0xff1a1d1b };
    inline const juce::Colour controlFill      { 0xff2a2e2b };
    inline const juce::Colour controlFillHover { 0xff363b37 };
    inline const juce::Colour controlFillOn    { 0xff4c534e };
    inline const juce::Colour controlDisabled  { 0xff7b827d };

    // Grey-green hammertone enamel with white engraving filled in.
    inline const juce::Colour enamelLight      { 0xff61706a };
    inline const juce::Colour enamelDark       { 0xff4b5953 };
    inline const juce::Colour legend           { 0xfff7f5ec };

    // Meter face, black phenolic parts and the single red jewel.
    inline const juce::Colour meterFace        { 0xfff4ebd2 };
    inline const juce::Colour meterFaceShade   { 0xffdccda6 };
    inline const juce::Colour meterInk         { 0xff25211a };
    inline const juce::Colour meterRed         { 0xffa62a1c };
    inline const juce::Colour phenolic         { 0xff121312 };
    inline const juce::Colour jewelRed         { 0xffe8311f };

    /** Bundled Jost at an em height in pixels, lightly tracked like engraving. */
    juce::Font panelFont (float emHeight, bool strong = true);
}

/**
    A slider drawn as panel hardware: a fluted knob, or a switch for a choice
    parameter (two positions make a lever, more make a stepped rotary).
    Shift-drag is fine control; clicking a switch throws it.
*/
class PanelSlider : public juce::Slider
{
public:
    PanelSlider();

    /** One legend per position; a lever prints the first below and the second above. */
    void setSwitchPositions (const juce::StringArray& legends, float sweepDegrees = 0.0f);
    bool isSwitch() const noexcept { return ! positions.isEmpty(); }
    bool isLever() const noexcept  { return positions.size() == 2; }
    const juce::StringArray& getPositions() const noexcept { return positions; }

    /** Values printed around a hero knob. */
    void setScaleValues (std::vector<double> values) { scaleValues = std::move (values); }
    const std::vector<double>& getScaleValues() const noexcept { return scaleValues; }

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void focusGained (FocusChangeType) override;

    /** True while focused from the keyboard; a mouse click needs no ring. */
    bool showsFocusRing() const { return focusFromKeyboard && hasKeyboardFocus (true); }

private:
    int positionAt (juce::Point<float>) const;

    juce::StringArray positions;
    std::vector<double> scaleValues;
    juce::Point<float> dragStart;
    bool gestureActive = false;
    bool focusFromKeyboard = false;
};

/**
    Hardware look after 1950s broadcast tube gear: hammertone enamel panel,
    engraved white legends, fluted black bakelite knobs, chrome bat levers and
    chicken-head selectors.

    The surface is an original EON design that borrows the era's visual
    grammar without reproducing a commercial product's faceplate, logo, or
    artwork.
*/
class TubeCompLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TubeCompLookAndFeel();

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

    /** The bypass lever with its pilot jewel. */
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>& area,
                                     const juce::String& sectionName) override;
    juce::Font getAlertWindowTitleFont() override;
    juce::Font getAlertWindowMessageFont() override;
    juce::Font getAlertWindowFont() override;

    juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> screenPos,
                                           juce::Rectangle<int> parentArea) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
};
