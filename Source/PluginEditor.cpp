#include "PluginEditor.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
    using namespace TubeCompTokens;

    constexpr int sectionHeaderHeight = 24;
    constexpr int legendLineHeight = 16;
    constexpr int valueLineHeight = 16;
    constexpr int toolbarHeight = 44;
    constexpr int namePlateHeight = 40;

    // Two procedural tiles for enamel paint variation and fine matte grain,
    // generated once and tiled by the static panel cache.
    const juce::Image& panelCloudTile()
    {
        static const juce::Image tile = []
        {
            juce::Image small (juce::Image::ARGB, 64, 64, true);
            juce::Random random (0x670a1e);
            for (int y = 0; y < 64; ++y)
            {
                for (int x = 0; x < 64; ++x)
                {
                    const float a = random.nextFloat();
                    const bool light = random.nextBool();
                    small.setPixelAt (x, y, (light ? juce::Colours::white
                                                   : juce::Colours::black)
                                                .withAlpha (0.008f + a * 0.024f));
                }
            }

            juce::Image scaled (juce::Image::ARGB, 512, 512, true);
            juce::Graphics g (scaled);
            g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
            g.drawImage (small, juce::Rectangle<float> (0.0f, 0.0f, 512.0f, 512.0f));
            return scaled;
        }();
        return tile;
    }

    const juce::Image& panelGrainTile()
    {
        static const juce::Image tile = []
        {
            juce::Image image (juce::Image::ARGB, 256, 256, true);
            juce::Random random (0x670b0c);
            for (int y = 0; y < 256; ++y)
            {
                for (int x = 0; x < 256; ++x)
                {
                    if (random.nextFloat() > 0.50f)
                        continue;
                    const bool light = random.nextBool();
                    image.setPixelAt (x, y, (light ? juce::Colours::white
                                                   : juce::Colours::black)
                                                .withAlpha (random.nextFloat() * 0.042f));
                }
            }
            return image;
        }();
        return tile;
    }

    struct EditorLayout
    {
        juce::Rectangle<int> toolbar;
        juce::Rectangle<int> face;
        juce::Rectangle<int> heroStrip;
        juce::Rectangle<int> heroGroupFrame;
        juce::Rectangle<int> envelopeGroupArea;
        juce::Rectangle<int> tubeStrip;
        juce::Rectangle<int> utilityStrip;
        juce::Rectangle<int> utilityKnobArea;
        juce::Rectangle<int> utilitySwitchArea;
        juce::Rectangle<int> namePlate;
    };

    EditorLayout makeEditorLayout (juce::Rectangle<int> bounds)
    {
        auto frame = bounds.reduced (space16, space12);
        EditorLayout layout;

        layout.toolbar = frame.removeFromTop (toolbarHeight);
        frame.removeFromTop (space8);
        layout.namePlate = frame.removeFromBottom (namePlateHeight);
        frame.removeFromBottom (space8);
        layout.face = frame;

        // Three deliberate vertical tiers inside the faceplate:
        // 1) Hero Dynamics + GR VU bay (~42%)
        // 2) Tube Stage + Stereo L/R VU bay (~29%)
        // 3) Recessed Utility Trims + 4x2 Mode Matrix (~29%, capped cleanly)
        auto field = layout.face.reduced (space16, space12);
        const int utilityHeight = juce::jlimit (162, 200,
                                                juce::roundToInt (field.getHeight() * 0.26f));
        layout.utilityStrip = field.removeFromBottom (utilityHeight);
        field.removeFromBottom (space12);

        const int remaining = field.getHeight() - space12;
        const int heroHeight = juce::roundToInt (remaining * 0.59f);
        layout.heroStrip = field.removeFromTop (heroHeight);
        field.removeFromTop (space12);
        layout.tubeStrip = field;

        // Split Hero Strip horizontally: framed Hero Group (GR VU + Threshold + Ratio)
        // on the left (~60%), secondary Envelope controls (Attack, Release, Knee) on the right.
        auto heroBody = layout.heroStrip;
        heroBody.removeFromTop (sectionHeaderHeight + space8);
        const int heroGroupWidth = juce::jlimit (500, 860,
                                                 juce::roundToInt (heroBody.getWidth() * 0.59f));
        layout.heroGroupFrame = heroBody.removeFromLeft (heroGroupWidth);
        heroBody.removeFromLeft (space16);
        layout.envelopeGroupArea = heroBody;

        // Split Utility Strip horizontally: 4 trim knobs on the left, 4x2 mode matrix on the right.
        auto utilityBody = layout.utilityStrip.reduced (space16, space12);
        constexpr int switchColumns = 4;
        const int minSwitchBlockWidth = switchColumns * 116 + space12 * (switchColumns - 1);
        const int switchBlockWidth = juce::jmin (utilityBody.getWidth() - 280,
                                                 juce::jmax (minSwitchBlockWidth,
                                                             juce::roundToInt (utilityBody.getWidth() * 0.60f)));
        layout.utilitySwitchArea = utilityBody.removeFromRight (juce::jmax (minSwitchBlockWidth, switchBlockWidth));
        utilityBody.removeFromRight (space16);
        layout.utilityKnobArea = utilityBody;

        return layout;
    }

    /** Places one label + rotary knob (with built-in TextBoxBelow value readout)
        tightly stacked so the label always sits 4 px above the control. */
    void placeKnobCell (juce::Rectangle<int> cell, juce::Slider& slider, juce::Label& label,
                        int targetDialSize, float labelFontSize)
    {
        const int maxDialFromHeight = cell.getHeight() - legendLineHeight - labelGap - valueLineHeight - labelGap;
        const int dialSize = juce::jmax (44, juce::jmin (targetDialSize,
                                                         juce::jmin (cell.getWidth(), maxDialFromHeight)));
        const int sliderHeight = dialSize + labelGap + valueLineHeight;
        const int sliderWidth = juce::jmax (dialSize, juce::jmin (cell.getWidth(), dialSize + space16));
        const int totalHeight = legendLineHeight + labelGap + sliderHeight;

        auto cluster = cell.withSizeKeepingCentre (cell.getWidth(), totalHeight);
        auto labelArea = cluster.removeFromTop (legendLineHeight);
        cluster.removeFromTop (labelGap);

        label.setFont (juce::FontOptions (labelFontSize, juce::Font::bold));
        label.setMinimumHorizontalScale (0.78f);
        label.setBounds (labelArea);
        slider.setBounds (cluster.withSizeKeepingCentre (sliderWidth, sliderHeight));
    }

    void placeKnobRow (juce::Rectangle<int> row,
                       std::initializer_list<std::pair<juce::Slider*, juce::Label*>> controls,
                       int targetDialSize, int gap, float labelFontSize)
    {
        const int count = static_cast<int> (controls.size());
        if (count <= 0)
            return;

        const int usableWidth = juce::jmax (0, row.getWidth() - gap * (count - 1));
        const int baseWidth = usableWidth / count;
        const int extra = usableWidth % count;
        int index = 0;

        for (auto [slider, label] : controls)
        {
            const int cellWidth = baseWidth + (index < extra ? 1 : 0);
            auto cell = row.removeFromLeft (cellWidth);
            placeKnobCell (cell, *slider, *label, targetDialSize, labelFontSize);
            if (++index < count)
                row.removeFromLeft (gap);
        }
    }

    void setupRotary (juce::Slider& slider, juce::Label& label, const juce::String& text,
                      const juce::String& tooltip, juce::Component& parent,
                      float labelFontSize, int decimalPlaces = 2)
    {
        // Add to parent first so setTextBoxStyle() invokes TubeCompLookAndFeel::createSliderTextBox().
        parent.addAndMakeVisible (slider);
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, valueLineHeight);
        slider.setColour (juce::Slider::textBoxTextColourId, dimText);
        slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0x50090807));
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setTooltip (text + " - " + tooltip + " (double-click to reset, Shift-drag for fine control)");
        slider.setNumDecimalPlacesToDisplay (decimalPlaces);
        slider.setWantsKeyboardFocus (true);

        label.setText (text.toUpperCase(), juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, creamText);
        label.setFont (juce::FontOptions (labelFontSize, juce::Font::bold));
        label.setMinimumHorizontalScale (0.78f);
        parent.addAndMakeVisible (label);
    }

    void drawScrew (juce::Graphics& g, juce::Point<float> centre)
    {
        g.setColour (juce::Colours::black.withAlpha (0.68f));
        g.fillEllipse (centre.x - 5.5f, centre.y - 4.5f, 11.0f, 11.0f);
        juce::ColourGradient head (juce::Colour (0xffd8cfbe), centre.x - 3.0f, centre.y - 3.0f,
                                   juce::Colour (0xff524c44), centre.x + 3.5f, centre.y + 3.5f, true);
        g.setGradientFill (head);
        g.fillEllipse (centre.x - 4.5f, centre.y - 4.5f, 9.0f, 9.0f);
        g.setColour (juce::Colours::white.withAlpha (0.32f));
        g.drawEllipse (centre.x - 4.1f, centre.y - 4.1f, 8.2f, 8.2f, 0.8f);
        g.setColour (juce::Colour (0xff141311));
        g.drawLine (centre.x - 3.0f, centre.y - 0.3f, centre.x + 3.0f, centre.y - 0.3f, 1.4f);
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.drawLine (centre.x - 3.0f, centre.y + 0.7f, centre.x + 3.0f, centre.y + 0.7f, 0.7f);
    }

    void drawSectionHeader (juce::Graphics& g, juce::Rectangle<int> header,
                            const juce::String& title, const juce::String& sub,
                            bool accentRule, int leftTextIndent = 0)
    {
        auto r = header.toFloat();
        auto textRow = r.removeFromTop (20.0f);
        auto titleBox = textRow.removeFromLeft (textRow.getWidth() * 0.62f);
        if (leftTextIndent > 0)
            titleBox.removeFromLeft (static_cast<float> (leftTextIndent));

        g.setColour (creamText);
        g.setFont (juce::FontOptions (fontSection, juce::Font::bold));
        g.drawText (title, titleBox, juce::Justification::centredLeft);

        g.setColour (dimText);
        g.setFont (juce::FontOptions (fontCaption, juce::Font::bold));
        g.drawText (sub, textRow, juce::Justification::centredRight);

        g.setColour (accentRule ? accentBrass.withAlpha (0.34f) : controlBorder.withAlpha (0.50f));
        g.fillRect (r.getX(), r.getBottom() - 1.0f, r.getWidth(), 1.0f);
    }

    void placeUtilityControl (juce::Rectangle<int> cell, juce::Label& label, juce::Component& control)
    {
        constexpr int comboHeight = 36; // >= 32px click-target hard gate
        const int stackHeight = legendLineHeight + labelGap + comboHeight;
        auto stack = cell.withSizeKeepingCentre (cell.getWidth(), juce::jmin (cell.getHeight(), stackHeight));

        label.setFont (juce::FontOptions (fontCaption, juce::Font::bold));
        label.setMinimumHorizontalScale (0.78f);
        label.setBounds (stack.removeFromTop (legendLineHeight));
        stack.removeFromTop (labelGap);
        control.setBounds (stack);
    }
}

