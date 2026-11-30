#pragma once

// Tchiskibidi STYLE plugins: the window. Same layout for every style (so it is easy to learn),
// a different skin per style (colours, fonts, materials, illustration).
// Laid out at 1100 x 720 inside "view", scaled to the window.

#include <juce_gui_basics/juce_gui_basics.h>
#include "TchiskibidiStyleProcessor.h"

namespace tstyle
{
namespace ui
{
constexpr int W = 1100, H = 720;

inline juce::String pickFont (std::initializer_list<const char*> names)
{
    static const juce::StringArray installed = juce::Font::findAllTypefaceNames();
    for (auto* n : names) if (installed.contains (n, true)) return n;
    return juce::Font::getDefaultSansSerifFontName();
}

struct Skin
{
    juce::Colour bg, bg2, panel, edge, text, muted, a1, a2, a3, ink;   // ink = text drawn on an accent
    juce::String titleFont, labelFont;
    int titleStyle = juce::Font::bold;
    float titleSize = 64.0f, radius = 14.0f;
    bool light = false;
    StyleId id = StyleId::Botanica;

    juce::Font title (float h) const { return juce::Font (juce::FontOptions (titleFont, h, titleStyle)); }
    juce::Font label (float h, bool bold = true) const { return juce::Font (juce::FontOptions (labelFont, h, bold ? juce::Font::bold : juce::Font::plain)); }
    juce::Font body (float h, bool bold = false) const { return juce::Font (juce::FontOptions().withHeight (h).withStyle (bold ? "Bold" : "Regular")); }
};

inline Skin makeSkin (StyleId id)
{
    Skin s; s.id = id;
    switch (id)
    {
        case StyleId::Botanica:
            s.bg = juce::Colour (0xff08110a); s.bg2 = juce::Colour (0xff1d3b1c); s.panel = juce::Colour (0xd9122412); s.edge = juce::Colour (0xff3d6a36);
            s.text = juce::Colour (0xffe6f2d8); s.muted = juce::Colour (0xff8fb07c); s.a1 = juce::Colour (0xffb6ff4a); s.a2 = juce::Colour (0xffff3dbb); s.a3 = juce::Colour (0xff3df5ff); s.ink = juce::Colour (0xff08110a);
            s.titleFont = pickFont ({ "Georgia", "Times New Roman" }); s.titleStyle = juce::Font::bold | juce::Font::italic; s.titleSize = 70;
            s.labelFont = pickFont ({ "Courier New", "Menlo", "Consolas" }); s.radius = 12; break;
        case StyleId::WestCoast:
            s.bg = juce::Colour (0xff160826); s.bg2 = juce::Colour (0xffa8325a); s.panel = juce::Colour (0xc0160826); s.edge = juce::Colour (0xffc9d2dc);
            s.text = juce::Colour (0xfffff5e6); s.muted = juce::Colour (0xffe9c9b9); s.a1 = juce::Colour (0xff2ad4c8); s.a2 = juce::Colour (0xffffd24d); s.a3 = juce::Colour (0xffff6ba0); s.ink = juce::Colour (0xff10202a);
            s.titleFont = pickFont ({ "Snell Roundhand", "Brush Script MT", "Segoe Script", "Georgia" }); s.titleStyle = juce::Font::bold | juce::Font::italic; s.titleSize = 66;
            s.labelFont = pickFont ({ "Futura", "Arial Black", "Arial" }); s.radius = 22; break;
        case StyleId::Rnb:
            s.bg = juce::Colour (0xff17060f); s.bg2 = juce::Colour (0xff5c1640); s.panel = juce::Colour (0x14ffffff); s.edge = juce::Colour (0xff8c4a68);
            s.text = juce::Colour (0xfffbe9f1); s.muted = juce::Colour (0xffd8a5bd); s.a1 = juce::Colour (0xfff2b8a0); s.a2 = juce::Colour (0xffff9fd2); s.a3 = juce::Colour (0xffffd9ec); s.ink = juce::Colour (0xff3b0c25);
            s.titleFont = pickFont ({ "Didot", "Bodoni 72", "Bodoni MT", "Georgia" }); s.titleStyle = juce::Font::italic; s.titleSize = 78;
            s.labelFont = pickFont ({ "Avenir Next", "Segoe UI", "Helvetica Neue", "Arial" }); s.radius = 24; break;
        case StyleId::NeoSoul:
            s.bg = juce::Colour (0xffefe2c6); s.bg2 = juce::Colour (0xffe4d2ae); s.panel = juce::Colour (0xfff8f0dc); s.edge = juce::Colour (0xff3a2416);
            s.text = juce::Colour (0xff3a2416); s.muted = juce::Colour (0xff6e5038); s.a1 = juce::Colour (0xffc4561f); s.a2 = juce::Colour (0xffe0a93b); s.a3 = juce::Colour (0xff5a3420); s.ink = juce::Colour (0xfff8f0dc);
            s.titleFont = pickFont ({ "Baskerville", "Georgia" }); s.titleStyle = juce::Font::plain; s.titleSize = 64;
            s.labelFont = pickFont ({ "Courier New", "Menlo", "Consolas" }); s.radius = 8; s.light = true; break;
        case StyleId::Trap:
            s.bg = juce::Colour (0xff050506); s.bg2 = juce::Colour (0xff0d1a1e); s.panel = juce::Colour (0xff0a0d0f); s.edge = juce::Colour (0xff2a3338);
            s.text = juce::Colour (0xffe8f6f8); s.muted = juce::Colour (0xff86a3a8); s.a1 = juce::Colour (0xff9ff3ff); s.a2 = juce::Colour (0xffff2a3d); s.a3 = juce::Colour (0xffe9fbff); s.ink = juce::Colour (0xff050506);
            s.titleFont = pickFont ({ "Impact", "Haettenschweiler", "Arial Black", "Arial" }); s.titleStyle = juce::Font::plain; s.titleSize = 84;
            s.labelFont = pickFont ({ "Menlo", "Consolas", "Courier New" }); s.radius = 2; break;
    }
    return s;
}

inline void fillRotatedEllipse (juce::Graphics& g, float cx, float cy, float rx, float ry, float deg, juce::Colour c)
{
    juce::Path p; p.addEllipse (cx - rx, cy - ry, rx * 2.0f, ry * 2.0f);
    p.applyTransform (juce::AffineTransform::rotation (juce::degreesToRadians (deg), cx, cy));
    g.setColour (c); g.fillPath (p);
}

//==============================================================================
// Backgrounds and illustrations, one per style
inline void paintBackground (juce::Graphics& g, const Skin& s)
{
    const float w = (float) W, h = (float) H;
    switch (s.id)
    {
        case StyleId::Botanica:
        {
            g.fillAll (s.bg);
            g.setGradientFill (juce::ColourGradient (s.bg2, 260, 420, s.bg.withAlpha (0.0f), 820, 420, true)); g.fillRect (0.0f, 0.0f, w, h);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a1236), 960, 90, s.bg.withAlpha (0.0f), 1380, 90, true)); g.fillRect (0.0f, 0.0f, w, h);
            juce::Path vine; vine.startNewSubPath (1070, -10); vine.cubicTo (1040, 60, 1062, 120, 1036, 180);
            g.setColour (juce::Colour (0xff2f5a2a)); g.strokePath (vine, juce::PathStrokeType (3.0f));
            fillRotatedEllipse (g, 1050, 50, 11, 26, 35, juce::Colour (0xff3f7a35));
            fillRotatedEllipse (g, 1058, 118, 10, 24, -30, juce::Colour (0xff5f9f45));
            g.setColour (s.a1); g.fillRect (1040.0f, 190.0f, 9.0f, 9.0f);
            g.setColour (s.a2); g.fillRect (1052.0f, 200.0f, 5.0f, 5.0f);
            g.setColour (s.a2.withAlpha (0.6f)); g.fillRect (640.0f, 26.0f, 120.0f, 3.0f);
            g.setColour (s.a3.withAlpha (0.6f)); g.fillRect (680.0f, 32.0f, 60.0f, 2.0f);
            break;
        }
        case StyleId::WestCoast:
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff160826), 0, 0, juce::Colour (0xffff8a3d), 0, h, false));
            g.fillAll();
            g.setGradientFill (juce::ColourGradient (juce::Colour (0x00000000), 0, 0, juce::Colour (0x553d0f3f), 0, h * 0.5f, false)); g.fillRect (0.0f, 0.0f, w, h);
            g.setColour (s.a1.withAlpha (0.55f));
            for (float y : { 98.0f, 104.0f, h - 58.0f, h - 52.0f }) g.fillRect (0.0f, y, w, 1.5f);
            g.setColour (s.edge); g.drawRect (0.0f, 0.0f, w, h, 3.0f);
            break;
        }
        case StyleId::Rnb:
        {
            g.fillAll (s.bg);
            g.setGradientFill (juce::ColourGradient (s.bg2, 880, 140, s.bg.withAlpha (0.0f), 1340, 140, true)); g.fillRect (0.0f, 0.0f, w, h);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b0c32), 110, 640, s.bg.withAlpha (0.0f), 560, 640, true)); g.fillRect (0.0f, 0.0f, w, h);
            for (int k = 0; k < 3; ++k)
            {
                juce::Path p; const float y = h - 70.0f + (float) k * 14.0f;
                p.startNewSubPath (-20, y); p.cubicTo (260, y - 70, 420, y + 60, 620, y - 10); p.cubicTo (820, y - 70, 980, y + 30, w + 20, y - 20);
                g.setColour (s.a2.withAlpha (0.22f - 0.05f * (float) k)); g.strokePath (p, juce::PathStrokeType (1.6f));
            }
            break;
        }
        case StyleId::NeoSoul:
        {
            g.fillAll (s.bg);
            // walnut cheeks
            for (int side = 0; side < 2; ++side)
            {
                const float x = side == 0 ? 0.0f : w - 18.0f;
                g.setColour (juce::Colour (0xff6b3d22)); g.fillRect (x, 0.0f, 18.0f, h);
                g.setColour (juce::Colour (0xff5a3019));
                for (float yy = 0; yy < h; yy += 9.0f) g.fillRect (x, yy + 3.0f * std::sin (yy * 0.05f), 18.0f, 2.0f);
            }
            g.setColour (s.edge); g.fillRect (18.0f, 96.0f, w - 36.0f, 2.0f);
            break;
        }
        case StyleId::Trap:
        {
            g.fillAll (s.bg);
            g.setColour (s.a1.withAlpha (0.05f));
            for (float x = 0; x < w; x += 40.0f) g.fillRect (x, 0.0f, 1.0f, h);
            for (float y = 0; y < h; y += 40.0f) g.fillRect (0.0f, y, w, 1.0f);
            g.setColour (s.a1);
            juce::Path c;
            c.addTriangle (0, 0, 22, 0, 0, 22); c.addTriangle (w, 0, w - 22, 0, w, 22); c.addTriangle (0, h, 22, h, 0, h - 22); c.addTriangle (w, h, w - 22, h, w, h - 22);
            g.fillPath (c);
            break;
        }
    }
}

