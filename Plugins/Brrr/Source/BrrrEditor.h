#pragma once

// TCHISKI BRRR: the window. Laid out at 1100 x 900 inside "view", scaled to the window.
// Light on the CPU: the background is drawn once; every 1/20 s only what changed is redrawn
// (the step bars of the cassettes that play, the chord, the pads).

#include <juce_gui_basics/juce_gui_basics.h>
#include "BrrrProcessor.h"

namespace brrr
{
namespace ui
{
constexpr int W = 1100, H = 900;
inline juce::Colour col (juce::uint32 c) { return juce::Colour (0xff000000 | c); }
const juce::Colour ink = col (0x1a0d2e), text = col (0xf3eeff), muted = col (0xa99ad0), lime = col (0xc6ff3d), coral = col (0xff5f4d),
                   amber = col (0xffb84d), pink = col (0xff4fd8), cyan = col (0x3de8ff), card = col (0x20123a), deep = col (0x0c0716), plum = col (0x2c1e48);

inline juce::String pickFont (std::initializer_list<const char*> names)
{
    static const juce::StringArray installed = juce::Font::findAllTypefaceNames();
    for (auto* n : names) if (installed.contains (n, true)) return n;
    return juce::Font::getDefaultSansSerifFontName();
}
inline juce::Font font (float h, bool bold = true)
{
    static const juce::String f = pickFont ({ "Inter", "Avenir Next", "Helvetica Neue", "Segoe UI", "Arial" });
    return juce::Font (juce::FontOptions (f, h, bold ? juce::Font::bold : juce::Font::plain));
}
inline juce::Font mono (float h)
{
    static const juce::String f = pickFont ({ "Space Mono", "Menlo", "Consolas", "Courier New" });
    return juce::Font (juce::FontOptions (f, h, juce::Font::bold));
}

// sticker shapes, drawn in a 46 x 46 box (the same family as Twistybidi)
inline juce::Path stickerShape (int k)
{
    juce::Path p;
    switch (k % 5)
    {
        case 0: p.addEllipse (4, 4, 38, 38); break;
        case 1: p.addRoundedRectangle (4.0f, 4.0f, 38.0f, 38.0f, 8.0f); break;
        case 2: p.startNewSubPath (23, 3); p.cubicTo (35, 3, 44, 11, 42, 24); p.cubicTo (41, 36, 33, 44, 21, 42); p.cubicTo (9, 41, 3, 32, 4, 21); p.cubicTo (5, 10, 12, 3, 23, 3); p.closeSubPath(); break;
        case 3: p.startNewSubPath (13, 5); p.lineTo (33, 5); p.lineTo (44, 23); p.lineTo (33, 41); p.lineTo (13, 41); p.lineTo (2, 23); p.closeSubPath(); break;
        default:
            p.startNewSubPath (8, 9); p.lineTo (38, 9); p.quadraticTo (42, 9, 42, 13); p.lineTo (42, 19);
            p.addCentredArc (42, 23, 4, 4, 0, juce::MathConstants<float>::pi * 2.0f, juce::MathConstants<float>::pi); p.lineTo (42, 33);
            p.quadraticTo (42, 37, 38, 37); p.lineTo (8, 37); p.quadraticTo (4, 37, 4, 33); p.lineTo (4, 27);
            p.addCentredArc (4, 23, 4, 4, 0, juce::MathConstants<float>::pi, 0.0f); p.lineTo (4, 13); p.quadraticTo (4, 9, 8, 9); p.closeSubPath();
            break;
    }
    return p;
}

// a small drawing for each category of the bin
inline void drawCatIcon (juce::Graphics& g, int cat, juce::Rectangle<float> r, juce::Colour c)
{
    const auto cc = r.getCentre(); const float s = r.getWidth() / 20.0f;
    g.setColour (c);
    juce::PathStrokeType st (1.8f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path p;
    switch (cat)
    {
        case 0: // a drum and its two sticks
                g.fillRoundedRectangle (cc.x - 7 * s, cc.y + 1 * s, 14 * s, 7 * s, 1.5f * s);
                g.fillEllipse (juce::Rectangle<float> (14 * s, 5 * s).withCentre (cc.translated (0, 0.5f * s)));
                p.startNewSubPath (cc.x - 8 * s, cc.y - 8 * s); p.lineTo (cc.x + 2 * s, cc.y - 1 * s);
                p.startNewSubPath (cc.x + 8 * s, cc.y - 8 * s); p.lineTo (cc.x - 2 * s, cc.y - 1 * s); g.strokePath (p, st); break;
        case 1: for (int i = 0; i <= 16; ++i) { const float x = cc.x - 8 * s + (float) i * s, y = cc.y + std::sin ((float) i * 0.45f) * 5 * s; if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); }
                g.strokePath (p, juce::PathStrokeType (2.4f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); break;
        case 2: g.drawRect (juce::Rectangle<float> (16 * s, 11 * s).withCentre (cc), 1.6f * s);
                for (int k = 0; k < 3; ++k) { g.fillRect (cc.x - 5 * s + (float) k * 4.5f * s, cc.y - 5.5f * s, 2.2f * s, 6 * s); }
                break;
        case 3: for (int k = -1; k <= 1; ++k) { juce::Path w; for (int i = 0; i <= 16; ++i) { const float x = cc.x - 8 * s + (float) i * s, y = cc.y + (float) k * 4.5f * s + std::sin ((float) i * 0.7f) * 1.5f * s; if (i == 0) w.startNewSubPath (x, y); else w.lineTo (x, y); } g.strokePath (w, st); } break;
        case 4: p.addTriangle (cc.x, cc.y - 7 * s, cc.x + 7 * s, cc.y, cc.x, cc.y + 7 * s); p.addTriangle (cc.x, cc.y - 7 * s, cc.x - 7 * s, cc.y, cc.x, cc.y + 7 * s); g.fillPath (p); break;
        case 5: g.fillEllipse (juce::Rectangle<float> (6 * s, 5 * s).withCentre (cc.translated (-2 * s, 5 * s)));
                p.startNewSubPath (cc.x + 1 * s, cc.y + 5 * s); p.lineTo (cc.x + 1 * s, cc.y - 7 * s); p.lineTo (cc.x + 6 * s, cc.y - 4 * s); g.strokePath (p, st); break;
        default: for (int k = 0; k < 4; ++k) { const float a = (float) k * juce::MathConstants<float>::pi / 4.0f;
                     p.startNewSubPath (cc.x - std::cos (a) * 7 * s, cc.y - std::sin (a) * 7 * s); p.lineTo (cc.x + std::cos (a) * 7 * s, cc.y + std::sin (a) * 7 * s); }
                 g.strokePath (p, st); break;
    }
}

struct PaintButton : public juce::Button
{
    explicit PaintButton (const juce::String& n = {}) : juce::Button (n) {}
    std::function<void (juce::Graphics&, juce::Rectangle<float>, bool on, bool over, bool down)> painter;
    void paintButton (juce::Graphics& g, bool over, bool down) override { if (painter) painter (g, getLocalBounds().toFloat(), getToggleState(), over, down); }
};

struct HoldPad : public juce::Component, public juce::SettableTooltipClient
{
    std::function<void (bool)> onHold;
    std::function<void (juce::Graphics&, juce::Rectangle<float>)> painter;
    void paint (juce::Graphics& g) override { if (painter) painter (g, getLocalBounds().toFloat()); }
    void mouseDown (const juce::MouseEvent&) override { if (onHold) onHold (true); }
    void mouseUp (const juce::MouseEvent&) override { if (onHold) onHold (false); }
};

// grab it and drop it on Ableton (files rendered when the drag starts); a simple click calls onClick
struct DragChip : public juce::Component, public juce::SettableTooltipClient
{
    std::function<juce::StringArray()> makeFiles;
    std::function<void()> onClick;
    std::function<void (juce::Graphics&, juce::Rectangle<float>, bool over, bool busy)> painter;
    bool busy = false;
    void paint (juce::Graphics& g) override { if (painter) painter (g, getLocalBounds().toFloat(), isMouseOver(), busy); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent&) override { dragged = false; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6 || ! makeFiles) return;
        dragging = dragged = true; busy = true; repaint();
        juce::MouseCursor::showWaitCursor();
        const auto files = makeFiles();
        juce::MouseCursor::hideWaitCursor();
        busy = false; repaint();
        if (files.isEmpty()) { dragging = false; return; }
        juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this, [this] { dragging = false; });
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        dragging = false;
        if (! dragged && e.getDistanceFromDragStart() < 6 && onClick) onClick();
    }
private:
    bool dragging = false, dragged = false;
};

struct Look : public juce::LookAndFeel_V4
{
    Look()
    {
        setColour (juce::PopupMenu::backgroundColourId, ink);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::headerTextColourId, muted);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, lime.withAlpha (0.25f));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::BubbleComponent::backgroundColourId, ink);
        setColour (juce::BubbleComponent::outlineColourId, lime);
        setColour (juce::TooltipWindow::textColourId, text);
        setColour (juce::AlertWindow::backgroundColourId, ink);
        setColour (juce::AlertWindow::textColourId, text);
        setColour (juce::AlertWindow::outlineColourId, lime);
        setColour (juce::TextEditor::backgroundColourId, plum);
        setColour (juce::TextEditor::textColourId, text);
        setColour (juce::TextEditor::outlineColourId, lime.withAlpha (0.5f));
        setColour (juce::TextEditor::focusedOutlineColourId, lime);
        setColour (juce::TextButton::buttonColourId, plum);
        setColour (juce::TextButton::textColourOffId, text);
    }
    juce::Font getPopupMenuFont() override { return font (14.0f, false); }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& sl) override
    {
        const auto c = juce::Colour ((juce::uint32) (juce::int64) sl.getProperties().getWithDefault ("col", (juce::int64) lime.getARGB()));
        const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 2.0f;
        const auto cc = b.getCentre();
        const float th = juce::jmax (3.0f, r * 0.26f);
        juce::Path tr; tr.addCentredArc (cc.x, cc.y, r, r, 0.0f, a0, a1, true);
        g.setColour (juce::Colours::white.withAlpha (0.1f)); g.strokePath (tr, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path arc; arc.addCentredArc (cc.x, cc.y, r, r, 0.0f, a0, a0 + pos * (a1 - a0), true);
        g.setColour (c); g.strokePath (arc, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (plum); g.fillEllipse (juce::Rectangle<float> (r * 1.2f, r * 1.2f).withCentre (cc));
        if (sl.isMouseOverOrDragging()) { g.setColour (c.withAlpha (0.5f)); g.drawEllipse (juce::Rectangle<float> (r * 1.2f, r * 1.2f).withCentre (cc), 1.0f); }
    }
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& sl) override
    {
        const float cy = (float) y + (float) h * 0.5f;
        const juce::Rectangle<float> tr ((float) x, cy - 2.5f, (float) w, 5.0f);
        juce::ColourGradient cg (coral, tr.getX(), 0, cyan, tr.getRight(), 0, false);
        cg.addColour (0.45, juce::Colours::white.withAlpha (0.12f)); cg.addColour (0.55, juce::Colours::white.withAlpha (0.12f));
        g.setGradientFill (cg); g.fillRoundedRectangle (tr, 2.5f);
        g.setColour (muted); g.fillRect (tr.getCentreX() - 1.0f, cy - 7.0f, 2.0f, 14.0f);
        const float v = (float) sl.getValue();
        const auto glow = std::abs (v) < 0.02f ? amber : (v < 0 ? coral : cyan);
        const auto th = juce::Rectangle<float> (18.0f, 18.0f).withCentre ({ pos, cy });
        g.setColour (glow); g.fillEllipse (th.expanded (3.0f));
        g.setColour (juce::Colours::white); g.fillEllipse (th);
    }
};
} // namespace ui