TubeCompAudioProcessorEditor::TubeCompAudioProcessorEditor (TubeCompAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setOpaque (true);
    setBufferedToImage (false);
    setColour (juce::ResizableWindow::backgroundColourId, chassisDark);
    setLookAndFeel (&lookAndFeel);

    // Dedicated Hero GR meter always tracks gain reduction; L/R pair follows Meter Mode.
    gainReductionMeter.setMeterLabel ("GAIN REDUCTION");
    gainReductionMeter.setDisplayMode (VUMeterComponent::DisplayMode::gainReduction);
    gainReductionMeter.setLevelProvider ([this] { return processorRef.getGainReductionDb(); });

    addAndMakeVisible (leftMeter);
    addAndMakeVisible (rightMeter);
    addAndMakeVisible (gainReductionMeter);

    bypassButton.setWantsKeyboardFocus (true);
    bypassButton.setTooltip ("Latency-compensated hardware bypass");
    addAndMakeVisible (bypassButton);

    meterModeBox.addItemList ({ "Input", "Output", "Gain Reduction" }, 1);
    meterModeBox.setSelectedId (2, juce::dontSendNotification);
    meterModeBox.setWantsKeyboardFocus (true);
    meterModeBox.onChange = [this] { updateMeterMode(); };
    meterModeLabel.setText ("METER MODE", juce::dontSendNotification);
    meterModeLabel.setTooltip ("Stereo L/R VU source: Input, Output, or Gain Reduction");
    meterModeLabel.setJustificationType (juce::Justification::centredLeft);
    meterModeLabel.setColour (juce::Label::textColourId, dimText);
    meterModeLabel.setFont (juce::FontOptions (fontCaption, juce::Font::bold));
    addAndMakeVisible (meterModeLabel);
    addAndMakeVisible (meterModeBox);

    // Unused legacy section labels kept hidden (headers are painted into panelCache).
    compressorSectionLabel.setVisible (false);
    tubeSectionLabel.setVisible (false);

    // Hero Tier (large engraved ring dials): Threshold + Ratio.
    setupRotary (thresholdSlider, thresholdLabel, "Threshold", "Compression onset level", *this, fontLabel, 1);
    setupRotary (ratioSlider, ratioLabel, "Ratio", "Compression slope", *this, fontLabel, 1);
    lookAndFeel.setRingDialStyle (&thresholdSlider, true);
    lookAndFeel.setRingDialStyle (&ratioSlider, true);

    // Standard Tier: Envelope + Tube Stage.
    setupRotary (attackSlider, attackLabel, "Attack", "Envelope rise time", *this, fontLabel, 1);
    setupRotary (releaseSlider, releaseLabel, "Release", "Envelope recovery time", *this, fontLabel, 0);
    setupRotary (kneeSlider, kneeLabel, "Knee", "Soft knee width", *this, fontLabel, 1);

    setupRotary (inputGainSlider, inputGainLabel, "Input", "Drive into compressor and tube stage", *this, fontLabel, 1);
    setupRotary (driveSlider, driveLabel, "Drive", "12AX7 nonlinear gain", *this, fontLabel, 1);
    setupRotary (biasDriveSlider, biasDriveLabel, "Bias Drive", "Cathode operating point", *this, fontLabel, 2);
    setupRotary (harmonicsSlider, harmonicsLabel, "Harmonics", "Odd / even harmonic balance", *this, fontLabel, 2);
    setupRotary (brightnessSlider, brightnessLabel, "Brightness", "Post-tube high-frequency tilt", *this, fontLabel, 2);

    // Utility Tier: Trims & Detector Filters.
    setupRotary (mixSlider, mixLabel, "Mix", "Dry / wet parallel blend", *this, fontCaption, 2);
    setupRotary (outputGainSlider, outputGainLabel, "Output", "Final makeup gain", *this, fontCaption, 1);
    setupRotary (lookAheadSlider, lookAheadLabel, "Look Ahead", "Predictive detector delay (feedforward only)", *this, fontCaption, 1);
    setupRotary (sidechainHPFSlider, sidechainHPFLabel, "S-Chain HPF", "Sidechain high-pass filter", *this, fontCaption, 0);

    auto configureUtilityCombo = [this] (juce::ComboBox& box, juce::Label& label,
                                         const juce::String& title, const juce::String& tip,
                                         const juce::StringArray& items)
    {
        box.addItemList (items, 1);
        box.setWantsKeyboardFocus (true);
        box.setTooltip (tip);
        addAndMakeVisible (box);

        label.setText (title.toUpperCase(), juce::dontSendNotification);
        label.setTooltip (tip);
        label.setJustificationType (juce::Justification::centredLeft);
        label.setColour (juce::Label::textColourId, dimText);
        label.setFont (juce::FontOptions (fontCaption, juce::Font::bold));
        addAndMakeVisible (label);
    };

    configureUtilityCombo (oversampleBox, oversampleLabel, "O/Sample",
                           "Linear-phase FIR oversampling rate", { "1x", "2x", "4x", "8x" });
    configureUtilityCombo (circuitModelBox, circuitModelLabel, "Circuit",
                           "Fast waveshaper or WDF 12AX7 triode model", { "Fast", "Tube (WDF)" });
    configureUtilityCombo (topologyBox, topologyLabel, "Detector",
                           "Feedforward or causal vari-mu feedback detector", { "Feedforward", "Feedback" });
    configureUtilityCombo (timeConstantBox, timeConstantLabel, "Time Const",
                           "Fairchild time constant 1-6, or Custom Attack/Release",
                           { "Custom", "1", "2", "3", "4", "5", "6" });
    configureUtilityCombo (linkModeBox, linkModeLabel, "Link",
                           "Stereo detector linking: L/R, Linked, or Lat/Ver (M/S)",
                           { "Left/Right", "Linked", "Lat/Ver" });
    configureUtilityCombo (transformerBox, transformerLabel, "Iron",
                           "Output transformer stage: LF weight, odd core saturation, HF rolloff",
                           { "Off", "On" });

    auto& apvts = processorRef.apvts;
    thresholdAttachment    = std::make_unique<SliderAttachment> (apvts, ParamIDs::threshold, thresholdSlider);
    ratioAttachment        = std::make_unique<SliderAttachment> (apvts, ParamIDs::ratio, ratioSlider);
    attackAttachment       = std::make_unique<SliderAttachment> (apvts, ParamIDs::attack, attackSlider);
    releaseAttachment      = std::make_unique<SliderAttachment> (apvts, ParamIDs::release, releaseSlider);
    kneeAttachment         = std::make_unique<SliderAttachment> (apvts, ParamIDs::knee, kneeSlider);
    lookAheadAttachment    = std::make_unique<SliderAttachment> (apvts, ParamIDs::lookAhead, lookAheadSlider);
    sidechainHPFAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::sidechainHPF, sidechainHPFSlider);

    inputGainAttachment    = std::make_unique<SliderAttachment> (apvts, ParamIDs::inputGain, inputGainSlider);
    outputGainAttachment   = std::make_unique<SliderAttachment> (apvts, ParamIDs::outputGain, outputGainSlider);
    driveAttachment        = std::make_unique<SliderAttachment> (apvts, ParamIDs::drive, driveSlider);
    harmonicsAttachment    = std::make_unique<SliderAttachment> (apvts, ParamIDs::harmonics, harmonicsSlider);
    brightnessAttachment   = std::make_unique<SliderAttachment> (apvts, ParamIDs::brightness, brightnessSlider);
    mixAttachment          = std::make_unique<SliderAttachment> (apvts, ParamIDs::mix, mixSlider);
    biasDriveAttachment    = std::make_unique<SliderAttachment> (apvts, ParamIDs::biasDrive, biasDriveSlider);

    oversampleAttachment   = std::make_unique<ComboBoxAttachment> (apvts, ParamIDs::oversample, oversampleBox);
    circuitModelAttachment = std::make_unique<ComboBoxAttachment> (apvts, ParamIDs::circuitModel, circuitModelBox);
    topologyAttachment     = std::make_unique<ComboBoxAttachment> (apvts, ParamIDs::topology, topologyBox);
    timeConstantAttachment = std::make_unique<ComboBoxAttachment> (apvts, ParamIDs::timeConstant, timeConstantBox);
    linkModeAttachment     = std::make_unique<ComboBoxAttachment> (apvts, ParamIDs::linkMode, linkModeBox);
    transformerAttachment  = std::make_unique<ComboBoxAttachment> (apvts, ParamIDs::transformer, transformerBox);
    bypassAttachment       = std::make_unique<ButtonAttachment> (apvts, ParamIDs::bypass, bypassButton);

    // Explicit unit-aware value formatting on every knob so label, unit, and
    // value are all readable at rest and editable by typing.
    auto setUnitFormat = [] (juce::Slider& s, const juce::String& suffix, int decimals,
                             double minVal, double maxVal, bool showPlus = false)
    {
        s.textFromValueFunction = [suffix, decimals, showPlus] (double v)
        {
            const juce::String sign = (showPlus && v > 0.05) ? "+" : "";
            return sign + juce::String (v, decimals) + suffix;
        };
        s.valueFromTextFunction = [minVal, maxVal] (const juce::String& t)
        {
            return juce::jlimit (minVal, maxVal, t.getDoubleValue());
        };
        s.updateText();
    };
    auto setPercentFormat = [] (juce::Slider& s)
    {
        s.textFromValueFunction = [] (double v)
        {
            return juce::String (juce::roundToInt (v * 100.0)) + "%";
        };
        s.valueFromTextFunction = [] (const juce::String& t)
        {
            return juce::jlimit (0.0, 1.0, t.getDoubleValue() / 100.0);
        };
        s.updateText();
    };

    setUnitFormat (thresholdSlider, " dB", 1, -60.0, 0.0);
    setUnitFormat (ratioSlider, ":1", 1, 1.0, 20.0);
    setUnitFormat (attackSlider, " ms", 1, 0.1, 100.0);
    setUnitFormat (releaseSlider, " ms", 0, 10.0, 1000.0);
    setUnitFormat (kneeSlider, " dB", 1, 0.0, 24.0);
    setUnitFormat (inputGainSlider, " dB", 1, -24.0, 24.0, true);
    setUnitFormat (driveSlider, " dB", 1, 0.0, 24.0);
    setUnitFormat (outputGainSlider, " dB", 1, -24.0, 24.0, true);
    setUnitFormat (lookAheadSlider, " ms", 1, 0.0, 20.0);
    setUnitFormat (sidechainHPFSlider, " Hz", 0, 20.0, 500.0);
    setPercentFormat (mixSlider);
    setPercentFormat (harmonicsSlider);
    setPercentFormat (brightnessSlider);
    setPercentFormat (biasDriveSlider);

    // Toolbar controls (warm panel palette, >= 36px height).
    presetPrevButton.setTooltip ("Previous factory preset");
    presetNextButton.setTooltip ("Next factory preset");
    undoButton.setTooltip ("Undo last parameter change");
    redoButton.setTooltip ("Redo parameter change");
    abButton.setTooltip ("Compare A/B parameter states");

    presetPrevButton.onClick = [this]
    {
        const int next = juce::jlimit (0, processorRef.getNumPrograms() - 1,
                                       getDisplayedProgram() - 1);
        if (next != getDisplayedProgram())
            processorRef.setCurrentProgram (next);
    };
    presetNextButton.onClick = [this]
    {
        const int next = juce::jlimit (0, processorRef.getNumPrograms() - 1,
                                       getDisplayedProgram() + 1);
        if (next != getDisplayedProgram())
            processorRef.setCurrentProgram (next);
    };

    presetNameLabel.setText (processorRef.getProgramName (getDisplayedProgram()), juce::dontSendNotification);
    presetNameLabel.setJustificationType (juce::Justification::centred);
    presetNameLabel.setColour (juce::Label::textColourId, creamText);
    presetNameLabel.setFont (juce::FontOptions (fontSection, juce::Font::bold));

    undoButton.onClick = [this]
    {
        if (undoStack.empty())
            return;
        auto state = undoStack.back();
        undoStack.pop_back();
        redoStack.push_back (processorRef.apvts.copyState());
        applyRestoredState (state);
    };
    redoButton.onClick = [this]
    {
        if (redoStack.empty())
            return;
        auto state = redoStack.back();
        redoStack.pop_back();
        undoStack.push_back (processorRef.apvts.copyState());
        applyRestoredState (state);
    };

    abButton.setClickingTogglesState (true);
    abButton.onClick = [this]
    {
        auto current = processorRef.apvts.copyState();
        if (activeAB == 0)
        {
            abSnapshotA = current;
            activeAB = 1;
            if (abSnapshotB.isValid())
                applyRestoredState (abSnapshotB);
        }
        else
        {
            abSnapshotB = current;
            activeAB = 0;
            if (abSnapshotA.isValid())
                applyRestoredState (abSnapshotA);
        }
        abButton.setButtonText (activeAB == 0 ? "A/B" : "B/A");
    };

    sizeBox.addItemList ({ "90%", "100%", "110%", "125%" }, 1);
    sizeBox.setSelectedId (2, juce::dontSendNotification); // matches initial 1180x820 (100%)
    sizeBox.setWantsKeyboardFocus (true);
    sizeBox.setTooltip ("Window scale");
    sizeBox.onChange = [this]
    {
        static const std::array<juce::Point<int>, 4> sizes {{
            { 1062, 738 }, { 1180, 820 }, { 1298, 902 }, { 1475, 1025 }
        }};
        const int index = juce::jlimit (0, 3, sizeBox.getSelectedItemIndex());
        setSize (sizes[static_cast<size_t> (index)].x, sizes[static_cast<size_t> (index)].y);
    };
    sizeLabel.setText ("SCALE", juce::dontSendNotification);
    sizeLabel.setJustificationType (juce::Justification::centredRight);
    sizeLabel.setColour (juce::Label::textColourId, dimText);
    sizeLabel.setFont (juce::FontOptions (fontCaption, juce::Font::bold));

    for (auto* b : { &presetPrevButton, &presetNextButton, &undoButton, &redoButton, &abButton })
    {
        b->setWantsKeyboardFocus (true);
        addAndMakeVisible (*b);
    }
    undoButton.setEnabled (false);
    redoButton.setEnabled (false);
    addAndMakeVisible (presetNameLabel);
    addAndMakeVisible (sizeBox);
    addAndMakeVisible (sizeLabel);

    lastCommittedState = processorRef.apvts.copyState();
    juce::Component* undoSources[] = {
        &thresholdSlider, &ratioSlider, &attackSlider, &releaseSlider, &kneeSlider,
        &lookAheadSlider, &sidechainHPFSlider, &inputGainSlider, &outputGainSlider,
        &driveSlider, &harmonicsSlider, &brightnessSlider, &mixSlider, &biasDriveSlider,
        &oversampleBox, &circuitModelBox, &topologyBox, &timeConstantBox, &linkModeBox,
        &transformerBox, &bypassButton
    };
    for (auto* c : undoSources)
        c->addMouseListener (this, false);
    for (auto* parameter : processorRef.getParameters())
        if (auto* withID = dynamic_cast<juce::AudioProcessorParameterWithID*> (parameter))
            processorRef.apvts.addParameterListener (withID->paramID, this);

    bypassButton.onClick = [this]
    {
        commitGestureTransaction();
        repaint();
    };
    timeConstantBox.onChange = [this]
    {
        commitGestureTransaction();
        updateTimeConstantDimming();
    };
    topologyBox.onChange = [this]
    {
        commitGestureTransaction();
        updateLookAheadDimming();
    };

    auto addDoubleClickReset = [this] (juce::Slider& slider, const juce::String& paramID)
    {
        if (auto* parameter = processorRef.apvts.getParameter (paramID))
            slider.setDoubleClickReturnValue (true, parameter->convertFrom0to1 (parameter->getDefaultValue()));
    };
    addDoubleClickReset (thresholdSlider, ParamIDs::threshold);
    addDoubleClickReset (ratioSlider, ParamIDs::ratio);
    addDoubleClickReset (attackSlider, ParamIDs::attack);
    addDoubleClickReset (releaseSlider, ParamIDs::release);
    addDoubleClickReset (kneeSlider, ParamIDs::knee);
    addDoubleClickReset (lookAheadSlider, ParamIDs::lookAhead);
    addDoubleClickReset (sidechainHPFSlider, ParamIDs::sidechainHPF);
    addDoubleClickReset (inputGainSlider, ParamIDs::inputGain);
    addDoubleClickReset (outputGainSlider, ParamIDs::outputGain);
    addDoubleClickReset (driveSlider, ParamIDs::drive);
    addDoubleClickReset (harmonicsSlider, ParamIDs::harmonics);
    addDoubleClickReset (brightnessSlider, ParamIDs::brightness);
    addDoubleClickReset (mixSlider, ParamIDs::mix);
    addDoubleClickReset (biasDriveSlider, ParamIDs::biasDrive);

    for (auto* slider : { &thresholdSlider, &ratioSlider, &attackSlider, &releaseSlider,
                          &kneeSlider, &lookAheadSlider, &sidechainHPFSlider, &inputGainSlider,
                          &outputGainSlider, &driveSlider, &harmonicsSlider, &brightnessSlider,
                          &mixSlider, &biasDriveSlider })
        lookAndFeel.setPrintedSweep (slider, -150.0f, 150.0f);

    updateTimeConstantDimming();
    updateLookAheadDimming();
    updateMeterMode();
    startTimerHz (15);

    readoutMap = {
        { &thresholdSlider, "Threshold" }, { &ratioSlider, "Ratio" },
        { &attackSlider, "Attack" }, { &releaseSlider, "Release" },
        { &kneeSlider, "Knee" }, { &lookAheadSlider, "Look-Ahead" },
        { &sidechainHPFSlider, "Sidechain HPF" }, { &inputGainSlider, "Input" },
        { &outputGainSlider, "Output" }, { &driveSlider, "Drive" },
        { &harmonicsSlider, "Harmonics" }, { &brightnessSlider, "Brightness" },
        { &mixSlider, "Mix" }, { &biasDriveSlider, "Bias Drive" }
    };
    readoutComboMap = {
        { &oversampleBox, "Oversampling" }, { &circuitModelBox, "Circuit Model" },
        { &topologyBox, "Detector Mode" }, { &timeConstantBox, "Time Constant" },
        { &linkModeBox, "Link" }, { &transformerBox, "Output Iron" },
        { &meterModeBox, "Meter Mode" }
    };

    setResizable (true, true);
    setResizeLimits (980, 738, 1600, 1120);
    setSize (1180, 820);
}

