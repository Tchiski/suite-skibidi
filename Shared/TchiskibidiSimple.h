#pragma once

// "Mode Simple" of the effects (Zénith, Aurora, Prisme, Bulle): a page with a few big controls,
// drawn above the full editor ("Avancé"). The macros only move the plugin's real parameters.

#include "TchiskibidiInstrumentUI.h"
#include "TchiskibidiVersion.h"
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

    bool ringOnly = false;   // only the ticks and the value arc (something else is drawn in the middle)
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto ring = showLabel ? r.removeFromTop (r.getHeight() - (sub.isNotEmpty() ? 34.0f : 20.0f)) : r;
        const float s = juce::jmin (ring.getWidth(), ring.getHeight());
        const auto c = ring.getCentre();
        const float R = s * 0.5f - 3.0f;
        const float a0 = -2.4f, a1 = 2.4f, a = a0 + (a1 - a0) * value;
        const float arcR = R - 2.0f, bez = R * 0.80f, ri = R * 0.64f;
        // value arc, thin with a soft glow
        juce::Path track; track.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, a1, true);
        g.setColour (juce::Colours::white.withAlpha (0.10f)); g.strokePath (track, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path arc; arc.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, a, true);
        g.setColour (col1.withAlpha (0.22f)); g.strokePath (arc, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (col1, c.x - R, c.y + R, col2, c.x + R, c.y - R, false));
        g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // ticks
        for (int i = 0; i <= 30; ++i)
        {
            const float ta = a0 + (a1 - a0) * (float) i / 30.0f;
            const bool major = i % 5 == 0, lit = ta <= a + 0.001f;
            const auto p1 = c.getPointOnCircumference (arcR - 6.0f, ta), p2 = c.getPointOnCircumference (arcR - (major ? 13.0f : 9.0f), ta);
            g.setColour (lit ? col2.withAlpha (major ? 0.95f : 0.7f) : juce::Colours::white.withAlpha (major ? 0.35f : 0.16f));
            g.drawLine ({ p1, p2 }, major ? 1.6f : 1.0f);
        }
        if (! ringOnly)
        {
            // drop shadow, metal bezel, dark glass face
            g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillEllipse (juce::Rectangle<float> (bez * 2, bez * 2).withCentre (c.translated (0, 4)));
            juce::ColourGradient metal (juce::Colour (0xffeeeaf6), c.x - bez, c.y - bez, juce::Colour (0xff221c30), c.x + bez, c.y + bez, false);
            metal.addColour (0.45, juce::Colour (0xff7a7290)); metal.addColour (0.55, juce::Colour (0xff4a4260));
            g.setGradientFill (metal); g.fillEllipse (juce::Rectangle<float> (bez * 2, bez * 2).withCentre (c));
            g.setGradientFill (juce::ColourGradient (discTop, c.x, c.y - ri, discBottom, c.x, c.y + ri, false));
            g.fillEllipse (juce::Rectangle<float> (ri * 2, ri * 2).withCentre (c));
            for (int k = 1; k <= 5; ++k)   // brushed rings
            { g.setColour (juce::Colours::white.withAlpha (0.025f)); g.drawEllipse (juce::Rectangle<float> (ri * 2 * (float) k / 5.5f, ri * 2 * (float) k / 5.5f).withCentre (c), 1.0f); }
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.18f), c.x, c.y - ri, juce::Colours::white.withAlpha (0.0f), c.x, c.y, false));
            g.fillEllipse (juce::Rectangle<float> (ri * 1.6f, ri * 1.0f).withCentre (c.translated (0, -ri * 0.42f)));
            g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawEllipse (juce::Rectangle<float> (ri * 2, ri * 2).withCentre (c), 1.0f);
            // pointer
            const auto p1 = c.getPointOnCircumference (ri * 0.45f, a), p2 = c.getPointOnCircumference (ri * 0.9f, a);
            g.setColour (col2.withAlpha (0.35f)); g.drawLine ({ p1, p2 }, 5.0f);
            g.setColour (juce::Colours::white); g.drawLine ({ p1, p2 }, 2.0f);
        }
        if (caption.isNotEmpty())
        {
            g.setColour (ink.withAlpha (0.75f)); g.setFont (LNF::font (juce::jmax (9.5f, ri * 0.13f)));
            g.drawText (caption, juce::Rectangle<float> (ri * 2, ri * 0.3f).withCentre (c.translated (0, -ri * 0.4f)), juce::Justification::centred);
        }
        if (valueText)
        {
            g.setColour (ink); g.setFont (LNF::font (juce::jmax (11.0f, ri * (ringOnly ? 0.5f : 0.34f))));
            g.drawText (valueText (value), juce::Rectangle<float> (ri * 2, ri * 0.8f).withCentre (c.translated (0, ringOnly ? 6.0f : 0.0f)), juce::Justification::centred);
        }
        if (showLabel)
        {
            g.setColour (LNF::text); g.setFont (LNF::font (13.0f));
            g.drawText (label, r.removeFromTop (20.0f), juce::Justification::centred);
            if (sub.isNotEmpty()) { g.setColour (LNF::textDim); g.setFont (LNF::font (10.5f, false)); g.drawText (sub, r, juce::Justification::centredTop); }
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

// the name of the plugin, engraved in a gradient (like Supernova)
inline void drawTitle (juce::Graphics& g, const juce::String& name, float x, float y, juce::Colour light, juce::Colour deep, juce::Colour dim)
{
    g.setColour (dim); g.setFont (LNF::font (10.0f)); g.drawText (tchk::headerText(), (int) x + 2, (int) y, 260, 12, juce::Justification::centredLeft);
    juce::GlyphArrangement ga; ga.addLineOfText (LNF::font (30.0f), name, x, y + 42.0f);
    juce::Path tp; ga.createPath (tp);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillPath (tp, juce::AffineTransform::translation (0, 2));
    g.setGradientFill (juce::ColourGradient (light, 0, y + 14.0f, deep, 0, y + 44.0f, false)); g.fillPath (tp);
    g.setColour (juce::Colours::white.withAlpha (0.25f)); g.strokePath (tp, juce::PathStrokeType (0.6f));
}

// hexagon chips with the page's colours
inline void styleChips (std::initializer_list<Chip*> chips, juce::Colour offFill)
{
    for (auto* c : chips) { c->shape = Chip::hex; c->offFill = offFill; c->outline = false; }
}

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
