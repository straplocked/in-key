// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#pragma once

#include <pfs_core/pfs_core.h>

// The palette of the Advanced plugins. What is InKey's own: the violet accent,
// the red of recording and the note colours.
namespace InKeyColours
{
    // === Surfaces ===
    const juce::Colour background       { 0xff040408 };
    const juce::Colour displayArea      { 0xff0e0e18 };
    const juce::Colour panelTop         { 0xff0a0a14 };
    const juce::Colour panelBottom      { 0xff030306 };
    const juce::Colour bevelLight       { 0x14ffffff };
    const juce::Colour bevelDark        { 0x38000000 };

    // === Text ===
    const juce::Colour textBright       { 0xffe8e8e8 };
    const juce::Colour textDim          { 0xff8a9a8a };
    const juce::Colour axisText         { 0xff7f8f7f };

    // === Accents ===
    const juce::Colour accent           { 0xffa87bff };
    const juce::Colour record           { 0xffff5252 };
    const juce::Colour play             { 0xff7aff3a };
    const juce::Colour pitchLine        { 0xffffcc44 };   // drawn envelopes and glides
    const juce::Colour gainUp           { 0xff7aff3a };
    const juce::Colour gainDown         { 0xffff5252 };

    // === Knobs ===
    const juce::Colour knobBackground   { 0xff141422 };
    const juce::Colour knobEdge         { 0xff1e1e34 };
    const juce::Colour knobShadow       { 0x40020204 };

    // === Piano roll ===
    const juce::Colour gridLine         { 0xff141420 };
    const juce::Colour gridLineStrong   { 0xff1e1e2c };
    const juce::Colour gridLineOctave   { 0xff34344a };
    const juce::Colour blackKeyRow      { 0xff090910 };
    const juce::Colour whiteKey         { 0xff1c1c2a };
    const juce::Colour blackKey         { 0xff07070c };
    const juce::Colour outOfScale       { 0x60000000 };

    // === Chromatic note colours (by pitch class 0-11) ===
    const juce::Colour noteChromatic[12] = {
        juce::Colour (0xffff5f57),   // C  - red
        juce::Colour (0xffff7a45),   // C# - red-orange
        juce::Colour (0xffff9a3c),   // D  - orange
        juce::Colour (0xffffb938),   // D# - amber
        juce::Colour (0xffffdc4a),   // E  - yellow
        juce::Colour (0xff7aff3a),   // F  - lime
        juce::Colour (0xff3fe08a),   // F# - green
        juce::Colour (0xff2fd6c8),   // G  - teal
        juce::Colour (0xff3ac8ff),   // G# - cyan
        juce::Colour (0xff6f9fff),   // A  - blue
        juce::Colour (0xffa87bff),   // A# - violet
        juce::Colour (0xffff6ab0),   // B  - pink
    };

    inline juce::Colour getNoteColour (int midiNote, float confidence)
    {
        return noteChromatic[midiNote % 12].withMultipliedBrightness (0.7f + confidence * 0.3f);
    }
}

// The look of the Advanced plugins (fonts, buttons, menus and knobs)
class InKeyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    InKeyLookAndFeel();

    // A button that shows a coloured symbol in front of its text
    enum class Icon { none, record, play, stop };
    static void setIcon (juce::Button&, Icon);

    // The backdrop of the bars at the top and the bottom of the window
    static void drawBar (juce::Graphics&, juce::Rectangle<float> area);
    // A group of controls with its name in the top left corner
    static constexpr int kGroupTitleHeight = 20;
    static void drawGroup (juce::Graphics&, juce::Rectangle<float> area, const juce::String& title);

    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override          { return pfs::Fonts::getBody (12.0f); }
    juce::Font getAlertWindowTitleFont() override   { return pfs::Fonts::getBold (14.0f); }
    juce::Font getAlertWindowMessageFont() override { return pfs::Fonts::getBody (12.0f); }
    juce::Font getAlertWindowFont() override        { return pfs::Fonts::getBody (12.0f); }
    juce::Font getLabelFont (juce::Label&) override;

    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int width, int height) override;

    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int, int, int, int, juce::ComboBox&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isHighlighted, bool isDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool isHighlighted, bool isDown) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
};
