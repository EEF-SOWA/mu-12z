#include "PluginEditor.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace
{
    using namespace TubeCompTokens;

    constexpr int legendLineHeight = 18;
    constexpr int valueLineHeight = 18;
    constexpr int toolbarHeight = 44;
    constexpr int namePlateHeight = 32;
    constexpr int zoneGap = 28; // holds the engraved hairline between two rows

    // One tile of hammertone enamel: a wrapped field of small dimples shaded by
    // the panel lamp, generated once and tiled by the static panel cache.
    const juce::Image& hammertoneTile()
    {
        static const juce::Image tile = []
        {
            constexpr int size = 256;
            constexpr int cells = 52;
            constexpr float cellSize = static_cast<float> (size) / static_cast<float> (cells);

            juce::Random random (0x670a1e);
            std::vector<juce::Point<float>> dimples;
            for (int i = 0; i < cells * cells; ++i)
                dimples.push_back ({ random.nextFloat(), random.nextFloat() });

            juce::Image image (juce::Image::ARGB, size, size, true);
            const juce::Image::BitmapData pixels (image, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < size; ++y)
            {
                for (int x = 0; x < size; ++x)
                {
                    const int cellX = x * cells / size, cellY = y * cells / size;
                    float slope = 0.0f;
                    for (int ny = cellY - 1; ny <= cellY + 1; ++ny)
                    {
                        for (int nx = cellX - 1; nx <= cellX + 1; ++nx)
                        {
                            const auto& jitter = dimples[static_cast<size_t> (
                                juce::negativeAwareModulo (ny, cells) * cells + juce::negativeAwareModulo (nx, cells))];
                            const float dx = static_cast<float> (x) / cellSize - (static_cast<float> (nx) + jitter.x);
                            const float dy = static_cast<float> (y) / cellSize - (static_cast<float> (ny) + jitter.y);
                            slope -= (dx + dy) * std::exp (-(dx * dx + dy * dy) * 3.2f);
                        }
                    }
                    const float strength = juce::jlimit (0.0f, 0.16f, std::abs (slope) * 0.075f);
                    pixels.setPixelColour (x, y, (slope > 0.0f ? juce::Colours::white : juce::Colours::black)
                                                     .withAlpha (strength));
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
        juce::Rectangle<int> heroRow;
        juce::Rectangle<int> compressorGroup;
        juce::Rectangle<int> tubeGroup;
        juce::Rectangle<int> switchRow;
        juce::Rectangle<int> namePlate;
        juce::Rectangle<int> readoutTag;
    };

    EditorLayout makeEditorLayout (juce::Rectangle<int> bounds)
    {
        EditorLayout layout;
        layout.toolbar = bounds.removeFromTop (toolbarHeight).reduced (space12, space8);
        layout.face = bounds.withTrimmedLeft (space8).withTrimmedRight (space8).withTrimmedBottom (space8);

        auto field = layout.face.reduced (space24, space16);
        layout.namePlate = field.removeFromBottom (namePlateHeight);
        layout.readoutTag = layout.namePlate.withTrimmedLeft (layout.namePlate.getWidth() * 7 / 10);
        field.removeFromBottom (zoneGap);

        const int rows = field.getHeight() - zoneGap * 2;
        layout.heroRow = field.removeFromTop (rows / 2);
        field.removeFromTop (zoneGap);
        auto knobRow = field.removeFromTop (rows / 4);
        field.removeFromTop (zoneGap);
        layout.switchRow = field;

        // Four compressor knobs and five tube knobs share one cell width.
        layout.compressorGroup = knobRow.removeFromLeft ((knobRow.getWidth() - space32) * 4 / 9);
        knobRow.removeFromLeft (space32);
        layout.tubeGroup = knobRow;
        return layout;
    }

    /** Places one label + rotary knob (with built-in TextBoxBelow value readout)
        tightly stacked so the label always sits 4 px above the control. */
    void placeKnobCell (juce::Rectangle<int> cell, juce::Slider& slider, juce::Label& label, int targetDialSize)
    {
        const int maxDialFromHeight = cell.getHeight() - legendLineHeight - labelGap - valueLineHeight - labelGap;
        const int dialSize = juce::jmin (targetDialSize, cell.getWidth(), maxDialFromHeight);
        const int sliderHeight = dialSize + labelGap + valueLineHeight;
        auto cluster = cell.withSizeKeepingCentre (cell.getWidth(), legendLineHeight + labelGap + sliderHeight);
        label.setBounds (cluster.removeFromTop (legendLineHeight));
        cluster.removeFromTop (labelGap);
        slider.setBounds (cluster);
    }

    void placeKnobRow (juce::Rectangle<int> row,
                       std::initializer_list<std::pair<juce::Slider*, juce::Label*>> controls,
                       int targetDialSize)
    {
        int remaining = static_cast<int> (controls.size());
        for (auto [slider, label] : controls)
            placeKnobCell (row.removeFromLeft (row.getWidth() / remaining--), *slider, *label, targetDialSize);
    }

    /** Bottom strip cell: every label and lower legend shares one line, whether
        the control is a trim knob or a switch with its legends around it. */
    void placeStripCell (juce::Rectangle<int> cell, juce::Component& control, juce::Label& label,
                         int trimDial, bool isTrim)
    {
        const int trimHeight = trimDial + labelGap + valueLineHeight;
        const int controlHeight = trimHeight + space12;
        auto cluster = cell.withSizeKeepingCentre (cell.getWidth(), legendLineHeight + space8 + controlHeight);
        label.setBounds (cluster.removeFromTop (legendLineHeight));
        control.setBounds (cluster.removeFromBottom (isTrim ? trimHeight : controlHeight));
    }

    void setupLabel (juce::Label& label, const juce::String& text, juce::Component& parent, float fontSize)
    {
        label.setText (text.toUpperCase(), juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (panelFont (fontSize));
        label.setBorderSize (juce::BorderSize<int> (0));
        label.setMinimumHorizontalScale (0.85f);
        parent.addAndMakeVisible (label);
    }

    void setupRotary (juce::Slider& slider, juce::Label& label, const juce::String& text,
                      const juce::String& tooltip, juce::Component& parent, float labelFontSize = fontLabel)
    {
        // Add to parent first so setTextBoxStyle() invokes TubeCompLookAndFeel::createSliderTextBox().
        parent.addAndMakeVisible (slider);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, valueLineHeight);
        slider.setTooltip (text + " - " + tooltip + " (double-click to reset, Shift-drag for fine control)");
        slider.setTitle (text);
        slider.setWantsKeyboardFocus (true);
        setupLabel (label, text, parent, labelFontSize);
    }

    void setupSwitch (PanelSlider& control, juce::Label& label, const juce::String& text,
                      const juce::String& tooltip, juce::Component& parent,
                      const juce::StringArray& legends, float sweepDegrees = 0.0f)
    {
        parent.addAndMakeVisible (control);
        control.setSwitchPositions (legends, sweepDegrees);
        control.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        control.setTooltip (text + " - " + tooltip);
        control.setTitle (text);
        control.setWantsKeyboardFocus (true);
        setupLabel (label, text, parent, fontLabel);
    }

    /** Slotted oval-head rack screw in its cup washer. */
    void drawScrew (juce::Graphics& g, juce::Point<float> centre, float slotAngle)
    {
        auto disc = [&] (float radius, juce::Colour light, juce::Colour shade)
        {
            g.setGradientFill ({ light, centre.translated (-radius * 0.7f, -radius * 0.7f),
                                 shade, centre.translated (radius * 0.7f, radius * 0.7f), false });
            g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre));
        };
        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillEllipse (juce::Rectangle<float> (18.0f, 18.0f).withCentre (centre.translated (1.4f, 1.8f)));
        disc (7.2f, juce::Colour (0xff6f7470), juce::Colour (0xffd8dbd5));
        disc (5.8f, juce::Colour (0xfff2f3ee), juce::Colour (0xff7b807c));
        g.setColour (juce::Colour (0xff1d201e));
        g.drawLine ({ centre.getPointOnCircumference (5.0f, slotAngle),
                      centre.getPointOnCircumference (5.0f, slotAngle + juce::MathConstants<float>::pi) }, 1.6f);
    }

    /** V-groove cut into the enamel: shaded upper wall, lit lower wall. */
    void drawHairline (juce::Graphics& g, juce::Rectangle<int> row, const juce::String& title = {})
    {
        auto gap = row.withTop (row.getY() - zoneGap).withHeight (zoneGap).toFloat();
        const float y = std::floor (gap.getCentreY());
        auto cut = [&] (float fromX, float toX)
        {
            g.setColour (juce::Colours::black.withAlpha (0.50f));
            g.fillRect (fromX, y - 1.0f, toX - fromX, 1.0f);
            g.setColour (juce::Colours::white.withAlpha (0.24f));
            g.fillRect (fromX, y, toX - fromX, 1.0f);
        };
        if (title.isEmpty())
        {
            cut (gap.getX(), gap.getRight());
            return;
        }

        const auto font = panelFont (fontSection).withExtraKerningFactor (0.12f);
        const float half = juce::GlyphArrangement::getStringWidth (font, title) * 0.5f + static_cast<float> (space12);
        cut (gap.getX(), gap.getCentreX() - half);
        cut (gap.getCentreX() + half, gap.getRight());
        g.setColour (legend);
        g.setFont (font);
        g.drawText (title, gap, juce::Justification::centred, false);
    }
}

TubeCompAudioProcessorEditor::TubeCompAudioProcessorEditor (TubeCompAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setOpaque (true);
    setBufferedToImage (false);
    setColour (juce::ResizableWindow::backgroundColourId, chassis);
    setLookAndFeel (&lookAndFeel);

    // Dedicated Hero GR meter always tracks gain reduction; L/R pair follows Meter Mode.
    gainReductionMeter.setMeterLabel ("GAIN REDUCTION");
    gainReductionMeter.setDisplayMode (VUMeterComponent::DisplayMode::gainReduction);
    gainReductionMeter.setLevelProvider ([this] { return processorRef.getGainReductionDb(); });

    gainReductionMeter.setPeakReadoutVisible (true);
    gainReductionMeter.setTooltip ("Gain reduction in dB. Click to reset the peak reading.");
    gainReductionMeter.setTitle ("Gain reduction meter");
    leftMeter.setTitle ("Left meter");
    rightMeter.setTitle ("Right meter");

    addAndMakeVisible (leftMeter);
    addAndMakeVisible (rightMeter);
    addAndMakeVisible (gainReductionMeter);

    // Hero row.
    setupRotary (inputGainSlider, inputGainLabel, "Input", "Drive into compressor and tube stage", *this, fontSection);
    setupRotary (thresholdSlider, thresholdLabel, "Threshold", "Compression onset level", *this, fontSection);
    setupRotary (timeConstantSwitch, timeConstantLabel, "Time Constant",
                 "Fairchild time constant 1-6, or C for Custom Attack/Release", *this, fontSection);
    setupRotary (outputGainSlider, outputGainLabel, "Output", "Final makeup gain", *this, fontSection);
    inputGainSlider.setScaleValues ({ -24.0, -12.0, 0.0, 12.0, 24.0 });
    thresholdSlider.setScaleValues ({ -60.0, -50.0, -40.0, -30.0, -20.0, -10.0, 0.0 });
    outputGainSlider.setScaleValues ({ -24.0, -12.0, 0.0, 12.0, 24.0 });
    timeConstantSwitch.setSwitchPositions ({ "C", "1", "2", "3", "4", "5", "6" }, 210.0f);
    timeConstantSwitch.setTooltip ("Time Constant - Fairchild time constant 1-6, or C for custom Attack and Release");

    // Second row: compressor, then tube stage.
    setupRotary (ratioSlider, ratioLabel, "Ratio", "Compression slope", *this);
    setupRotary (attackSlider, attackLabel, "Attack", "Envelope rise time", *this);
    setupRotary (releaseSlider, releaseLabel, "Release", "Envelope recovery time", *this);
    setupRotary (kneeSlider, kneeLabel, "Knee", "Soft knee width", *this);

    setupRotary (driveSlider, driveLabel, "Drive", "12AX7 nonlinear gain", *this);
    setupRotary (biasDriveSlider, biasDriveLabel, "Bias", "Cathode operating point", *this);
    setupRotary (harmonicsSlider, harmonicsLabel, "Harmonics", "Odd / even harmonic balance", *this);
    setupRotary (brightnessSlider, brightnessLabel, "Brightness", "Post-tube high-frequency tilt", *this);
    setupRotary (mixSlider, mixLabel, "Mix", "Dry / wet parallel blend", *this);

    // Bottom strip: switches, trims, bypass.
    setupSwitch (topologySwitch, topologyLabel, "Detector",
                 "Causal vari-mu feedback, or feedforward", *this, { "FORWARD", "FEEDBACK" });
    setupSwitch (circuitModelSwitch, circuitModelLabel, "Circuit",
                 "WDF 12AX7 triode model, or fast waveshaper", *this, { "FAST", "TUBE" });
    setupSwitch (transformerSwitch, transformerLabel, "Iron",
                 "Output transformer stage: LF weight, odd core saturation, HF rolloff", *this, { "OFF", "ON" });
    setupSwitch (linkModeSwitch, linkModeLabel, "Link",
                 "Stereo detector: independent left/right, linked, or lateral/vertical (M/S)", *this,
                 { "L/R", "LINKED", "L/V" }, 100.0f);
    setupSwitch (oversampleSwitch, oversampleLabel, "O/Sample",
                 "Linear-phase FIR oversampling: 1x, 2x, 4x or 8x", *this, { "1", "2", "4", "8" }, 150.0f);
    setupSwitch (meterModeSwitch, meterModeLabel, "Meter",
                 "Left/right meters show input, output or gain reduction", *this, { "IN", "OUT", "GR" }, 100.0f);
    meterModeSwitch.textFromValueFunction = [] (double v)
    {
        return juce::StringArray { "Input", "Output", "Gain Reduction" }[juce::roundToInt (v)];
    };
    meterModeSwitch.setRange (0.0, 2.0, 1.0);
    meterModeSwitch.setValue (1.0, juce::dontSendNotification);
    meterModeSwitch.onValueChange = [this] { updateMeterMode(); };

    setupRotary (sidechainHPFSlider, sidechainHPFLabel, "S-Chain HPF", "Sidechain high-pass filter", *this);
    setupRotary (lookAheadSlider, lookAheadLabel, "Look Ahead", "Predictive detector delay (feedforward only)", *this);

    bypassButton.setWantsKeyboardFocus (true);
    bypassButton.setMouseClickGrabsKeyboardFocus (false);
    bypassButton.setTooltip ("Bypass - latency-compensated; the lamp is lit while the unit is in circuit");
    bypassButton.setTitle ("Bypass");
    addAndMakeVisible (bypassButton);
    setupLabel (bypassLabel, "Bypass", *this, fontLabel);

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

    oversampleAttachment   = std::make_unique<SliderAttachment> (apvts, ParamIDs::oversample, oversampleSwitch);
    circuitModelAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::circuitModel, circuitModelSwitch);
    topologyAttachment     = std::make_unique<SliderAttachment> (apvts, ParamIDs::topology, topologySwitch);
    timeConstantAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::timeConstant, timeConstantSwitch);
    linkModeAttachment     = std::make_unique<SliderAttachment> (apvts, ParamIDs::linkMode, linkModeSwitch);
    transformerAttachment  = std::make_unique<SliderAttachment> (apvts, ParamIDs::transformer, transformerSwitch);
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

    // Toolbar.
    presetPrevButton.setTooltip ("Previous factory preset");
    presetNextButton.setTooltip ("Next factory preset");
    presetButton.setTooltip ("Browse, save and delete presets");
    undoButton.setTooltip ("Undo last parameter change");
    redoButton.setTooltip ("Redo parameter change");
    slotAButton.setTooltip ("Compare: use settings A");
    slotBButton.setTooltip ("Compare: use settings B");
    copySlotButton.setTooltip ("Copy the active settings to the other slot");
    presetPrevButton.setTitle ("Previous preset");
    presetNextButton.setTitle ("Next preset");
    presetButton.setTitle ("Preset");
    slotAButton.setTitle ("Settings A");
    slotBButton.setTitle ("Settings B");
    sizeBox.setTitle ("Window scale");

    presetPrevButton.onClick = [this] { selectFactoryPreset (getDisplayedProgram() - 1); };
    presetNextButton.onClick = [this] { selectFactoryPreset (getDisplayedProgram() + 1); };
    presetButton.onClick = [this] { showPresetMenu(); };
    presetButton.getProperties().set ("opensMenu", true);
    presetButton.setButtonText (getDisplayedPresetName());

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

    slotAButton.onClick = [this] { selectABSlot (0); };
    slotBButton.onClick = [this] { selectABSlot (1); };
    copySlotButton.onClick = [this]
    {
        (activeAB == 0 ? abSnapshotB : abSnapshotA) = processorRef.apvts.copyState();
    };
    updateABButtons();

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
    setupLabel (sizeLabel, "Scale", *this, fontLabel);
    sizeLabel.setJustificationType (juce::Justification::centredRight);

    for (auto* b : { &presetPrevButton, &presetNextButton, &presetButton, &undoButton, &redoButton,
                     &slotAButton, &slotBButton, &copySlotButton })
    {
        b->setWantsKeyboardFocus (true);
        b->setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (*b);
    }
    undoButton.setEnabled (false);
    redoButton.setEnabled (false);
    addAndMakeVisible (sizeBox);

    lastCommittedState = processorRef.apvts.copyState();
    juce::Component* undoSources[] = {
        &thresholdSlider, &ratioSlider, &attackSlider, &releaseSlider, &kneeSlider,
        &lookAheadSlider, &sidechainHPFSlider, &inputGainSlider, &outputGainSlider,
        &driveSlider, &harmonicsSlider, &brightnessSlider, &mixSlider, &biasDriveSlider,
        &oversampleSwitch, &circuitModelSwitch, &topologySwitch, &timeConstantSwitch, &linkModeSwitch,
        &transformerSwitch, &bypassButton
    };
    for (auto* c : undoSources)
        c->addMouseListener (this, false);
    meterModeSwitch.addMouseListener (this, false);
    for (auto* parameter : processorRef.getParameters())
        if (auto* withID = dynamic_cast<juce::AudioProcessorParameterWithID*> (parameter))
            processorRef.apvts.addParameterListener (withID->paramID, this);

    bypassButton.onClick = [this]
    {
        commitGestureTransaction();
        repaint();
    };
    timeConstantSwitch.onValueChange = [this]
    {
        commitGestureTransaction();
        updateTimeConstantDimming();
    };
    topologySwitch.onValueChange = [this]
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

    // A quick second throw of a switch must not count as a reset.
    for (auto* control : { &oversampleSwitch, &circuitModelSwitch, &topologySwitch, &timeConstantSwitch,
                           &linkModeSwitch, &transformerSwitch })
        control->setDoubleClickReturnValue (false, 0.0);

    updateTimeConstantDimming();
    updateLookAheadDimming();
    updateMeterMode();
    startTimerHz (15);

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
    // Without a parameter change nothing else would clear the flag above.
    triggerAsyncUpdate();
}

