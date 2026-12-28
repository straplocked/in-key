// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#include "PluginEditor.h"
#include "Analysis/KeyDetector.h"
#include "Data/MidiExporter.h"
#if JucePlugin_Enable_ARA
 #include "ARA/InKeyPlaybackRenderer.h"
#endif

InKeyEditor::InKeyEditor (InKeyProcessor& p)
    : pfs::ScaledEditor (p),
      processorRef (p),
      waveformComponent (p.getAudioCapture()),
      presetPanel (p.getPresetManager())
{
    setLookAndFeel (&lookAndFeel);

    // Capture button
    captureButton.setButtonText ("Capture");
    captureButton.onClick = [this]()
    {
        auto state = processorRef.getState();
        if (state == PluginState::IDLE || state == PluginState::EDITING)
        {
            // Save current take's notes before recapture
            if (showPianoRoll && processorRef.getActiveTakeIndex() >= 0)
                processorRef.saveActiveTakeNotes (pianoRollComponent.getNotes());

            showPianoRoll = false;
            pianoRollComponent.clear();
            pitchCurveComponent.clear();
            pianoRollComponent.setVisible (false);
            waveformComponent.setVisible (true);
            pitchCurveComponent.setVisible (true);
            processorRef.startCapture();
        }
        else if (state == PluginState::CAPTURING)
        {
            processorRef.stopCapture();
        }
    };
    content.addAndMakeVisible (captureButton);

    // Play button
    playButton.setButtonText ("Play");
    playButton.onClick = [this]()
    {
        auto state = processorRef.getState();
        if (state == PluginState::EDITING)
        {
            processorRef.startPlayback (pianoRollComponent.getNotes());
        }
        else if (state == PluginState::PLAYING)
        {
            processorRef.stopPlayback();
        }
    };
    content.addAndMakeVisible (playButton);

    // Take selector
    takeSelector.onChange = [this]()
    {
        int selectedIndex = takeSelector.getSelectedId() - 1; // IDs are 1-based
        if (selectedIndex >= 0 && selectedIndex != processorRef.getActiveTakeIndex())
            switchToTake (selectedIndex);
    };
    content.addAndMakeVisible (takeSelector);

    // Align button
    alignButton.setButtonText ("Align");
    alignButton.onClick = [this]() { performAlignment(); };
    content.addAndMakeVisible (alignButton);

    // Undo button
    undoButton.onClick = [this]()
    {
        if (pianoRollComponent.canUndo())
        {
            pianoRollComponent.getUndoManager().undo();
            pianoRollComponent.repaint();
            updatePropertiesFromSelection();
            notesChanged();
        }
    };
    content.addAndMakeVisible (undoButton);

    // Redo button
    redoButton.onClick = [this]()
    {
        if (pianoRollComponent.canRedo())
        {
            pianoRollComponent.getUndoManager().redo();
            pianoRollComponent.repaint();
            updatePropertiesFromSelection();
            notesChanged();
        }
    };
    content.addAndMakeVisible (redoButton);

    // Quantize button
    quantizeButton.setButtonText ("Quantize");
    quantizeButton.onClick = [this]()
    {
        float strength = static_cast<float> (quantizeStrengthSlider.getValue()) / 100.0f;
        auto scale = getCurrentScale();
        pianoRollComponent.quantizePitchToScale (strength, scale);
        pianoRollComponent.repaint();
        updatePropertiesFromSelection();
    };
    content.addAndMakeVisible (quantizeButton);

    // Correct Pitch button (intelligent, non-linear correction)
    correctPitchButton.setButtonText ("Correct");
    correctPitchButton.onClick = [this]()
    {
        float strength = static_cast<float> (quantizeStrengthSlider.getValue()) / 100.0f;
        auto scale = getCurrentScale();
        pianoRollComponent.intelligentCorrectPitch (strength, scale);
        pianoRollComponent.repaint();
        updatePropertiesFromSelection();
    };
    content.addAndMakeVisible (correctPitchButton);

    // Auto Level button
    levelButton.setButtonText ("Level");
    levelButton.onClick = [this]()
    {
        int activeTake = processorRef.getActiveTakeIndex();
        if (activeTake < 0 || activeTake >= processorRef.getNumTakes())
            return;

        auto& take = processorRef.getTakes()[static_cast<size_t> (activeTake)];
        float strength = static_cast<float> (quantizeStrengthSlider.getValue()) / 100.0f;
        pianoRollComponent.autoLevelNotes (take.audio.getReadPointer (0),
                                            take.audio.getNumSamples(),
                                            take.sampleRate, strength);
        pianoRollComponent.repaint();
        updatePropertiesFromSelection();
    };
    content.addAndMakeVisible (levelButton);

    // Scale root selector (C, C#, D, ...)
    for (int i = 0; i < 12; ++i)
        scaleRootSelector.addItem (QuantizationEngine::rootNoteName (i), i + 1);
    scaleRootSelector.setSelectedId (1, juce::dontSendNotification); // C
    scaleRootSelector.onChange = [this]()
    {
        pianoRollComponent.setCurrentScale (getCurrentScale());
    };
    content.addAndMakeVisible (scaleRootSelector);

    // Scale type selector
    scaleTypeSelector.addItem ("Chromatic", 1);
    scaleTypeSelector.addItem ("Major", 2);
    scaleTypeSelector.addItem ("Natural Minor", 3);
    scaleTypeSelector.addItem ("Harmonic Minor", 4);
    scaleTypeSelector.addItem ("Pentatonic", 5);
    scaleTypeSelector.addItem ("Blues", 6);
    scaleTypeSelector.addItem ("Dorian", 7);
    scaleTypeSelector.addItem ("Mixolydian", 8);
    scaleTypeSelector.addItem ("Custom", 9);
    scaleTypeSelector.setSelectedId (1, juce::dontSendNotification);
    scaleTypeSelector.onChange = [this]()
    {
        pianoRollComponent.setCurrentScale (getCurrentScale());
        layoutContent(); // shows or hides the notes of the custom scale
    };
    content.addAndMakeVisible (scaleTypeSelector);

    // Custom scale toggle buttons (12 pitch classes)
    {
        const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        for (int i = 0; i < 12; ++i)
        {
            customScaleButtons[i].setButtonText (noteNames[i]);
            customScaleButtons[i].setClickingTogglesState (true);
            customScaleButtons[i].setToggleState (true, juce::dontSendNotification); // all on by default
            customScaleButtons[i].onClick = [this]()
            {
                pianoRollComponent.setCurrentScale (getCurrentScale());
            };
            content.addAndMakeVisible (customScaleButtons[i]);
        }
    }

    // Quantize strength slider (0-100%)
    quantizeStrengthSlider.setup (content, "Strength", 0.0, 100.0, 1.0, 100.0, 0, "%");

    // Reset button
    resetButton.setButtonText ("Reset");
    resetButton.onClick = [this]()
    {
        pianoRollComponent.resetAllEdits();
        pianoRollComponent.repaint();
        updatePropertiesFromSelection();
    };
    content.addAndMakeVisible (resetButton);

    // A/B toggle button: hear the take without the edits
    abToggleButton.setButtonText ("Bypass");
    abToggleButton.setClickingTogglesState (true);
    abToggleButton.setColour (juce::TextButton::buttonOnColourId, InKeyColours::record.withAlpha (0.35f));
    abToggleButton.onClick = [this]()
    {
        processorRef.setBypassEdits (abToggleButton.getToggleState());
    };
    content.addAndMakeVisible (abToggleButton);

    // Detect Key button
    detectKeyButton.setButtonText ("Detect");
    detectKeyButton.onClick = [this]()
    {
        auto result = KeyDetector::detect (pianoRollComponent.getNotes());
        scaleRootSelector.setSelectedId (result.rootNote + 1, juce::sendNotification);
        scaleTypeSelector.setSelectedId (result.scaleTypeIndex + 1, juce::sendNotification);
    };
    content.addAndMakeVisible (detectKeyButton);

    // Settings button (detection settings dialog)
    settingsButton.setButtonText ("Detection");
    settingsButton.onClick = [this]() { showDetectionSettings(); };
    content.addAndMakeVisible (settingsButton);

    // Tuning (A4 reference) controls
    for (auto [label, text] : { std::pair (&keyLabel, "Key"), std::pair (&tuningLabel, "A4") })
    {
        label->setText (text, juce::dontSendNotification);
        label->setFont (pfs::Fonts::getBody (11.0f));
        label->setColour (juce::Label::textColourId, InKeyColours::textDim);
        label->setJustificationType (juce::Justification::centredRight);
        label->setBorderSize ({});
        content.addAndMakeVisible (*label);
    }

    tuningSlider.setSliderStyle (juce::Slider::LinearBar);
    tuningSlider.setRange (415.0, 465.0, 0.1);
    tuningSlider.setValue (440.0, juce::dontSendNotification);
    tuningSlider.setDoubleClickReturnValue (true, 440.0);
    tuningSlider.setNumDecimalPlacesToDisplay (1);
    tuningSlider.setTextValueSuffix (" Hz");
    tuningSlider.setTooltip ("A4 reference frequency (default 440 Hz)");
    tuningSlider.onValueChange = [this]() {
        processorRef.setA4Reference (static_cast<float> (tuningSlider.getValue()));
    };
    content.addAndMakeVisible (tuningSlider);

    // Time quantization controls
    timeQuantizeButton.setButtonText ("Snap Time");
    timeQuantizeButton.onClick = [this]()
    {
        double bpm = bpmSlider.getValue();
        int subdivision = 4; // default quarter note
        switch (subdivisionSelector.getSelectedId())
        {
            case 1: subdivision = 1; break;   // Whole
            case 2: subdivision = 2; break;   // Half
            case 3: subdivision = 4; break;   // Quarter
            case 4: subdivision = 8; break;   // Eighth
            case 5: subdivision = 16; break;  // Sixteenth
            default: subdivision = 4; break;
        }
        float strength = static_cast<float> (quantizeStrengthSlider.getValue()) / 100.0f;

        // Get capture start time offset for grid alignment
        double captureStartTime = 0.0;
        int activeTake = processorRef.getActiveTakeIndex();
        if (activeTake >= 0 && activeTake < processorRef.getNumTakes())
        {
            auto& take = processorRef.getTakes()[static_cast<size_t> (activeTake)];
            captureStartTime = static_cast<double> (take.captureStartSampleInDAW) / take.sampleRate;
        }

        pianoRollComponent.quantizeTime (bpm, subdivision, strength, captureStartTime);
        pianoRollComponent.repaint();
        updatePropertiesFromSelection();
    };
    content.addAndMakeVisible (timeQuantizeButton);

    // BPM
    bpmSlider.setup (content, "BPM", 20.0, 300.0, 0.1, 120.0, 1);
    bpmSlider.setTooltip ("Beats per minute for time quantization grid");

    // Subdivision selector
    subdivisionSelector.addItem ("Whole", 1);
    subdivisionSelector.addItem ("Half", 2);
    subdivisionSelector.addItem ("Quarter", 3);
    subdivisionSelector.addItem ("Eighth", 4);
    subdivisionSelector.addItem ("16th", 5);
    subdivisionSelector.setSelectedId (3, juce::dontSendNotification); // Default to quarter note
    subdivisionSelector.setTooltip ("Beat grid subdivision for time quantization");
    content.addAndMakeVisible (subdivisionSelector);

    // Preset panel
    presetPanel.onGatherSettings = [this]() { return gatherCurrentSettings(); };
    presetPanel.onApplyPreset = [this](const PresetData& preset) { applyPreset (preset); };
    presetPanel.onMessage = [this](const juce::String& text) { showMessage (text); };
    content.addAndMakeVisible (presetPanel);

    // Try to read BPM from DAW transport
    if (auto* playHead = processorRef.getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (auto bpm = pos->getBpm())
                bpmSlider.setValue (*bpm, juce::dontSendNotification);
        }
    }

    // MIDI Export button
    exportMidiButton.setButtonText ("Export MIDI");
    exportMidiButton.onClick = [this]()
    {
        auto chooser = std::make_shared<juce::FileChooser> (
            "Export MIDI", juce::File::getSpecialLocation (juce::File::userDesktopDirectory),
            "*.mid");

        chooser->launchAsync (juce::FileBrowserComponent::saveMode
                               | juce::FileBrowserComponent::canSelectFiles,
            [this, chooser] (const juce::FileChooser& fc)
            {
                auto result = fc.getResult();
                if (result != juce::File())
                {
                    auto file = result.withFileExtension ("mid");
                    bool ok = MidiExporter::exportToFile (file, pianoRollComponent.getNotes());
                    showMessage (ok ? "MIDI exported: " + file.getFileName() : juce::String ("MIDI export failed"));
                }
            });
    };
    content.addAndMakeVisible (exportMidiButton);

    // Status label
    statusLabel.setFont (pfs::Fonts::getBody (11.0f));
    statusLabel.setColour (juce::Label::textColourId, InKeyColours::textDim);
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    content.addAndMakeVisible (statusLabel);

    // Waveform + pitch curve
    content.addAndMakeVisible (waveformComponent);
    content.addAndMakeVisible (pitchCurveComponent);

    // Piano roll
    content.addChildComponent (pianoRollComponent);
    pianoRollComponent.addListener (this);

    // Detection settings, on top of the piano roll
    content.addChildComponent (detectionSettings);
    detectionSettings.onReanalyze = [this] (PitchDetector::Settings pitchSettings, NoteSegmenter::Settings segSettings)
    {
        processorRef.getPitchDetectorSettings() = pitchSettings;
        processorRef.getNoteSegmenter().setSettings (segSettings);
        processorRef.reanalyzeActiveTake();
    };

    // Window and text size
    viewButton.setButtonText ("View");
    viewButton.setTooltip ("Size of the window, the text and the controls");
    viewButton.onClick = [this]() { showViewMenu(); };
    content.addAndMakeVisible (viewButton);

    // Properties panel
    content.addAndMakeVisible (propertiesPanel);
    propertiesPanel.onPropertyChanged = [this] (int noteId, float pitchShift, float formantShift,
                                                 double timeOffset, double durationScale,
                                                 float gainDB, float vibratoDepthScale,
                                                 float driftScale, float sibilantGainDB,
                                                 float fadeInMs, float fadeOutMs)
    {
        pianoRollComponent.editNoteProperty (noteId, pitchShift, formantShift,
                                              timeOffset, durationScale, gainDB,
                                              vibratoDepthScale, driftScale, sibilantGainDB,
                                              fadeInMs, fadeOutMs);
        pianoRollComponent.repaint();
    };

    propertiesPanel.onMultiPropertyChanged = [this] (float pitchDelta, float formantDelta,
                                                      float gainDelta, float vibratoDelta,
                                                      float driftDelta, float sibGainDelta,
                                                      float fadeInDelta, float fadeOutDelta)
    {
        // Apply delta to all selected notes
        const auto& selectedIds = pianoRollComponent.getSelectedNoteIds();
        if (selectedIds.empty())
            return;

        for (const auto& note : pianoRollComponent.getNotes())
        {
            if (selectedIds.count (note.id))
            {
                float newPitch = juce::jlimit (-24.0f, 24.0f,
                                                note.pitchShiftSemitones + pitchDelta);
                float newFormant = juce::jlimit (-12.0f, 12.0f,
                                                  note.formantShiftSemitones + formantDelta);
                float newGain = juce::jlimit (-24.0f, 12.0f,
                                               note.gainDB + gainDelta);
                float newVibrato = juce::jlimit (0.0f, 2.0f,
                                                   note.vibratoDepthScale + vibratoDelta);
                float newDrift = juce::jlimit (0.0f, 1.0f,
                                                note.driftScale + driftDelta);
                float newSibGain = juce::jlimit (-12.0f, 6.0f,
                                                    note.sibilantGainDB + sibGainDelta);
                float newFadeIn = juce::jlimit (0.0f, 100.0f,
                                                  note.fadeInMs + fadeInDelta);
                float newFadeOut = juce::jlimit (0.0f, 100.0f,
                                                   note.fadeOutMs + fadeOutDelta);
                pianoRollComponent.editNoteProperty (note.id, newPitch, newFormant,
                                                      note.timeOffset, note.durationScale,
                                                      newGain, newVibrato, newDrift,
                                                      newSibGain, newFadeIn, newFadeOut);
            }
        }
        pianoRollComponent.repaint();
    };

    processorRef.getPitchAnalyzer().addListener (this);

    // Restore tuning slider from processor state
    tuningSlider.setValue (static_cast<double> (processorRef.getA4Reference()), juce::dontSendNotification);

    // Restore state if editor re-opened with existing takes
    if (processorRef.getState() == PluginState::EDITING
        && processorRef.getNumTakes() > 0)
    {
        showPianoRoll = true;
        auto* activeTake = processorRef.switchToTake (processorRef.getActiveTakeIndex());
        if (activeTake != nullptr)
        {
            pianoRollComponent.setData (activeTake->notes, activeTake->pitchCurve, activeTake->duration);
            pianoRollComponent.setVisible (true);
            waveformComponent.setVisible (false);
            pitchCurveComponent.setVisible (false);

            updateTakeSelector();
        }
    }

    // ARA mode: hide capture controls and listen for analysis
