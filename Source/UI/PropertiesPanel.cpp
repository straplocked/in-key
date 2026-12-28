// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#include "PropertiesPanel.h"
#include "InKeyLookAndFeel.h"

PropertiesPanel::PropertiesPanel()
{
    noteLabel.setFont (pfs::Fonts::getBody (11.5f));
    noteLabel.setJustificationType (juce::Justification::centredLeft);
    noteLabel.setBorderSize ({});
    addAndMakeVisible (noteLabel);

    // Accepts note names like "C4" or relative shifts like "+2"
    pitchInputField.setFont (pfs::Fonts::getMono (12.0f));
    pitchInputField.setJustification (juce::Justification::centred);
    pitchInputField.setTextToShowWhenEmpty ("C4", InKeyColours::textDim.withAlpha (0.5f));
    pitchInputField.setTooltip ("Type note name (C4, Bb3) or shift (+2, -1.5st)");
    pitchInputField.addListener (this);
    addAndMakeVisible (pitchInputField);

    pitchShiftSlider.setup   (*this, "Pitch",     -24.0, 24.0,  0.01, 0.0, 2, " st");
    formantShiftSlider.setup (*this, "Formant",   -12.0, 12.0,  0.5,  0.0, 1, " st");
    gainSlider.setup         (*this, "Volume",    -24.0, 12.0,  0.1,  0.0, 1, " dB");
    vibratoSlider.setup      (*this, "Vibrato",     0.0, 2.0,   0.01, 1.0, 2);
    driftSlider.setup        (*this, "Drift",       0.0, 1.0,   0.01, 1.0, 2);
    sibilantGainSlider.setup (*this, "Sibilance", -12.0, 6.0,   0.1,  0.0, 1, " dB");
    fadeInSlider.setup       (*this, "Fade In",     0.0, 100.0, 1.0,  0.0, 0, " ms");
    fadeOutSlider.setup      (*this, "Fade Out",    0.0, 100.0, 1.0,  0.0, 0, " ms");

    vibratoSlider.setTooltip ("How much of the vibrato stays (1 = as sung)");
    driftSlider.setTooltip ("How much of the slow pitch drift stays (1 = as sung)");
    sibilantGainSlider.setTooltip ("Level of the S sounds in this note");

    for (auto* knob : knobs)
        knob->addListener (this);

    setSelectedNote (nullptr);
}

