#pragma once

// "Mode Simple" of the effects (Zénith, Aurora, Prisme, Bulle): a page with a few big controls,
// drawn above the full editor ("Avancé"). The macros only move the plugin's real parameters.

#include "TchiskibidiInstrumentUI.h"
#include "TchiskibidiParams.h"

namespace tchk
{
// the page itself: transparent (the sky shows), draws with paintFn, refreshed by the editor's timer
struct SimplePage : public juce::Component
{
    std::function<void (juce::Graphics&)> paintFn;
    void paint (juce::Graphics& g) override { if (paintFn) paintFn (g); }
};

// big round macro: drag up/down (or the wheel), double-click = default
class MacroKnob : public juce::Component, public juce::SettableTooltipClient
{
public:
    MacroKnob (juce::String labelIn, juce::Colour c1, juce::Colour c2) : label (std::move (labelIn)), col1 (c1), col2 (c2) {}
    std::function<void (float)> onChange;          // 0..1, called while dragging
    std::function<juce::String (float)> valueText;  // text in the middle (empty = none)
    juce::String sub;                               // small text under the label
    juce::String caption;                           // small text inside, above the value
    float defaultValue = 0.5f;
    bool showLabel = true;
    juce::Colour discTop { 0xff3a2a5a }, discBottom { 0xff10081c }, ink { 0xfff4ecff };
    void setValue (float v, bool notify = false) { value = juce::jlimit (0.0f, 1.0f, v); repaint(); if (notify && onChange) onChange (value); }
    float getValue() const { return value; }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto ring = showLabel ? r.removeFromTop (r.getHeight() - (sub.isNotEmpty() ? 34.0f : 20.0f)) : r;
        const float s = juce::jmin (ring.getWidth(), ring.getHeight());
        const auto c = ring.getCentre();
        const float R = s * 0.5f - 2.0f, w = juce::jmax (4.0f, R * 0.14f);
        const float a0 = -2.35f, a1 = 2.35f, a = a0 + (a1 - a0) * value;
        juce::Path track; track.addCentredArc (c.x, c.y, R - w * 0.5f, R - w * 0.5f, 0, a0, a1, true);
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.strokePath (track, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path arc; arc.addCentredArc (c.x, c.y, R - w * 0.5f, R - w * 0.5f, 0, a0, a, true);
        g.setColour (col1.withAlpha (0.3f)); g.strokePath (arc, juce::PathStrokeType (w * 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (col1, c.x - R, c.y, col2, c.x + R, c.y, false));
        g.strokePath (arc, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float ri = R - w * 2.0f;
        g.setGradientFill (juce::ColourGradient (discTop, c.x - ri * 0.4f, c.y - ri * 0.6f, discBottom, c.x + ri * 0.5f, c.y + ri, true));
        g.fillEllipse (c.x - ri, c.y - ri, ri * 2, ri * 2);
        const auto tip = c.getPointOnCircumference (ri * 0.78f, a);
        g.setColour (juce::Colours::white.withAlpha (0.9f)); g.fillEllipse (tip.x - w * 0.35f, tip.y - w * 0.35f, w * 0.7f, w * 0.7f);
        if (caption.isNotEmpty())
        {
            g.setColour (ink.withAlpha (0.8f)); g.setFont (LNF::font (juce::jmax (10.0f, ri * 0.13f)));
            g.drawText (caption, juce::Rectangle<float> (ri * 2, ri * 0.3f).withCentre (c.translated (0, -ri * 0.42f)), juce::Justification::centred);
        }
        if (valueText)
        {
            g.setColour (ink); g.setFont (LNF::font (juce::jmax (11.0f, ri * 0.42f)));
            g.drawText (valueText (value), juce::Rectangle<float> (ri * 2, ri * 0.8f).withCentre (c), juce::Justification::centred);
        }
        if (showLabel)
        {
            g.setColour (LNF::text); g.setFont (LNF::font (14.0f));
            g.drawText (label, r.removeFromTop (20.0f), juce::Justification::centred);
            if (sub.isNotEmpty()) { g.setColour (LNF::textDim); g.setFont (LNF::font (11.0f, false)); g.drawText (sub, r, juce::Justification::centredTop); }
        }
    }
    void mouseDown (const juce::MouseEvent&) override { startValue = value; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        setValue (startValue + (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / 220.0f);
        if (onChange) onChange (value);
    }
    void mouseDoubleClick (const juce::MouseEvent&) override { setValue (defaultValue, true); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { setValue (value + w.deltaY * 0.08f, true); }
private:
    juce::String label;
    juce::Colour col1, col2;
    float value = 0.5f, startValue = 0.5f;
};

// horizontal slider with words at both ends ("Derrière ... Devant", "léger ... fort")
class MacroSlider : public juce::Component
{
public:
    MacroSlider (juce::String leftIn, juce::String rightIn, juce::Colour c1, juce::Colour c2) : left (std::move (leftIn)), right (std::move (rightIn)), col1 (c1), col2 (c2) {}
    std::function<void (float)> onChange;
    std::function<juce::String (float)> valueText;
    float defaultValue = 0.5f;
    void setValue (float v, bool notify = false) { value = juce::jlimit (0.0f, 1.0f, v); repaint(); if (notify && onChange) onChange (value); }
    float getValue() const { return value; }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto top = r.removeFromTop (18.0f);
        g.setColour (LNF::text); g.setFont (LNF::font (12.5f));
        g.drawText (left, top, juce::Justification::centredLeft);
        g.drawText (right, top, juce::Justification::centredRight);
        if (valueText) { g.setColour (LNF::textDim); g.drawText (valueText (value), top, juce::Justification::centred); }
        auto bar = r.withSizeKeepingCentre (r.getWidth() - 16.0f, 12.0f);
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillRoundedRectangle (bar, 6.0f);
        auto fill = bar.withWidth (bar.getWidth() * value);
        g.setGradientFill (juce::ColourGradient (col1, bar.getX(), 0, col2, bar.getRight(), 0, false)); g.fillRoundedRectangle (fill, 6.0f);
        g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (22, 22).withCentre ({ bar.getX() + bar.getWidth() * value, bar.getCentreY() }));
    }
    void mouseDown (const juce::MouseEvent& e) override { setFromX (e.position.x); }
    void mouseDrag (const juce::MouseEvent& e) override { setFromX (e.position.x); }
    void mouseDoubleClick (const juce::MouseEvent&) override { setValue (defaultValue, true); }
private:
    void setFromX (float x) { setValue ((x - 8.0f) / juce::jmax (1.0f, (float) getWidth() - 16.0f), true); }
    juce::String left, right;
    juce::Colour col1, col2;
    float value = 0.5f;
};

// a rounded card (simple pages draw their panels with it)
inline void drawCard (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill, juce::Colour edge, float radius = 20.0f)
{
    g.setColour (fill); g.fillRoundedRectangle (r, radius);
    g.setColour (edge); g.drawRoundedRectangle (r.reduced (0.75f), radius, 1.5f);
}
inline void drawTag (juce::Graphics& g, const juce::String& t, int x, int y, juce::Colour c, int w = 300)
{
    g.setColour (c); g.setFont (LNF::font (11.0f)); g.drawText (t, x, y, w, 14, juce::Justification::centredLeft);
}
} // namespace tchk