inline void paintTitle (juce::Graphics& g, const Skin& s, const juce::String& title, const juce::String& subtitle, juce::Rectangle<float> r)
{
    const auto f = s.title (s.titleSize);
    g.setFont (f);
    switch (s.id)
    {
        case StyleId::Botanica:
            g.setColour (s.a2.withAlpha (0.75f)); g.drawText (title, r.translated (-4, 0), juce::Justification::centredLeft, false);
            g.setColour (s.a3.withAlpha (0.7f));  g.drawText (title, r.translated (4, 2), juce::Justification::centredLeft, false);
            g.setColour (juce::Colour (0xffeaf7d6)); g.drawText (title, r, juce::Justification::centredLeft, false);
            {
                const juce::Rectangle<int> band ((int) r.getX() + 90, (int) r.getCentreY() + 4, 160, 8);
                g.setColour (s.bg); g.fillRect (band);
                juce::Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (band.translated (16, 0));
                g.setColour (s.a1); g.drawText (title, r.translated (16, 0), juce::Justification::centredLeft, false);
            }
            break;
        case StyleId::WestCoast:
        case StyleId::Rnb:
        case StyleId::Trap:
        {
            juce::ColourGradient cg = s.id == StyleId::WestCoast ? juce::ColourGradient (juce::Colours::white, 0, r.getY(), juce::Colours::white, 0, r.getBottom(), false)
                                    : s.id == StyleId::Rnb ? juce::ColourGradient (s.a3, r.getX(), 0, juce::Colour (0xffc9776a), r.getX() + 260, 0, false)
                                                           : juce::ColourGradient (juce::Colours::white, 0, r.getY() + 10, juce::Colour (0xff5a7a82), 0, r.getBottom() - 10, false);
            if (s.id == StyleId::WestCoast) { cg.addColour (0.45, juce::Colour (0xffc9d2dc)); cg.addColour (0.55, juce::Colour (0xff6b7685)); }
            if (s.id == StyleId::Trap) { cg.addColour (0.4, juce::Colour (0xffbfeff5)); g.setColour (s.a1.withAlpha (0.25f)); g.drawText (title, r.translated (0, 2).expanded (2), juce::Justification::centredLeft, false); }
            if (s.id == StyleId::Rnb) cg.addColour (0.6, juce::Colour (0xffffe2d4));
            g.setGradientFill (cg);
            g.drawText (title, r, juce::Justification::centredLeft, false);
            break;
        }
        case StyleId::NeoSoul:
            g.setColour (s.text); g.drawText (title, r, juce::Justification::centredLeft, false);
            break;
    }
    const float tw = juce::GlyphArrangement::getStringWidth (f, title);
    g.setColour (s.id == StyleId::Trap ? s.a2 : s.a1);
    g.setFont (s.id == StyleId::Rnb || s.id == StyleId::NeoSoul ? s.title (22.0f) : s.label (13.0f));
    if (s.id == StyleId::Trap)
    {
        const juce::Rectangle<float> tag (r.getX() + tw + 16.0f, r.getCentreY() - 14.0f, 64.0f, 28.0f);
        g.setColour (s.a2); g.fillRect (tag);
        g.setColour (s.ink); g.setFont (s.title (22.0f)); g.drawText ("808", tag, juce::Justification::centred, false);
    }
    else g.drawText (subtitle, juce::Rectangle<float> (r.getX() + tw + 18.0f, r.getCentreY() - 2.0f, 300.0f, 30.0f), juce::Justification::centredLeft, false);
}