#if JucePlugin_Enable_ARA
    if (processorRef.isInARAMode())
    {
        captureButton.setVisible (false);

        if (auto* dc = processorRef.getARADocumentController())
            dc->addListener (this);
    }
#endif

    // Tooltips
    captureButton.setTooltip ("Start/stop audio capture (R)");
    playButton.setTooltip ("Play/stop edited audio (Space)");
    undoButton.setTooltip ("Undo last edit (Cmd+Z)");
    redoButton.setTooltip ("Redo last edit (Cmd+Shift+Z)");
    quantizeButton.setTooltip ("Snap notes to scale (Q)");
    correctPitchButton.setTooltip ("Intelligent pitch correction: far-off notes get more correction");
    levelButton.setTooltip ("Auto-level note volumes to a uniform level");
    resetButton.setTooltip ("Reset all edits to original");
    abToggleButton.setTooltip ("Hear the original, without your edits (B)");
    alignButton.setTooltip ("Align active take to reference using DTW");
    detectKeyButton.setTooltip ("Auto-detect musical key");
    exportMidiButton.setTooltip ("Export notes as MIDI file");
    settingsButton.setTooltip ("Adjust pitch detection and note segmentation settings");
    scaleRootSelector.setTooltip ("Scale root note");
    scaleTypeSelector.setTooltip ("Scale type");
    quantizeStrengthSlider.setTooltip ("Quantize strength (0-100%)");
    timeQuantizeButton.setTooltip ("Snap note start times to beat grid (T)");

    // Controls made before they had a parent still have the default colours
    sendLookAndFeelChange();
    updateControls();

    setResizable (true, true);
    setContentLimits (960, 540, 3840, 2160);
    setContentSize (1060, 700);
    startTimer (50);
}