//==============================================================================
class BrrrEditor;

// a sticker of the bin: drag it onto a cassette (or click it, then click a cassette)
struct Sticker : public juce::Component, public juce::SettableTooltipClient
{
    int elem = 0, shape = 0;
    bool inHand = false;
    std::function<void()> onPick;
    void paint (juce::Graphics& g) override
    {
        using namespace ui;
        const auto c = styleColour (elem / kLayers);
        const float tilt = inHand ? 0.0f : ((float) ((elem * 977 + 3) % 100) / 100.0f - 0.5f) * 0.25f;
        const float sc = (inHand ? 1.42f : 1.26f) * (isMouseOver() ? 1.06f : 1.0f);
        auto p = stickerShape (shape);
        const auto t = juce::AffineTransform::translation (-23.0f, -23.0f).rotated (tilt).scaled (sc).translated ((float) getWidth() * 0.5f, 38.0f);
        p.applyTransform (t);
        if (inHand) { g.setColour (c.withAlpha (0.35f)); g.strokePath (p, juce::PathStrokeType (12.0f)); }
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillPath (p, juce::AffineTransform::translation (2.5f, 3.0f));
        g.setColour (juce::Colours::white); g.strokePath (p, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c); g.fillPath (p);
        drawCatIcon (g, categoryOf (elem), juce::Rectangle<float> (26, 26).withCentre ({ (float) getWidth() * 0.5f, 38.0f }), ink);
        g.setColour (text); g.setFont (font (11.0f));
        g.drawFittedText (elemName (elem), juce::Rectangle<int> (0, 74, getWidth(), 16), juce::Justification::centred, 1, 0.75f);
        g.setColour (c); g.setFont (font (9.5f));
        g.drawFittedText (styleName (elem / kLayers), juce::Rectangle<int> (0, 90, getWidth(), 14), juce::Justification::centred, 1, 0.75f);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent&) override { dragged = false; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragged || e.getDistanceFromDragStart() < 5) return;
        dragged = true;
        if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this))
        {
            auto img = createComponentSnapshot (getLocalBounds().withHeight (78), true, 1.0f);
            c->startDragging ("elem:" + juce::String (elem), this, juce::ScaledImage (img), true);
        }
    }
    void mouseUp (const juce::MouseEvent&) override { if (! dragged && onPick) onPick(); }
private:
    bool dragged = false;
};