inline void paintHero (juce::Graphics& g, const Skin& s, juce::Rectangle<float> r)
{
    juce::Graphics::ScopedSaveState ss (g);
    juce::Path clip; clip.addRoundedRectangle (r, s.radius);
    const float cx = r.getCentreX(), cy = r.getCentreY(), w = r.getWidth(), h = r.getHeight();
    switch (s.id)
    {
        case StyleId::Botanica:
        {
            g.setColour (s.a2.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (5, 0), 4);
            g.setColour (s.a3.withAlpha (0.45f)); g.fillRoundedRectangle (r.translated (-5, 0), 4);
            g.setColour (juce::Colour (0xffe8e4d2)); g.fillRoundedRectangle (r, 4);
            const float sc = h / 260.0f;
            auto plant = [&] (float dx)
            {
                juce::Graphics::ScopedSaveState s2 (g);
                g.addTransform (juce::AffineTransform::scale (sc).translated (cx - 150.0f * sc + dx, r.getY() - 40.0f * sc));
                juce::Path stem; stem.startNewSubPath (145, 300); stem.cubicTo (143, 230, 145, 150, 155, 60);
                g.setColour (juce::Colour (0xff2f5a2a)); g.strokePath (stem, juce::PathStrokeType (3.0f));
                fillRotatedEllipse (g, 112, 230, 22, 58, -40, juce::Colour (0xff5f9f45));
                fillRotatedEllipse (g, 182, 198, 22, 56, 38, juce::Colour (0xff3f7a35));
                fillRotatedEllipse (g, 118, 140, 18, 46, -35, juce::Colour (0xff8fcf4a));
                fillRotatedEllipse (g, 182, 118, 17, 44, 35, juce::Colour (0xff5f9f45));
                fillRotatedEllipse (g, 155, 62, 14, 30, 0, juce::Colour (0xff8fcf4a));
            };
            const float bands[][3] = { { 0.0f, 0.38f, 0 }, { 0.38f, 0.08f, 20 }, { 0.46f, 0.24f, 0 }, { 0.70f, 0.05f, -16 }, { 0.75f, 0.25f, 0 } };
            for (auto& b : bands)
            {
                juce::Graphics::ScopedSaveState s3 (g);
                g.reduceClipRegion (juce::Rectangle<float> (r.getX(), r.getY() + b[0] * h, w, b[1] * h).toNearestInt());
                plant (b[2]);
            }
            g.setColour (s.a2.withAlpha (0.6f)); g.fillRect (r.getX(), r.getY() + 0.40f * h, w, 3.0f);
            g.setColour (s.a3.withAlpha (0.8f)); g.fillRect (r.getX(), r.getY() + 0.72f * h, w, 2.0f);
            g.setColour (juce::Colour (0xff3d4a33)); g.setFont (juce::Font (juce::FontOptions ("Georgia", 13.0f, juce::Font::italic)));
            g.drawText (u8 ("Specimen n° 07 · kalimba silvestris"), r.reduced (12, 6).removeFromBottom (18), juce::Justification::centredLeft, false);
            g.setColour (juce::Colour (0xffc4207f)); g.setFont (s.label (12.0f));
            g.drawText ("[CORRUPT]", r.reduced (12, 6).removeFromBottom (18), juce::Justification::centredRight, false);
            break;
        }
        case StyleId::WestCoast:
        {
            g.reduceClipRegion (clip);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a0c3d), 0, r.getY(), juce::Colour (0xffff7a4d), 0, r.getBottom(), false)); g.fillRect (r);
            const float sunR = h * 0.36f, horizon = r.getY() + h * 0.66f;
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffe680), 0, horizon - sunR * 1.3f, juce::Colour (0xffff4f6a), 0, horizon, false));
            g.fillEllipse (cx - sunR, horizon - sunR * 1.25f, sunR * 2.0f, sunR * 2.0f);
            g.setColour (juce::Colour (0xffe8496d));
            for (int k = 0; k < 4; ++k) g.fillRect (r.getX(), horizon - sunR * 0.55f + (float) k * sunR * 0.16f, w, 3.0f + (float) k * 2.0f);
            g.setColour (juce::Colour (0xff170722)); g.fillRect (r.getX(), horizon, w, r.getBottom() - horizon);
            g.setColour (s.a1.withAlpha (0.7f));
            for (int k = -4; k <= 4; ++k) g.drawLine (cx, horizon, cx + (float) k * w * 0.22f, r.getBottom(), 1.3f);
            g.drawLine (r.getX(), horizon + (r.getBottom() - horizon) * 0.45f, r.getRight(), horizon + (r.getBottom() - horizon) * 0.45f, 1.3f);
            auto palm = [&] (float x, float top, float scale)
            {
                juce::Path trunk; trunk.startNewSubPath (x, horizon); trunk.cubicTo (x + 2, horizon - 40 * scale, x + 6, top + 40 * scale, x + 14 * scale, top);
                g.setColour (juce::Colour (0xff12051c)); g.strokePath (trunk, juce::PathStrokeType (6.0f * scale));
                const float fx = x + 14 * scale, fy = top;
                for (auto a : { -150.0f, -110.0f, -60.0f, -20.0f, 20.0f })
                {
                    juce::Path fr; fr.startNewSubPath (fx, fy);
                    const float rad = juce::degreesToRadians (a);
                    fr.quadraticTo (fx + std::cos (rad) * 30 * scale, fy + std::sin (rad) * 30 * scale - 10 * scale, fx + std::cos (rad) * 55 * scale, fy + std::sin (rad) * 40 * scale + 14 * scale);
                    g.strokePath (fr, juce::PathStrokeType (7.0f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }
            };
            palm (r.getX() + w * 0.16f, r.getY() + h * 0.18f, 1.0f);
            palm (r.getX() + w * 0.80f, r.getY() + h * 0.36f, 0.7f);
            g.restoreState(); g.saveState();
            g.setColour (s.edge); g.drawRoundedRectangle (r, s.radius, 2.0f);
            break;
        }
        case StyleId::Rnb:
        {
            g.reduceClipRegion (clip);
            g.setColour (juce::Colour (0xff1d0726)); g.fillRect (r);
            g.setColour (s.a3); g.fillEllipse (cx + w * 0.12f, r.getY() + h * 0.12f, h * 0.36f, h * 0.36f);
            g.setColour (juce::Colour (0xff1d0726)); g.fillEllipse (cx + w * 0.06f, r.getY() + h * 0.06f, h * 0.36f, h * 0.36f);
            for (int k = 0; k < 3; ++k)
            {
                juce::Path p; const float y = r.getY() + h * (0.62f + 0.11f * (float) k);
                p.startNewSubPath (r.getX() - 10, y); p.cubicTo (r.getX() + w * 0.3f, y - h * 0.22f, r.getX() + w * 0.55f, y + h * 0.18f, r.getRight() + 10, y - h * 0.08f);
                p.lineTo (r.getRight() + 10, r.getBottom() + 10); p.lineTo (r.getX() - 10, r.getBottom() + 10); p.closeSubPath();
                g.setColour (juce::Colour (0xffff4fd8).withAlpha (0.25f + 0.22f * (float) k)); g.fillPath (p);
            }
            g.setColour (juce::Colours::white);
            for (auto pt : { juce::Point<float> (0.2f, 0.2f), { 0.35f, 0.4f }, { 0.12f, 0.5f }, { 0.5f, 0.15f } }) g.fillEllipse (r.getX() + pt.x * w, r.getY() + pt.y * h, 2.5f, 2.5f);
            g.restoreState(); g.saveState();
            g.setColour (s.edge); g.drawRoundedRectangle (r, s.radius, 1.0f);
            break;
        }
        case StyleId::NeoSoul:
        {
            g.setColour (juce::Colour (0xff2b1a10)); g.fillRoundedRectangle (r, 10);
            g.setColour (juce::Colour (0xff5a3420)); g.drawRoundedRectangle (r.reduced (3), 8, 6.0f);
            const float rad = h * 0.42f; const float rx = cx - w * 0.06f;
            g.setColour (juce::Colour (0xff120a06)); g.fillEllipse (rx - rad, cy - rad, rad * 2, rad * 2);
            g.setColour (juce::Colour (0xff2a1a10));
            for (float k = 0.85f; k > 0.45f; k -= 0.12f) g.drawEllipse (rx - rad * k, cy - rad * k, rad * 2 * k, rad * 2 * k, 1.5f);
            g.setColour (s.a1); g.fillEllipse (rx - rad * 0.36f, cy - rad * 0.36f, rad * 0.72f, rad * 0.72f);
            g.setColour (s.bg); g.fillEllipse (rx - 3, cy - 3, 6, 6);
            g.setColour (juce::Colour (0xffd8c7a4));
            g.drawLine (r.getRight() - 30, r.getY() + 26, rx + rad * 0.55f, cy + rad * 0.55f, 5.0f);
            g.fillEllipse (r.getRight() - 42, r.getY() + 14, 24, 24);
            break;
        }
        case StyleId::Trap:
        {
            g.setColour (juce::Colour (0xff0a0d0f)); g.fillRect (r);
            g.setColour (s.edge); g.drawRect (r, 1.0f);
            juce::Path wave;
            for (int i = 0; i <= 200; ++i)
            {
                const float x = (float) i / 200.0f;
                const float y = std::sin (x * 22.0f * (1.0f - 0.5f * x)) * std::exp (-x * 2.2f) * h * 0.38f;
                if (i == 0) wave.startNewSubPath (r.getX() + 8 + x * (w - 16), cy - y); else wave.lineTo (r.getX() + 8 + x * (w - 16), cy - y);
            }
            g.setColour (s.a1.withAlpha (0.25f)); g.strokePath (wave, juce::PathStrokeType (14.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (s.a3); g.strokePath (wave, juce::PathStrokeType (2.5f));
            g.setColour (s.muted); g.setFont (s.label (11.0f));
            g.drawText ("808 // GLIDE // DRIVE", r.reduced (8, 6), juce::Justification::topLeft, false);
            break;
        }
    }
}

//==============================================================================
struct PaintButton : public juce::Button
{
    explicit PaintButton (const juce::String& name) : juce::Button (name) {}
    std::function<void (juce::Graphics&, juce::Rectangle<float>, bool on, bool over, bool down)> painter;
    void paintButton (juce::Graphics& g, bool over, bool down) override { if (painter) painter (g, getLocalBounds().toFloat(), getToggleState(), over, down); }
};

struct Look : public juce::LookAndFeel_V4
{
    Skin s;
    explicit Look (const Skin& sk) : s (sk)
    {
        setColour (juce::BubbleComponent::backgroundColourId, s.panel.withAlpha (1.0f));
        setColour (juce::BubbleComponent::outlineColourId, s.a1);
        setColour (juce::TooltipWindow::textColourId, s.text);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& sl) override
    {
        const auto col = juce::Colour ((juce::uint32) (juce::int64) sl.getProperties().getWithDefault ("col", (juce::int64) s.a1.getARGB()));
        const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = a0 + pos * (a1 - a0);
        const auto disc = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
        juce::Colour ink = col;
        switch (s.id)
        {
            case StyleId::WestCoast:   // chrome
                g.setGradientFill (juce::ColourGradient (juce::Colours::white, c.x - r * 0.4f, c.y - r * 0.5f, juce::Colour (0xff5d6878), c.x + r, c.y + r, true));
                g.fillEllipse (disc);
                ink = juce::Colour (0xffc8243c);
                break;
            case StyleId::NeoSoul:     // bakelite
                g.setColour (juce::Colour (0xff2a1a10)); g.fillEllipse (disc.translated (0, 3));
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff7a4a2c), c.x - r * 0.3f, c.y - r * 0.4f, juce::Colour (0xff3a2416), c.x + r, c.y + r, true));
                g.fillEllipse (disc);
                ink = s.ink;
                break;
            case StyleId::Trap:        // sharp ring + LED arc
                g.setColour (juce::Colour (0xff12171a)); g.fillEllipse (disc);
                g.setColour (s.edge); g.drawEllipse (disc, 1.0f);
                break;
            default:                   // glowing ring
                g.setColour (col.withAlpha (0.12f)); g.fillEllipse (disc.expanded (r * 0.25f));
                g.setGradientFill (juce::ColourGradient (col.interpolatedWith (juce::Colours::black, 0.62f), c.x - r * 0.3f, c.y - r * 0.4f, juce::Colour (0xff0a0a0c), c.x + r, c.y + r, true));
                g.fillEllipse (disc);
                g.setColour (col.withAlpha (0.55f)); g.drawEllipse (disc, 2.0f);
                break;
        }
        juce::Path arc; arc.addCentredArc (c.x, c.y, r + 5.0f, r + 5.0f, 0.0f, a0, ang, true);
        g.setColour (col);
        g.strokePath (arc, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (ink);
        const auto p = c.getPointOnCircumference (r - 9.0f, ang);
        if (s.id == StyleId::NeoSoul || s.id == StyleId::WestCoast) g.drawLine (juce::Line<float> (c.getPointOnCircumference (r * 0.25f, ang), p), 3.5f);
        else g.fillRect (juce::Rectangle<float> (6.0f, 6.0f).withCentre (p));
        if (sl.isMouseOverOrDragging()) { g.setColour (s.text.withAlpha (0.3f)); g.drawEllipse (disc.expanded (3.0f), 1.0f); }
    }
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& sl) override
    {
        const auto col = juce::Colour ((juce::uint32) (juce::int64) sl.getProperties().getWithDefault ("col", (juce::int64) s.a1.getARGB()));
        const float cy = (float) y + (float) h * 0.5f;
        const juce::Rectangle<float> track ((float) x, cy - 2.5f, (float) w, 5.0f);
        g.setColour (s.light ? s.edge.withAlpha (0.2f) : s.edge.withAlpha (0.6f)); g.fillRoundedRectangle (track, 2.5f);
        g.setColour (col); g.fillRoundedRectangle (track.withWidth (juce::jmax (0.0f, pos - (float) x)), 2.5f);
        const float th = 14.0f;
        if (s.id == StyleId::Trap) g.fillRect (juce::Rectangle<float> (6.0f, th).withCentre ({ pos, cy }));
        else g.fillEllipse (juce::Rectangle<float> (th, th).withCentre ({ pos, cy }));
        if (sl.isMouseOverOrDragging()) { g.setColour (s.text.withAlpha (0.35f)); g.drawEllipse (juce::Rectangle<float> (th + 6, th + 6).withCentre ({ pos, cy }), 1.0f); }
    }
};