InKeyEditor::~InKeyEditor()
{
    setLookAndFeel (nullptr);
    stopTimer();

#if JucePlugin_Enable_ARA
    if (auto* dc = processorRef.getARADocumentController())
        dc->removeListener (this);
#endif

    processorRef.getPitchAnalyzer().removeListener (this);
    pianoRollComponent.removeListener (this);

    // Save current take's notes on editor close
    if (showPianoRoll && processorRef.getActiveTakeIndex() >= 0)
        processorRef.saveActiveTakeNotes (pianoRollComponent.getNotes());
}

void InKeyEditor::paintContent (juce::Graphics& g)
{
    g.fillAll (InKeyColours::background);

    InKeyLookAndFeel::drawBar (g, headerArea.toFloat());
    InKeyLookAndFeel::drawBar (g, toolbarArea.toFloat());
    InKeyLookAndFeel::drawGroup (g, tuneArea.toFloat(), "TUNE");
    InKeyLookAndFeel::drawGroup (g, timeArea.toFloat(), "TIME");

    const auto title = headerArea.withTrimmedLeft (14).withWidth (120);
    g.setFont (pfs::Fonts::getTitle (19.0f));
    g.setColour (juce::Colour (0x40000000));
    g.drawText ("IN KEY", title.translated (1, 1), juce::Justification::centredLeft);
    g.setColour (InKeyColours::textBright);
    g.drawText ("IN KEY", title, juce::Justification::centredLeft);
}

