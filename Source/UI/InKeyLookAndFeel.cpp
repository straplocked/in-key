// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 InKey contributors
// This file is part of InKey. See LICENSE for details.

#include "InKeyLookAndFeel.h"

namespace
{
    constexpr float kCorner = 4.0f;
    constexpr float kDisabled = 0.45f;
    const juce::Identifier iconProperty ("icon");

    // The raised surface that buttons and menus share
    void drawSurface (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour top, juce::Colour bottom)
    {
        g.setGradientFill (juce::ColourGradient::vertical (top, bounds.getY(), bottom, bounds.getBottom()));
        g.fillRoundedRectangle (bounds, kCorner);

        g.setColour (InKeyColours::bevelLight);
        g.drawLine (bounds.getX() + kCorner, bounds.getY(), bounds.getRight() - kCorner, bounds.getY(), 1.0f);
        g.setColour (InKeyColours::bevelDark);
        g.drawLine (bounds.getX() + kCorner, bounds.getBottom(), bounds.getRight() - kCorner, bounds.getBottom(), 1.0f);

        g.setColour (InKeyColours::gridLineStrong);
        g.drawRoundedRectangle (bounds, kCorner, 0.5f);
    }

    void drawArrow (juce::Graphics& g, float cx, float cy, float s, bool left)
    {
        const float w = s * (left ? 0.4f : -0.4f), h = s * 0.45f;
        juce::Path p;
        p.addTriangle (cx + w, cy - h, cx + w, cy + h, cx - w, cy);
        g.fillPath (p);
    }

    void drawSave (juce::Graphics& g, float cx, float cy, float s)
    {
        g.fillRect (cx - s * 0.15f, cy - s * 0.45f, s * 0.3f, s * 0.5f);
        juce::Path p;
        p.addTriangle (cx - s * 0.4f, cy + s * 0.05f, cx + s * 0.4f, cy + s * 0.05f, cx, cy + s * 0.45f);
        g.fillPath (p);
        g.drawLine (cx - s * 0.5f, cy + s * 0.6f, cx + s * 0.5f, cy + s * 0.6f, 1.5f);
    }

    void drawUndo (juce::Graphics& g, float cx, float cy, float s, bool redo)
    {
        const float d = redo ? -1.0f : 1.0f;
        juce::Path curve;
        curve.startNewSubPath (cx + d * s * 0.4f, cy + s * 0.15f);
        curve.cubicTo (cx + d * s * 0.4f, cy - s * 0.5f, cx - d * s * 0.4f, cy - s * 0.5f, cx - d * s * 0.4f, cy + s * 0.15f);
        g.strokePath (curve, juce::PathStrokeType (1.5f));
        juce::Path head;
        head.addTriangle (cx - d * s * 0.4f, cy + s * 0.4f, cx - d * s * 0.15f, cy, cx - d * s * 0.65f, cy);
        g.fillPath (head);
    }
}

InKeyLookAndFeel::InKeyLookAndFeel()
{
    using namespace InKeyColours;
    setDefaultSansSerifTypeface (pfs::Fonts::getSpaceGroteskTypeface());

    setColour (juce::ResizableWindow::backgroundColourId, background);
    setColour (juce::Label::textColourId, textBright);
    setColour (juce::Slider::rotarySliderFillColourId, accent);
    setColour (juce::Slider::trackColourId, accent);
    setColour (juce::Slider::textBoxTextColourId, textDim);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::textColourId, textBright);
    setColour (juce::ComboBox::outlineColourId, gridLine);
    setColour (juce::TextButton::buttonColourId, knobBackground);
    setColour (juce::TextButton::buttonOnColourId, accent.withAlpha (0.35f));
    setColour (juce::TextButton::textColourOnId, textBright);
    setColour (juce::TextButton::textColourOffId, textDim);
    setColour (juce::TextEditor::backgroundColourId, background);
    setColour (juce::TextEditor::textColourId, textBright);
    setColour (juce::TextEditor::outlineColourId, gridLineStrong);
    setColour (juce::TextEditor::focusedOutlineColourId, accent);
    setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.4f));
    setColour (juce::TextEditor::highlightedTextColourId, textBright);
    setColour (juce::CaretComponent::caretColourId, accent);
    setColour (juce::PopupMenu::backgroundColourId, panelTop);
    setColour (juce::PopupMenu::textColourId, textBright);
    setColour (juce::PopupMenu::headerTextColourId, accent);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, knobEdge);
    setColour (juce::PopupMenu::highlightedTextColourId, textBright);
    setColour (juce::TooltipWindow::backgroundColourId, panelTop);
    setColour (juce::TooltipWindow::textColourId, textBright);
    setColour (juce::TooltipWindow::outlineColourId, gridLineOctave);
    setColour (juce::AlertWindow::backgroundColourId, panelTop);
    setColour (juce::AlertWindow::textColourId, textBright);
    setColour (juce::AlertWindow::outlineColourId, gridLineOctave);
}