TubeCompAudioProcessorEditor::~TubeCompAudioProcessorEditor()
{
    stopTimer();
    for (auto* parameter : processorRef.getParameters())
        if (auto* withID = dynamic_cast<juce::AudioProcessorParameterWithID*> (parameter))
            processorRef.apvts.removeParameterListener (withID->paramID, this);
    setLookAndFeel (nullptr);
}

int TubeCompAudioProcessorEditor::getDisplayedProgram() const
{
    return processorRef.getCurrentProgram();
}

void TubeCompAudioProcessorEditor::applyRestoredState (const juce::ValueTree& state)
{
    if (! state.isValid())
        return;
    programmaticChange = true;
    processorRef.apvts.replaceState (state);
}

void TubeCompAudioProcessorEditor::updateTimeConstantDimming()
{
    const bool customTiming = timeConstantBox.getSelectedItemIndex() == 0;
    attackSlider.setEnabled (customTiming);
    releaseSlider.setEnabled (customTiming);
    const auto alpha = customTiming ? 1.0f : 0.38f;
    attackLabel.setAlpha (alpha);
    releaseLabel.setAlpha (alpha);
}

void TubeCompAudioProcessorEditor::updateLookAheadDimming()
{
    const bool feedForward = topologyBox.getSelectedItemIndex() == 0;
    lookAheadSlider.setEnabled (feedForward);
    lookAheadLabel.setAlpha (feedForward ? 1.0f : 0.38f);
}

