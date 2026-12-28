// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#pragma once

#include "InKeyLookAndFeel.h"

// A rotary knob with its name above and its value below. It handles like the
// knobs of the Advanced plugins:
//   drag / wheel    change          Shift-drag        fine
//   double-click    type a value    Cmd/Ctrl-click    back to the default
class Knob : public juce::Slider
{
public:
    static constexpr int kNameHeight = 16;
    static constexpr int kValueHeight = 16;

    Knob()
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, kValueHeight);

        nameLabel.setFont (pfs::Fonts::getBody (10.5f));
        nameLabel.setColour (juce::Label::textColourId, InKeyColours::textDim);
        nameLabel.setJustificationType (juce::Justification::centred);
        nameLabel.setMinimumHorizontalScale (0.85f);
        nameLabel.setBorderSize ({});
        nameLabel.setInterceptsMouseClicks (false, false);
    }

    void setup (juce::Component& parent, const juce::String& name, double min, double max, double step,
                double defaultValue, int decimals, const juce::String& suffix = {})
    {
        setRange (min, max, step);
        setValue (defaultValue, juce::dontSendNotification);
        setDoubleClickReturnValue (true, defaultValue, juce::ModifierKeys::commandModifier);
        textFromValueFunction = [decimals, suffix] (double value) { return pfs::ValueText::fixed (value, decimals) + suffix; };
        updateText();

        nameLabel.setText (name, juce::dontSendNotification);
        parent.addAndMakeVisible (nameLabel);
        parent.addAndMakeVisible (*this);
    }

    // The knob is centred in the area, as large as fits
    void place (juce::Rectangle<int> area)
    {
        nameLabel.setBounds (area.removeFromTop (kNameHeight));
        setBounds (area);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        setMouseDragSensitivity (e.mods.isShiftDown() ? 1500 : 250);
        juce::Slider::mouseDown (e);
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (isEnabled())
            showTextBox();
    }

    void enablementChanged() override
    {
        juce::Slider::enablementChanged();
        nameLabel.setAlpha (isEnabled() ? 1.0f : 0.45f);
    }

private:
    juce::Label nameLabel;
};