//==============================================================================
// a cassette of the stage
struct Cassette : public juce::Component, public juce::DragAndDropTarget, public juce::SettableTooltipClient
{
    Cassette (BrrrProcessor& p, int index) : proc (p), slot (index)
    {
        using namespace ui;
        const char* labels[] = { "VOLUME", "DENSITÉ", "COULEUR", "ESPACE" };
        const char* ids[] = { "vol", "den", "ton", "esp" };
        const char* help[] = { "VOLUME de cette cassette.", "DENSITÉ : plus ou moins de notes.", "COULEUR : à gauche plus sombre, à droite plus clair.", "ESPACE : la réverbération de cette cassette." };
        for (int k = 0; k < 4; ++k)
        {
            auto& s = knobs[(size_t) k];
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
            s.setPopupDisplayEnabled (true, true, nullptr);
            s.setTooltip (u8 (help[k]));
            s.setBounds (6 + k * 44, 70, 34, 34);
            addChildComponent (s);
            att[(size_t) k] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, sid (ids[k], slot), s);
            if (auto* prm = proc.apvts.getParameter (sid (ids[k], slot))) s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
            knobLabels[(size_t) k] = u8 (labels[k]);
        }
        const char* bids[] = { "mute", "solo", "lock" };
        const char* btxt[] = { "M", "S", "" };
        const juce::Colour bcol[] = { coral, amber, lime };
        const char* bhelp[] = { "M : coupe cette cassette.", "S (solo) : n'écoute que cette cassette (et les autres en solo).", "CADENAS : SURPRENDS-MOI ne touchera pas à cette cassette." };
        for (int k = 0; k < 3; ++k)
        {
            auto& b = toggles[(size_t) k];
            const auto c = bcol[k]; const juce::String t = btxt[k]; const bool isLock = k == 2;
            b.painter = [c, t, isLock] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool)
            {
                g.setColour (on ? c : plum); g.fillRoundedRectangle (r.reduced (1), 6);
                if (over && ! on) { g.setColour (c.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (1), 6, 1.0f); }
                g.setColour (on ? ink : col (0xd9cff0));
                if (isLock)
                {
                    const auto cc = r.getCentre();
                    juce::Path sh; sh.addCentredArc (cc.x + (on ? 0.0f : 3.0f), cc.y - 2, 3.5f, 4.0f, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
                    g.strokePath (sh, juce::PathStrokeType (1.6f));
                    g.fillRoundedRectangle (cc.x - 5, cc.y - 1, 10, 7, 1.5f);
                }
                else { g.setFont (font (11.0f)); g.drawText (t, r, juce::Justification::centred, false); }
            };
            b.setClickingTogglesState (true);
            b.setTooltip (u8 (bhelp[k]));
            addChildComponent (b);
            batt[(size_t) k] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, sid (bids[k], slot), b);
        }
        reroll.painter = [] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            g.setColour (plum); g.fillRoundedRectangle (r.reduced (1), 6);
            const auto cc = r.getCentre();
            juce::Path a; a.addCentredArc (cc.x, cc.y, 5, 5, 0, 0.6f, 5.6f, true);
            g.setColour (over ? lime : col (0xd9cff0)); g.strokePath (a, juce::PathStrokeType (1.6f));
            const auto tip = cc.getPointOnCircumference (5, 0.6f);
            juce::Path h; h.addTriangle (tip.x - 3, tip.y - 4, tip.x + 4, tip.y - 1, tip.x - 1, tip.y + 3); g.fillPath (h);
        };
        reroll.onClick = [this] { proc.rerollSlot (slot); };
        reroll.setTooltip (u8 ("↻ : un nouveau rythme pour cette cassette (le son ne change pas)."));
        addChildComponent (reroll);
        remove.painter = [] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            g.setColour (ink.withAlpha (over ? 1.0f : 0.8f)); g.fillEllipse (r.reduced (1));
            g.setColour (over ? coral : text); g.setFont (font (11.0f)); g.drawText (u8 ("✕"), r, juce::Justification::centred, false);
        };
        remove.onClick = [this] { proc.clearSlot (slot); };
        remove.setTooltip (u8 ("✕ : vide la cassette."));
        addChildComponent (remove);
        stem.painter = [] (juce::Graphics& g, juce::Rectangle<float> r, bool over, bool busy)
        {
            g.setColour (ink.withAlpha (over ? 1.0f : 0.8f)); g.fillRoundedRectangle (r.reduced (1), 5);
            g.setColour (over ? lime : text); g.setFont (font (10.0f));
            g.drawText (busy ? u8 ("…") : u8 ("⠿ stem"), r, juce::Justification::centred, false);
        };
        stem.makeFiles = [this] { auto f = exportMidi && *exportMidi ? proc.renderMidi (slot) : proc.renderWav (slot); return f.existsAsFile() ? juce::StringArray { f.getFullPathName() } : juce::StringArray(); };
        stem.setTooltip (u8 ("⠿ STEM : attrape et glisse dans Ableton, 8 mesures de cette cassette (en WAV ou en MIDI, choisis en bas à droite)."));
        addChildComponent (stem);
        setTooltip (u8 ("Une cassette : glisse un son du bac dessus. Clique sur le nom pour choisir parmi 8 variantes. Attrape le haut de la cassette pour la déplacer."));
    }

    void resized() override
    {
        remove.setBounds (getWidth() - 28, 6, 22, 22);
        stem.setBounds (getWidth() - 80, 7, 48, 20);
        const int bx = getWidth() - 62;
        toggles[0].setBounds (bx, 72, 26, 20); toggles[1].setBounds (bx + 30, 72, 26, 20);
        reroll.setBounds (bx, 96, 26, 20); toggles[2].setBounds (bx + 30, 96, 26, 20);
    }

    void refresh()   // the sound changed: show or hide the controls
    {
        const int e = proc.elemAt (slot);
        const bool filled = e >= 0;
        for (auto& k : knobs) { k.setVisible (filled); if (filled) k.getProperties().set ("col", (juce::int64) styleColour (e / kLayers).getARGB()); }
        for (auto& b : toggles) b.setVisible (filled);
        reroll.setVisible (filled); remove.setVisible (filled); stem.setVisible (filled);
        shownElem = e; shownSound = proc.soundAt (slot);
        repaint();
    }

    void tick (bool playing, int step, float& rot)
    {
        const int e = proc.elemAt (slot);
        if (e != shownElem || proc.soundAt (slot) != shownSound) { refresh(); return; }
        if (e < 0) return;
        const uint32_t bars = proc.slotBar[(size_t) slot].load();
        const bool sounding = proc.slotLevel[(size_t) slot].load() > 0.001f;
        if (bars != shownBars || (playing && step != shownStep) || playing != shownPlaying || sounding != shownSounding)
        {
            shownBars = bars; shownStep = step; shownPlaying = playing; shownSounding = sounding; reelRot = rot;
            repaint (stripArea());
        }
    }

    void paint (juce::Graphics& g) override
    {
        using namespace ui;
        const auto r = getLocalBounds().toFloat();
        const int e = proc.elemAt (slot);
        if (e < 0)
        {
            const bool hot = dragOver || (hand != nullptr && *hand >= 0);
            juce::Path p; p.addRoundedRectangle (r.reduced (1.5f), 12.0f);
            juce::Path d; const float dash[] = { 6.0f, 5.0f };
            juce::PathStrokeType (2.0f).createDashedStroke (d, p, dash, 2);
            g.setColour (hot ? lime.withAlpha (dragOver ? 0.16f : 0.07f) : juce::Colours::white.withAlpha (0.02f)); g.fillPath (p);
            g.setColour (hot ? lime : juce::Colours::white.withAlpha (0.18f)); g.fillPath (d);
            const auto c = hot ? lime : muted.withAlpha (0.7f);
            const auto cr = juce::Rectangle<float> (70, 40).withCentre (r.getCentre().translated (0, -12));
            g.setColour (c); g.drawRoundedRectangle (cr, 6, 1.6f);
            g.drawEllipse (juce::Rectangle<float> (14, 14).withCentre (cr.getCentre().translated (-13, 0)), 1.6f);
            g.drawEllipse (juce::Rectangle<float> (14, 14).withCentre (cr.getCentre().translated (13, 0)), 1.6f);
            g.setFont (font (12.0f));
            g.drawText (dragOver ? u8 ("lâche ici !") : (hand != nullptr && *hand >= 0) ? u8 ("clique ici pour le poser") : u8 ("+ glisse un son ici"),
                        r.withTrimmedTop (r.getHeight() * 0.62f).withHeight (20), juce::Justification::centred, false);
            g.setColour (muted.withAlpha (0.5f)); g.setFont (font (10.0f, false));
            g.drawText (juce::String (slot + 1), r.reduced (10, 6), juce::Justification::topLeft, false);
            return;
        }
        const auto c = styleColour (e / kLayers);
        const bool muted_ = proc.param (sid ("mute", slot)) > 0.5f;
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.reduced (2).translated (0, 4), 12);
        g.setColour (card); g.fillRoundedRectangle (r.reduced (1), 12);
        g.setColour (dragOver ? lime : c.withAlpha (muted_ ? 0.35f : 1.0f)); g.drawRoundedRectangle (r.reduced (1), 12, dragOver ? 3.0f : 2.0f);
        // band
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip; clip.addRoundedRectangle (r.reduced (1), 12); g.reduceClipRegion (clip);
            g.setColour (c.withAlpha (muted_ ? 0.45f : 1.0f)); g.fillRect (r.withHeight (34));
        }
        const auto icon = juce::Rectangle<float> (24, 24).withPosition (8, 5);
        g.setColour (ink); g.fillEllipse (icon);
        drawCatIcon (g, categoryOf (e), icon.reduced (3), c);
        const int snd = proc.soundAt (slot);
        g.setColour (ink); g.setFont (font (13.0f));
        g.drawFittedText (soundOf (e, snd) + u8 (" ▾"), juce::Rectangle<int> (38, 3, getWidth() - 124, 17), juce::Justification::centredLeft, 1, 0.75f);
        g.setColour (ink.withAlpha (0.72f)); g.setFont (font (9.0f));
        g.drawFittedText (styleName (e / kLayers).toUpperCase() + u8 (" · ") + elemName (e).toUpperCase(), juce::Rectangle<int> (38, 19, getWidth() - 124, 12), juce::Justification::centredLeft, 1, 0.7f);
        paintStrip (g, c);
        g.setColour (muted); g.setFont (font (7.5f));
        for (int k = 0; k < 4; ++k) g.drawText (knobLabels[(size_t) k], juce::Rectangle<int> (k * 44, 104, 46, 12), juce::Justification::centred, false);
        if (muted_) { g.setColour (coral); g.setFont (font (10.0f)); g.drawText (u8 ("COUPÉE"), juce::Rectangle<int> (getWidth() - 62, 52, 56, 12), juce::Justification::centred, false); }
    }

    // drag and drop: a sticker from the bin, or another cassette
    bool isInterestedInDragSource (const SourceDetails& d) override
    {
        const auto s = d.description.toString();
        return s.startsWith ("elem:") || (s.startsWith ("slot:") && s.fromFirstOccurrenceOf (":", false, false).getIntValue() != slot);
    }
    void itemDragEnter (const SourceDetails&) override { dragOver = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { dragOver = false; repaint(); }
    void itemDropped (const SourceDetails& d) override
    {
        dragOver = false;
        const auto s = d.description.toString();
        const int v = s.fromFirstOccurrenceOf (":", false, false).getIntValue();
        if (s.startsWith ("elem:")) proc.dropOn (slot, juce::jlimit (0, kElems - 1, v));
        else proc.moveSlot (v, slot);
        if (onDropped) onDropped();
        refresh();
    }

    void mouseDown (const juce::MouseEvent&) override { dragged = false; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragged || proc.elemAt (slot) < 0 || e.getMouseDownY() > 36 || e.getDistanceFromDragStart() < 6) return;
        dragged = true;
        if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this))
            c->startDragging ("slot:" + juce::String (slot), this, juce::ScaledImage (createComponentSnapshot (getLocalBounds().withHeight (36), true, 1.0f)), true);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (dragged) return;
        if (hand != nullptr && *hand >= 0) { proc.dropOn (slot, *hand); if (onDropped) onDropped(); refresh(); return; }
        const int el = proc.elemAt (slot);
        if (el < 0) { if (onEmptyClick) onEmptyClick (slot); return; }
        if (e.getMouseDownY() <= 34 && e.getMouseDownX() < getWidth() - 84) showSounds();
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (proc.elemAt (slot) < 0 || e.getPosition().y > 34) return;
        const int d = w.deltaY > 0 ? -1 : 1;
        proc.setSound (slot, (proc.soundAt (slot) + d + kSounds) % kSounds);
    }

    void showSounds()
    {
        const int el = proc.elemAt (slot);
        juce::PopupMenu m;
        m.addSectionHeader (elemName (el).toUpperCase() + u8 (" · ") + styleName (el / kLayers).toUpperCase() + u8 (" : 8 variantes"));
        for (int k = 0; k < kSounds; ++k) m.addItem (k + 1, soundOf (el, k) + u8 ("  —  ") + soundDescOf (el, k), true, k == proc.soundAt (slot));
        juce::Component::SafePointer<Cassette> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (240), [safe] (int r)
        {
            if (safe != nullptr && r > 0) safe->proc.setSound (safe->slot, r - 1);
        });
    }

    BrrrProcessor& proc;
    const int slot;
    const int* hand = nullptr;           // the sticker "in the hand" of the window (click-to-place)
    const bool* exportMidi = nullptr;
    std::function<void()> onDropped;
    std::function<void (int)> onEmptyClick;