void TubeCompAudioProcessorEditor::updateMeterMode()
{
    const int mode = meterModeBox.getSelectedItemIndex();
    if (mode == 0)
    {
        leftMeter.setMeterLabel ("L IN");
        rightMeter.setMeterLabel ("R IN");
        leftMeter.setDisplayMode (VUMeterComponent::DisplayMode::level);
        rightMeter.setDisplayMode (VUMeterComponent::DisplayMode::level);
        leftMeter.setLevelProvider ([this] { return processorRef.getInputLevelDb (0); });
        rightMeter.setLevelProvider ([this] { return processorRef.getInputLevelDb (1); });
        return;
    }

    if (mode == 1)
    {
        leftMeter.setMeterLabel ("L OUT");
        rightMeter.setMeterLabel ("R OUT");
        leftMeter.setDisplayMode (VUMeterComponent::DisplayMode::level);
        rightMeter.setDisplayMode (VUMeterComponent::DisplayMode::level);
        leftMeter.setLevelProvider ([this] { return processorRef.getOutputLevelDb (0); });
        rightMeter.setLevelProvider ([this] { return processorRef.getOutputLevelDb (1); });
        return;
    }

    leftMeter.setMeterLabel ("GR L");
    rightMeter.setMeterLabel ("GR R");
    leftMeter.setDisplayMode (VUMeterComponent::DisplayMode::gainReduction);
    rightMeter.setDisplayMode (VUMeterComponent::DisplayMode::gainReduction);
    leftMeter.setLevelProvider ([this] { return processorRef.getChannelGainReductionDb (0); });
    rightMeter.setLevelProvider ([this] { return processorRef.getChannelGainReductionDb (1); });
}