// a chip you grab with the mouse and drop on Ableton (renders the files when you start dragging)
struct DragChip : public juce::Component, public juce::SettableTooltipClient
{
    std::function<juce::StringArray()> makeFiles;
    std::function<void (juce::Graphics&, juce::Rectangle<float>, bool over, bool busy)> painter;
    bool busy = false;
    void paint (juce::Graphics& g) override { if (painter) painter (g, getLocalBounds().toFloat(), isMouseOver(), busy); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6 || ! makeFiles) return;
        dragging = true; busy = true; repaint();
        juce::MouseCursor::showWaitCursor();
        const auto files = makeFiles();
        juce::MouseCursor::hideWaitCursor();
        busy = false; repaint();
        if (files.isEmpty()) { dragging = false; return; }
        juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this, [this] { dragging = false; });
    }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
private:
    bool dragging = false;
};
} // namespace ui

//==============================================================================
class StyleEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit StyleEditor (StyleProcessor& p)
        : juce::AudioProcessorEditor (p), proc (p), skin (ui::makeSkin (p.styleId)), look (skin)
    {
        using namespace ui;
        setLookAndFeel (&look);
        addAndMakeVisible (view);
        view.setBounds (0, 0, W, H);

        background.fn = [this] (juce::Graphics& g) { paintStatic (g); };
        for (auto* l : { &background, &overlay }) { l->setBounds (0, 0, W, H); l->setInterceptsMouseClicks (false, false); }
        background.setBufferedToImage (true);
        view.addAndMakeVisible (background);

        const auto& d = proc.def;
        // ---- dose
        for (int i = 0; i < 3; ++i)
        {
            auto b = std::make_unique<PaintButton> (u8 (d.doseNames[i]));
            const auto name = u8 (d.doseNames[i]);
            b->painter = [this, name] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool) { paintPill (g, r.reduced (2), name, on, over, 13.0f); };
            b->onClick = [this, i] { setParam ("dose", (float) i); };
            b->setTooltip (u8 (d.doseNames[i]) + " : " + u8 (d.doseHelp[i]));
            b->setBounds (30 + i * 102, 344, 96, 46);
            view.addAndMakeVisible (*b);
            dose[(size_t) i] = std::move (b);
        }
        // ---- big knobs
        const juce::Colour kc[4] = { skin.a1, skin.a2, skin.id == StyleId::NeoSoul ? skin.a3 : skin.a3, skin.text };
        for (int i = 0; i < 4; ++i)
        {
            auto k = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
            k->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
            k->getProperties().set ("col", (juce::int64) kc[i].getARGB());
            k->setPopupDisplayEnabled (true, true, &view);
            k->setBounds (30 + i * 75, 428, 66, 66);
            k->setTooltip (i < 3 ? u8 (d.macroHelp[i]) : u8 ("VOLUME : le volume de sortie de tout le plugin."));
            view.addAndMakeVisible (*k);
            const auto id = i < 3 ? pid ("m", i) : juce::String ("volume");
            sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *k));
            if (auto* prm = proc.apvts.getParameter (id)) k->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
            knobs[(size_t) i] = std::move (k);
        }
        // ---- listen
        play.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool down)
        {
            auto rr = r.reduced (2).translated (0, down ? 1.0f : 0.0f);
            const auto label = on ? u8 ("■  STOP") : u8 ("▶  ÉCOUTER");
            paintPill (g, rr, label, true, over, 19.0f, on ? 0.6f + 0.4f * std::sin (phase * 3.0f) : 0.0f);
            juce::ignoreUnused (on);
        };
        play.setClickingTogglesState (true);
        play.setTooltip (u8 ("ÉCOUTER : joue le style sans lancer Ableton, pour essayer les sons. Quand Ableton joue, le plugin joue tout seul avec lui."));
        play.setBounds (30, 606, 300, 56);
        view.addAndMakeVisible (play);
        buttonAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "play", play));

        // ---- the six instruments
        for (int l = 0; l < kLayers; ++l) makeCard (l);

        // ---- variation, export
        variation.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            paintPill (g, r.reduced (2), u8 ("NOUVELLE VARIATION"), false, over, 13.0f);
            g.setColour (skin.muted); g.setFont (skin.label (10.0f, false));
            g.drawText (u8 ("n° ") + juce::String ((int) proc.param ("seed") + 1), r.reduced (2).removeFromBottom (14), juce::Justification::centred, false);
        };
        variation.onClick = [this] { setParam ("seed", (float) (((int) proc.param ("seed") + 1) % 1000)); variation.repaint(); };
        variation.setTooltip (u8 ("NOUVELLE VARIATION : change les rythmes et les mélodies, avec les mêmes sons. Clique jusqu'à ce que ça te plaise."));
        variation.setBounds (352, 606, 190, 56);
        view.addAndMakeVisible (variation);

        for (int i = 0; i < 2; ++i)
        {
            auto& b = i == 0 ? wavBtn : midiBtn;
            const juce::String name = i == 0 ? "WAV" : "MIDI";
            b.painter = [this, name, i] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool) { paintPill (g, r.reduced (2), name, exportMidi == (i == 1), over, 13.0f); };
            b.onClick = [this, i] { exportMidi = i == 1; wavBtn.repaint(); midiBtn.repaint(); for (auto& c : cards) c.chip->repaint(); allChip.repaint(); };
            b.setTooltip (i == 0 ? u8 ("WAV : tu glisses le son (stems audio).") : u8 ("MIDI : tu glisses les notes, pour les jouer avec tes propres sons dans Ableton."));
            b.setBounds (556 + i * 70, 606, 66, 56);
            view.addAndMakeVisible (b);
        }
        allChip.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool over, bool busy)
        {
            paintChip (g, r.reduced (2), busy ? u8 ("préparation…") : (u8 ("⠿  GLISSER TOUS LES STEMS (") + (exportMidi ? "MIDI" : "WAV") + u8 (", 8 mesures)")), over);
        };
        allChip.makeFiles = [this]
        {
            juce::StringArray f;
            for (int l = 0; l < kLayers; ++l)
                if (proc.param (pid ("on", l)) > 0.5f) f.add ((exportMidi ? proc.renderMidi (l) : proc.renderWav (l)).getFullPathName());
            return f;
        };
        allChip.setTooltip (u8 ("Attrape et glisse dans Ableton : un fichier par instrument allumé, 8 mesures au tempo du projet. Pour avoir une piste par fichier, maintiens Cmd en lâchant."));
        allChip.setBounds (700, 606, 370, 56);
        view.addAndMakeVisible (allChip);

        overlay.fn = [this] (juce::Graphics& g) { paintDynamic (g); };
        view.addAndMakeVisible (overlay);

        setResizable (true, true);
        setResizeLimits (660, 432, 1650, 1080);
        if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
        setSize (990, 648);
        startTimerHz (30);
    }

    ~StyleEditor() override
    {
        stopTimer();
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override { g.fillAll (skin.bg); }
    void resized() override { view.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) ui::W)); }