juce::String TubeCompAudioProcessorEditor::getDisplayedPresetName() const
{
    const auto userPreset = processorRef.presets.getCurrentName();
    return userPreset.isNotEmpty() ? userPreset : processorRef.getProgramName (getDisplayedProgram());
}

void TubeCompAudioProcessorEditor::selectFactoryPreset (int index)
{
    if (juce::isPositiveAndBelow (index, processorRef.getNumPrograms()))
        processorRef.setCurrentProgram (index);
}

void TubeCompAudioProcessorEditor::showPresetMenu()
{
    const auto current = processorRef.presets.getCurrentName();
    juce::PopupMenu menu;
    menu.setLookAndFeel (&lookAndFeel);

    menu.addSectionHeader ("FACTORY");
    for (int i = 0; i < processorRef.getNumPrograms(); ++i)
        menu.addItem (processorRef.getProgramName (i), true, current.isEmpty() && i == getDisplayedProgram(),
                      [this, i] { selectFactoryPreset (i); });

    menu.addSectionHeader ("USER");
    const auto names = processorRef.presets.getNames();
    if (names.isEmpty())
        menu.addItem ("No saved presets", false, false, nullptr);
    for (const auto& name : names)
        menu.addItem (name, true, name == current, [this, name] { processorRef.presets.load (name); });

    menu.addSeparator();
    menu.addItem ("Save As...", [this] { askForPresetName(); });
    menu.addItem (current.isEmpty() ? juce::String ("Delete") : "Delete \"" + current + "\"", current.isNotEmpty(), false,
                  [this, current]
                  {
                      confirm ("Delete preset", "Delete \"" + current + "\"? This cannot be undone.", "Delete",
                               [this, current] { processorRef.presets.remove (current); });
                  });
    menu.addItem ("Open Preset Folder", [this]
    {
        processorRef.presets.getDirectory().createDirectory();
        processorRef.presets.getDirectory().startAsProcess();
    });

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton)
                                                  .withParentComponent (this)
                                                  .withDeletionCheck (*this)
                                                  .withMinimumWidth (presetButton.getWidth()));
}