void TubeCompAudioProcessorEditor::updateReadout (juce::Component* source)
{
    auto show = [this] (const juce::String& name, const juce::String& value)
    {
        readoutText = name + ": " + value;
        repaint();
    };

    if (auto* slider = dynamic_cast<juce::Slider*> (source))
    {
        const auto entry = std::find_if (readoutMap.begin(), readoutMap.end(),
                                         [slider] (const auto& e) { return e.first == slider; });
        if (entry != readoutMap.end())
            show (entry->second, slider->getTextFromValue (slider->getValue()));
        return;
    }
    if (auto* combo = dynamic_cast<juce::ComboBox*> (source))
    {
        const auto entry = std::find_if (readoutComboMap.begin(), readoutComboMap.end(),
                                         [combo] (const auto& e) { return e.first == combo; });
        if (entry != readoutComboMap.end())
            show (entry->second, combo->getText());
        return;
    }
}

void TubeCompAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    if (e.eventComponent != nullptr || e.originalComponent != nullptr)
    {
        gesturePreState = processorRef.apvts.copyState();
        gestureTracked = true;
    }
}

void TubeCompAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    triggerAsyncUpdate();
}

void TubeCompAudioProcessorEditor::mouseEnter (const juce::MouseEvent& e)
{
    updateReadout (e.eventComponent != nullptr ? e.eventComponent : e.originalComponent);
}