void InKeyEditor::layoutContent()
{
    auto area = content.getLocalBounds();
    const auto centred = [] (juce::Rectangle<int> r) { return r.withSizeKeepingCentre (r.getWidth(), 24); };

    // === Header: name, undo, presets, bypass, view ===
    headerArea = area.removeFromTop (40);
    auto header = headerArea.reduced (8, 0);
    presetPanel.setBounds (centred (header.withSizeKeepingCentre (340, header.getHeight())));
    viewButton.setBounds (centred (header.removeFromRight (48)));
    header.removeFromRight (4);
    abToggleButton.setBounds (centred (header.removeFromRight (62)));
    header.removeFromLeft (124);
    undoButton.setBounds (centred (header.removeFromLeft (36)));
    header.removeFromLeft (4);
    redoButton.setBounds (centred (header.removeFromLeft (36)));

    // === Toolbar: recording and takes on the left, key and tuning on the right ===
    toolbarArea = area.removeFromTop (36);
    auto toolbar = toolbarArea.reduced (8, 0);
    captureButton.setBounds (centred (toolbar.removeFromLeft (92)));
    toolbar.removeFromLeft (4);
    playButton.setBounds (centred (toolbar.removeFromLeft (72)));
    toolbar.removeFromLeft (12);
    takeSelector.setBounds (centred (toolbar.removeFromLeft (112)));
    toolbar.removeFromLeft (4);
    alignButton.setBounds (centred (toolbar.removeFromLeft (60)));

    tuningSlider.setBounds (centred (toolbar.removeFromRight (84)));
    toolbar.removeFromRight (6);
    tuningLabel.setBounds (centred (toolbar.removeFromRight (22)));
    toolbar.removeFromRight (12);
    detectKeyButton.setBounds (centred (toolbar.removeFromRight (64)));
    toolbar.removeFromRight (4);
    scaleTypeSelector.setBounds (centred (toolbar.removeFromRight (136)));
    toolbar.removeFromRight (4);
    scaleRootSelector.setBounds (centred (toolbar.removeFromRight (56)));
    toolbar.removeFromRight (6);
    keyLabel.setBounds (centred (toolbar.removeFromRight (30)));

    // The notes of a custom scale, in a row below
    const bool isCustomScale = scaleTypeSelector.getSelectedId() == 9;
    if (isCustomScale)
    {
        auto row = area.removeFromTop (30).reduced (8, 3);
        toolbarArea.setBottom (area.getY());
        row = row.removeFromRight (12 * 36);
        for (auto& button : customScaleButtons)
            button.setBounds (row.removeFromLeft (36).reduced (2, 0));
    }
    for (auto& button : customScaleButtons)
        button.setVisible (isCustomScale);

    // === Footer: status and what is needed less often; the corner is for resizing ===
    footerArea = area.removeFromBottom (30);
    auto footer = footerArea.reduced (8, 3).withTrimmedRight (12);
    exportMidiButton.setBounds (footer.removeFromRight (88));
    footer.removeFromRight (4);
    settingsButton.setBounds (footer.removeFromRight (78));
    footer.removeFromRight (8);
    statusLabel.setBounds (footer);

    // === Controls: the selected note, tuning all notes, timing of all notes ===
    auto controls = area.removeFromBottom (124).withTrimmedTop (6).reduced (6, 0);
    timeArea = controls.removeFromRight (160);
    controls.removeFromRight (6);
    tuneArea = controls.removeFromRight (224);
    controls.removeFromRight (6);
    propertiesPanel.setBounds (controls);

    auto tune = tuneArea.reduced (8, 5);
    quantizeStrengthSlider.place (tune.removeFromRight (66));
    tune.removeFromRight (6);
    tune.removeFromTop (InKeyLookAndFeel::kGroupTitleHeight + 6);
    const int column = (tune.getWidth() - 4) / 2;
    auto row = tune.removeFromTop (26);
    quantizeButton.setBounds (row.removeFromLeft (column));
    correctPitchButton.setBounds (row.removeFromRight (column));
    tune.removeFromTop (6);
    row = tune.removeFromTop (26);
    levelButton.setBounds (row.removeFromLeft (column));
    resetButton.setBounds (row.removeFromRight (column));

    auto time = timeArea.reduced (8, 5);
    bpmSlider.place (time.removeFromRight (62));
    time.removeFromRight (6);
    time.removeFromTop (InKeyLookAndFeel::kGroupTitleHeight + 6);
    subdivisionSelector.setBounds (time.removeFromTop (26));
    time.removeFromTop (6);
    timeQuantizeButton.setBounds (time.removeFromTop (26));

    // === Display ===
    waveformComponent.setBounds (area);
    pitchCurveComponent.setBounds (area);
    pianoRollComponent.setBounds (area);
    detectionSettings.setBounds (area.withSizeKeepingCentre (DetectionSettingsDialog::kWidth, DetectionSettingsDialog::kHeight));

    content.repaint();
}

