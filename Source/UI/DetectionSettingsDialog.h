// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#pragma once

#include "InKeyLookAndFeel.h"
#include "../Analysis/PitchDetector.h"
#include "../Analysis/NoteSegmenter.h"

// Settings for finding notes. Opens on top of the piano roll, inside the
// plugin window.
class DetectionSettingsDialog : public juce::Component
{
public:
    static constexpr int kWidth = 380, kHeight = 262;

    DetectionSettingsDialog()
    {
        addSlider (yinThresholdSlider, yinThresholdLabel, "YIN threshold", 0.05, 0.5, 0.01, 2);
        addSlider (minFreqSlider, minFreqLabel, "Lowest pitch", 40.0, 200.0, 1.0, 0, " Hz");
        addSlider (maxFreqSlider, maxFreqLabel, "Highest pitch", 400.0, 1200.0, 10.0, 0, " Hz");
        addSlider (confidenceSlider, confidenceLabel, "Confidence", 0.1, 0.8, 0.05, 2);
        addSlider (minDurationSlider, minDurationLabel, "Shortest note", 10.0, 200.0, 5.0, 0, " ms");

        reanalyzeButton.setButtonText ("Re-analyze");
        reanalyzeButton.setTooltip ("Find the notes again with these settings. Edits of this take are lost.");
        reanalyzeButton.onClick = [this]()
        {
            if (onReanalyze)
                onReanalyze (getPitchSettings(), getSegmenterSettings());
        };
        addAndMakeVisible (reanalyzeButton);

        closeButton.setButtonText ("Close");
        closeButton.onClick = [this]() { setVisible (false); };
        addAndMakeVisible (closeButton);
    }

    void open (const PitchDetector::Settings& pitch, const NoteSegmenter::Settings& segments)
    {
        yinThresholdSlider.setValue (pitch.threshold, juce::dontSendNotification);
        minFreqSlider.setValue (pitch.minFrequency, juce::dontSendNotification);
        maxFreqSlider.setValue (pitch.maxFrequency, juce::dontSendNotification);
        confidenceSlider.setValue (segments.confidenceThreshold, juce::dontSendNotification);
        minDurationSlider.setValue (segments.minNoteDuration * 1000.0, juce::dontSendNotification);
        setVisible (true);
        toFront (true);
    }

    PitchDetector::Settings getPitchSettings() const
    {
        PitchDetector::Settings s;
        s.threshold = static_cast<float> (yinThresholdSlider.getValue());
        s.minFrequency = static_cast<float> (minFreqSlider.getValue());
        s.maxFrequency = static_cast<float> (maxFreqSlider.getValue());
        return s;
    }

    NoteSegmenter::Settings getSegmenterSettings() const
    {
        NoteSegmenter::Settings s;
        s.confidenceThreshold = static_cast<float> (confidenceSlider.getValue());
        s.minNoteDuration = minDurationSlider.getValue() / 1000.0;
        return s;
    }

    std::function<void (PitchDetector::Settings, NoteSegmenter::Settings)> onReanalyze;

    void resized() override
    {
        auto area = getLocalBounds().reduced (16, 12);
        area.removeFromTop (32);

        for (auto [label, slider] : { std::pair (&yinThresholdLabel, &yinThresholdSlider),
                                      std::pair (&minFreqLabel, &minFreqSlider),
                                      std::pair (&maxFreqLabel, &maxFreqSlider),
                                      std::pair (&confidenceLabel, &confidenceSlider),
                                      std::pair (&minDurationLabel, &minDurationSlider) })
        {
            auto row = area.removeFromTop (32);
            label->setBounds (row.removeFromLeft (104));
            slider->setBounds (row);
        }

        auto buttons = area.removeFromBottom (26);
        closeButton.setBounds (buttons.removeFromRight (72));
        buttons.removeFromRight (8);
        reanalyzeButton.setBounds (buttons.removeFromRight (104));
    }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        g.fillAll (InKeyColours::panelTop);
        g.setColour (InKeyColours::gridLineOctave);
        g.drawRect (bounds, 1.0f);
        g.setColour (InKeyColours::accent);
        g.fillRect (bounds.withHeight (2.0f));

        g.setColour (InKeyColours::textBright);
        g.setFont (pfs::Fonts::getBold (13.0f));
        g.drawText ("Note detection", bounds.reduced (16.0f, 12.0f).withHeight (22.0f), juce::Justification::centredLeft);
    }

private:
    void addSlider (juce::Slider& slider, juce::Label& label, const juce::String& name,
                    double min, double max, double step, int decimals, const juce::String& suffix = {})
    {
        label.setText (name, juce::dontSendNotification);
        label.setFont (pfs::Fonts::getBody (11.0f));
        label.setColour (juce::Label::textColourId, InKeyColours::textDim);
        label.setBorderSize ({});
        addAndMakeVisible (label);

        slider.setSliderStyle (juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
        slider.setRange (min, max, step);
        slider.textFromValueFunction = [decimals, suffix] (double value) { return pfs::ValueText::fixed (value, decimals) + suffix; };
        slider.updateText();
        addAndMakeVisible (slider);
    }

    juce::Slider yinThresholdSlider;
    juce::Slider minFreqSlider;
    juce::Slider maxFreqSlider;
    juce::Slider confidenceSlider;
    juce::Slider minDurationSlider;
    juce::Label yinThresholdLabel;
    juce::Label minFreqLabel;
    juce::Label maxFreqLabel;
    juce::Label confidenceLabel;
    juce::Label minDurationLabel;
    juce::TextButton reanalyzeButton;
    juce::TextButton closeButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DetectionSettingsDialog)
};