void TubeCompAudioProcessorEditor::showDialog (std::function<void (int)> onClose)
{
    dialog->setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (*dialog);
    dialog->setCentrePosition (getLocalBounds().getCentre());
    dialog->enterModalState (true, juce::ModalCallbackFunction::create (
        [safeThis = juce::Component::SafePointer (this), onClose = std::move (onClose)] (int result)
        {
            if (safeThis != nullptr)
                onClose (result);
        }));
}

void TubeCompAudioProcessorEditor::askForPresetName()
{
    dialog = std::make_unique<juce::AlertWindow> ("Save preset", "Name this preset.", juce::MessageBoxIconType::NoIcon);
    dialog->addTextEditor ("name", processorRef.presets.getCurrentName());
    dialog->getTextEditor ("name")->applyFontToAllText (panelFont (fontValue, false));
    dialog->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    showDialog ([this] (int result)
    {
        const auto name = dialog->getTextEditorContents ("name").trim();
        dialog.reset();
        if (result == 0 || name.isEmpty())
            return;
        if (processorRef.presets.exists (name))
            confirm ("Replace preset", "\"" + name + "\" already exists. Replace it?", "Replace",
                     [this, name] { savePreset (name); });
        else
            savePreset (name);
    });
}

void TubeCompAudioProcessorEditor::savePreset (const juce::String& name)
{
    if (processorRef.presets.save (name))
        return;

    dialog = std::make_unique<juce::AlertWindow> (
        "Preset not saved", "Could not write to " + processorRef.presets.getDirectory().getFullPathName(),
        juce::MessageBoxIconType::NoIcon);
    dialog->addButton ("OK", 0, juce::KeyPress (juce::KeyPress::returnKey));
    showDialog ([this] (int) { dialog.reset(); });
}