void InKeyEditor::showViewMenu()
{
    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    addViewItems (menu, { { "Small", 960, 600 }, { "Medium", 1060, 700 }, { "Large", 1440, 900 } });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&viewButton).withDeletionCheck (*this));
}

void InKeyEditor::showDetectionSettings()
{
    if (detectionSettings.isVisible())
        detectionSettings.setVisible (false);
    else
        detectionSettings.open (processorRef.getPitchDetectorSettings(), processorRef.getNoteSegmenter().getSettings());
}

void InKeyEditor::showMessage (const juce::String& text)
{
    statusLabel.setText (text, juce::dontSendNotification);
    messageEnd = juce::Time::getMillisecondCounter() + 5000;
}

void InKeyEditor::updateControls()
{
#if JucePlugin_Enable_ARA
    const bool ara = processorRef.isInARAMode();
#else
    const bool ara = false;
#endif
    const auto state = processorRef.getState();
    const bool playing = state == PluginState::PLAYING;
    const bool recording = state == PluginState::CAPTURING;
    const bool editing = showPianoRoll && (ara || state == PluginState::EDITING);
    // Notes can be changed while they play. Clicking a note plays it, so
    // dimming all of this then would flicker.
    const bool notesEditable = editing || (showPianoRoll && playing);

    captureButton.setButtonText (recording ? "Stop" : processorRef.getNumTakes() > 0 ? "New Take" : "Capture");
    InKeyLookAndFeel::setIcon (captureButton, recording ? InKeyLookAndFeel::Icon::stop : InKeyLookAndFeel::Icon::record);
    captureButton.setEnabled (state == PluginState::IDLE || state == PluginState::EDITING || recording);

    playButton.setButtonText (playing ? "Stop" : "Play");
    InKeyLookAndFeel::setIcon (playButton, playing ? InKeyLookAndFeel::Icon::stop : InKeyLookAndFeel::Icon::play);
    playButton.setEnabled (editing || playing);

    undoButton.setEnabled (notesEditable && pianoRollComponent.canUndo());
    redoButton.setEnabled (notesEditable && pianoRollComponent.canRedo());

    const bool severalTakes = processorRef.getNumTakes() > 1;
    takeSelector.setVisible (severalTakes);
    takeSelector.setEnabled (editing);
    alignButton.setVisible (severalTakes);
    alignButton.setEnabled (editing && processorRef.getActiveTakeIndex() != processorRef.getReferenceTakeIndex());

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &abToggleButton, &presetPanel, &scaleRootSelector, &scaleTypeSelector, &detectKeyButton, &tuningSlider,
             &quantizeStrengthSlider, &quantizeButton, &correctPitchButton, &levelButton, &resetButton,
             &bpmSlider, &subdivisionSelector, &timeQuantizeButton, &exportMidiButton, &propertiesPanel })
        c->setEnabled (notesEditable);
    settingsButton.setEnabled (editing);
    for (auto& button : customScaleButtons)
        button.setEnabled (notesEditable);

    if (! notesEditable)
        detectionSettings.setVisible (false);
}