void InKeyLookAndFeel::setIcon (juce::Button& button, Icon icon)
{
    if (button.getProperties().set (iconProperty, static_cast<int> (icon)))
        button.repaint();
}

void InKeyLookAndFeel::drawBar (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setGradientFill (juce::ColourGradient::vertical (InKeyColours::panelTop, area.getY(),
                                                       InKeyColours::panelBottom, area.getBottom()));
    g.fillRect (area);
    g.setColour (InKeyColours::bevelLight);
    g.fillRect (area.withTop (area.getBottom() - 1.0f));
}

void InKeyLookAndFeel::drawGroup (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& title)
{
    area = area.reduced (0.5f);
    g.setGradientFill (juce::ColourGradient::vertical (InKeyColours::panelTop, area.getY(),
                                                       InKeyColours::panelBottom, area.getBottom()));
    g.fillRoundedRectangle (area, kCorner);
    g.setColour (InKeyColours::gridLineStrong);
    g.drawRoundedRectangle (area, kCorner, 1.0f);

    g.setColour (InKeyColours::textDim);
    g.setFont (pfs::Fonts::getBold (10.0f));
    g.drawText (title, area.withTrimmedLeft (9.0f).withTrimmedTop (3.0f).withHeight (16.0f), juce::Justification::centredLeft);
}

//==============================================================================
// JUCE sets tooltips in the font of the default look, which is not this one
static juce::TextLayout layoutTooltip (const juce::String& text)
{
    juce::AttributedString s;
    s.setJustification (juce::Justification::centred);
    s.append (text, pfs::Fonts::getBody (11.0f), InKeyColours::textBright);
    juce::TextLayout layout;
    layout.createLayout (s, 320.0f);
    return layout;
}

juce::Rectangle<int> InKeyLookAndFeel::getTooltipBounds (const juce::String& text, juce::Point<int> pos, juce::Rectangle<int> parentArea)
{
    const auto layout = layoutTooltip (text);
    const int w = juce::roundToInt (std::ceil (layout.getWidth())) + 16, h = juce::roundToInt (std::ceil (layout.getHeight())) + 10;
    return juce::Rectangle<int> (pos.x > parentArea.getCentreX() ? pos.x - (w + 12) : pos.x + 24,
                                 pos.y > parentArea.getCentreY() ? pos.y - (h + 6) : pos.y + 6, w, h)
        .constrainedWithin (parentArea);
}

void InKeyLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
{
    const auto bounds = juce::Rectangle<int> (width, height).toFloat();
    g.setColour (InKeyColours::panelTop);
    g.fillRoundedRectangle (bounds, kCorner);
    g.setColour (InKeyColours::gridLineOctave);
    g.drawRoundedRectangle (bounds.reduced (0.5f), kCorner, 1.0f);
    layoutTooltip (text).draw (g, bounds.withSizeKeepingCentre (320.0f, bounds.getHeight() - 10.0f));
}