private:
    struct Layer : public juce::Component
    {
        std::function<void (juce::Graphics&)> fn;
        void paint (juce::Graphics& g) override { if (fn) fn (g); }
    };
    struct Card
    {
        juce::Rectangle<int> r;
        std::unique_ptr<ui::PaintButton> power, prev, next;
        std::unique_ptr<juce::Slider> vol, den;
        std::unique_ptr<ui::DragChip> chip;
    };

    StyleProcessor& proc;
    ui::Skin skin;
    ui::Look look;
    juce::Component view;
    Layer background, overlay;
    std::array<std::unique_ptr<ui::PaintButton>, 3> dose;
    std::array<std::unique_ptr<juce::Slider>, 4> knobs;
    ui::PaintButton play { "play" }, variation { "variation" }, wavBtn { "wav" }, midiBtn { "midi" };
    ui::DragChip allChip;
    std::array<Card, kLayers> cards;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAtt;
    bool exportMidi = false;
    float phase = 0.0f, flash = 0.0f;
    int lastDose = -1;
    juce::String help, chordText;
    juce::Random rng;

    static juce::Rectangle<int> cardBounds (int l) { return { 352 + (l % 2) * 366, 104 + (l / 2) * 164, 352, 150 }; }

    void setParam (const juce::String& id, float value)
    {
        if (auto* prm = proc.apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (value));
            prm->endChangeGesture();
        }
    }

    juce::String helpDefault() const
    {
        return u8 ("Mets le plugin sur une piste MIDI. Il suit tes accords (menu « MIDI From » d'Ableton, ou Tchiskibidi Supernova) et joue avec le tempo. Passe la souris sur un bouton pour savoir ce qu'il fait.");
    }

    // ---------- painting helpers (skin aware)
    void paintPill (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, bool on, bool over, float fontSize, float glow = 0.0f)
    {
        const float rad = juce::jmin (skin.radius, r.getHeight() * 0.5f);
        if (on)
        {
            if (skin.id == StyleId::Botanica)
            {
                g.setColour (skin.a2); g.fillRoundedRectangle (r.translated (3, 0), rad);
                g.setColour (skin.a3); g.fillRoundedRectangle (r.translated (-3, 0), rad);
            }
            if (glow > 0.0f) { g.setColour (skin.a1.withAlpha (0.25f * glow)); g.fillRoundedRectangle (r.expanded (5), rad + 5); }
            if (skin.id == StyleId::WestCoast) g.setGradientFill (juce::ColourGradient (skin.a1.brighter (0.4f), 0, r.getY(), skin.a1.darker (0.3f), 0, r.getBottom(), false));
            else if (skin.id == StyleId::Rnb) g.setGradientFill (juce::ColourGradient (skin.a3, r.getX(), 0, skin.a1, r.getRight(), 0, false));
            else g.setColour (skin.a1);
            g.fillRoundedRectangle (r, rad);
            if (skin.id == StyleId::NeoSoul) { g.setColour (skin.edge); g.drawRoundedRectangle (r, rad, 2.0f); }
            g.setColour (skin.ink);
        }
        else
        {
            g.setColour (skin.panel); g.fillRoundedRectangle (r, rad);
            g.setColour (over ? skin.a1 : skin.edge.withAlpha (skin.light ? 1.0f : 0.8f)); g.drawRoundedRectangle (r, rad, skin.light ? 2.0f : 1.2f);
            g.setColour (skin.text);
        }
        g.setFont (skin.label (fontSize));
        g.drawFittedText (text, r.toNearestInt().reduced (6, 2), juce::Justification::centred, 2, 0.8f);
    }
    void paintChip (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, bool over)
    {
        const float rad = juce::jmin (skin.radius, r.getHeight() * 0.5f);
        juce::Path p; p.addRoundedRectangle (r, rad);
        juce::Path dsh; const float dashes[] = { 5.0f, 4.0f };
        juce::PathStrokeType (1.5f).createDashedStroke (dsh, p, dashes, 2);
        g.setColour (skin.a1.withAlpha (over ? 0.18f : 0.07f)); g.fillPath (p);
        g.setColour (over ? skin.a1 : skin.a1.withAlpha (0.7f)); g.fillPath (dsh);
        g.setColour (skin.text); g.setFont (skin.label (12.0f));
        g.drawFittedText (text, r.toNearestInt().reduced (6, 2), juce::Justification::centred, 2, 0.8f);
    }

    void makeCard (int l)
    {
        using namespace ui;
        auto& c = cards[(size_t) l];
        c.r = cardBounds (l);
        const auto name = u8 (proc.def.layerNames[l]);

        c.power = std::make_unique<PaintButton> (name);
        c.power->painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool)
        {
            const auto dot = juce::Rectangle<float> (22, 22).withCentre ({ r.getX() + 13, r.getCentreY() });
            g.setColour (on ? skin.a1 : skin.edge.withAlpha (0.6f));
            if (skin.id == StyleId::Trap) g.fillRect (dot.reduced (4)); else g.fillEllipse (dot.reduced (4));
            if (on && ! skin.light) { g.setColour (skin.a1.withAlpha (0.3f)); g.fillEllipse (dot.expanded (2)); }
            g.setColour (over ? skin.a1 : skin.edge.withAlpha (0.7f)); g.drawEllipse (dot, 1.2f);
            juce::ignoreUnused (r);
        };
        c.power->setClickingTogglesState (true);
        c.power->setTooltip (name + u8 (" : clique sur le rond pour allumer ou éteindre cet instrument."));
        c.power->setBounds (c.r.getX() + 10, c.r.getY() + 8, 28, 30);
        view.addAndMakeVisible (*c.power);
        buttonAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid ("on", l), *c.power));

        for (int dir = 0; dir < 2; ++dir)
        {
            auto b = std::make_unique<PaintButton> (dir == 0 ? "prev" : "next");
            b->painter = [this, dir] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
            {
                const auto rr = r.reduced (3);
                g.setColour (over ? skin.a1 : skin.edge.withAlpha (0.8f)); g.drawRoundedRectangle (rr, juce::jmin (skin.radius, 8.0f), 1.2f);
                juce::Path t; const auto cc = rr.getCentre();
                if (dir == 0) t.addTriangle (cc.x + 4, cc.y - 6, cc.x + 4, cc.y + 6, cc.x - 5, cc.y);
                else t.addTriangle (cc.x - 4, cc.y - 6, cc.x - 4, cc.y + 6, cc.x + 5, cc.y);
                g.setColour (over ? skin.a1 : skin.text); g.fillPath (t);
            };
            b->onClick = [this, l, dir]
            {
                const int cur = (int) proc.param (pid ("snd", l));
                setParam (pid ("snd", l), (float) ((cur + (dir == 0 ? kSounds - 1 : 1)) % kSounds));
            };
            b->setTooltip (u8 ("Change le son de : ") + name + u8 (" (4 sons au choix)."));
            b->setBounds (dir == 0 ? c.r.getX() + 10 : c.r.getRight() - 46, c.r.getY() + 46, 36, 36);
            view.addAndMakeVisible (*b);
            (dir == 0 ? c.prev : c.next) = std::move (b);
        }

        for (int k = 0; k < 2; ++k)
        {
            auto s = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
            s->getProperties().set ("col", (juce::int64) (k == 0 ? skin.a1 : skin.a2).getARGB());
            s->setPopupDisplayEnabled (true, true, &view);
            s->setBounds (c.r.getX() + 14 + k * 128, c.r.getY() + 112, 118, 26);
            s->setTooltip (k == 0 ? u8 ("VOLUME de : ") + name : u8 ("DENSITÉ de : ") + name + u8 (" (plus ou moins de notes)."));
            view.addAndMakeVisible (*s);
            const auto id = pid (k == 0 ? "vol" : "den", l);
            sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *s));
            if (auto* prm = proc.apvts.getParameter (id)) s->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
            (k == 0 ? c.vol : c.den) = std::move (s);
        }

        c.chip = std::make_unique<DragChip>();
        c.chip->painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool over, bool busy) { paintChip (g, r, busy ? u8 ("…") : (u8 ("⠿ ") + (exportMidi ? "MIDI" : "WAV")), over); };
        c.chip->makeFiles = [this, l] { return juce::StringArray { (exportMidi ? proc.renderMidi (l) : proc.renderWav (l)).getFullPathName() }; };
        c.chip->setTooltip (u8 ("Attrape et glisse dans Ableton : ") + name + u8 (" seul, 8 mesures (stem)."));
        c.chip->setBounds (c.r.getRight() - 86, c.r.getY() + 110, 74, 30);
        view.addAndMakeVisible (*c.chip);
    }

    // ---------- static layer
    void paintStatic (juce::Graphics& g)
    {
        using namespace ui;
        paintBackground (g, skin);
        paintTitle (g, skin, u8 (proc.def.title), u8 (proc.def.subtitle), { 30, 14, 640, 80 });
        g.setColour (skin.muted); g.setFont (skin.label (12.0f));
        g.drawText (u8 ("TCHISKIBIDI  ·  STYLE"), juce::Rectangle<float> (700, 22, 370, 20), juce::Justification::centredRight, false);

        paintHero (g, skin, { 30, 106, 300, 200 });

        auto section = [&] (float y, const juce::String& t)
        {
            g.setColour (skin.text);
            g.setFont (skin.id == StyleId::Rnb || skin.id == StyleId::NeoSoul || skin.id == StyleId::Botanica ? skin.title (20.0f).withStyle (juce::Font::italic) : skin.label (14.0f));
            g.drawText (t, juce::Rectangle<float> (30, y, 300, 24), juce::Justification::centredLeft, false);
        };
        section (316, u8 ("Combien de style ?"));
        section (400, u8 ("Les gros boutons"));

        for (int i = 0; i < 4; ++i)
        {
            g.setColour (i < 3 ? (i == 0 ? skin.a1 : i == 1 ? skin.a2 : (skin.light ? skin.a3 : skin.a3)) : skin.text);
            g.setFont (skin.label (12.0f));
            g.drawText (i < 3 ? u8 (proc.def.macroNames[i]) : juce::String ("VOLUME"), juce::Rectangle<float> (22.0f + (float) i * 75.0f, 496, 82, 18), juce::Justification::centred, false);
        }
        g.setColour (skin.muted); g.setFont (skin.body (11.5f));
        g.drawFittedText (u8 ("Passe la souris sur un bouton : son explication s'affiche en bas."), juce::Rectangle<int> (30, 522, 300, 32), juce::Justification::topLeft, 2, 1.0f);

        // instrument cards
        for (int l = 0; l < kLayers; ++l)
        {
            const auto r = cardBounds (l).toFloat();
            if (skin.id == StyleId::Botanica) { g.setColour (skin.panel); g.fillRoundedRectangle (r, skin.radius); g.setColour (skin.edge); g.drawRoundedRectangle (r, skin.radius, 1.2f); g.setColour (l == 5 ? skin.a2 : skin.a1); g.fillRect (r.getX(), r.getY() + 12, 3.0f, r.getHeight() - 24); }
            else if (skin.id == StyleId::WestCoast) { g.setColour (juce::Colour (0xfffbf6ea)); g.fillRoundedRectangle (r, 10); g.setColour (juce::Colour (0xff1c2a5c)); g.drawRoundedRectangle (r.reduced (1.5f), 9, 3.0f); }
            else if (skin.id == StyleId::Trap) { g.setColour (skin.panel); g.fillRect (r); g.setColour (skin.edge); g.drawRect (r, 1.0f); g.setColour (l == 1 ? skin.a2 : skin.a1); g.fillRect (r.getX(), r.getY(), 3.0f, r.getHeight()); }
            else { g.setColour (skin.panel); g.fillRoundedRectangle (r, skin.radius); g.setColour (skin.edge.withAlpha (skin.light ? 1.0f : 0.7f)); g.drawRoundedRectangle (r, skin.radius, skin.light ? 2.0f : 1.0f); }
            g.setColour (skin.id == StyleId::WestCoast ? juce::Colour (0xff1c2a5c) : skin.text);
            g.setFont (skin.label (16.0f));
            g.drawText (u8 (proc.def.layerNames[l]).toUpperCase(), juce::Rectangle<float> (r.getX() + 44, r.getY() + 10, 220, 26), juce::Justification::centredLeft, false);
            g.setColour (skin.id == StyleId::WestCoast ? juce::Colour (0xff55608a) : skin.muted); g.setFont (skin.label (10.0f, false));
            g.drawText ("VOLUME", juce::Rectangle<float> (r.getX() + 16, r.getY() + 98, 110, 14), juce::Justification::centredLeft, false);
            g.drawText (u8 ("DENSITÉ"), juce::Rectangle<float> (r.getX() + 144, r.getY() + 98, 110, 14), juce::Justification::centredLeft, false);
        }
        if (skin.id == StyleId::Botanica)   // scanlines
        {
            g.setColour (juce::Colours::black.withAlpha (0.12f));
            for (int y = 0; y < H; y += 3) g.fillRect (0, y, W, 1);
        }
    }

    // ---------- dynamic layer (chord, sound names, LEDs, help, glitch flash)
    void paintDynamic (juce::Graphics& g)
    {
        using namespace ui;
        const bool playing = proc.uiPlaying.load();
        // chord readout
        g.setFont (skin.label (17.0f));
        g.setColour (skin.id == StyleId::Trap ? skin.a1 : skin.a1);
        const juce::Rectangle<float> line (560, 50, 510, 26);
        g.drawText (chordText, line, juce::Justification::centredRight, false);
        const float tw = juce::GlyphArrangement::getStringWidth (skin.label (17.0f), chordText);
        g.setColour ((skin.light ? skin.a1 : skin.a1).withAlpha (playing ? 0.55f + 0.45f * std::sin (phase * 4.0f) : 0.25f));
        g.fillEllipse (line.getRight() - tw - 18.0f, line.getCentreY() - 5.0f, 10.0f, 10.0f);
        if (proc.uiHostPlaying.load())
        {
            g.setColour (skin.muted); g.setFont (skin.label (11.0f));
            g.drawText (u8 ("▶ joue avec Ableton"), juce::Rectangle<float> (30, 664, 300, 14), juce::Justification::centred, false);
        }
        // sound names + activity LEDs on the cards
        for (int l = 0; l < kLayers; ++l)
        {
            const auto r = cardBounds (l).toFloat();
            const int snd = juce::jlimit (0, kSounds - 1, (int) proc.param (pid ("snd", l)));
            const bool on = proc.param (pid ("on", l)) > 0.5f;
            const auto ink = skin.id == StyleId::WestCoast ? juce::Colour (0xff1c2a5c) : skin.text;
            g.setColour (on ? ink : ink.withAlpha (0.4f));
            g.setFont (skin.id == StyleId::Rnb || skin.id == StyleId::Botanica ? skin.title (20.0f).withStyle (juce::Font::italic) : skin.label (16.0f));
            g.drawText (u8 (StyleProcessor::soundName (proc.def, l, snd)), juce::Rectangle<float> (r.getX() + 50, r.getY() + 46, r.getWidth() - 100, 22), juce::Justification::centred, false);
            g.setColour (skin.id == StyleId::WestCoast ? juce::Colour (0xff55608a) : skin.muted); g.setFont (skin.body (11.5f));
            g.drawText (on ? u8 (StyleProcessor::soundDesc (proc.def, l, snd)) : u8 ("éteint · clique sur le rond pour l'allumer"),
                        juce::Rectangle<float> (r.getX() + 50, r.getY() + 68, r.getWidth() - 100, 16), juce::Justification::centred, false);
            g.setFont (skin.label (10.0f, false));
            g.drawText (juce::String (snd + 1) + "/" + juce::String (kSounds), juce::Rectangle<float> (r.getRight() - 80, r.getY() + 14, 30, 16), juce::Justification::centredRight, false);
            const float lv = juce::jlimit (0.0f, 1.0f, proc.engine.layerLevel[(size_t) l].load() * 3.0f);
            const auto led = juce::Rectangle<float> (r.getRight() - 40, r.getY() + 14, 24, 16);
            for (int k = 0; k < 4; ++k)
            {
                const bool lit = on && lv > (float) k * 0.22f + 0.02f;
                g.setColour (lit ? (l == 5 && skin.id == StyleId::Botanica ? skin.a2 : skin.a1) : skin.edge.withAlpha (0.35f));
                g.fillRect (led.getX() + (float) k * 6.0f, led.getBottom() - 4.0f - (float) k * 3.0f, 4.0f, 4.0f + (float) k * 3.0f);
            }
        }
        // help bar
        const juce::Rectangle<float> hb (30, 682, 1040, 30);
        g.setColour (skin.light ? skin.panel : skin.panel.withAlpha (0.9f)); g.fillRoundedRectangle (hb, juce::jmin (skin.radius, 10.0f));
        g.setColour (skin.edge.withAlpha (0.6f)); g.drawRoundedRectangle (hb, juce::jmin (skin.radius, 10.0f), 1.0f);
        g.setColour (skin.text); g.setFont (skin.body (12.5f));
        g.drawFittedText (help, hb.toNearestInt().reduced (12, 2), juce::Justification::centredLeft, 2, 0.85f);
        // Botanica glitch flash
        if (skin.id == StyleId::Botanica && flash > 0.01f)
        {
            for (int i = 0; i < 4; ++i)
            {
                g.setColour ((i & 1 ? skin.a2 : skin.a3).withAlpha (0.25f * flash));
                g.fillRect (0.0f, rng.nextFloat() * (float) H, (float) W, 2.0f + rng.nextFloat() * 6.0f);
            }
            g.setColour (skin.a1.withAlpha (0.8f * flash));
            for (int i = 0; i < 6; ++i) { const float sz = 4.0f + rng.nextFloat() * 8.0f; g.fillRect (rng.nextFloat() * (float) W, rng.nextFloat() * (float) H, sz, sz); }
        }
    }

    void timerCallback() override
    {
        phase += juce::MathConstants<float>::twoPi * 0.5f / 30.0f;
        if (phase > 1000.0f) phase = 0.0f;
        const int dv = (int) proc.param ("dose");
        if (dv != lastDose) { lastDose = dv; for (int i = 0; i < 3; ++i) dose[(size_t) i]->setToggleState (i == dv, juce::dontSendNotification); }
        if (proc.engine.flash.exchange (0.0f) > 0.5f) flash = 1.0f; else flash *= 0.82f;

        const int src = proc.uiSource.load();
        chordText = u8 ("écoute : ") + StyleProcessor::chordName (proc.uiMask.load(), proc.uiRoot.load())
                  + (src == 1 ? u8 ("  ·  via MIDI") : src == 2 ? u8 ("  ·  via Supernova") : u8 ("  ·  joue des accords !"));

        // help text of the control under the mouse
        juce::String h;
        if (auto* c = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse())
            for (auto* p = c; p != nullptr && p != this; p = p->getParentComponent())
                if (auto* tc = dynamic_cast<juce::TooltipClient*> (p)) { h = tc->getTooltip(); if (h.isNotEmpty()) break; }
        help = h.isNotEmpty() ? h : helpDefault();
        overlay.repaint();
        if (play.getToggleState()) play.repaint();
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StyleEditor)
};

inline juce::AudioProcessorEditor* StyleProcessor::createEditor() { return new StyleEditor (*this); }
} // namespace tstyle