void TubeCompAudioProcessorEditor::confirm (const juce::String& title, const juce::String& message,
                                            const juce::String& action, std::function<void()> onConfirm)
{
    dialog = std::make_unique<juce::AlertWindow> (title, message, juce::MessageBoxIconType::NoIcon);
    dialog->addButton (action, 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    showDialog ([this, onConfirm = std::move (onConfirm)] (int result)
    {
        dialog.reset();
        if (result != 0)
            onConfirm();
    });
}

void TubeCompAudioProcessorEditor::selectABSlot (int slot)
{
    if (slot == activeAB)
        return;

    (activeAB == 0 ? abSnapshotA : abSnapshotB) = processorRef.apvts.copyState();
    activeAB = slot;
    // An unused B starts as a copy of what is playing.
    applyRestoredState (activeAB == 0 ? abSnapshotA : abSnapshotB);
    updateABButtons();
}

void TubeCompAudioProcessorEditor::updateABButtons()
{
    slotAButton.setToggleState (activeAB == 0, juce::dontSendNotification);
    slotBButton.setToggleState (activeAB == 1, juce::dontSendNotification);
    copySlotButton.setButtonText (activeAB == 0 ? "COPY TO B" : "COPY TO A");
}

void TubeCompAudioProcessorEditor::updateTimeConstantDimming()
{
    const bool customTiming = timeConstantSwitch.getValue() < 0.5;
    attackSlider.setEnabled (customTiming);
    releaseSlider.setEnabled (customTiming);
    const auto alpha = customTiming ? 1.0f : 0.42f;
    attackLabel.setAlpha (alpha);
    releaseLabel.setAlpha (alpha);
}

void TubeCompAudioProcessorEditor::updateLookAheadDimming()
{
    const bool feedForward = topologySwitch.getValue() < 0.5;
    lookAheadSlider.setEnabled (feedForward);
    lookAheadLabel.setAlpha (feedForward ? 1.0f : 0.42f);
}

void TubeCompAudioProcessorEditor::updateMeterMode()
{
    const int mode = juce::roundToInt (meterModeSwitch.getValue());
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

void TubeCompAudioProcessorEditor::updateReadout()
{
    juce::String text;
    if (hoveredSlider != nullptr)
        text = hoveredSlider->getTitle() + "   " + hoveredSlider->getTextFromValue (hoveredSlider->getValue());
    if (text == readoutText)
        return;
    readoutText = text;
    repaint (makeEditorLayout (getLocalBounds()).readoutTag);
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
    hoveredSlider = dynamic_cast<juce::Slider*> (e.eventComponent);
    updateReadout();
}

void TubeCompAudioProcessorEditor::mouseExit (const juce::MouseEvent&)
{
    hoveredSlider = nullptr;
    updateReadout();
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

    presetButton.setButtonText (getDisplayedPresetName());
    undoButton.setEnabled (! undoStack.empty());
    redoButton.setEnabled (! redoStack.empty());
    updateReadout();
}

void TubeCompAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (panelCache.isValid())
        g.drawImage (panelCache, getLocalBounds().toFloat());
    else
        paintPanel (g);

    // Live line on the phenolic tag: hovered control, bypass state, or the model.
    const auto tag = makeEditorLayout (getLocalBounds()).readoutTag.reduced (space12, 0);
    g.setColour (legend);
    g.setFont (panelFont (fontValue));
    g.drawFittedText (readoutText.isNotEmpty() ? readoutText
                          : bypassButton.getToggleState() ? juce::String ("BYPASSED")
                                                          : juce::String ("CLASS-A 12AX7  /  DUAL-MONO"),
                      tag, juce::Justification::centred, 1);
}

void TubeCompAudioProcessorEditor::paintPanel (juce::Graphics& g)
{
    const auto layout = makeEditorLayout (getLocalBounds());
    g.fillAll (chassis);

    // One sheet of hammertone enamel, lit from the upper left.
    const auto face = layout.face.toFloat();
    juce::Path sheet;
    sheet.addRoundedRectangle (face, radiusLarge);
    g.setGradientFill ({ enamelLight, face.getTopLeft(), enamelDark, face.getBottomRight(), false });
    g.fillPath (sheet);
    g.setTiledImageFill (hammertoneTile(), 0, 0, 1.0f);
    g.fillPath (sheet);
    g.setGradientFill ({ juce::Colours::white.withAlpha (0.50f), face.getTopLeft(),
                         juce::Colours::black.withAlpha (0.50f), face.getBottomRight(), false });
    g.drawRoundedRectangle (face.reduced (0.6f), radiusLarge, 1.2f);

    const auto screws = face.reduced (static_cast<float> (space12));
    drawScrew (g, screws.getTopLeft(), 0.5f);
    drawScrew (g, screws.getTopRight(), 2.0f);
    drawScrew (g, screws.getBottomLeft(), 1.3f);
    drawScrew (g, screws.getBottomRight(), 2.7f);

    drawHairline (g, layout.compressorGroup, "COMPRESSOR");
    drawHairline (g, layout.tubeGroup, "TUBE STAGE");
    drawHairline (g, layout.switchRow);
    drawHairline (g, layout.namePlate);

    // Engraved identity and the black phenolic tag behind the live readout.
    g.setColour (legend);
    g.setFont (panelFont (fontTitle));
    g.drawText ("MU-12Z", layout.namePlate, juce::Justification::centredLeft, false);
    g.setFont (panelFont (fontLabel).withExtraKerningFactor (0.12f));
    g.drawText ("VARIABLE-MU TUBE COMPRESSOR", layout.namePlate, juce::Justification::centred, false);

    const auto tag = layout.readoutTag.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (tag.translated (1.2f, 1.6f), radiusSmall);
    g.setColour (phenolic);
    g.fillRoundedRectangle (tag, radiusSmall);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawRoundedRectangle (tag.reduced (0.5f), radiusSmall, 1.0f);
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

    // 1. Toolbar.
    {
        auto tb = layout.toolbar;
        presetPrevButton.setBounds (tb.removeFromLeft (space32));
        tb.removeFromLeft (space4);
        presetButton.setBounds (tb.removeFromLeft (220));
        tb.removeFromLeft (space4);
        presetNextButton.setBounds (tb.removeFromLeft (space32));
        tb.removeFromLeft (space24);

        undoButton.setBounds (tb.removeFromLeft (64));
        tb.removeFromLeft (space4);
        redoButton.setBounds (tb.removeFromLeft (64));
        tb.removeFromLeft (space24);

        slotAButton.setBounds (tb.removeFromLeft (space32));
        tb.removeFromLeft (space4);
        slotBButton.setBounds (tb.removeFromLeft (space32));
        tb.removeFromLeft (space4);
        copySlotButton.setBounds (tb.removeFromLeft (96));

        sizeBox.setBounds (tb.removeFromRight (80));
        tb.removeFromRight (space8);
        sizeLabel.setBounds (tb.removeFromRight (64));
    }

    // 2. Hero row: two large knobs either side of the gain reduction meter.
    auto hero = layout.heroRow;
    const int meterWidth = juce::roundToInt (static_cast<float> (hero.getWidth()) * 0.34f);
    const int sideWidth = (hero.getWidth() - meterWidth) / 2 - space8;
    const auto inputSide = hero.removeFromLeft (sideWidth);
    const auto outputSide = hero.removeFromRight (sideWidth);
    gainReductionMeter.setBounds (hero.withSizeKeepingCentre (
        meterWidth, juce::jmin (hero.getHeight(), juce::roundToInt (static_cast<float> (meterWidth) * 0.76f))));

    const int heroDialHeight = hero.getHeight() - legendLineHeight - valueLineHeight - labelGap * 2;
    const float heroBody = static_cast<float> (juce::jmin (sideWidth / 2 - numeralWidth * 2,
                                                           heroDialHeight - numeralHeight * 2)) / heroTickRatio;
    const int heroDial = juce::roundToInt (heroBody * heroTickRatio) + numeralHeight * 2;
    placeKnobRow (inputSide, { { &inputGainSlider, &inputGainLabel },
                               { &thresholdSlider, &thresholdLabel } }, heroDial);
    placeKnobRow (outputSide, { { &timeConstantSwitch, &timeConstantLabel },
                                { &outputGainSlider, &outputGainLabel } }, heroDial);

    // 3. Compressor and tube stage.
    const int standardDial = juce::roundToInt (heroBody * tierStandard / knobBodyRatio);
    placeKnobRow (layout.compressorGroup, { { &ratioSlider, &ratioLabel },
                                            { &attackSlider, &attackLabel },
                                            { &releaseSlider, &releaseLabel },
                                            { &kneeSlider, &kneeLabel } }, standardDial);
    placeKnobRow (layout.tubeGroup, { { &driveSlider, &driveLabel },
                                      { &biasDriveSlider, &biasDriveLabel },
                                      { &harmonicsSlider, &harmonicsLabel },
                                      { &brightnessSlider, &brightnessLabel },
                                      { &mixSlider, &mixLabel } }, standardDial);

    // 4. Bottom strip between the two channel meters.
    {
        auto strip = layout.switchRow;
        const int trimDial = juce::roundToInt (heroBody * tierTrim / knobBodyRatio);
        const int vuWidth = strip.getWidth() * 23 / 200;
        const int vuHeight = juce::jmin (strip.getHeight(), juce::roundToInt (static_cast<float> (vuWidth) * 0.86f));
        leftMeter.setBounds (strip.removeFromLeft (vuWidth).withSizeKeepingCentre (vuWidth, vuHeight));
        rightMeter.setBounds (strip.removeFromRight (vuWidth).withSizeKeepingCentre (vuWidth, vuHeight));
        strip.reduce (space12, 0);

        struct Cell { juce::Component& control; juce::Label& label; int share; };
        const Cell cells[] = {
            { topologySwitch, topologyLabel, 10 },      { circuitModelSwitch, circuitModelLabel, 8 },
            { transformerSwitch, transformerLabel, 6 }, { linkModeSwitch, linkModeLabel, 12 },
            { oversampleSwitch, oversampleLabel, 11 },  { meterModeSwitch, meterModeLabel, 12 },
            { sidechainHPFSlider, sidechainHPFLabel, 13 }, { lookAheadSlider, lookAheadLabel, 13 },
            { bypassButton, bypassLabel, 11 }
        };
        int shares = 0;
        for (const auto& cell : cells)
            shares += cell.share;
        for (const auto& cell : cells)
        {
            const auto area = strip.removeFromLeft (strip.getWidth() * cell.share / shares);
            shares -= cell.share;
            const bool isTrim = &cell.control == &sidechainHPFSlider || &cell.control == &lookAheadSlider;
            placeStripCell (area, cell.control, cell.label, trimDial, isTrim);
        }
    }

    rebuildPanelCache();
}