//==============================================================================
// Shrinks only as far as needed for the longest item to fit
juce::Font InKeyLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    const auto font = pfs::Fonts::getBody (11.0f);
    const float available = static_cast<float> (box.getWidth()) - 18.0f;
    float widest = 0.0f;
    for (int i = 0; i < box.getNumItems(); ++i)
        widest = juce::jmax (widest, juce::GlyphArrangement::getStringWidth (font, box.getItemText (i)));
    if (widest > available && available > 0.0f)
        return font.withHeight (juce::jmax (10.0f, font.getHeight() * available / widest));
    return font;
}

void InKeyLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (1, 1, box.getWidth() - 16, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setMinimumHorizontalScale (0.85f);
}

// Values under knobs use the fixed-width font
juce::Font InKeyLookAndFeel::getLabelFont (juce::Label& label)
{
    if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr)
        return pfs::Fonts::getMono (10.0f);
    return LookAndFeel_V4::getLabelFont (label);
}

void InKeyLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                     int, int, int, int, juce::ComboBox& box)
{
    if (! box.isEnabled())
        g.setOpacity (kDisabled);
    drawSurface (g, juce::Rectangle<int> (width, height).toFloat().reduced (0.5f),
                 InKeyColours::panelTop, InKeyColours::panelBottom);

    const float x = static_cast<float> (width) - 12.0f, y = static_cast<float> (height) * 0.5f;
    juce::Path arrow;
    arrow.addTriangle (x - 3.0f, y - 2.0f, x + 3.0f, y - 2.0f, x, y + 3.0f);
    g.setColour ((isButtonDown ? InKeyColours::textBright : InKeyColours::axisText)
                     .withMultipliedAlpha (box.isEnabled() ? 1.0f : kDisabled));
    g.fillPath (arrow);
}

void InKeyLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                             bool isHighlighted, bool isDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    auto top = InKeyColours::panelTop, bottom = InKeyColours::panelBottom;
    if (button.getToggleState())
    {
        const auto on = button.findColour (juce::TextButton::buttonOnColourId);
        top = on.brighter (0.1f);
        bottom = on.darker (0.2f);
    }
    drawSurface (g, bounds, top, bottom);

    if (button.isEnabled() && (isHighlighted || isDown))
    {
        g.setColour (isDown ? juce::Colour (0x18ffffff) : juce::Colour (0x0cffffff));
        g.fillRoundedRectangle (bounds, kCorner);
    }
}

void InKeyLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    const float alpha = button.isEnabled() ? 1.0f : kDisabled;
    const auto text = button.getButtonText();
    const auto colour = button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId
                                                                   : juce::TextButton::textColourOffId)
                            .withMultipliedAlpha (alpha);
    g.setColour (colour);

    if (text.length() == 1)
    {
        const float s = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.4f;
        const float cx = bounds.getCentreX(), cy = bounds.getCentreY();
        switch (static_cast<int> (text[0]))
        {
            case 0x25C0: drawArrow (g, cx, cy, s, true);  return;
            case 0x25B6: drawArrow (g, cx, cy, s, false); return;
            case 0x2913: drawSave (g, cx, cy, s);         return;
            case 0x21A9: drawUndo (g, cx, cy, s, false);  return;
            case 0x21AA: drawUndo (g, cx, cy, s, true);   return;
            default: break;
        }
    }

    const auto font = pfs::Fonts::getBody (juce::jmin (13.0f, bounds.getHeight() * 0.5f));
    g.setFont (font);

    const auto icon = static_cast<Icon> (static_cast<int> (button.getProperties().getWithDefault (iconProperty, 0)));
    if (icon != Icon::none)
    {
        constexpr float size = 9.0f, gap = 7.0f;
        const float textWidth = juce::GlyphArrangement::getStringWidth (font, text);
        auto row = bounds.withSizeKeepingCentre (juce::jmin (bounds.getWidth(), size + gap + textWidth + 1.0f), size);
        const auto shape = row.removeFromLeft (size);

        g.setColour ((icon == Icon::play ? InKeyColours::play : InKeyColours::record).withMultipliedAlpha (alpha));
        if (icon == Icon::record)
            g.fillEllipse (shape);
        else if (icon == Icon::stop)
            g.fillRect (shape);
        else
        {
            juce::Path p;
            p.addTriangle (shape.getTopLeft(), shape.getBottomLeft(), { shape.getRight(), shape.getCentreY() });
            g.fillPath (p);
        }
        g.setColour (colour);
        bounds = bounds.withLeft (shape.getRight() + gap).withRight (row.getRight());
        g.drawText (text, bounds, juce::Justification::centredLeft, false);
        return;
    }

    g.drawText (text, bounds, juce::Justification::centred, false);
}