void TubeCompAudioProcessorEditor::mouseExit (const juce::MouseEvent&)
{
    readoutText.clear();
    repaint();
}

void TubeCompAudioProcessorEditor::parameterChanged (const juce::String&, float)
{
    triggerAsyncUpdate();
}

void TubeCompAudioProcessorEditor::handleAsyncUpdate()
{
    updateTimeConstantDimming();
    updateLookAheadDimming();
    commitGestureTransaction();
    repaint();
}

void TubeCompAudioProcessorEditor::commitGestureTransaction()
{
    auto current = processorRef.apvts.copyState();

    if (! lastCommittedState.isValid())
        lastCommittedState = current;

    if (current.isEquivalentTo (lastCommittedState))
    {
        programmaticChange = false;
        gesturePreState = juce::ValueTree();
        gestureTracked = false;
        return;
    }

    if (programmaticChange)
    {
        programmaticChange = false;
        lastCommittedState = current;
        gesturePreState = juce::ValueTree();
        gestureTracked = false;
        return;
    }

    auto pre = gesturePreState.isValid() ? gesturePreState : lastCommittedState;
    if (pre.isEquivalentTo (current))
    {
        lastCommittedState = current;
        gesturePreState = juce::ValueTree();
        gestureTracked = false;
        return;
    }

    undoStack.push_back (pre);
    if (undoStack.size() > static_cast<size_t> (maxUndoDepth))
        undoStack.pop_front();
    redoStack.clear();

    lastCommittedState = current;
    gesturePreState = juce::ValueTree();
    gestureTracked = false;
}

void TubeCompAudioProcessorEditor::timerCallback()
{
    const float wantedScale = getPeer() != nullptr
        ? juce::jlimit (1.0f, 3.0f, static_cast<float> (getPeer()->getPlatformScaleFactor()))
        : 1.0f;
    if (std::abs (wantedScale - panelCacheScale) > 0.01f)
        rebuildPanelCache();

    const auto programName = processorRef.getProgramName (getDisplayedProgram());
    if (presetNameLabel.getText() != programName)
        presetNameLabel.setText (programName, juce::dontSendNotification);

    undoButton.setEnabled (! undoStack.empty());
    redoButton.setEnabled (! redoStack.empty());
    repaint();
}

void TubeCompAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (panelCache.isValid())
        g.drawImage (panelCache, getLocalBounds().toFloat());
    else
        paintPanel (g);

    const auto layout = makeEditorLayout (getLocalBounds());
    const bool bypassed = bypassButton.getToggleState();

    // Live pilot status jewel (left of DYNAMICS title) & bypass badge.
    {
        auto statusArea = layout.heroStrip.withHeight (20);
        const float ledR = 4.0f;
        const auto ledPos = juce::Point<float> (static_cast<float> (statusArea.getX() + 6),
                                                static_cast<float> (statusArea.getCentreY()));
        const auto lampCol = bypassed ? semanticAlert : accentBrass;
        g.setColour (lampCol.withAlpha (0.28f));
        g.fillEllipse (ledPos.x - ledR * 2.0f, ledPos.y - ledR * 2.0f, ledR * 4.0f, ledR * 4.0f);
        g.setColour (lampCol);
        g.fillEllipse (ledPos.x - ledR, ledPos.y - ledR, ledR * 2.0f, ledR * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.60f));
        g.fillEllipse (ledPos.x - ledR * 0.45f, ledPos.y - ledR * 0.55f, ledR * 0.6f, ledR * 0.5f);

        if (bypassed)
        {
            auto badge = juce::Rectangle<float> (static_cast<float> (statusArea.getX() + 188),
                                                 static_cast<float> (statusArea.getY() + 1),
                                                 78.0f, 18.0f);
            g.setColour (semanticAlert.withAlpha (0.92f));
            g.fillRoundedRectangle (badge, radiusSmall);
            g.setColour (creamText);
            g.setFont (juce::FontOptions (fontCaption, juce::Font::bold));
            g.drawText ("BYPASSED", badge, juce::Justification::centred);
        }
    }

    // Live hover readout (or model spec at rest) on the right side of the cream nameplate.
    {
        auto plate = layout.namePlate.toFloat().reduced (static_cast<float> (space16), 0.0f);
        auto rightSlot = plate.removeFromRight (plate.getWidth() * 0.34f);
        g.setFont (juce::FontOptions (fontCaption, juce::Font::bold));
        if (readoutText.isNotEmpty())
        {
            auto pill = rightSlot.withSizeKeepingCentre (juce::jmin (rightSlot.getWidth(), 220.0f), 24.0f);
            g.setColour (plateInk);
            g.fillRoundedRectangle (pill, radiusSmall);
            g.setColour (accentBrass);
            g.drawFittedText (readoutText, pill.reduced (8.0f, 0.0f).toNearestInt(),
                              juce::Justification::centred, 1);
        }
        else
        {
            g.setColour (plateSubInk);
            g.drawFittedText ("CLASS-A 12AX7  /  DUAL-MONO", rightSlot.toNearestInt(),
                              juce::Justification::centredRight, 1);
        }
    }
}