void PropertiesPanel::setSelectedNote (const Note* note)
{
    updatingFromNote = true;
    selectionCount = (note != nullptr) ? 1 : 0;

    if (note == nullptr)
    {
        currentNoteId = -1;
        noteLabel.setText ("Select a note", juce::dontSendNotification);
        noteLabel.setColour (juce::Label::textColourId, InKeyColours::textDim);
        pitchShiftSlider.setValue (0.0, juce::dontSendNotification);
        formantShiftSlider.setValue (0.0, juce::dontSendNotification);
        gainSlider.setValue (0.0, juce::dontSendNotification);
        vibratoSlider.setValue (1.0, juce::dontSendNotification);
        driftSlider.setValue (1.0, juce::dontSendNotification);
        sibilantGainSlider.setValue (0.0, juce::dontSendNotification);
        fadeInSlider.setValue (0.0, juce::dontSendNotification);
        fadeOutSlider.setValue (0.0, juce::dontSendNotification);
        pitchInputField.setText ("", juce::dontSendNotification);
        pitchInputField.setEnabled (false);
        pitchShiftSlider.setEnabled (false);
        formantShiftSlider.setEnabled (false);
        gainSlider.setEnabled (false);
        vibratoSlider.setEnabled (false);
        driftSlider.setEnabled (false);
        sibilantGainSlider.setEnabled (false);
        fadeInSlider.setEnabled (false);
        fadeOutSlider.setEnabled (false);
        prevPitchValue = 0.0f;
        prevFormantValue = 0.0f;
        prevGainValue = 0.0f;
        prevVibratoValue = 1.0f;
        prevDriftValue = 1.0f;
        prevSibilantGainValue = 0.0f;
        prevFadeInValue = 0.0f;
        prevFadeOutValue = 0.0f;
    }
    else
    {
        currentNoteId = note->id;
        noteLabel.setColour (juce::Label::textColourId, InKeyColours::textBright);
        currentMidiNote = note->midiNote;
        currentTimeOffset = note->timeOffset;
        currentDurationScale = note->durationScale;

        int displayMidi = note->midiNote + static_cast<int> (std::round (note->pitchShiftSemitones));
        juce::String info = juce::String (Note::midiToNoteName (displayMidi))
                            + juce::String (Note::midiToOctave (displayMidi))
                            + "  " + juce::String (note->originalPitch, 1) + " Hz";
        noteLabel.setText (info, juce::dontSendNotification);

        // Update pitch input field with current target note name
        juce::String pitchText = juce::String (Note::midiToNoteName (displayMidi))
                                  + juce::String (Note::midiToOctave (displayMidi));
        float cents = (note->pitchShiftSemitones - std::round (note->pitchShiftSemitones)) * 100.0f;
        if (std::abs (cents) > 0.5f)
            pitchText += (cents > 0 ? "+" : "") + juce::String (static_cast<int> (cents)) + "c";
        pitchInputField.setText (pitchText, juce::dontSendNotification);
        pitchInputField.setEnabled (true);

        pitchShiftSlider.setValue (note->pitchShiftSemitones, juce::dontSendNotification);
        formantShiftSlider.setValue (note->formantShiftSemitones, juce::dontSendNotification);
        gainSlider.setValue (note->gainDB, juce::dontSendNotification);
        vibratoSlider.setValue (note->vibratoDepthScale, juce::dontSendNotification);
        driftSlider.setValue (note->driftScale, juce::dontSendNotification);
        sibilantGainSlider.setValue (note->sibilantGainDB, juce::dontSendNotification);
        fadeInSlider.setValue (note->fadeInMs, juce::dontSendNotification);
        fadeOutSlider.setValue (note->fadeOutMs, juce::dontSendNotification);
        pitchShiftSlider.setEnabled (true);
        formantShiftSlider.setEnabled (true);
        gainSlider.setEnabled (true);
        vibratoSlider.setEnabled (true);
        driftSlider.setEnabled (true);
        sibilantGainSlider.setEnabled (! note->sibilantRegions.empty());
        fadeInSlider.setEnabled (true);
        fadeOutSlider.setEnabled (true);
        prevPitchValue = note->pitchShiftSemitones;
        prevFormantValue = note->formantShiftSemitones;
        prevGainValue = note->gainDB;
        prevVibratoValue = note->vibratoDepthScale;
        prevDriftValue = note->driftScale;
        prevSibilantGainValue = note->sibilantGainDB;
        prevFadeInValue = note->fadeInMs;
        prevFadeOutValue = note->fadeOutMs;
    }

    updatingFromNote = false;
}