void InKeyEditor::timerCallback()
{
    updateControls();
    const auto showStatus = [this] (const juce::String& text)
    {
        if (juce::Time::getMillisecondCounter() >= messageEnd)
            statusLabel.setText (text, juce::dontSendNotification);
    };

#if JucePlugin_Enable_ARA
    if (processorRef.isInARAMode())
    {
        // ARA mode: no capture states to manage
        // Update DAW playhead tracking if editing
        if (showPianoRoll)
        {
            if (processorRef.dawIsPlaying.load())
            {
                double playPos = processorRef.dawPlayheadInCapture.load();
                pianoRollComponent.setPlayheadPosition (playPos);
            }
            else
            {
                pianoRollComponent.setPlayheadPosition (-1.0);
            }
        }
        return;
    }
#endif

    auto state = processorRef.getState();

    if (state == PluginState::CAPTURING)
    {
        auto duration = processorRef.getAudioCapture().getCapturedDurationSeconds();
        showStatus ("Recording... " + juce::String (duration, 1) + "s");
    }
    else if (state == PluginState::ANALYZING)
    {
        auto progress = processorRef.getPitchAnalyzer().getProgress();
        showStatus ("Analyzing... " + juce::String (static_cast<int> (progress * 100.0f)) + "%");
    }
    else if (state == PluginState::EDITING)
    {

        // Try to update BPM from DAW transport if still at default
        if (showPianoRoll)
        {
            if (auto* playHead = processorRef.getPlayHead())
            {
                if (auto pos = playHead->getPosition())
                {
                    if (auto bpm = pos->getBpm())
                    {
                        if (*bpm > 0.0 && std::abs (bpmSlider.getValue() - 120.0) < 0.01)
                            bpmSlider.setValue (*bpm, juce::dontSendNotification);
                    }
                }
            }
        }

        // Show playhead if DAW transport is playing through our region
        if (processorRef.dawIsPlaying.load())
        {
            double playPos = processorRef.dawPlayheadInCapture.load();
            pianoRollComponent.setPlayheadPosition (playPos);
        }
        else
        {
            pianoRollComponent.setPlayheadPosition (-1.0);
        }

        auto numNotes = pianoRollComponent.getNotes().size();
        int takeNum = processorRef.getActiveTakeIndex() + 1;
        int totalTakes = processorRef.getNumTakes();

        juce::String info;
        if (totalTakes > 1)
            info = "Take " + juce::String (takeNum) + "/" + juce::String (totalTakes) + ", ";

        auto& activeTakes = processorRef.getTakes();
        if (processorRef.getActiveTakeIndex() >= 0
            && processorRef.getActiveTakeIndex() < static_cast<int> (activeTakes.size()))
        {
            auto duration = activeTakes[static_cast<size_t> (processorRef.getActiveTakeIndex())].duration;
            info += juce::String (duration, 1) + "s, ";
        }

        info += juce::String (numNotes) + " notes";

        // Show selection info
        const auto& selectedIds = pianoRollComponent.getSelectedNoteIds();
        if (selectedIds.size() > 1)
        {
            info += " | " + juce::String (static_cast<int> (selectedIds.size())) + " selected";
        }
        else if (selectedIds.size() == 1)
        {
            int selectedId = *selectedIds.begin();
            for (const auto& note : pianoRollComponent.getNotes())
            {
                if (note.id == selectedId)
                {
                    int displayMidi = note.midiNote + static_cast<int> (std::round (note.pitchShiftSemitones));
                    info += " | " + juce::String (Note::midiToNoteName (displayMidi))
                            + juce::String (Note::midiToOctave (displayMidi));

                    if (std::abs (note.pitchShiftSemitones) > 0.01f)
                    {
                        int wholeSt = static_cast<int> (std::round (note.pitchShiftSemitones));
                        float cents = (note.pitchShiftSemitones - static_cast<float> (wholeSt)) * 100.0f;
                        juce::String shiftStr = (wholeSt > 0 ? "+" : "") + juce::String (wholeSt) + " st";
                        if (std::abs (cents) > 0.5f)
                            shiftStr += " " + juce::String (static_cast<int> (cents)) + "c";
                        info += " (" + shiftStr + ")";
                    }
                    else
                    {
                        info += " (" + juce::String (note.originalPitch, 1) + " Hz)";
                    }
                    break;
                }
            }
        }

        showStatus (info);
    }
    else if (state == PluginState::PLAYING)
    {
        double pos = processorRef.getAudioEngine().getPlaybackPosition();
        pianoRollComponent.setPlayheadPosition (pos);

        showStatus ("Playing... " + juce::String (pos, 1) + "s");
    }
    else
    {
        showStatus ("Ready. Press Capture to record.");
    }
}

void InKeyEditor::analysisComplete()
{
    showPianoRoll = true;

    int activeIdx = processorRef.getActiveTakeIndex();
    if (activeIdx >= 0 && activeIdx < processorRef.getNumTakes())
    {
        auto& take = processorRef.getTakes()[static_cast<size_t> (activeIdx)];
        pianoRollComponent.setData (take.notes, take.pitchCurve, take.duration);
    }

    pianoRollComponent.setVisible (true);
    waveformComponent.setVisible (false);
    pitchCurveComponent.setVisible (false);

    updateTakeSelector();
    updateControls();
}

void InKeyEditor::analysisProgress (float /*progress*/)
{
}

#if JucePlugin_Enable_ARA
void InKeyEditor::araAnalysisComplete (juce::ARAAudioSource* source)
{
    auto* dc = processorRef.getARADocumentController();
    if (dc == nullptr)
        return;

    auto* analysis = dc->getAnalysis (source);
    if (analysis == nullptr)
        return;

    // Load analysis results into the piano roll
    showPianoRoll = true;
    double duration = static_cast<double> (analysis->numSamples) / analysis->sampleRate;
    pianoRollComponent.setData (analysis->notes, analysis->pitchCurve, duration);
    pianoRollComponent.setVisible (true);
    waveformComponent.setVisible (false);
    pitchCurveComponent.setVisible (false);

    statusLabel.setText ("ARA: " + juce::String (analysis->notes.size()) + " notes detected",
                         juce::dontSendNotification);
    updateControls();
}

void InKeyEditor::araAnalysisProgress (juce::ARAAudioSource* /*source*/, float progress)
{
    statusLabel.setText ("Analyzing... " + juce::String (static_cast<int> (progress * 100.0f)) + "%",
                         juce::dontSendNotification);
}
#endif

void InKeyEditor::noteSelected (const Note* note)
{
    // Called for single selection or first selected note
    // Full selection handling is in selectionChanged
    (void) note;
}

void InKeyEditor::selectionChanged (const std::set<int>& selectedIds)
{
    updatePropertiesFromSelection();
    (void) selectedIds;
}

void InKeyEditor::noteEdited (const Note& note)
{
    updatePropertiesFromSelection();
    (void) note;
}