private:
    std::array<juce::Slider, 4> knobs;
    std::array<juce::String, 4> knobLabels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> att;
    std::array<ui::PaintButton, 3> toggles;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 3> batt;
    ui::PaintButton reroll, remove;
    ui::DragChip stem;
    int shownElem = -2, shownSound = -1, shownStep = -1; uint32_t shownBars = 0; bool shownPlaying = false, shownSounding = false;
    float reelRot = 0.0f;
    bool dragOver = false, dragged = false;

    juce::Rectangle<int> stripArea() const { return { 6, 37, getWidth() - 12, 30 }; }
    void paintStrip (juce::Graphics& g, juce::Colour c)
    {
        using namespace ui;
        const auto a = stripArea().toFloat();
        const auto rc = juce::Point<float> (a.getX() + 13.0f, a.getCentreY());
        g.setColour (col (0x3a2418)); g.fillEllipse (juce::Rectangle<float> (24, 24).withCentre (rc));
        g.setColour (col (0xf0e8ff)); g.fillEllipse (juce::Rectangle<float> (12, 12).withCentre (rc));
        g.setColour (col (0x2a1d40));
        for (int k = 0; k < 3; ++k)
        {
            const float an = (shownPlaying ? reelRot : 0.0f) + (float) k * juce::MathConstants<float>::twoPi / 3.0f;
            g.fillEllipse (juce::Rectangle<float> (3, 3).withCentre (rc.getPointOnCircumference (3.5f, an)));
        }
        const float x0 = a.getX() + 32.0f, w = (a.getRight() - x0 - 15.0f * 2.0f) / 16.0f;
        for (int k = 0; k < 16; ++k)
        {
            const bool hit = (shownBars >> k) & 1u, cur = shownPlaying && k == shownStep;
            const float h = hit ? (cur ? 24.0f : 18.0f) : 4.0f;
            const auto br = juce::Rectangle<float> (x0 + (float) k * (w + 2.0f), a.getBottom() - 3.0f - h, w, h);
            g.setColour (hit ? (cur ? c.brighter (0.4f) : c.withAlpha (shownSounding ? 0.9f : 0.45f)) : (cur ? text.withAlpha (0.6f) : juce::Colours::white.withAlpha (0.08f)));
            g.fillRoundedRectangle (br, 1.5f);
        }
    }
};