void PropertiesPanel::setSelectedNotes (const std::vector<const Note*>& selectedNotes)
{
    if (selectedNotes.empty())
    {
        setSelectedNote (nullptr);
        return;
    }

    if (selectedNotes.size() == 1)
    {
        setSelectedNote (selectedNotes[0]);
        return;
    }

    updatingFromNote = true;
    selectionCount = static_cast<int> (selectedNotes.size());
    currentNoteId = selectedNotes[0]->id;

    noteLabel.setColour (juce::Label::textColourId, InKeyColours::textBright);
    noteLabel.setText (juce::String (selectionCount) + " notes", juce::dontSendNotification);

    // Show average values
    float avgPitch = 0.0f;
    float avgFormant = 0.0f;
    float avgGain = 0.0f;
    float avgVibrato = 0.0f;
    float avgDrift = 0.0f;
    float avgSibilantGain = 0.0f;
    float avgFadeIn = 0.0f;
    float avgFadeOut = 0.0f;
    bool anySibilants = false;
    for (const auto* note : selectedNotes)
    {
        avgPitch += note->pitchShiftSemitones;
        avgFormant += note->formantShiftSemitones;
        avgGain += note->gainDB;
        avgVibrato += note->vibratoDepthScale;
        avgDrift += note->driftScale;
        avgSibilantGain += note->sibilantGainDB;
        avgFadeIn += note->fadeInMs;
        avgFadeOut += note->fadeOutMs;
        if (! note->sibilantRegions.empty()) anySibilants = true;
    }
    avgPitch /= static_cast<float> (selectionCount);
    avgFormant /= static_cast<float> (selectionCount);
    avgGain /= static_cast<float> (selectionCount);
    avgVibrato /= static_cast<float> (selectionCount);
    avgDrift /= static_cast<float> (selectionCount);
    avgSibilantGain /= static_cast<float> (selectionCount);
    avgFadeIn /= static_cast<float> (selectionCount);
    avgFadeOut /= static_cast<float> (selectionCount);

    pitchShiftSlider.setValue (avgPitch, juce::dontSendNotification);
    formantShiftSlider.setValue (avgFormant, juce::dontSendNotification);
    gainSlider.setValue (avgGain, juce::dontSendNotification);
    vibratoSlider.setValue (avgVibrato, juce::dontSendNotification);
    driftSlider.setValue (avgDrift, juce::dontSendNotification);
    sibilantGainSlider.setValue (avgSibilantGain, juce::dontSendNotification);
    fadeInSlider.setValue (avgFadeIn, juce::dontSendNotification);
    fadeOutSlider.setValue (avgFadeOut, juce::dontSendNotification);
    pitchShiftSlider.setEnabled (true);
    formantShiftSlider.setEnabled (true);
    gainSlider.setEnabled (true);
    vibratoSlider.setEnabled (true);
    driftSlider.setEnabled (true);
    sibilantGainSlider.setEnabled (anySibilants);
    fadeInSlider.setEnabled (true);
    fadeOutSlider.setEnabled (true);
    prevPitchValue = avgPitch;
    prevFormantValue = avgFormant;
    prevGainValue = avgGain;
    prevVibratoValue = avgVibrato;
    prevDriftValue = avgDrift;
    prevSibilantGainValue = avgSibilantGain;
    prevFadeInValue = avgFadeIn;
    prevFadeOutValue = avgFadeOut;

    updatingFromNote = false;
}

void PropertiesPanel::paint (juce::Graphics& g)
{
    InKeyLookAndFeel::drawGroup (g, getLocalBounds().toFloat(), "NOTE");
}

void PropertiesPanel::resized()
{
    auto area = getLocalBounds().reduced (8, 5);
    auto info = area.removeFromLeft (92).withTrimmedTop (InKeyLookAndFeel::kGroupTitleHeight + 6);
    noteLabel.setBounds (info.removeFromTop (18));
    info.removeFromTop (6);
    pitchInputField.setBounds (info.removeFromTop (24).withTrimmedRight (12));

    const int numKnobs = static_cast<int> (std::size (knobs));
    for (int i = 0; i < numKnobs; ++i)
        knobs[i]->place (area.removeFromLeft (area.getWidth() / (numKnobs - i)));
}

void PropertiesPanel::sliderValueChanged (juce::Slider* slider)
{
    if (updatingFromNote || currentNoteId < 0)
        return;

    if (slider == &pitchShiftSlider || slider == &formantShiftSlider
        || slider == &gainSlider || slider == &vibratoSlider || slider == &driftSlider
        || slider == &sibilantGainSlider || slider == &fadeInSlider || slider == &fadeOutSlider)
    {
        float pitchShift = static_cast<float> (pitchShiftSlider.getValue());
        float formantShift = static_cast<float> (formantShiftSlider.getValue());
        float gain = static_cast<float> (gainSlider.getValue());
        float vibrato = static_cast<float> (vibratoSlider.getValue());
        float drift = static_cast<float> (driftSlider.getValue());
        float sibGain = static_cast<float> (sibilantGainSlider.getValue());
        float fadeIn = static_cast<float> (fadeInSlider.getValue());
        float fadeOut = static_cast<float> (fadeOutSlider.getValue());

        if (selectionCount > 1 && onMultiPropertyChanged)
        {
            // Multi-note mode: apply delta
            float pitchDelta = pitchShift - prevPitchValue;
            float formantDelta = formantShift - prevFormantValue;
            float gainDelta = gain - prevGainValue;
            float vibratoDelta = vibrato - prevVibratoValue;
            float driftDelta = drift - prevDriftValue;
            float sibGainDelta = sibGain - prevSibilantGainValue;
            float fadeInDelta = fadeIn - prevFadeInValue;
            float fadeOutDelta = fadeOut - prevFadeOutValue;
            prevPitchValue = pitchShift;
            prevFormantValue = formantShift;
            prevGainValue = gain;
            prevVibratoValue = vibrato;
            prevDriftValue = drift;
            prevSibilantGainValue = sibGain;
            prevFadeInValue = fadeIn;
            prevFadeOutValue = fadeOut;

            if (std::abs (pitchDelta) > 0.001f || std::abs (formantDelta) > 0.001f
                || std::abs (gainDelta) > 0.001f || std::abs (vibratoDelta) > 0.001f
                || std::abs (driftDelta) > 0.001f || std::abs (sibGainDelta) > 0.001f
                || std::abs (fadeInDelta) > 0.001f || std::abs (fadeOutDelta) > 0.001f)
                onMultiPropertyChanged (pitchDelta, formantDelta, gainDelta, vibratoDelta,
                                         driftDelta, sibGainDelta, fadeInDelta, fadeOutDelta);
        }
        else if (onPropertyChanged)
        {
            onPropertyChanged (currentNoteId, pitchShift, formantShift,
                               currentTimeOffset, currentDurationScale, gain,
                               vibrato, drift, sibGain, fadeIn, fadeOut);
        }
    }
}