void TubeCompAudioProcessorEditor::paintPanel (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    if (bounds.isEmpty())
        return;

    const auto layout = makeEditorLayout (getLocalBounds());

    // Outer dark chassis surround.
    g.setColour (chassisDark);
    g.fillAll();

    // Recessed preset display well in the toolbar so the preset name reads as
    // a warm integrated hardware readout.
    {
        auto pBounds = presetNameLabel.getBounds().toFloat();
        if (! pBounds.isEmpty())
        {
            g.setColour (recessBottom);
            g.fillRoundedRectangle (pBounds, radiusSmall);
            g.setColour (controlBorder.withAlpha (0.75f));
            g.drawRoundedRectangle (pBounds.reduced (0.5f), radiusSmall, 1.0f);
        }
    }

    // Main graphite-enamel faceplate.
    auto face = layout.face.toFloat();
    juce::ColourGradient panelGrad (panelTop, face.getX(), face.getY(),
                                    panelBottom, face.getX(), face.getBottom(), false);
    g.setGradientFill (panelGrad);
    g.fillRoundedRectangle (face, radiusLarge);

    g.saveState();
    g.reduceClipRegion (face.toNearestInt());

    // Subtle framed Hero Dynamics Bay (VU + Threshold + Ratio) with consistent
    // top-left light bevel so the primary controls immediately stand out.
    {
        auto heroBox = layout.heroGroupFrame.toFloat();
        juce::ColourGradient heroGrad (heroBayTop, heroBox.getX(), heroBox.getY(),
                                       heroBayBottom, heroBox.getX(), heroBox.getBottom(), false);
        g.setGradientFill (heroGrad);
        g.fillRoundedRectangle (heroBox, radiusMedium);

        // Top-left subtle catch-light + dark bottom-right edge.
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (heroBox.reduced (0.5f), radiusMedium, 1.0f);
        g.setColour (accentBrass.withAlpha (0.24f));
        g.drawLine (heroBox.getX() + radiusMedium, heroBox.getY() + 1.0f,
                    heroBox.getRight() - radiusMedium, heroBox.getY() + 1.0f, 1.2f);
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.drawRoundedRectangle (heroBox.expanded (0.5f), radiusMedium, 1.2f);
    }

    // Recessed lower Utility & Mode bay (sunk plate with upper lip shadow).
    {
        auto recess = layout.utilityStrip.toFloat();
        juce::ColourGradient recessGrad (recessTop, recess.getX(), recess.getY(),
                                         recessBottom, recess.getX(), recess.getBottom(), false);
        g.setGradientFill (recessGrad);
        g.fillRoundedRectangle (recess, radiusMedium);

        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.drawRoundedRectangle (recess, radiusMedium, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.09f));
        g.drawLine (recess.getX() + radiusMedium, recess.getBottom() - 1.0f,
                    recess.getRight() - radiusMedium, recess.getBottom() - 1.0f, 1.0f);

        // Vertical divider between Utility Knobs and 4x2 Mode Matrix.
        const float divX = static_cast<float> (layout.utilityKnobArea.getRight() + space8);
        g.setColour (controlBorder.withAlpha (0.45f));
        g.drawLine (divX, recess.getY() + static_cast<float> (space12),
                    divX, recess.getBottom() - static_cast<float> (space12), 1.0f);
    }

    // Paint tooth (cloud + fine matte enamel grain) and soft upper-left lamp sheen.
    g.setTiledImageFill (panelCloudTile(), 0, 0, 1.0f);
    g.fillRect (face);
    g.setTiledImageFill (panelGrainTile(), 0, 0, 1.0f);
    g.fillRect (face);

    {
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.045f),
                                    face.getX() + face.getWidth() * 0.14f, face.getY(),
                                    juce::Colours::transparentWhite,
                                    face.getRight(), face.getBottom(), true);
        g.setGradientFill (sheen);
        g.fillRect (face);
    }

    g.restoreState();

    // Faceplate outer bevel (lit top-left, shaded bottom-right).
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawRoundedRectangle (face, radiusLarge, 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.11f));
    g.drawRoundedRectangle (face.reduced (1.5f), radiusLarge - 1.0f, 1.0f);

    // Corner chassis screws.
    drawScrew (g, { 10.0f, 10.0f });
    drawScrew (g, { bounds.getWidth() - 10.0f, 10.0f });
    drawScrew (g, { 10.0f, bounds.getHeight() - 10.0f });
    drawScrew (g, { bounds.getWidth() - 10.0f, bounds.getHeight() - 10.0f });

    // Engraved section headers for the two primary processing tiers.
    drawSectionHeader (g, layout.heroStrip.withHeight (sectionHeaderHeight),
                       "DYNAMICS  /  VARI-MU", "HERO COMPRESSION  &  ENVELOPE", true, 18);
    drawSectionHeader (g, layout.tubeStrip.withHeight (sectionHeaderHeight),
                       "TUBE STAGE  /  12AX7", "STEREO METERING  &  HARMONIC COLOR", false);

    // Cream bottom nameplate carrying the EON product identity.
    {
        auto plate = layout.namePlate.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.50f));
        g.fillRoundedRectangle (plate.translated (1.5f, 2.0f), radiusSmall);
        juce::ColourGradient plateGrad (plateCream, plate.getX(), plate.getY(),
                                        plateCream.darker (0.14f), plate.getX(), plate.getBottom(), false);
        g.setGradientFill (plateGrad);
        g.fillRoundedRectangle (plate, radiusSmall);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawRoundedRectangle (plate, radiusSmall, 1.0f);

        auto plateText = plate.reduced (static_cast<float> (space16), 0.0f);
        g.setColour (plateInk);
        g.setFont (juce::FontOptions (fontTitle, juce::Font::italic | juce::Font::bold));
        g.drawText ("EON-Vari mu DSP", plateText.removeFromLeft (plateText.getWidth() * 0.36f),
                    juce::Justification::centredLeft);

        g.setColour (plateSubInk);
        g.setFont (juce::FontOptions (fontCaption, juce::Font::bold));
        g.drawText ("VARIABLE-MU  /  MODEL EON-670",
                    plateText.removeFromLeft (plateText.getWidth() * 0.48f),
                    juce::Justification::centred);
    }
}

void TubeCompAudioProcessorEditor::rebuildPanelCache()
{
    if (getWidth() <= 0 || getHeight() <= 0)
        return;

    float scale = 1.0f;
    if (auto* peer = getPeer())
        scale = juce::jlimit (1.0f, 3.0f, static_cast<float> (peer->getPlatformScaleFactor()));

    panelCache = juce::Image (juce::Image::ARGB,
                              juce::roundToInt (getWidth() * scale),
                              juce::roundToInt (getHeight() * scale), true);
    juce::Graphics g (panelCache);
    g.addTransform (juce::AffineTransform::scale (scale));
    paintPanel (g);
    panelCacheScale = scale;
}