void InKeyEditor::noteAuditionRequested (const Note& note)
{
    // Skip audition if DAW is playing or not in editing state
    if (processorRef.dawIsPlaying.load() || processorRef.getState() != PluginState::EDITING)
        return;

    int activeTake = processorRef.getActiveTakeIndex();
    if (activeTake < 0 || activeTake >= processorRef.getNumTakes())
        return;

    auto& take = processorRef.getTakes()[static_cast<size_t> (activeTake)];

    // Render just this one note
    NoteList singleNote;
    singleNote.push_back (note);

    auto rendered = processorRef.getAudioEngine().render (take.audio, take.sampleRate,
                                                           singleNote, take.pitchCurve);

    if (rendered.getNumSamples() > 0)
    {
        // Trim to just the note's region
        int startSample = static_cast<int> (note.editedStartTime() * take.sampleRate);
        int endSample = static_cast<int> ((note.editedStartTime() + note.editedDuration()) * take.sampleRate);
        startSample = juce::jlimit (0, rendered.getNumSamples(), startSample);
        endSample = juce::jlimit (startSample, rendered.getNumSamples(), endSample);
        int length = endSample - startSample;

        if (length > 0)
        {
            juce::AudioBuffer<float> trimmed (1, length);
            trimmed.copyFrom (0, 0, rendered, 0, startSample, length);
            processorRef.startPreviewPlayback (trimmed, take.sampleRate);
        }
    }
}

void InKeyEditor::playFromPositionRequested (double timeInSeconds)
{
    if (processorRef.getState() == PluginState::EDITING && showPianoRoll)
    {
        processorRef.startPlaybackFromPosition (pianoRollComponent.getNotes(), timeInSeconds);
    }
}

void InKeyEditor::notesChanged()
{
#if JucePlugin_Enable_ARA
    if (processorRef.isInARAMode())
    {
        // ARA mode: update the analysis data with edited notes and re-render
        if (auto* dc = processorRef.getARADocumentController())
        {
            if (auto* araController = dc->getDocumentController())
            {
                // Find the first active ARA source with analysis and update its notes
                if (auto* doc = araController->getDocument<juce::ARADocument>())
                {
                    for (auto* source : doc->getAudioSources())
                    {
                        auto* analysis = dc->getAnalysis (source);
                        if (analysis != nullptr && analysis->analysisComplete.load())
                        {
                            analysis->notes = pianoRollComponent.getNotes();
                            break;
                        }
                    }
                }

                // Signal all playback renderers to re-render
                for (auto* renderer : araController->getPlaybackRenderers<InKeyPlaybackRenderer>())
                {
                    renderer->notifyEditsChanged();
                }
            }
        }
        return;
    }
#endif

    // Save edited notes to active take and request background re-render
    if (processorRef.getActiveTakeIndex() >= 0)
        processorRef.saveActiveTakeNotes (pianoRollComponent.getNotes());

    processorRef.requestRender();
}

void InKeyEditor::updatePropertiesFromSelection()
{
    const auto& selectedIds = pianoRollComponent.getSelectedNoteIds();

    if (selectedIds.empty())
    {
        propertiesPanel.setSelectedNote (nullptr);
        return;
    }

    if (selectedIds.size() == 1)
    {
        int selectedId = *selectedIds.begin();
        for (const auto& note : pianoRollComponent.getNotes())
        {
            if (note.id == selectedId)
            {
                propertiesPanel.setSelectedNote (&note);
                return;
            }
        }
        propertiesPanel.setSelectedNote (nullptr);
        return;
    }

    // Multiple selection
    std::vector<const Note*> selectedNotes;
    for (const auto& note : pianoRollComponent.getNotes())
    {
        if (selectedIds.count (note.id))
            selectedNotes.push_back (&note);
    }
    propertiesPanel.setSelectedNotes (selectedNotes);
}

void InKeyEditor::updateTakeSelector()
{
    takeSelector.clear (juce::dontSendNotification);

    for (int i = 0; i < processorRef.getNumTakes(); ++i)
    {
        juce::String name = "Take " + juce::String (i + 1);
        if (i == processorRef.getReferenceTakeIndex())
            name += " (ref)";

        takeSelector.addItem (name, i + 1); // ComboBox IDs are 1-based
    }

    takeSelector.setSelectedId (processorRef.getActiveTakeIndex() + 1, juce::dontSendNotification);
}

void InKeyEditor::switchToTake (int index)
{
    // Save current take's notes
    if (processorRef.getActiveTakeIndex() >= 0)
        processorRef.saveActiveTakeNotes (pianoRollComponent.getNotes());

    auto* take = processorRef.switchToTake (index);
    if (take != nullptr)
    {
        pianoRollComponent.setData (take->notes, take->pitchCurve, take->duration);
        pianoRollComponent.repaint();
        propertiesPanel.setSelectedNote (nullptr);
        updateTakeSelector();
        processorRef.requestRender();
    }
}

void InKeyEditor::performAlignment()
{
    // Save current notes first
    processorRef.saveActiveTakeNotes (pianoRollComponent.getNotes());

    bool success = processorRef.alignActiveTakeToReference();

    if (success)
    {
        // Reload aligned notes into the piano roll
        int activeIdx = processorRef.getActiveTakeIndex();
        if (activeIdx >= 0)
        {
            auto& take = processorRef.getTakes()[static_cast<size_t> (activeIdx)];
            pianoRollComponent.setData (take.notes, take.pitchCurve, take.duration);
            pianoRollComponent.repaint();
        }

        processorRef.requestRender();
        showMessage ("Alignment complete!");
    }
    else
    {
        showMessage ("Alignment failed");
    }
}

ScaleDefinition InKeyEditor::getCurrentScale() const
{
    int root = scaleRootSelector.getSelectedId() - 1;
    if (root < 0) root = 0;

    switch (scaleTypeSelector.getSelectedId())
    {
        case 2:  return QuantizationEngine::majorScale (root);
        case 3:  return QuantizationEngine::naturalMinorScale (root);
        case 4:  return QuantizationEngine::harmonicMinorScale (root);
        case 5:  return QuantizationEngine::pentatonicScale (root);
        case 6:  return QuantizationEngine::bluesScale (root);
        case 7:  return QuantizationEngine::dorianScale (root);
        case 8:  return QuantizationEngine::mixolydianScale (root);
        case 9:
        {
            // Custom scale: read toggle states
            ScaleDefinition custom;
            custom.name = "Custom";
            custom.rootNote = root;
            custom.degrees.resize (12, false);
            for (int i = 0; i < 12; ++i)
                custom.degrees[static_cast<size_t> (i)] = customScaleButtons[i].getToggleState();
            return custom;
        }
        default: return QuantizationEngine::chromaticScale (root);
    }
}