void PropertiesPanel::textEditorReturnKeyPressed (juce::TextEditor& editor)
{
    if (&editor == &pitchInputField && currentNoteId >= 0 && selectionCount == 1)
    {
        float newPitch = parsePitchInput (editor.getText(), currentMidiNote);
        if (! std::isnan (newPitch))
        {
            pitchShiftSlider.setValue (newPitch, juce::sendNotification);
        }
    }

    // Unfocus the text field
    editor.moveKeyboardFocusToSibling (false);
}

void PropertiesPanel::textEditorFocusLost (juce::TextEditor& editor)
{
    if (&editor == &pitchInputField && currentNoteId >= 0 && selectionCount == 1)
    {
        float newPitch = parsePitchInput (editor.getText(), currentMidiNote);
        if (! std::isnan (newPitch))
        {
            pitchShiftSlider.setValue (newPitch, juce::sendNotification);
        }
    }
}

float PropertiesPanel::parsePitchInput (const juce::String& text, int midiNote) const
{
    auto trimmed = text.trim();
    if (trimmed.isEmpty())
        return std::nanf ("");

    // Check for relative shifts: "+2", "-1.5", "+3st", "-0.5st"
    if (trimmed[0] == '+' || (trimmed[0] == '-' && trimmed.length() > 1))
    {
        auto numStr = trimmed.removeCharacters ("st");
        float value = numStr.getFloatValue();
        if (value != 0.0f || numStr == "0" || numStr == "+0" || numStr == "-0")
            return juce::jlimit (-24.0f, 24.0f, value);
    }

    // Parse note name: C4, C#4, Db3, Bb5, etc.
    static const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* flatNames[] = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };

    int parsedNote = -1;
    int nameLen = 0;

    for (int i = 0; i < 12; ++i)
    {
        // Try sharp names first (C#, D#, etc.)
        juce::String sharp (noteNames[i]);
        if (trimmed.startsWithIgnoreCase (sharp) && sharp.length() > nameLen)
        {
            parsedNote = i;
            nameLen = sharp.length();
        }

        // Try flat names (Db, Eb, etc.)
        juce::String flat (flatNames[i]);
        if (trimmed.startsWithIgnoreCase (flat) && flat.length() > nameLen)
        {
            parsedNote = i;
            nameLen = flat.length();
        }
    }

    if (parsedNote < 0 || nameLen >= trimmed.length())
        return std::nanf ("");

    // Parse octave number after note name
    auto octaveStr = trimmed.substring (nameLen);
    int octave = octaveStr.getIntValue();
    if (octave < -1 || octave > 9)
        return std::nanf ("");

    // Convert to MIDI: C4 = 60
    int targetMidi = (octave + 1) * 12 + parsedNote;
    targetMidi = juce::jlimit (0, 127, targetMidi);

    // Compute the pitch shift needed to reach the target from the original
    float shift = static_cast<float> (targetMidi - midiNote);
    return juce::jlimit (-24.0f, 24.0f, shift);
}