//==============================================================================
class BrrrEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer, private juce::KeyListener
{
public:
    explicit BrrrEditor (BrrrProcessor& p) : juce::AudioProcessorEditor (p), proc (p)
    {
        using namespace ui;
        setLookAndFeel (&look);
        addAndMakeVisible (view);
        view.setBounds (0, 0, W, H);
        background.fn = [this] (juce::Graphics& g) { paintStatic (g); };
        background.setBounds (0, 0, W, H);
        background.setInterceptsMouseClicks (false, false);
        background.setBufferedToImage (true);
        view.addAndMakeVisible (background);

        // ---- header
        helpLine.fn = [this] (juce::Graphics& g)
        {
            g.setColour (help.isEmpty() ? muted : text); g.setFont (font (11.5f, help.isNotEmpty()));
            g.drawFittedText (help.isEmpty() ? helpDefault() : help, helpLine.getLocalBounds().reduced (2, 0), juce::Justification::centredLeft, 2, 0.85f);
        };
        helpLine.setBounds (24, 60, 610, 26);
        helpLine.setInterceptsMouseClicks (false, false);
        view.addAndMakeVisible (helpLine);

        linkBox.fn = [this] (juce::Graphics& g) { paintLink (g); };
        linkBox.setBounds (650, 14, 250, 44);
        linkBox.setInterceptsMouseClicks (false, false);
        view.addAndMakeVisible (linkBox);

        play.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool down)
        {
            const bool host = proc.uiHostPlaying.load();
            g.setColour (on ? lime : host ? cyan : amber); g.fillRoundedRectangle (r.reduced (1).translated (0, down ? 1.0f : 0.0f), 12);
            if (over) { g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillRoundedRectangle (r.reduced (1), 12); }
            g.setColour (ink); g.setFont (font (host && ! on ? 11.0f : 13.0f));
            g.drawFittedText (on ? u8 ("■ STOP") : host ? u8 ("♪ AVEC\nABLETON") : u8 ("▶ JOUER"), r.toNearestInt(), juce::Justification::centred, 2, 0.8f);
        };
        play.setClickingTogglesState (true);
        play.setTooltip (u8 ("JOUER : écoute la box sans lancer Ableton. Quand Ableton joue, la box joue toute seule avec lui."));
        play.setBounds (910, 14, 84, 44);
        view.addAndMakeVisible (play);
        playAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "play", play);

        favBtn.painter = [] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            g.setColour (ink); g.fillRoundedRectangle (r.reduced (1), 12);
            g.setColour (over ? lime : juce::Colours::white.withAlpha (0.15f)); g.drawRoundedRectangle (r.reduced (1), 12, 1.0f);
            g.setColour (pink); g.setFont (font (13.0f)); g.drawText (u8 ("♥"), r.withWidth (26).translated (6, 0), juce::Justification::centred, false);
            g.setColour (col (0xd9cff0)); g.setFont (font (11.0f)); g.drawText (u8 ("FAVORIS ▾"), r.withTrimmedLeft (28), juce::Justification::centredLeft, false);
        };
        favBtn.onClick = [this] { showFavourites(); };
        favBtn.setTooltip (u8 ("FAVORIS : garde la box telle qu'elle est (sons, réglages) sous un nom, et retrouve-la dans n'importe quel projet."));
        favBtn.setBounds (1002, 14, 84, 44);
        view.addAndMakeVisible (favBtn);

        const char* gk[] = { "groove", "volume" };
        const char* gh[] = { "GROOVE : le swing de toute la box (0 = carré, à fond = très balancé).", "VOLUME : le volume de sortie de toute la box." };
        for (int k = 0; k < 2; ++k)
        {
            auto& s = globalKnobs[(size_t) k];
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
            s.getProperties().set ("col", (juce::int64) (k == 0 ? amber : lime).getARGB());
            s.setPopupDisplayEnabled (true, true, &view);
            s.setTooltip (u8 (gh[k]));
            s.setBounds (470 + k * 80, 12, 40, 40);
            view.addAndMakeVisible (s);
            globalAtt[(size_t) k] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, gk[k], s);
            if (auto* prm = proc.apvts.getParameter (gk[k])) s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
        }

        // ---- the stage
        for (int i = 0; i < kSlots; ++i)
        {
            auto c = std::make_unique<Cassette> (proc, i);
            c->hand = &hand; c->exportMidi = &exportMidi;
            c->onDropped = [this] { setHand (-1); };
            c->onEmptyClick = [this] (int s) { showAddMenu (s); };
            c->setBounds (26 + (i % 4) * 266, 116 + (i / 4) * 136, 256, 126);
            view.addAndMakeVisible (*c);
            c->refresh();
            cassettes[(size_t) i] = std::move (c);
        }

        // ---- the bin
        for (int c = 0; c < kCats; ++c)
        {
            auto& b = catTabs[(size_t) c];
            const auto name = u8 (categoryName (c));
            b.painter = [this, c, name] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
            {
                const bool on = c == cat;
                g.setColour (on ? amber : ink); g.fillRoundedRectangle (r.reduced (1), 9);
                if (over && ! on) { g.setColour (amber.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (1), 9, 1.0f); }
                drawCatIcon (g, c, juce::Rectangle<float> (16, 16).withCentre ({ r.getX() + 15, r.getCentreY() }), on ? ink : amber);
                g.setColour (on ? ink : col (0xd9cff0)); g.setFont (font (10.5f));
                g.drawFittedText (name, r.withTrimmedLeft (26).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
            };
            b.onClick = [this, c] { cat = c; refreshBin(); };
            view.addAndMakeVisible (b);
        }
        {
            const int widths[] = { 104, 130, 100, 92, 88, 146, 160 };
            int x = 160;
            for (int c = 0; c < kCats; ++c) { catTabs[(size_t) c].setBounds (x, 546, widths[c], 28); x += widths[c] + 5; }
        }
        for (int f = 0; f < kStyles + 1; ++f)
        {
            auto& b = styleChips[(size_t) f];
            const int st = f - 1;
            const auto name = st < 0 ? juce::String ("TOUS") : styleName (st);
            b.painter = [this, st, name] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
            {
                const bool on = st == styleFilter;
                const auto c = st < 0 ? text : styleColour (st);
                const float rad = r.getHeight() * 0.5f;
                if (on) { g.setColour (c); g.fillRoundedRectangle (r.reduced (1), rad); }
                else { g.setColour (c.withAlpha (over ? 0.9f : 0.5f)); g.drawRoundedRectangle (r.reduced (1), rad, 1.0f); }
                g.setColour (on ? ink : c); g.setFont (font (10.0f));
                g.drawFittedText (name, r.toNearestInt(), juce::Justification::centred, 1, 0.75f);
            };
            b.onClick = [this, st] { styleFilter = st; refreshBin(); };
            b.setTooltip (u8 ("Ne montre que les sons de ce style."));
            view.addAndMakeVisible (b);
        }
        {
            int x = 82;
            for (int f = 0; f < kStyles + 1; ++f)
            {
                const int w = 22 + (int) juce::GlyphArrangement::getStringWidth (font (10.0f), f == 0 ? juce::String ("TOUS") : styleName (f - 1));
                styleChips[(size_t) f].setBounds (x, 583, w, 22); x += w + 5;
            }
        }
        for (int k = 0; k < kStyles; ++k)
        {
            auto s = std::make_unique<Sticker>();
            s->setTooltip (u8 ("Attrape ce sticker et lâche-le sur une cassette (ou clique dessus, puis clique sur une cassette)."));
            view.addChildComponent (*s);
            stickers[(size_t) k] = std::move (s);
        }
        refreshBin();

        // ---- live + export
        static const char* padNames[] = { "FILL", "DROP", "BREAK", "MONTÉE", "STUTTER" };
        static const char* padHelp[] = {
            "FILL (touche A, ou Do0 en MIDI) : tant que tu tiens, la batterie fait un roulement.",
            "DROP (touche Z, ou Do#0) : il ne reste que les batteries et les basses. Tu lâches : tout revient sur la mesure suivante.",
            "BREAK (touche E, ou Ré0) : batteries, basses et percus se taisent, il reste les nappes. Retour sur la mesure suivante.",
            "MONTÉE (touche R, ou Ré#0) : la tension monte. Tu lâches : ça retombe sur la mesure suivante.",
            "STUTTER (touche T, ou Mi0) : le son bégaie tant que tu tiens." };
        const juce::Colour padCol[] = { coral, amber, lime, cyan, pink };
        for (int i = 0; i < 5; ++i)
        {
            auto& pd = pads[(size_t) i];
            const auto c = padCol[i];
            pd.painter = [this, i, c] (juce::Graphics& g, juce::Rectangle<float> r)
            {
                const bool on = (proc.uiPerfNow.load() >> i) & 1;
                auto rr = r.reduced (4).translated (0, on ? 2.0f : 0.0f);
                if (on) { g.setColour (c.withAlpha (0.35f)); g.fillRoundedRectangle (rr.expanded (3), 14); g.setColour (c); g.fillRoundedRectangle (rr, 12); }
                else
                {
                    g.setColour (plum); g.fillRoundedRectangle (rr, 12);
                    juce::Graphics::ScopedSaveState ss (g);
                    juce::Path clip; clip.addRoundedRectangle (rr, 12); g.reduceClipRegion (clip);
                    g.setColour (c); g.fillRect (rr.withTop (rr.getBottom() - 3));
                }
                g.setColour (on ? ink : text);
                g.setFont (mono (11.0f)); g.drawText (juce::String::charToString ((juce::juce_wchar) "AZERT"[i]), rr.withTrimmedBottom (rr.getHeight() * 0.5f), juce::Justification::centredBottom, false);
                g.setFont (font (14.0f)); g.drawText (u8 (padNames[i]), rr.withTrimmedTop (rr.getHeight() * 0.48f), juce::Justification::centredTop, false);
            };
            pd.onHold = [this, i] (bool down) { mousePerf = down ? (mousePerf | (1 << i)) : (mousePerf & ~(1 << i)); pushPerf(); if (down) grabKeyboardFocus(); };
            pd.setTooltip (u8 (padHelp[i]));
            pd.setBounds (24 + i * 108, 804, 108, 70);
            view.addAndMakeVisible (pd);
        }
        dj.setSliderStyle (juce::Slider::LinearHorizontal);
        dj.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        dj.setPopupDisplayEnabled (true, true, &view);
        dj.setTooltip (u8 ("FILTRE DJ : vers la gauche le son devient sourd, vers la droite il devient fin. Double-clic : retour au milieu."));
        dj.setBounds (598, 812, 212, 26);
        view.addAndMakeVisible (dj);
        djAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "djf", dj);
        dj.setDoubleClickReturnValue (true, 0.0);

        surprise.painter = [] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool down)
        {
            auto rr = r.reduced (2).withTrimmedRight (4).withTrimmedBottom (4);
            if (! down) { g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (rr.translated (4, 4), 14); }
            else rr = rr.translated (3, 3);
            g.setGradientFill (juce::ColourGradient (lime, rr.getX(), 0, cyan, rr.getRight(), 0, false)); g.fillRoundedRectangle (rr, 14);
            if (over) { g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillRoundedRectangle (rr, 14); }
            g.setColour (ink); g.setFont (font (15.0f));
            g.drawFittedText (u8 ("SURPRENDS-MOI"), rr.toNearestInt(), juce::Justification::centred, 1, 0.8f);
        };
        surprise.onClick = [this] { proc.surprise(); refreshAll(); };
        surprise.setTooltip (u8 ("SURPRENDS-MOI : une nouvelle box au hasard (sons et rythmes), sauf les cassettes avec le cadenas. Pas content ? ◀ pour revenir."));
        surprise.setBounds (874, 776, 172, 60);
        view.addAndMakeVisible (surprise);
        for (int d = 0; d < 2; ++d)
        {
            auto& b = d == 0 ? prevBtn : nextBtn;
            b.painter = [this, d] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
            {
                const bool can = d == 0 ? proc.historyPos() > 0 : proc.historyPos() + 1 < proc.historySize();
                g.setColour (ink); g.fillRoundedRectangle (r.reduced (1), 10);
                juce::Path t; const auto cc = r.getCentre();
                if (d == 0) t.addTriangle (cc.x + 5, cc.y - 7, cc.x + 5, cc.y + 7, cc.x - 6, cc.y); else t.addTriangle (cc.x - 5, cc.y - 7, cc.x - 5, cc.y + 7, cc.x + 6, cc.y);
                g.setColour (can ? (over ? lime : text) : text.withAlpha (0.25f)); g.fillPath (t);
            };
            b.onClick = [this, d] { if (d == 0) proc.previousVariation(); else proc.nextVariation(); refreshAll(); };
            b.setTooltip (d == 0 ? u8 ("◀ : revient à la box d'avant.") : u8 ("▶ : repart vers les box plus récentes."));
            b.setBounds (d == 0 ? 834 : 1050, 776, 36, 56);
            view.addAndMakeVisible (b);
        }
        allStems.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool over, bool busy)
        {
            juce::Path outline; outline.addRoundedRectangle (r.reduced (1.5f), 12);
            g.setColour (over ? lime : juce::Colours::white.withAlpha (0.25f)); g.strokePath (outline, juce::PathStrokeType (2.0f));
            g.setColour (col (0xd9cff0)); g.setFont (font (12.0f));
            g.drawText (busy ? u8 ("préparation…") : u8 ("⠿ TOUS LES STEMS"), r.withTrimmedRight (90), juce::Justification::centredRight, false);
            g.setColour (exportMidi ? muted : lime); g.drawText ("WAV", juce::Rectangle<float> (r.getRight() - 84, r.getY(), 34, r.getHeight()), juce::Justification::centred, false);
            g.setColour (muted); g.drawText (u8 ("·"), juce::Rectangle<float> (r.getRight() - 52, r.getY(), 10, r.getHeight()), juce::Justification::centred, false);
            g.setColour (exportMidi ? lime : muted); g.drawText ("MIDI", juce::Rectangle<float> (r.getRight() - 44, r.getY(), 36, r.getHeight()), juce::Justification::centred, false);
        };
        allStems.makeFiles = [this]
        {
            juce::StringArray f;
            for (int i = 0; i < kSlots; ++i)
                if (proc.elemAt (i) >= 0 && proc.param (sid ("mute", i)) < 0.5f)
                {
                    auto file = exportMidi ? proc.renderMidi (i) : proc.renderWav (i);
                    if (file.existsAsFile()) f.add (file.getFullPathName());
                }
            return f;
        };
        allStems.onClick = [this] { exportMidi = ! exportMidi; allStems.repaint(); };
        allStems.setTooltip (u8 ("Attrape et glisse dans Ableton : un fichier par cassette, 8 mesures au tempo du projet. Un simple clic choisit WAV (le son) ou MIDI (les notes)."));
        allStems.setBounds (834, 840, 252, 44);
        view.addAndMakeVisible (allStems);

        addKeyListener (this);
        setWantsKeyboardFocus (true);
        setResizable (true, true);
        setResizeLimits (660, 540, 1650, 1350);
        if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
        setSize (935, 765);
        startTimerHz (20);
    }

    ~BrrrEditor() override
    {
        stopTimer();
        removeKeyListener (this);
        proc.uiPerf = 0;
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override { g.fillAll (ui::col (0x120a20)); }
    void resized() override { view.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) ui::W)); }
    void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); setHand (-1); }
    void visibilityChanged() override { if (isShowing()) grabKeyboardFocus(); }