void TubeCompAudioProcessorEditor::resized()
{
    const auto layout = makeEditorLayout (getLocalBounds());

    // 1. Toolbar (36 px tall controls, all >= 32px click target).
    {
        auto tb = layout.toolbar.reduced (0, space4);
        presetPrevButton.setBounds (tb.removeFromLeft (36));
        tb.removeFromLeft (space4);
        presetNextButton.setBounds (tb.removeFromLeft (36));
        tb.removeFromLeft (space8);
        presetNameLabel.setBounds (tb.removeFromLeft (220));
        tb.removeFromLeft (space16);

        undoButton.setBounds (tb.removeFromLeft (68));
        tb.removeFromLeft (space4);
        redoButton.setBounds (tb.removeFromLeft (68));
        tb.removeFromLeft (space8);
        abButton.setBounds (tb.removeFromLeft (56));

        auto rightZone = tb.removeFromRight (144);
        sizeBox.setBounds (rightZone.removeFromRight (88));
        rightZone.removeFromRight (space8);
        sizeLabel.setBounds (rightZone);
    }

    // 2. Hero Group (GR VU + Hero THRESHOLD + Hero RATIO).
    {
        auto heroInner = layout.heroGroupFrame.reduced (space16, space8);
        const int heroMeterWidth = juce::jlimit (188, 320,
                                                 juce::roundToInt (heroInner.getWidth() * 0.37f));
        const int heroMeterHeight = juce::jmin (heroInner.getHeight() - space8,
                                                juce::roundToInt (heroMeterWidth * 0.76f));
        gainReductionMeter.setBounds (heroInner.removeFromLeft (heroMeterWidth)
                                          .withSizeKeepingCentre (heroMeterWidth, heroMeterHeight));
        heroInner.removeFromLeft (space16);

        const int heroDialSize = juce::jlimit (132, 232,
                                               juce::jmin ((heroInner.getWidth() - space12) / 2,
                                                           heroInner.getHeight() - legendLineHeight - valueLineHeight - labelGap * 2));
        placeKnobRow (heroInner,
                      { { &thresholdSlider, &thresholdLabel },
                        { &ratioSlider, &ratioLabel } },
                      heroDialSize, space12, fontLabel);
    }

    // 3. Secondary Envelope Sub-Group (Attack, Release, Knee — Standard Tier).
    {
        const int stdDialSize = juce::jlimit (88, 152,
                                              juce::roundToInt (layout.envelopeGroupArea.getWidth() / 3.0f * 0.78f));
        placeKnobRow (layout.envelopeGroupArea,
                      { { &attackSlider, &attackLabel },
                        { &releaseSlider, &releaseLabel },
                        { &kneeSlider, &kneeLabel } },
                      stdDialSize, space12, fontLabel);
    }

    // 4. Tier 2 — Tube Stage (Stereo L/R VU pair + 5 Standard Tier Knobs).
    {
        auto tubeBody = layout.tubeStrip;
        tubeBody.removeFromTop (sectionHeaderHeight + space8);

        const int pairWidth = juce::jlimit (276, 460,
                                            juce::roundToInt (tubeBody.getWidth() * 0.31f));
        auto meterPair = tubeBody.removeFromLeft (pairWidth);
        const int eachMeterW = (meterPair.getWidth() - space8) / 2;
        const int eachMeterH = juce::jmin (meterPair.getHeight() - space4,
                                           juce::roundToInt (eachMeterW * 0.80f));
        leftMeter.setBounds (meterPair.removeFromLeft (eachMeterW)
                                 .withSizeKeepingCentre (eachMeterW, eachMeterH));
        meterPair.removeFromLeft (space8);
        rightMeter.setBounds (meterPair.withSizeKeepingCentre (eachMeterW, eachMeterH));

        tubeBody.removeFromLeft (space16);

        const int tubeDialSize = juce::jlimit (88, 144,
                                               juce::jmin (tubeBody.getWidth() / 5 - space12,
                                                           tubeBody.getHeight() - legendLineHeight - valueLineHeight - labelGap * 2));
        placeKnobRow (tubeBody,
                      { { &inputGainSlider, &inputGainLabel },
                        { &driveSlider, &driveLabel },
                        { &biasDriveSlider, &biasDriveLabel },
                        { &harmonicsSlider, &harmonicsLabel },
                        { &brightnessSlider, &brightnessLabel } },
                      tubeDialSize, space12, fontLabel);
    }

    // 5. Tier 3 — Recessed Utility & Mode Bay.
    {
        const int utilDialSize = juce::jlimit (64, 96,
                                               juce::roundToInt (layout.utilityKnobArea.getWidth() / 4.0f * 0.76f));
        placeKnobRow (layout.utilityKnobArea,
                      { { &mixSlider, &mixLabel },
                        { &outputGainSlider, &outputGainLabel },
                        { &lookAheadSlider, &lookAheadLabel },
                        { &sidechainHPFSlider, &sidechainHPFLabel } },
                      utilDialSize, space8, fontCaption);

        struct SwitchCell
        {
            juce::Label* label = nullptr;
            juce::Component* control = nullptr;
        };
        const SwitchCell switchCells[] = {
            { &oversampleLabel, &oversampleBox },
            { &circuitModelLabel, &circuitModelBox },
            { &topologyLabel, &topologyBox },
            { &timeConstantLabel, &timeConstantBox },
            { &linkModeLabel, &linkModeBox },
            { &meterModeLabel, &meterModeBox },
            { &transformerLabel, &transformerBox },
            { nullptr, &bypassButton }
        };

        auto switchArea = layout.utilitySwitchArea;
        constexpr int cols = 4;
        constexpr int rows = 2;
        const int rowHeight = (switchArea.getHeight() - space12) / rows;

        for (int r = 0; r < rows; ++r)
        {
            auto rowArea = switchArea.removeFromTop (rowHeight);
            const int usable = juce::jmax (0, rowArea.getWidth() - space12 * (cols - 1));
            const int baseW = usable / cols;
            const int extra = usable % cols;

            for (int c = 0; c < cols; ++c)
            {
                const int w = baseW + (c < extra ? 1 : 0);
                auto cell = rowArea.removeFromLeft (w);
                const auto& item = switchCells[static_cast<size_t> (r * cols + c)];
                if (item.label != nullptr)
                {
                    placeUtilityControl (cell, *item.label, *item.control);
                }
                else
                {
                    // Align Bypass hardware switch bottom-aligned with the combo row.
                    constexpr int switchHeight = 40;
                    auto stack = cell.withSizeKeepingCentre (cell.getWidth(),
                                                             juce::jmin (cell.getHeight(), legendLineHeight + labelGap + 36));
                    stack.removeFromTop (legendLineHeight + labelGap - 4);
                    item.control->setBounds (stack.withHeight (juce::jmin (stack.getHeight(), switchHeight)));
                }

                if (c + 1 < cols)
                    rowArea.removeFromLeft (space12);
            }

            if (r + 1 < rows)
                switchArea.removeFromTop (space12);
        }
    }

    rebuildPanelCache();
}
