// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#pragma once

#include "PluginProcessor.h"
#include "Editing/QuantizationEngine.h"
#include "UI/InKeyLookAndFeel.h"
#include "UI/WaveformComponent.h"
#include "UI/PitchCurveComponent.h"
#include "UI/PianoRollComponent.h"
#include "UI/PropertiesPanel.h"
#include "UI/DetectionSettingsDialog.h"
#if JucePlugin_Enable_ARA
 #include "ARA/InKeyDocumentController.h"
#endif
#include "Presets/PresetData.h"
#include "UI/PresetPanel.h"

class InKeyEditor : public pfs::ScaledEditor,
                    public juce::FileDragAndDropTarget,
                    private juce::Timer,
                    private PitchAnalyzer::Listener,
                    private PianoRollComponent::Listener
#if JucePlugin_Enable_ARA
                  , private InKeyDocumentController::Listener
#endif
{
public:
    explicit InKeyEditor (InKeyProcessor&);
    ~InKeyEditor() override;

    bool keyPressed (const juce::KeyPress& key) override;

    // Preset files dropped anywhere on the plugin are imported
    bool isInterestedInFileDrag (const juce::StringArray& files) override { return PresetManager::canImport (files); }
    void filesDropped (const juce::StringArray& files, int, int) override { presetPanel.importFiles (files); }

private:
    // pfs::ScaledEditor
    void paintContent (juce::Graphics&) override;
    void layoutContent() override;

    void timerCallback() override;

    // Every control keeps its place; those that do nothing at the moment are dimmed
    void updateControls();
    // Shows a message in place of the status for a few seconds
    void showMessage (const juce::String& text);
    void showDetectionSettings();
    void showViewMenu();

    // PitchAnalyzer::Listener
    void analysisComplete() override;
    void analysisProgress (float progress) override;

#if JucePlugin_Enable_ARA
    // InKeyDocumentController::Listener (ARA mode)
    void araAnalysisComplete (juce::ARAAudioSource* source) override;
    void araAnalysisProgress (juce::ARAAudioSource* source, float progress) override;
#endif

    // PianoRollComponent::Listener
    void noteSelected (const Note* note) override;
    void selectionChanged (const std::set<int>& selectedIds) override;
    void noteEdited (const Note& note) override;
    void notesChanged() override;
    void noteAuditionRequested (const Note& note) override;
    void playFromPositionRequested (double timeInSeconds) override;

    // Update properties panel from current selection
    void updatePropertiesFromSelection();

    // Multi-take helpers
    void updateTakeSelector();
    void switchToTake (int index);
    void performAlignment();

    // Build current scale from selector state
    ScaleDefinition getCurrentScale() const;

    // Preset support
    PresetData gatherCurrentSettings();
    void applyPreset (const PresetData& preset);

    InKeyLookAndFeel lookAndFeel;
    InKeyProcessor& processorRef;

    juce::TextButton captureButton;
    juce::TextButton playButton;
    juce::TextButton undoButton { juce::String::charToString (0x21A9) };
    juce::TextButton redoButton { juce::String::charToString (0x21AA) };
    juce::TextButton viewButton;
    juce::TextButton quantizeButton;
    juce::TextButton correctPitchButton;
    juce::TextButton levelButton;
    juce::TextButton resetButton;
    juce::TextButton alignButton;
    juce::TextButton abToggleButton;
    juce::TextButton detectKeyButton;
    juce::TextButton exportMidiButton;
    juce::TextButton settingsButton;
    juce::ComboBox takeSelector;
    juce::ComboBox scaleRootSelector;
    juce::ComboBox scaleTypeSelector;
    Knob quantizeStrengthSlider;
    juce::Slider tuningSlider;
    juce::Label tuningLabel;
    juce::Label keyLabel;
    juce::Label statusLabel;

    // Time quantization controls
    juce::TextButton timeQuantizeButton;
    Knob bpmSlider;
    juce::ComboBox subdivisionSelector;

    // Custom scale toggle buttons (one per pitch class)
    juce::TextButton customScaleButtons[12];

    WaveformComponent waveformComponent;
    PitchCurveComponent pitchCurveComponent;
    PianoRollComponent pianoRollComponent;
    PropertiesPanel propertiesPanel;
    PresetPanel presetPanel;
    DetectionSettingsDialog detectionSettings;

    bool showPianoRoll = false;
    juce::uint32 messageEnd = 0;

    // Laid out in layoutContent(), drawn in paintContent()
    juce::Rectangle<int> headerArea, toolbarArea, tuneArea, timeArea, footerArea;

    juce::TooltipWindow tooltipWindow { &content };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InKeyEditor)
};