//==============================================================================
void InKeyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                         float startAngle, float endAngle, juce::Slider& slider)
{
    using namespace InKeyColours;
    const auto centre = juce::Rectangle<int> (x, y, width, height).toFloat().getCentre();
    const float radius = static_cast<float> (juce::jmin (width, height)) * 0.5f - 4.0f;
    const float arcRadius = radius - 1.5f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float alpha = slider.isEnabled() ? 1.0f : kDisabled;
    const auto body = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre);

    g.setColour (knobShadow);
    g.fillEllipse (body.translated (0.0f, 1.5f));
    g.setGradientFill ({ knobEdge.withMultipliedAlpha (alpha), centre.x, centre.y,
                         knobBackground.withMultipliedAlpha (alpha), centre.x, centre.y + radius, true });
    g.fillEllipse (body);

    const auto arc = [&] (float from, float to, juce::Colour colour)
    {
        juce::Path p;
        p.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, from, to, true);
        g.setColour (colour.withMultipliedAlpha (alpha));
        g.strokePath (p, juce::PathStrokeType (3.0f));
    };
    arc (startAngle, endAngle, knobBackground.darker (0.3f));

    // Values around zero grow from zero, the others from the left end
    const bool aroundZero = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
    const float from = aroundZero ? startAngle + static_cast<float> (slider.valueToProportionOfLength (0.0)) * (endAngle - startAngle)
                                  : startAngle;
    if (std::abs (angle - from) > 0.005f)
        arc (juce::jmin (from, angle), juce::jmax (from, angle), slider.findColour (juce::Slider::rotarySliderFillColourId));

    g.setColour (textBright.withMultipliedAlpha (alpha));
    g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (centre.getPointOnCircumference (arcRadius, angle)));

    g.setColour (axisText.withMultipliedAlpha (0.4f * alpha));
    for (const float a : { startAngle, endAngle })
        g.drawLine ({ centre.getPointOnCircumference (radius + 1.0f, a), centre.getPointOnCircumference (radius + 3.0f, a) }, 1.0f);
}

void InKeyLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                         float, float, juce::Slider::SliderStyle style, juce::Slider& slider)
{
    using namespace InKeyColours;
    const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
    const float alpha = slider.isEnabled() ? 1.0f : kDisabled;
    const auto colour = slider.findColour (juce::Slider::trackColourId).withMultipliedAlpha (alpha);

    if (style == juce::Slider::LinearBar)
    {
        const auto bounds = slider.getLocalBounds().toFloat().reduced (0.5f);
        drawSurface (g, bounds, panelTop, panelBottom);
        g.setColour (colour);
        g.fillRect (bounds.withTop (bounds.getBottom() - 2.0f).withRight (juce::jmax (bounds.getX(), sliderPos)).reduced (2.0f, 0.0f));
        return;
    }

    const auto track = area.withSizeKeepingCentre (area.getWidth(), 4.0f);
    g.setColour (knobBackground.withMultipliedAlpha (alpha));
    g.fillRoundedRectangle (track, 2.0f);
    g.setColour (colour);
    g.fillRoundedRectangle (track.withRight (sliderPos), 2.0f);
    g.setColour (textBright.withMultipliedAlpha (alpha));
    g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ sliderPos, area.getCentreY() }));
}
