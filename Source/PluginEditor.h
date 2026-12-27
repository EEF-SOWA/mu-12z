#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <deque>
#include "PluginProcessor.h"
#include "UI/TubeCompLookAndFeel.h"
#include "UI/VUMeterComponent.h"

#if defined(MELATONIN_INSPECTOR_ENABLED)
#include <melatonin_inspector/melatonin_inspector.h>
#endif

class TubeCompAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer,
                                     private juce::AsyncUpdater,
                                     private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit TubeCompAudioProcessorEditor (TubeCompAudioProcessor&);
    ~TubeCompAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    /** Static faceplate: chassis, enamel, hairlines, engraving, screws. Rendered
        once per resize into an image so repaints stay cheap. */
    void paintPanel (juce::Graphics&);
    void rebuildPanelCache();
    void resized() override;

private:
    void timerCallback() override;
    void handleAsyncUpdate() override;
    void parameterChanged (const juce::String&, float) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    void commitGestureTransaction();
    void applyRestoredState (const juce::ValueTree& state);
    void updateTimeConstantDimming();
    void updateLookAheadDimming();
    void updateMeterMode();
    void updateReadout();
    int getDisplayedProgram() const;
    juce::String getDisplayedPresetName() const;

    void selectFactoryPreset (int index);
    void showPresetMenu();
    void askForPresetName();
    void savePreset (const juce::String& name);
    void confirm (const juce::String& title, const juce::String& message,
                  const juce::String& action, std::function<void()> onConfirm);
    void showDialog (std::function<void (int)> onClose);

    void selectABSlot (int slot);
    void updateABButtons();

    TubeCompAudioProcessor& processorRef;
    TubeCompLookAndFeel lookAndFeel;

    VUMeterComponent leftMeter { "L OUT" }, rightMeter { "R OUT" };
    VUMeterComponent gainReductionMeter { "GAIN REDUCTION" };
    juce::ToggleButton bypassButton { "BYPASS" };
    juce::Label bypassLabel;

    PanelSlider thresholdSlider, ratioSlider, attackSlider, releaseSlider, kneeSlider;
    PanelSlider lookAheadSlider, sidechainHPFSlider, biasDriveSlider;
    PanelSlider inputGainSlider, outputGainSlider, driveSlider, harmonicsSlider, brightnessSlider, mixSlider;
    PanelSlider oversampleSwitch, circuitModelSwitch, topologySwitch, timeConstantSwitch, linkModeSwitch,
        transformerSwitch, meterModeSwitch;
    juce::Label thresholdLabel, ratioLabel, attackLabel, releaseLabel, kneeLabel;
    juce::Label lookAheadLabel, sidechainHPFLabel, biasDriveLabel;
    juce::Label inputGainLabel, outputGainLabel, driveLabel, harmonicsLabel, brightnessLabel, mixLabel,
        oversampleLabel, circuitModelLabel, topologyLabel, timeConstantLabel, linkModeLabel,
        transformerLabel, meterModeLabel;

    // Toolbar: preset prev/next + browser, undo/redo, A/B compare, UI scale.
    juce::TextButton presetPrevButton { juce::String::charToString (0x2039) },
        presetNextButton { juce::String::charToString (0x203a) };
    juce::TextButton presetButton;
    juce::TextButton undoButton { "UNDO" }, redoButton { "REDO" };
    juce::TextButton slotAButton { "A" }, slotBButton { "B" }, copySlotButton;
    juce::ComboBox sizeBox;
    juce::Label sizeLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> thresholdAttachment, ratioAttachment, attackAttachment,
        releaseAttachment, kneeAttachment;
    std::unique_ptr<SliderAttachment> lookAheadAttachment, sidechainHPFAttachment, biasDriveAttachment;
    std::unique_ptr<SliderAttachment> inputGainAttachment, outputGainAttachment, driveAttachment,
        harmonicsAttachment, brightnessAttachment, mixAttachment;
    std::unique_ptr<SliderAttachment> oversampleAttachment, circuitModelAttachment, topologyAttachment,
        timeConstantAttachment, linkModeAttachment, transformerAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    juce::ValueTree gesturePreState, lastCommittedState;
    juce::ValueTree abSnapshotA, abSnapshotB;
    std::deque<juce::ValueTree> undoStack, redoStack;
    int activeAB = 0; // 0 = A, 1 = B
    bool gestureTracked = false;
    bool programmaticChange = false;
    static constexpr int maxUndoDepth = 64;

    juce::String readoutText;
    juce::Slider* hoveredSlider = nullptr;

    juce::Image panelCache;
    float panelCacheScale = 1.0f;

    std::unique_ptr<juce::AlertWindow> dialog;
    juce::TooltipWindow tooltipWindow { this };

#if defined(MELATONIN_INSPECTOR_ENABLED)
    melatonin::Inspector inspector { *this, false };
#endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TubeCompAudioProcessorEditor)
};