private:
    struct Layer : public juce::Component
    {
        std::function<void (juce::Graphics&)> fn;
        void paint (juce::Graphics& g) override { if (fn) fn (g); }
    };

    BrrrProcessor& proc;
    ui::Look look;
    juce::Component view;
    Layer background, helpLine, linkBox;
    ui::PaintButton play, favBtn, surprise, prevBtn, nextBtn;
    std::array<juce::Slider, 2> globalKnobs;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 2> globalAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> playAtt;
    std::array<std::unique_ptr<Cassette>, kSlots> cassettes;
    std::array<ui::PaintButton, kCats> catTabs;
    std::array<ui::PaintButton, kStyles + 1> styleChips;
    std::array<std::unique_ptr<Sticker>, kStyles> stickers;
    std::array<ui::HoldPad, 5> pads;
    juce::Slider dj;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> djAtt;
    ui::DragChip allStems;
    int cat = 0, styleFilter = -1, hand = -1, mousePerf = 0, keyPerf = 0, lastPerf = -1, lastHist = -1, lastHistSize = -1;
    std::array<int, 5> keyCodes {};
    bool exportMidi = false, lastPlayShown = false, lastHostShown = false;
    juce::String help, shownLink, shownHelp;
    float rot = 0.0f;

    juce::String helpDefault() const
    {
        return u8 ("Glisse des sons du bac sur les cassettes : tout se cale sur le tempo et les accords de ta prod. Maintiens A Z E R T pour les effets live.");
    }
    void pushPerf() { proc.uiPerf = (mousePerf | keyPerf) & 31; }

    void setHand (int e)
    {
        if (hand == e) return;
        hand = e;
        for (auto& s : stickers) { const bool h = s->isVisible() && s->elem == hand; if (s->inHand != h) { s->inHand = h; s->repaint(); } }
        for (auto& c : cassettes) if (proc.elemAt (c->slot) < 0) c->repaint();
    }

    void refreshBin()
    {
        int k = 0;
        for (int e = 0; e < kElems; ++e)
        {
            if (categoryOf (e) != cat || (styleFilter >= 0 && e / kLayers != styleFilter)) continue;
            auto& s = *stickers[(size_t) k];
            s.elem = e; s.shape = (k + cat) % 5; s.inHand = e == hand;
            s.onPick = [this, e] { setHand (hand == e ? -1 : e); };
            s.setBounds (28 + k * 116, 616, 110, 106);
            s.setVisible (true); s.repaint();
            ++k;
        }
        for (; k < kStyles; ++k) stickers[(size_t) k]->setVisible (false);
        for (auto& b : catTabs) b.repaint();
        for (auto& b : styleChips) b.repaint();
    }
    void refreshAll()
    {
        for (auto& c : cassettes) c->refresh();
        prevBtn.repaint(); nextBtn.repaint();
    }

    // a click on an empty cassette: choose a sound from a menu (same as the bin)
    void showAddMenu (int slot)
    {
        juce::PopupMenu m;
        m.addSectionHeader (u8 ("CHOISIS UN SON POUR LA CASSETTE ") + juce::String (slot + 1));
        for (int c = 0; c < kCats; ++c)
        {
            juce::PopupMenu sub;
            for (int e = 0; e < kElems; ++e) if (categoryOf (e) == c) sub.addItem (e + 1, elemName (e) + u8 ("  —  ") + styleName (e / kLayers));
            m.addSubMenu (u8 (categoryName (c)), sub);
        }
        juce::Component::SafePointer<BrrrEditor> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (cassettes[(size_t) slot].get()), [safe, slot] (int r)
        {
            if (safe != nullptr && r > 0) { safe->proc.dropOn (slot, r - 1); safe->refreshAll(); }
        });
    }

    void showFavourites()
    {
        juce::PopupMenu m, del;
        m.addSectionHeader (u8 ("MES BOX GARDÉES"));
        auto x = proc.readFavourites();
        int i = 0;
        for (auto* e : x->getChildIterator())
        {
            m.addItem (100 + i, u8 ("♥  ") + e->getStringAttribute ("name") + "   (" + e->getStringAttribute ("date") + ")");
            del.addItem (1000 + i, e->getStringAttribute ("name"));
            ++i;
        }
        if (i == 0) m.addItem (1, u8 ("(aucune pour l'instant)"), false);
        m.addSeparator();
        m.addItem (2, u8 ("+ garder la box actuelle…"));
        if (i > 0) m.addSubMenu (u8 ("Supprimer"), del);
        juce::Component::SafePointer<BrrrEditor> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&favBtn).withMinimumWidth (260), [safe] (int r)
        {
            if (safe == nullptr || r == 0) return;
            if (r == 2) safe->askFavouriteName();
            else if (r >= 1000) safe->proc.deleteFavourite (r - 1000);
            else if (r >= 100) { safe->proc.loadFavourite (r - 100); safe->refreshAll(); }
        });
    }
    void askFavouriteName()
    {
        const auto def = u8 ("Box ") + juce::String (proc.favouriteNames().size() + 1) + " - " + juce::Time::getCurrentTime().formatted ("%d/%m");
        auto* aw = new juce::AlertWindow (u8 ("Garder cette box"), u8 ("Donne-lui un nom :"), juce::MessageBoxIconType::NoIcon, this);
        aw->setLookAndFeel (&look);
        aw->addTextEditor ("name", def);
        aw->addButton (u8 ("♥ GARDER"), 1, juce::KeyPress (juce::KeyPress::returnKey));
        aw->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<BrrrEditor> safe (this);
        juce::Component::SafePointer<juce::AlertWindow> safeAw (aw);
        aw->enterModalState (true, juce::ModalCallbackFunction::create ([safe, safeAw] (int r)
        {
            if (safe != nullptr && safeAw != nullptr && r == 1) safe->proc.saveFavourite (safeAw->getTextEditorContents ("name").trim());
        }), true);
    }

    // keyboard: A Z E R T = the live pads while held, Échap drops the sticker in hand
    using juce::Component::keyPressed;
    using juce::Component::keyStateChanged;
    bool keyPressed (const juce::KeyPress& k, juce::Component*) override
    {
        if (k == juce::KeyPress::escapeKey) { setHand (-1); return true; }
        if (k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown()) return false;
        const int idx = juce::String ("AZERT").indexOfChar (juce::CharacterFunctions::toUpperCase (k.getTextCharacter()));
        if (idx < 0) return false;
        if (! (keyPerf & (1 << idx))) { keyCodes[(size_t) idx] = k.getKeyCode(); keyPerf |= 1 << idx; pushPerf(); }
        return true;
    }
    bool keyStateChanged (bool, juce::Component*) override
    {
        if (keyPerf == 0) return false;
        for (int i = 0; i < 5; ++i)
            if ((keyPerf & (1 << i)) && ! juce::KeyPress::isKeyCurrentlyDown (keyCodes[(size_t) i])) keyPerf &= ~(1 << i);
        pushPerf();
        return false;
    }
    void focusLost (FocusChangeType) override { keyPerf = 0; pushPerf(); }

    //==============================================================================
    void paintLink (juce::Graphics& g)
    {
        using namespace ui;
        const auto r = linkBox.getLocalBounds().toFloat();
        g.setColour (ink); g.fillRoundedRectangle (r.reduced (0.5f), 12);
        g.setColour (lime.withAlpha (0.45f)); g.drawRoundedRectangle (r.reduced (0.5f), 12, 1.0f);
        juce::Path chain;
        chain.addRoundedRectangle (12.0f, 16.0f, 10.0f, 6.0f, 3.0f); chain.addRoundedRectangle (18.0f, 22.0f, 10.0f, 6.0f, 3.0f);
        g.setColour (lime); g.strokePath (chain, juce::PathStrokeType (1.8f));
        g.setFont (font (12.0f)); g.drawFittedText (shownLink.upToFirstOccurrenceOf ("\n", false, false), juce::Rectangle<int> (36, 5, 208, 18), juce::Justification::centredLeft, 1, 0.75f);
        g.setColour (muted); g.setFont (font (9.5f, false));
        g.drawFittedText (shownLink.fromFirstOccurrenceOf ("\n", false, false), juce::Rectangle<int> (36, 23, 208, 15), juce::Justification::centredLeft, 1, 0.75f);
    }

    void paintStatic (juce::Graphics& g)
    {
        using namespace ui;
        g.setGradientFill (juce::ColourGradient (col (0x2c1e48), 0, 0, col (0x120a20), 0, (float) H, false)); g.fillAll();
        // title sticker + tape stripes
        const juce::Colour stripes[] = { coral, amber, pink };
        for (int k = 0; k < 3; ++k) { g.setColour (stripes[k]); g.fillRect (254, 22 + k * 7, 200, 4); }
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.addTransform (juce::AffineTransform::rotation (-0.05f, 20, 12));
            g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (24, 16, 226, 46, 10);
            g.setColour (juce::Colours::white); g.fillRoundedRectangle (20, 12, 226, 46, 10);
            g.setColour (lime); g.fillRoundedRectangle (23, 15, 220, 40, 7);
            g.setColour (ink); g.setFont (font (25.0f));
            g.drawFittedText ("TCHISKI BRRR", juce::Rectangle<int> (23, 15, 220, 40), juce::Justification::centred, 1, 0.8f);
        }
        g.setColour (muted); g.setFont (font (9.5f));
        g.drawText ("GROOVE", juce::Rectangle<int> (450, 52, 80, 12), juce::Justification::centred, false);
        g.drawText ("VOLUME", juce::Rectangle<int> (530, 52, 80, 12), juce::Justification::centred, false);
        // stage
        g.setColour (deep); g.fillRoundedRectangle (14, 92, 1072, 434, 18);
        g.setColour (juce::Colours::white.withAlpha (0.14f)); g.drawRoundedRectangle (14, 92, 1072, 434, 18, 2.0f);
        g.setColour (muted); g.setFont (font (10.0f));
        g.drawText (u8 ("LA SCÈNE · 12 CASSETTES"), juce::Rectangle<int> (30, 98, 300, 14), juce::Justification::centredLeft, false);
        g.setColour (muted.withAlpha (0.6f)); g.setFont (font (10.0f, false));
        g.drawText (u8 ("attrape le haut d'une cassette pour la déplacer · molette sur le nom = autre variante"), juce::Rectangle<int> (400, 98, 670, 14), juce::Justification::centredRight, false);
        // the bin, torn paper
        {
            juce::Path p; const float x0 = 12, y0 = 538, w = 1076, h = 226;
            p.startNewSubPath (x0, y0 + 7);
            juce::Random rnd (7);
            for (float x = x0; x < x0 + w; x += 22) p.lineTo (x + 11, y0 + rnd.nextFloat() * 7), p.lineTo (juce::jmin (x0 + w, x + 22), y0 + 3 + rnd.nextFloat() * 5);
            p.lineTo (x0 + w, y0 + h); p.lineTo (x0, y0 + h); p.closeSubPath();
            g.setColour (col (0x2a1748).withAlpha (0.95f)); g.fillPath (p);
            g.setColour (juce::Colours::white.withAlpha (0.1f)); g.strokePath (p, juce::PathStrokeType (1.0f));
        }
        g.setColour (juce::Colours::white.withAlpha (0.7f)); g.setFont (font (10.0f));
        g.drawText (u8 ("LE BAC À SONS"), juce::Rectangle<int> (28, 552, 130, 14), juce::Justification::centredLeft, false);
        g.setColour (muted); g.drawText (u8 ("STYLE :"), juce::Rectangle<int> (28, 587, 52, 14), juce::Justification::centredLeft, false);
        // live box + DJ box
        g.setColour (ink); g.fillRoundedRectangle (14, 776, 560, 110, 14); g.fillRoundedRectangle (586, 776, 236, 110, 14);
        g.setColour (juce::Colours::white.withAlpha (0.1f)); g.drawRoundedRectangle (14, 776, 560, 110, 14, 1.0f); g.drawRoundedRectangle (586, 776, 236, 110, 14, 1.0f);
        g.setColour (coral); g.setFont (font (10.0f));
        g.drawText (u8 ("JOUE EN LIVE"), juce::Rectangle<int> (30, 784, 120, 14), juce::Justification::centredLeft, false);
        g.setColour (muted); g.setFont (font (10.0f, false));
        g.drawText (u8 ("maintiens : souris, touches A Z E R T ou notes MIDI Do0 à Mi0"), juce::Rectangle<int> (130, 784, 440, 14), juce::Justification::centredLeft, false);
        g.setColour (text); g.setFont (font (14.0f)); g.drawText ("FILTRE DJ", juce::Rectangle<int> (600, 786, 200, 18), juce::Justification::centredLeft, false);
        g.setFont (font (10.0f));
        g.setColour (coral); g.drawText (u8 ("◀ SOURD"), juce::Rectangle<int> (600, 846, 100, 14), juce::Justification::centredLeft, false);
        g.setColour (cyan); g.drawText (u8 ("AIGU ▶"), juce::Rectangle<int> (708, 846, 100, 14), juce::Justification::centredRight, false);
        g.setColour (muted); g.setFont (font (9.5f, false)); g.drawText (u8 ("double-clic : milieu"), juce::Rectangle<int> (600, 864, 200, 14), juce::Justification::centredLeft, false);
    }

    void timerCallback() override
    {
        const bool playing = proc.uiPlaying.load();
        const int step = proc.uiStep.load();
        if (playing) rot += 0.35f;
        for (auto& c : cassettes) c->tick (playing, step, rot);

        // chord + tempo
        static const char* src[] = { "accords : aucun pour l'instant, la box joue en La m7", "accords de ta piste MIDI · tempo d'Ableton", "accords de Supernova · tempo d'Ableton" };
        const double bpm = proc.lastBpm.load();
        const auto link = u8 ("LIÉ À TA PROD · ") + tstyle::StyleProcessor::chordName (proc.uiMask.load(), proc.uiRoot.load())
                        + (bpm > 20.0 ? u8 (" · ") + juce::String (juce::roundToInt (bpm)) + " BPM" : juce::String()) + "\n" + u8 (src[juce::jlimit (0, 2, proc.uiSource.load())]);
        if (link != shownLink) { shownLink = link; linkBox.repaint(); }

        const int perf = proc.uiPerfNow.load();
        if (perf != lastPerf) { lastPerf = perf; for (auto& p : pads) p.repaint(); }
        if (proc.historyPos() != lastHist || proc.historySize() != lastHistSize) { lastHist = proc.historyPos(); lastHistSize = proc.historySize(); prevBtn.repaint(); nextBtn.repaint(); }
        const bool host = proc.uiHostPlaying.load();
        if (host != lastHostShown) { lastHostShown = host; play.repaint(); }

        juce::String h;
        if (auto* c = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse())
            for (auto* p = c; p != nullptr && p != this; p = p->getParentComponent())
                if (auto* tc = dynamic_cast<juce::TooltipClient*> (p)) { h = tc->getTooltip(); if (h.isNotEmpty()) break; }
        if (h != shownHelp) { shownHelp = h; help = h; helpLine.repaint(); }
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrrrEditor)
};

inline juce::AudioProcessorEditor* BrrrProcessor::createEditor() { return new BrrrEditor (*this); }
} // namespace brrr