PresetData InKeyEditor::gatherCurrentSettings()
{
    PresetData data;

    // Pitch detection
    const auto& pitchSettings = processorRef.getPitchDetectorSettings();
    data.yinThreshold = pitchSettings.threshold;
    data.minFrequency = pitchSettings.minFrequency;
    data.maxFrequency = pitchSettings.maxFrequency;

    // Note segmentation
    const auto& segSettings = processorRef.getNoteSegmenter().getSettings();
    data.confidenceThreshold = segSettings.confidenceThreshold;
    data.minNoteDuration = segSettings.minNoteDuration;

    // Scale
    data.scaleRootNote = scaleRootSelector.getSelectedId() - 1;
    if (data.scaleRootNote < 0) data.scaleRootNote = 0;
    data.scaleTypeId = scaleTypeSelector.getSelectedId();

    // Custom scale degrees
    for (int i = 0; i < 12; ++i)
        data.customScaleDegrees[i] = customScaleButtons[i].getToggleState();

    // Quantization
    data.quantizeStrength = static_cast<float> (quantizeStrengthSlider.getValue());

    // Time quantization
    data.bpm = bpmSlider.getValue();
    data.subdivisionId = subdivisionSelector.getSelectedId();

    // Tuning
    data.a4Reference = static_cast<float> (tuningSlider.getValue());

    return data;
}

void InKeyEditor::applyPreset (const PresetData& preset)
{
    // Pitch detection
    auto& pitchSettings = processorRef.getPitchDetectorSettings();
    const auto before = gatherCurrentSettings();
    pitchSettings.threshold = preset.yinThreshold;
    pitchSettings.minFrequency = preset.minFrequency;
    pitchSettings.maxFrequency = preset.maxFrequency;

    // Note segmentation
    NoteSegmenter::Settings segSettings;
    segSettings.confidenceThreshold = preset.confidenceThreshold;
    segSettings.minNoteDuration = preset.minNoteDuration;
    processorRef.getNoteSegmenter().setSettings (segSettings);

    // Quantization
    quantizeStrengthSlider.setValue (static_cast<double> (preset.quantizeStrength), juce::dontSendNotification);

    if (preset.includesSong)
    {
        // Scale
        scaleRootSelector.setSelectedId (preset.scaleRootNote + 1, juce::dontSendNotification);
        scaleTypeSelector.setSelectedId (preset.scaleTypeId, juce::dontSendNotification);

        // Custom scale degrees
        for (int i = 0; i < 12; ++i)
            customScaleButtons[i].setToggleState (preset.customScaleDegrees[i], juce::dontSendNotification);

        // Time quantization
        bpmSlider.setValue (preset.bpm, juce::dontSendNotification);
        subdivisionSelector.setSelectedId (preset.subdivisionId, juce::dontSendNotification);

        // Tuning
        tuningSlider.setValue (static_cast<double> (preset.a4Reference), juce::dontSendNotification);
        processorRef.setA4Reference (preset.a4Reference);
    }

    // Update scale in piano roll
    pianoRollComponent.setCurrentScale (getCurrentScale());

    const bool detectsDifferently = ! juce::approximatelyEqual (before.yinThreshold, preset.yinThreshold)
                                    || ! juce::approximatelyEqual (before.minFrequency, preset.minFrequency)
                                    || ! juce::approximatelyEqual (before.maxFrequency, preset.maxFrequency)
                                    || ! juce::approximatelyEqual (before.confidenceThreshold, preset.confidenceThreshold)
                                    || ! juce::approximatelyEqual (before.minNoteDuration, preset.minNoteDuration);
    showMessage ((preset.hint.isNotEmpty() ? preset.hint : preset.name + " loaded.")
                             + (detectsDifferently ? " Re-analyze to find the notes with it." : ""));

    layoutContent();
}

bool InKeyEditor::keyPressed (const juce::KeyPress& key)
{
    auto state = processorRef.getState();

    // Space = Play / Stop
    if (key == juce::KeyPress::spaceKey)
    {
        if (state == PluginState::EDITING && showPianoRoll)
        {
            processorRef.startPlayback (pianoRollComponent.getNotes());
            return true;
        }
        else if (state == PluginState::PLAYING)
        {
            processorRef.stopPlayback();
            return true;
        }
    }

    // R = Capture / Stop capture
    if (key == juce::KeyPress ('r'))
    {
        if (state == PluginState::IDLE || state == PluginState::EDITING)
        {
            captureButton.triggerClick();
            return true;
        }
        else if (state == PluginState::CAPTURING)
        {
            captureButton.triggerClick();
            return true;
        }
    }

    // Q = Quantize pitch (using current scale/strength settings)
    if (key == juce::KeyPress ('q') && showPianoRoll && state == PluginState::EDITING)
    {
        float strength = static_cast<float> (quantizeStrengthSlider.getValue()) / 100.0f;
        auto scale = getCurrentScale();
        pianoRollComponent.quantizePitchToScale (strength, scale);
        pianoRollComponent.repaint();
        updatePropertiesFromSelection();
        return true;
    }

    // T = Quantize time (using current BPM/subdivision/strength settings)
    if (key == juce::KeyPress ('t') && showPianoRoll && state == PluginState::EDITING)
    {
        timeQuantizeButton.triggerClick();
        return true;
    }

    // F = Zoom to fit
    if (key == juce::KeyPress ('f') && showPianoRoll)
    {
        pianoRollComponent.zoomToFit();
        return true;
    }

    // B = Toggle A/B comparison
    if (key == juce::KeyPress ('b') && showPianoRoll && state == PluginState::EDITING)
    {
        abToggleButton.setToggleState (! abToggleButton.getToggleState(), juce::sendNotification);
        return true;
    }

    // Escape = Stop playback
    if (key == juce::KeyPress::escapeKey)
    {
        if (state == PluginState::PLAYING)
        {
            processorRef.stopPlayback();
            return true;
        }
        if (detectionSettings.isVisible())
        {
            detectionSettings.setVisible (false);
            return true;
        }
        return false;
    }

    return false;
}
