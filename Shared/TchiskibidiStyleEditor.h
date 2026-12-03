#pragma once

// Tchiskibidi STYLE plugins: the window (v2). Same layout for every style (so it is easy to learn),
// a different skin per style (colours, fonts, materials, illustration).
// Laid out at 1100 x 780 inside "view", scaled to the window.
//
//  header : title · chord heard · ÉCOUTER · FAVORIS
//  left   : animated illustration · how much style · big knobs
//  right  : the six instruments (sound, step bar, volume, density, stem)
//  live   : FILL DROP BREAK MONTÉE STUTTER (mouse, keys A Z E R T, MIDI C0..E0) + DJ filter
//  bottom : variations ◀ ▶ · SURPRENDS-MOI · GARDER ♥ · all the stems · help bar

#include <juce_gui_basics/juce_gui_basics.h>
#include "TchiskibidiStyleProcessor.h"
#include "TchiskibidiStyleArt.h"

namespace tstyle
{
namespace ui
{
constexpr int W = 1100, H = 780;

inline juce::String pickFont (std::initializer_list<const char*> names)
{
    static const juce::StringArray installed = juce::Font::findAllTypefaceNames();
    for (auto* n : names) if (installed.contains (n, true)) return n;
    return juce::Font::getDefaultSansSerifFontName();
}
inline juce::Colour rgba (int r, int g, int b, float a = 1.0f) { return juce::Colour ((juce::uint8) r, (juce::uint8) g, (juce::uint8) b, a); }
inline juce::String upper (juce::String t)   // also the accented letters (é -> É)
{
    t = t.toUpperCase();
    const char* pairs[][2] = { { "é", "É" }, { "è", "È" }, { "ê", "Ê" }, { "à", "À" }, { "â", "Â" }, { "ô", "Ô" }, { "î", "Î" }, { "û", "Û" }, { "ù", "Ù" }, { "ç", "Ç" }, { "ë", "Ë" }, { "ï", "Ï" } };
    for (auto& p : pairs) t = t.replace (juce::String::fromUTF8 (p[0]), juce::String::fromUTF8 (p[1]));
    return t;
}
inline juce::Colour hex (juce::uint32 c) { return juce::Colour (0xff000000 | c); }

struct Skin
{
    StyleId id = StyleId::Botanica;
    juce::Colour text, muted, a1, a2, a3, ink, edge, panel, track;
    juce::Colour cardText, cardMuted, cardTop, cardBot, cardEdge, cardShadow;
    float cardEdgeW = 1.0f, cardR = 16.0f; juce::Point<float> cardShadowOff;   // (0,0) = soft shadow
    float pillR = 14.0f, padR = 14.0f;
    juce::Colour padBg, padCols[5];
    juce::Colour surpA, surpB, surpInk, surpShadow; juce::Point<float> surpShadowOff;
    juce::Colour perfBg, perfEdge, helpBg, helpEdge, helpText, chordBg, chordEdge, chordText, chordDot, heroEdge, heroGlow;
    float perfEdgeW = 1.0f, perfR = 18.0f, chordR = 20.0f, heroR = 18.0f, heroEdgeW = 1.0f;
    juce::Colour knobCols[5], knobDisc;
    bool brassKnobs = false, sharp = false, light = false;
    juce::String titleFont, labelFont, soundFont, sectionFont, subtitle, doseTitle;
    int titleStyle = juce::Font::bold, soundStyle = juce::Font::plain, sectionStyle = juce::Font::plain;
    float titleSize = 66.0f, soundSize = 19.0f, sectionSize = 20.0f;

    juce::Font title (float h) const   { return juce::Font (juce::FontOptions (titleFont, h, titleStyle)); }
    juce::Font label (float h, bool bold = true) const { return juce::Font (juce::FontOptions (labelFont, h, bold ? juce::Font::bold : juce::Font::plain)); }
    juce::Font sound (float h) const   { return juce::Font (juce::FontOptions (soundFont, h, soundStyle)); }
    juce::Font section (float h) const { return juce::Font (juce::FontOptions (sectionFont, h, sectionStyle)); }
    juce::Font body (float h, bool bold = false) const { return juce::Font (juce::FontOptions().withHeight (h).withStyle (bold ? "Bold" : "Regular")); }
};

inline void setPads (Skin& s, std::initializer_list<juce::uint32> c) { int i = 0; for (auto v : c) s.padCols[i++] = hex (v); }
inline void setKnobs (Skin& s, std::initializer_list<juce::uint32> c) { int i = 0; for (auto v : c) s.knobCols[i++] = hex (v); }

inline Skin makeSkin (StyleId id)
{
    Skin s; s.id = id;
    const auto mono = pickFont ({ "Space Mono", "Menlo", "Consolas", "Courier New" });
    switch (id)
    {
        case StyleId::Botanica:
            s.text = hex (0xe6f2d8); s.muted = hex (0x8fb07c); s.a1 = hex (0xb6ff4a); s.a2 = hex (0x3df5ff); s.a3 = hex (0xff3dbb); s.ink = hex (0x06110a);
            s.edge = rgba (182, 255, 74, 0.22f); s.panel = rgba (12, 28, 17, 0.75f); s.track = rgba (182, 255, 74, 0.14f);
            s.cardText = s.text; s.cardMuted = s.muted; s.cardTop = rgba (24, 52, 32, 0.72f); s.cardBot = rgba (8, 20, 12, 0.72f); s.cardEdge = rgba (182, 255, 74, 0.18f); s.cardR = 18;
            s.pillR = 14; s.padR = 14; s.padBg = rgba (12, 28, 17, 0.8f); setPads (s, { 0xb6ff4a, 0x3df5ff, 0x9fe6c8, 0xffd24d, 0xff3dbb });
            s.surpA = s.a1; s.surpB = s.a2; s.surpInk = s.ink;
            s.perfBg = rgba (10, 26, 15, 0.8f); s.perfEdge = rgba (182, 255, 74, 0.22f); s.perfR = 18;
            s.helpBg = rgba (12, 28, 17, 0.8f); s.helpEdge = rgba (182, 255, 74, 0.15f); s.helpText = s.text;
            s.chordBg = rgba (12, 28, 17, 0.8f); s.chordEdge = rgba (182, 255, 74, 0.22f); s.chordText = s.a1; s.chordDot = s.a1; s.chordR = 20;
            s.heroEdge = rgba (182, 255, 74, 0.3f); s.heroGlow = s.a1; s.heroR = 20;
            setKnobs (s, { 0xb6ff4a, 0x3df5ff, 0xff3dbb, 0xe6f2d8, 0xe6f2d8 }); s.knobDisc = hex (0x08160d);
            s.titleFont = pickFont ({ "Cormorant Garamond", "Hoefler Text", "Georgia" }); s.titleStyle = juce::Font::bold | juce::Font::italic; s.titleSize = 68;
            s.labelFont = mono; s.soundFont = s.titleFont; s.soundStyle = juce::Font::bold | juce::Font::italic; s.soundSize = 20;
            s.sectionFont = s.titleFont; s.sectionStyle = juce::Font::italic; s.sectionSize = 21;
            s.subtitle = u8 ("CYBER · NATURE"); s.doseTitle = u8 ("Combien de nature ?"); break;
        case StyleId::WestCoast:
            s.text = hex (0xfff4e8); s.muted = hex (0xf0c8b0); s.a1 = hex (0x2ad4c8); s.a2 = hex (0xffb35c); s.a3 = hex (0xff5c8a); s.ink = hex (0x1a0b2e);
            s.edge = rgba (255, 214, 160, 0.32f); s.panel = rgba (26, 8, 40, 0.68f); s.track = rgba (255, 230, 200, 0.18f);
            s.cardText = s.text; s.cardMuted = s.muted; s.cardTop = rgba (44, 13, 60, 0.8f); s.cardBot = rgba (26, 8, 40, 0.7f); s.cardEdge = rgba (255, 214, 160, 0.25f); s.cardR = 16;
            s.pillR = 16; s.padR = 14; s.padBg = rgba (26, 8, 40, 0.72f); setPads (s, { 0x2ad4c8, 0xff5c8a, 0xffd08a, 0xffb35c, 0xc58bff });
            s.surpA = s.a1; s.surpB = s.a2; s.surpInk = s.ink;
            s.perfBg = rgba (26, 8, 40, 0.68f); s.perfEdge = rgba (255, 214, 160, 0.3f); s.perfR = 18;
            s.helpBg = rgba (26, 8, 40, 0.7f); s.helpEdge = rgba (255, 214, 160, 0.22f); s.helpText = s.text;
            s.chordBg = rgba (26, 8, 40, 0.72f); s.chordEdge = rgba (255, 214, 160, 0.32f); s.chordText = hex (0xffd08a); s.chordDot = s.a1; s.chordR = 20;
            s.heroEdge = rgba (255, 214, 160, 0.4f); s.heroGlow = hex (0xff8c5a); s.heroR = 18;
            setKnobs (s, { 0x2ad4c8, 0xffb35c, 0xff5c8a, 0xfff4e8, 0xfff4e8 }); s.knobDisc = hex (0x1a0726);
            s.titleFont = pickFont ({ "Yellowtail", "Snell Roundhand", "Brush Script MT", "Segoe Script", "Georgia" }); s.titleStyle = juce::Font::bold; s.titleSize = 70;
            s.labelFont = pickFont ({ "Montserrat", "Avenir Next", "Futura", "Segoe UI", "Arial" });
            s.soundFont = s.labelFont; s.soundStyle = juce::Font::bold; s.soundSize = 17;
            s.sectionFont = s.titleFont; s.sectionStyle = juce::Font::bold; s.sectionSize = 25;
            s.subtitle = u8 ("G-FUNK · SUNSET"); s.doseTitle = u8 ("Combien de G-funk ?"); break;
        case StyleId::Rnb:
            s.text = hex (0xfbe9f1); s.muted = hex (0xd8a5bd); s.a1 = hex (0xf2b8a0); s.a2 = hex (0xff9fd2); s.a3 = hex (0xffd9ec); s.ink = hex (0x3b0c25);
            s.edge = rgba (242, 184, 160, 0.36f); s.panel = rgba (40, 10, 30, 0.68f); s.track = rgba (255, 217, 236, 0.16f);
            s.cardText = s.text; s.cardMuted = s.muted; s.cardTop = rgba (70, 20, 52, 0.66f); s.cardBot = rgba (30, 8, 22, 0.66f); s.cardEdge = rgba (242, 184, 160, 0.3f); s.cardR = 24;
            s.pillR = 22; s.padR = 22; s.padBg = rgba (40, 10, 30, 0.72f); setPads (s, { 0xf2b8a0, 0xff9fd2, 0xffd9ec, 0xffcf9a, 0xd98cff });
            s.surpA = s.a3; s.surpB = s.a1; s.surpInk = s.ink;
            s.perfBg = rgba (40, 10, 30, 0.62f); s.perfEdge = rgba (242, 184, 160, 0.32f); s.perfR = 24;
            s.helpBg = rgba (40, 10, 30, 0.7f); s.helpEdge = rgba (242, 184, 160, 0.22f); s.helpText = s.text;
            s.chordBg = rgba (40, 10, 30, 0.78f); s.chordEdge = rgba (242, 184, 160, 0.36f); s.chordText = s.a3; s.chordDot = s.a2; s.chordR = 20;
            s.heroEdge = rgba (242, 184, 160, 0.46f); s.heroGlow = s.a2; s.heroR = 24;
            setKnobs (s, { 0xf2b8a0, 0xff9fd2, 0xffd9ec, 0xfbe9f1, 0xfbe9f1 }); s.knobDisc = hex (0x2a0a20);
            s.titleFont = pickFont ({ "Bodoni Moda", "Bodoni 72", "Didot", "Bodoni MT", "Georgia" }); s.titleStyle = juce::Font::bold | juce::Font::italic; s.titleSize = 78;
            s.labelFont = pickFont ({ "Manrope", "Avenir Next", "Segoe UI", "Helvetica Neue", "Arial" });
            s.soundFont = s.titleFont; s.soundStyle = juce::Font::italic; s.soundSize = 21;
            s.sectionFont = s.titleFont; s.sectionStyle = juce::Font::italic; s.sectionSize = 21;
            s.subtitle = u8 ("AFTER MIDNIGHT"); s.doseTitle = u8 ("Combien de R&B ?"); break;
        case StyleId::NeoSoul:
            s.text = hex (0xf3e7cc); s.muted = hex (0xd4b98c); s.a1 = hex (0xe3a23b); s.a2 = hex (0xc4561f); s.a3 = hex (0xe0694a); s.ink = hex (0x2a1810);
            s.edge = hex (0xb8873a); s.panel = hex (0x1e120a); s.track = rgba (58, 36, 22, 0.2f);
            s.cardText = hex (0x3a2416); s.cardMuted = hex (0x7a5a3e); s.cardTop = hex (0xf6ecd4); s.cardBot = hex (0xe9dab8); s.cardEdge = hex (0xb8873a); s.cardEdgeW = 2; s.cardR = 10;
            s.cardShadow = hex (0x2a1810); s.cardShadowOff = { 0, 6 };
            s.pillR = 10; s.padR = 10; s.padBg = hex (0x1e120a); setPads (s, { 0xe3a23b, 0xe0694a, 0xd4b98c, 0xffb347, 0xc4561f });
            s.surpA = hex (0xf0d592); s.surpB = hex (0xb8873a); s.surpInk = s.ink; s.surpShadow = hex (0x5a3a1c); s.surpShadowOff = { 0, 4 };
            s.perfBg = hex (0x1e120a); s.perfEdge = hex (0xb8873a); s.perfEdgeW = 2; s.perfR = 12;
            s.helpBg = hex (0x140a05); s.helpEdge = hex (0x5a3a1c); s.helpText = hex (0xffb347);
            s.chordBg = hex (0x140a05); s.chordEdge = hex (0xb8873a); s.chordText = hex (0xffb347); s.chordDot = hex (0xffb347); s.chordR = 8;
            s.heroEdge = hex (0xb8873a); s.heroEdgeW = 2; s.heroGlow = juce::Colours::black; s.heroR = 12;
            setKnobs (s, { 0xe3a23b, 0xe3a23b, 0xe3a23b, 0xe3a23b, 0xe3a23b }); s.knobDisc = hex (0x1e120a); s.brassKnobs = true;
            s.titleFont = pickFont ({ "DM Serif Display", "Baskerville", "Didot", "Georgia" }); s.titleStyle = juce::Font::plain; s.titleSize = 64;
            s.labelFont = mono; s.soundFont = s.titleFont; s.soundStyle = juce::Font::plain; s.soundSize = 20;
            s.sectionFont = s.titleFont; s.sectionStyle = juce::Font::italic; s.sectionSize = 21;
            s.subtitle = u8 ("MODÈLE NS-74 · STÉRÉO"); s.doseTitle = u8 ("Combien de soul ?"); break;
        case StyleId::Trap:
            s.text = hex (0xe8f6f8); s.muted = hex (0x86a3a8); s.a1 = hex (0x9ff3ff); s.a2 = hex (0xff2a3d); s.a3 = hex (0xff2a3d); s.ink = hex (0x050506);
            s.edge = hex (0x2a3338); s.panel = hex (0x0a0d0f); s.track = rgba (159, 243, 255, 0.14f);
            s.cardText = s.text; s.cardMuted = s.muted; s.cardTop = hex (0x0a0d0f); s.cardBot = hex (0x0a0d0f); s.cardEdge = hex (0x2a3338); s.cardR = 2;
            s.pillR = 2; s.padR = 2; s.padBg = hex (0x0a0d0f); setPads (s, { 0x9ff3ff, 0xff2a3d, 0x86a3a8, 0xe9fbff, 0x9ff3ff });
            s.surpA = juce::Colours::white; s.surpB = s.a1; s.surpInk = s.ink;
            s.perfBg = hex (0x07090b); s.perfEdge = hex (0x2a3338); s.perfR = 2;
            s.helpBg = hex (0x0a0d0f); s.helpEdge = hex (0x2a3338); s.helpText = s.text;
            s.chordBg = hex (0x0a0d0f); s.chordEdge = hex (0x2a3338); s.chordText = s.a1; s.chordDot = s.a2; s.chordR = 2;
            s.heroEdge = hex (0x2a3338); s.heroGlow = s.a1; s.heroR = 2;
            setKnobs (s, { 0x9ff3ff, 0x9ff3ff, 0xff2a3d, 0xe8f6f8, 0xe8f6f8 }); s.knobDisc = hex (0x12171a); s.sharp = true;
            s.titleFont = pickFont ({ "Anton", "Impact", "Haettenschweiler", "Arial Black", "Arial" }); s.titleStyle = juce::Font::plain; s.titleSize = 84;
            s.labelFont = pickFont ({ "Share Tech Mono", "Menlo", "Consolas", "Courier New" });
            s.soundFont = s.titleFont; s.soundStyle = juce::Font::plain; s.soundSize = 20;
            s.sectionFont = s.labelFont; s.sectionStyle = juce::Font::bold; s.sectionSize = 15;
            s.subtitle = u8 ("808 // ATLANTA"); s.doseTitle = u8 ("COMBIEN DE TRAP ?"); break;
        case StyleId::Funk:
            s.text = hex (0xfff1d6); s.muted = hex (0xf0c99a); s.a1 = hex (0xff8c1a); s.a2 = hex (0xffd23f); s.a3 = hex (0xe8452c); s.ink = hex (0x2b1408);
            s.edge = hex (0xffd23f); s.panel = hex (0x3a1c0c); s.track = rgba (255, 241, 214, 0.16f);
            s.cardText = s.text; s.cardMuted = s.muted; s.cardTop = hex (0x3a1c0c); s.cardBot = hex (0x3a1c0c); s.cardEdge = hex (0xffd23f); s.cardEdgeW = 3; s.cardR = 26;
            s.cardShadow = hex (0xe8452c); s.cardShadowOff = { 5, 5 };
            s.pillR = 22; s.padR = 22; s.padBg = hex (0x3a1c0c); setPads (s, { 0xff8c1a, 0xe8452c, 0xffd23f, 0xfff1d6, 0xff8c1a });
            s.surpA = s.a2; s.surpB = s.a2; s.surpInk = s.ink; s.surpShadow = s.a3; s.surpShadowOff = { 5, 5 };
            s.perfBg = hex (0x3a1c0c); s.perfEdge = hex (0xff8c1a); s.perfEdgeW = 3; s.perfR = 26;
            s.helpBg = hex (0x3a1c0c); s.helpEdge = hex (0xff8c1a); s.helpText = s.text;
            s.chordBg = hex (0xffd23f); s.chordEdge = hex (0xffd23f); s.chordText = s.ink; s.chordDot = s.a3; s.chordR = 20;
            s.heroEdge = hex (0xfff1d6); s.heroEdgeW = 4; s.heroGlow = s.a3; s.heroR = 26;
            setKnobs (s, { 0xff8c1a, 0xffd23f, 0xe8452c, 0xfff1d6, 0xfff1d6 }); s.knobDisc = hex (0x2b1408);
            s.titleFont = pickFont ({ "Shrikhand", "Cooper Black", "Cooper Std", "Arial Rounded MT Bold", "Arial Black" }); s.titleStyle = juce::Font::bold; s.titleSize = 74;
            s.labelFont = pickFont ({ "Bungee", "Futura", "Arial Rounded MT Bold", "Arial Black", "Arial" });
            s.soundFont = s.titleFont; s.soundStyle = juce::Font::bold; s.soundSize = 19;
            s.sectionFont = s.titleFont; s.sectionStyle = juce::Font::bold; s.sectionSize = 20;
            s.subtitle = u8 ("1974 · GET DOWN"); s.doseTitle = u8 ("Combien de funk ?"); break;
        case StyleId::Soul:
            s.text = hex (0xf5e9d0); s.muted = hex (0xc9bfa5); s.a1 = hex (0xf2c14e); s.a2 = hex (0xe85d4a); s.a3 = hex (0xe85d4a); s.ink = hex (0x0d1b3d);
            s.edge = rgba (242, 193, 78, 0.55f); s.panel = rgba (10, 21, 50, 0.85f); s.track = rgba (245, 233, 208, 0.16f);
            s.cardText = s.text; s.cardMuted = s.muted; s.cardTop = rgba (18, 36, 86, 0.9f); s.cardBot = rgba (10, 21, 50, 0.9f); s.cardEdge = rgba (242, 193, 78, 0.55f); s.cardR = 10;
            s.pillR = 8; s.padR = 8; s.padBg = rgba (10, 21, 50, 0.88f); setPads (s, { 0xf2c14e, 0xe85d4a, 0xf5e9d0, 0xf2c14e, 0xe85d4a });
            s.surpA = hex (0xfff0b8); s.surpB = hex (0xc48f2a); s.surpInk = s.ink; s.surpShadow = hex (0x6b4a12); s.surpShadowOff = { 0, 4 };
            s.perfBg = rgba (8, 18, 44, 0.85f); s.perfEdge = s.a1; s.perfR = 10;
            s.helpBg = rgba (8, 18, 44, 0.88f); s.helpEdge = rgba (242, 193, 78, 0.4f); s.helpText = s.text;
            s.chordBg = hex (0x0a1532); s.chordEdge = s.a1; s.chordText = s.a1; s.chordDot = s.a2; s.chordR = 6;
            s.heroEdge = s.a1; s.heroEdgeW = 2; s.heroGlow = juce::Colours::black; s.heroR = 10;
            setKnobs (s, { 0xf2c14e, 0xf2c14e, 0xe85d4a, 0xf5e9d0, 0xf5e9d0 }); s.knobDisc = hex (0x0a1532);
            s.titleFont = pickFont ({ "Abril Fatface", "Rockwell", "Didot", "Georgia" }); s.titleStyle = juce::Font::bold; s.titleSize = 72;
            s.labelFont = pickFont ({ "Oswald", "DIN Condensed", "Futura", "Gill Sans", "Arial Narrow", "Arial" });
            s.soundFont = s.titleFont; s.soundStyle = juce::Font::bold; s.soundSize = 19;
            s.sectionFont = s.titleFont; s.sectionStyle = juce::Font::bold; s.sectionSize = 20;
            s.subtitle = u8 ("MOTOR CITY · 45 TOURS"); s.doseTitle = u8 ("Combien de soul ?"); break;
        case StyleId::Experimental:
            s.text = hex (0x111111); s.muted = hex (0x555555); s.a1 = hex (0xff3b1f); s.a2 = hex (0x1f3bff); s.a3 = hex (0xff3b1f); s.ink = juce::Colours::white;
            s.edge = hex (0x111111); s.panel = hex (0xf6f5f1); s.track = rgba (17, 17, 17, 0.14f);
            s.cardText = s.text; s.cardMuted = s.muted; s.cardTop = hex (0xf6f5f1); s.cardBot = hex (0xf6f5f1); s.cardEdge = hex (0x111111); s.cardEdgeW = 2; s.cardR = 0;
            s.pillR = 0; s.padR = 0; s.padBg = hex (0xf6f5f1); setPads (s, { 0xff3b1f, 0x1f3bff, 0x111111, 0xff3b1f, 0x1f3bff });
            s.surpA = s.a1; s.surpB = s.a1; s.surpInk = juce::Colours::white; s.surpShadow = hex (0x111111); s.surpShadowOff = { 6, 6 };
            s.perfBg = hex (0xf6f5f1); s.perfEdge = hex (0x111111); s.perfEdgeW = 2; s.perfR = 0;
            s.helpBg = hex (0x111111); s.helpEdge = hex (0x111111); s.helpText = hex (0xe9e7e1);
            s.chordBg = hex (0x111111); s.chordEdge = hex (0x111111); s.chordText = hex (0xe9e7e1); s.chordDot = s.a1; s.chordR = 0;
            s.heroEdge = hex (0x111111); s.heroEdgeW = 2; s.heroGlow = juce::Colours::transparentBlack; s.heroR = 0;
            setKnobs (s, { 0xff3b1f, 0x1f3bff, 0xff3b1f, 0x111111, 0x111111 }); s.knobDisc = hex (0xf6f5f1); s.light = true; s.sharp = true;
            s.titleFont = pickFont ({ "Space Grotesk", "Helvetica Neue", "Helvetica", "Arial" }); s.titleStyle = juce::Font::bold; s.titleSize = 66;
            s.labelFont = pickFont ({ "IBM Plex Mono", "Menlo", "Consolas", "Courier New" });
            s.soundFont = s.titleFont; s.soundStyle = juce::Font::bold; s.soundSize = 18;
            s.sectionFont = s.titleFont; s.sectionStyle = juce::Font::bold; s.sectionSize = 18;
            s.subtitle = u8 ("LABO / NON-STANDARD"); s.doseTitle = u8 ("Combien de labo ?"); break;
        case StyleId::Grains:
            s.text = hex (0xecebff); s.muted = hex (0xa59fd6); s.a1 = hex (0x8b5cff); s.a2 = hex (0x3df5ff); s.a3 = hex (0xff3dbb); s.ink = hex (0x07060d);
            s.edge = hex (0x3a2f6b); s.panel = rgba (20, 16, 40, 0.85f); s.track = rgba (139, 92, 255, 0.2f);
            s.cardText = s.text; s.cardMuted = s.muted; s.cardTop = rgba (32, 24, 70, 0.78f); s.cardBot = rgba (14, 10, 30, 0.78f); s.cardEdge = hex (0x3a2f6b); s.cardR = 8;
            s.pillR = 8; s.padR = 8; s.padBg = rgba (20, 16, 40, 0.85f); setPads (s, { 0x8b5cff, 0x3df5ff, 0xff3dbb, 0xecebff, 0xff3dbb });
            s.surpA = s.a1; s.surpB = s.a2; s.surpInk = s.ink;
            s.perfBg = rgba (14, 10, 30, 0.8f); s.perfEdge = hex (0x3a2f6b); s.perfR = 10;
            s.helpBg = rgba (14, 10, 30, 0.85f); s.helpEdge = hex (0x3a2f6b); s.helpText = s.text;
            s.chordBg = rgba (20, 16, 40, 0.88f); s.chordEdge = hex (0x3a2f6b); s.chordText = s.a2; s.chordDot = s.a3; s.chordR = 6;
            s.heroEdge = hex (0x3a2f6b); s.heroGlow = s.a1; s.heroR = 10;
            setKnobs (s, { 0xff3dbb, 0x3df5ff, 0x8b5cff, 0xc6ff3d, 0xecebff }); s.knobDisc = hex (0x0c0a18);
            s.titleFont = mono; s.titleStyle = juce::Font::bold; s.titleSize = 72;
            s.labelFont = mono; s.soundFont = mono; s.soundStyle = juce::Font::bold; s.soundSize = 16;
            s.sectionFont = mono; s.sectionStyle = juce::Font::bold; s.sectionSize = 15;
            s.subtitle = u8 ("GRANULAR / GLITCH"); s.doseTitle = u8 ("COMBIEN DE GRAINS ?"); break;
    }
    return s;
}

inline std::unique_ptr<juce::Drawable> svg (const char* text)
{
    if (auto x = juce::XmlDocument::parse (juce::String::fromUTF8 (text))) return juce::Drawable::createFromSVG (*x);
    return {};
}

//==============================================================================
// the floor under everything (the illustrated "deco" SVG goes on top)
inline void paintBackground (juce::Graphics& g, const Skin& s)
{
    const float w = (float) W, h = (float) H;
    auto radial = [&] (juce::Colour c, float x, float y, float rx, float ry)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.addTransform (juce::AffineTransform::scale (1.0f, ry / rx, x, y));
        g.setGradientFill (juce::ColourGradient (c, x, y, c.withAlpha (0.0f), x + rx, y, true));
        g.fillRect (juce::Rectangle<float> (x - rx, y - rx, rx * 2.0f, rx * 2.0f));
    };
    switch (s.id)
    {
        case StyleId::Botanica:
            g.setGradientFill (juce::ColourGradient (hex (0x050c07), 0, 0, hex (0x071309), 0, h, false)); g.fillAll();
            radial (hex (0x173322), 858, 47, 700, 360); radial (hex (0x10291a), 110, 741, 600, 300); break;
        case StyleId::WestCoast:
        {
            juce::ColourGradient cg (hex (0x140827), 0, 0, hex (0xc4523f), 0, h, false);
            cg.addColour (0.30, hex (0x2c0d3c)); cg.addColour (0.55, hex (0x5a1846)); cg.addColour (0.78, hex (0x8d2c4f));
            g.setGradientFill (cg); g.fillAll(); break;
        }
        case StyleId::Rnb:
            g.setGradientFill (juce::ColourGradient (hex (0x1a0611), 0, 0, hex (0x10030b), 0, h, false)); g.fillAll();
            radial (hex (0x4a1238), 880, 78, 600, 400); break;
        case StyleId::NeoSoul:
        {
            const juce::uint32 wood[] = { 0x3a2213, 0x4a2c18, 0x33200f, 0x452815, 0x3d2414 };
            juce::Random rng (74);
            for (float x = 0; x < w; x += 3.0f)
            {
                const float t = std::fmod (x, 27.0f) / 27.0f;
                g.setColour (hex (wood[(int) (t * 5.0f) % 5]).interpolatedWith (hex (0x2a1810), 0.15f * rng.nextFloat()));
                g.fillRect (x, 0.0f, 3.0f, h);
            }
            g.setColour (juce::Colours::black.withAlpha (0.08f));
            for (int i = 0; i < 40; ++i) { juce::Path p; const float x = rng.nextFloat() * w; p.startNewSubPath (x, 0); p.cubicTo (x + 8, h * 0.3f, x - 8, h * 0.7f, x + 4, h); g.strokePath (p, juce::PathStrokeType (1.0f)); }
            break;
        }
        case StyleId::Trap:
            g.fillAll (hex (0x050506));
            g.setColour (s.a1.withAlpha (0.05f));
            for (float x = 0; x < w; x += 40.0f) g.fillRect (x, 0.0f, 1.0f, h);
            for (float y = 0; y < h; y += 40.0f) g.fillRect (0.0f, y, w, 1.0f);
            break;
        case StyleId::Funk: g.fillAll (hex (0x2b1408)); break;
        case StyleId::Soul:
        {
            juce::ColourGradient cg (hex (0x1f3a7a), 0, 0, hex (0x081230), w * 0.35f, h, false);
            cg.addColour (0.55, hex (0x0d1b3d));
            g.setGradientFill (cg); g.fillAll(); break;
        }
        case StyleId::Experimental: g.fillAll (hex (0xe9e7e1)); break;
        case StyleId::Grains:
            g.fillAll (hex (0x07060d)); radial (hex (0x1a1036), 550, 273, 700, 500); break;
    }
}

inline void paintTitle (juce::Graphics& g, const Skin& s, const juce::String& title, juce::Rectangle<float> r, float size)
{
    const auto f = s.title (size);
    g.setFont (f);
    const float tw = juce::GlyphArrangement::getStringWidth (f, title);
    auto draw = [&] (float dx, float dy) { g.drawText (title, r.translated (dx, dy), juce::Justification::centredLeft, false); };
    auto glow = [&] (juce::Colour c, float rad, float a)
    {
        for (int k = 0; k < 8; ++k)
        {
            const float ang = (float) k * juce::MathConstants<float>::twoPi / 8.0f;
            g.setColour (c.withAlpha (a)); draw (std::cos (ang) * rad, std::sin (ang) * rad);
        }
    };
    auto vgrad = [&] (std::initializer_list<std::pair<double, juce::uint32>> st)
    {
        const auto first = *st.begin(); const auto last = *(st.end() - 1);
        juce::ColourGradient cg (hex (first.second), 0, r.getCentreY() - size * 0.42f, hex (last.second), 0, r.getCentreY() + size * 0.42f, false);
        for (auto& p : st) if (p.first > 0.0 && p.first < 1.0) cg.addColour (p.first, hex (p.second));
        g.setGradientFill (cg);
    };
    switch (s.id)
    {
        case StyleId::Botanica:
            glow (s.a1, 6.0f, 0.06f); glow (s.a1, 2.5f, 0.10f);
            g.setColour (s.a2.withAlpha (0.35f)); draw (-2, 0);
            g.setColour (s.a3.withAlpha (0.25f)); draw (2, 0);
            g.setColour (hex (0xeaf7d6)); draw (0, 0); break;
        case StyleId::WestCoast:
            glow (hex (0xffb35c), 7.0f, 0.08f); glow (hex (0xffb35c), 3.0f, 0.12f);
            g.setColour (hex (0x5a1846).withAlpha (0.6f)); draw (0, 2);
            g.setColour (s.text); draw (0, 0); break;
        case StyleId::Rnb:
        {
            juce::ColourGradient cg (hex (0xffd9ec), r.getX(), r.getY(), hex (0xffe2d4), r.getX() + tw, r.getBottom(), false);
            cg.addColour (0.45, hex (0xf2b8a0)); cg.addColour (0.6, hex (0xc9776a));
            g.setGradientFill (cg); draw (0, 0); break;
        }
        case StyleId::NeoSoul:
            g.setColour (juce::Colours::black.withAlpha (0.45f)); draw (0, 2);
            vgrad ({ { 0.0, 0xfbe6b0 }, { 0.55, 0xc9a45c }, { 1.0, 0x8a5f24 } }); draw (0, 0); break;
        case StyleId::Trap:
            glow (s.a1, 6.0f, 0.06f);
            vgrad ({ { 0.0, 0xffffff }, { 0.4, 0xbfeff5 }, { 0.52, 0x5a7a82 }, { 1.0, 0xe9fbff } }); draw (0, 0); break;
        case StyleId::Funk:
            g.setColour (s.a3); draw (6, 6);
            g.setColour (s.a1); draw (3, 3);
            g.setColour (s.a2); draw (0, 0); break;
        case StyleId::Soul:
            g.setColour (juce::Colours::black.withAlpha (0.4f)); draw (0, 3);
            vgrad ({ { 0.0, 0xfff0b8 }, { 1.0, 0xc48f2a } }); draw (0, 0); break;
        case StyleId::Experimental:
            g.setColour (s.a1); g.fillRect (r.getX(), r.getCentreY() + size * 0.18f, tw, 12.0f);
            g.setColour (s.text); draw (0, 0); break;
        case StyleId::Grains:
            g.setColour (s.a1.withAlpha (0.5f)); draw (-5, 1);
            g.setColour (s.a2.withAlpha (0.45f)); draw (4, -2);
            g.setColour (s.a3.withAlpha (0.35f)); draw (7, 2);
            g.setColour (s.text); draw (0, 0); break;
    }
    g.setColour (s.muted); g.setFont (s.label (12.0f));
    g.drawText (s.subtitle, juce::Rectangle<float> (r.getX() + tw + 18.0f, r.getCentreY() + size * 0.08f, 260.0f, 20.0f), juce::Justification::centredLeft, false);
}

inline void fillShadowed (juce::Graphics& g, juce::Rectangle<float> r, float rad, juce::Colour shadow, juce::Point<float> off, bool soft)
{
    if (off.x != 0.0f || off.y != 0.0f) { g.setColour (shadow); g.fillRoundedRectangle (r + off, rad); }
    else if (soft)
        for (int k = 3; k >= 1; --k) { g.setColour (juce::Colours::black.withAlpha (0.07f)); g.fillRoundedRectangle (r.expanded ((float) k * 2.0f).translated (0, (float) k * 2.0f), rad + (float) k * 2.0f); }
}

//==============================================================================
struct PaintButton : public juce::Button
{
    explicit PaintButton (const juce::String& name) : juce::Button (name) {}
    std::function<void (juce::Graphics&, juce::Rectangle<float>, bool on, bool over, bool down)> painter;
    void paintButton (juce::Graphics& g, bool over, bool down) override { if (painter) painter (g, getLocalBounds().toFloat(), getToggleState(), over, down); }
};

// a live pad: acts while it is held down
struct HoldPad : public juce::Component, public juce::SettableTooltipClient
{
    std::function<void (bool)> onHold;
    std::function<void (juce::Graphics&, juce::Rectangle<float>, bool over)> painter;
    void paint (juce::Graphics& g) override { if (painter) painter (g, getLocalBounds().toFloat(), isMouseOver()); }
    void mouseDown (const juce::MouseEvent&) override { if (onHold) onHold (true); }
    void mouseUp (const juce::MouseEvent&) override { if (onHold) onHold (false); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
};

struct Look : public juce::LookAndFeel_V4
{
    Skin s;
    explicit Look (const Skin& sk) : s (sk)
    {
        const auto popBg = s.light ? hex (0xf6f5f1) : s.panel.withAlpha (1.0f).interpolatedWith (juce::Colours::black, 0.2f);
        setColour (juce::BubbleComponent::backgroundColourId, popBg);
        setColour (juce::BubbleComponent::outlineColourId, s.a1);
        setColour (juce::TooltipWindow::textColourId, s.text);
        setColour (juce::PopupMenu::backgroundColourId, popBg);
        setColour (juce::PopupMenu::textColourId, s.light ? s.text : s.text);
        setColour (juce::PopupMenu::headerTextColourId, s.muted);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, s.a1.withAlpha (0.25f));
        setColour (juce::PopupMenu::highlightedTextColourId, s.light ? s.text : juce::Colours::white);
        setColour (juce::AlertWindow::backgroundColourId, popBg);
        setColour (juce::AlertWindow::textColourId, s.text);
        setColour (juce::AlertWindow::outlineColourId, s.a1);
        setColour (juce::TextEditor::backgroundColourId, s.light ? juce::Colours::white : juce::Colours::black.withAlpha (0.35f));
        setColour (juce::TextEditor::textColourId, s.text);
        setColour (juce::TextEditor::outlineColourId, s.a1.withAlpha (0.5f));
        setColour (juce::TextEditor::focusedOutlineColourId, s.a1);
        setColour (juce::TextButton::buttonColourId, s.light ? juce::Colours::white : s.panel.withAlpha (1.0f));
        setColour (juce::TextButton::textColourOffId, s.text);
        setColour (juce::TextButton::buttonOnColourId, s.a1);
    }
    juce::Font getPopupMenuFont() override { return s.label (14.0f, false); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& sl) override
    {
        const auto col = juce::Colour ((juce::uint32) (juce::int64) sl.getProperties().getWithDefault ("col", (juce::int64) s.a1.getARGB()));
        const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = a0 + pos * (a1 - a0);
        const auto disc = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
        juce::Colour ink = col;
        juce::Path track; track.addCentredArc (c.x, c.y, r + 5.0f, r + 5.0f, 0.0f, a0, a1, true);
        g.setColour (s.track); g.strokePath (track, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (s.brassKnobs)
        {
            g.setColour (hex (0x2a1a10)); g.fillEllipse (disc.translated (0, 3));
            juce::ColourGradient cg (hex (0xf6d58e), c.x - r * 0.4f, c.y - r * 0.5f, hex (0x7a5220), c.x + r, c.y + r, true);
            cg.addColour (0.5, hex (0xc9973f));
            g.setGradientFill (cg); g.fillEllipse (disc);
            g.setColour (hex (0x5a3a1c)); g.drawEllipse (disc, 1.2f);
            ink = hex (0x3a2416);
        }
        else if (s.sharp && ! s.light)
        {
            g.setColour (s.knobDisc); g.fillEllipse (disc);
            g.setColour (s.edge.brighter (0.3f)); g.drawEllipse (disc, 1.0f);
        }
        else
        {
            if (! s.light) { g.setColour (col.withAlpha (0.10f)); g.fillEllipse (disc.expanded (r * 0.22f)); }
            g.setColour (s.knobDisc); g.fillEllipse (disc);
            g.setColour (s.light ? s.edge : col.withAlpha (0.4f)); g.drawEllipse (disc, s.light ? 2.0f : 1.5f);
        }
        juce::Path arc; arc.addCentredArc (c.x, c.y, r + 5.0f, r + 5.0f, 0.0f, a0, ang, true);
        g.setColour (col);
        g.strokePath (arc, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (ink);
        const auto p = c.getPointOnCircumference (r - 8.0f, ang);
        if (s.brassKnobs) g.drawLine (juce::Line<float> (c, p), 3.0f);
        else if (s.sharp) g.fillRect (juce::Rectangle<float> (5.0f, 5.0f).withCentre (p));
        else g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (p));
        if (sl.isMouseOverOrDragging()) { g.setColour (s.text.withAlpha (0.3f)); g.drawEllipse (disc.expanded (3.0f), 1.0f); }
    }
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& sl) override
    {
        const auto col = juce::Colour ((juce::uint32) (juce::int64) sl.getProperties().getWithDefault ("col", (juce::int64) s.a1.getARGB()));
        const auto trackCol = juce::Colour ((juce::uint32) (juce::int64) sl.getProperties().getWithDefault ("track", (juce::int64) s.track.getARGB()));
        const float cy = (float) y + (float) h * 0.5f;
        if (sl.getProperties().contains ("dj"))   // bipolar: muffled on the left, thin on the right
        {
            const juce::Rectangle<float> tr ((float) x, cy - 2.5f, (float) w, 5.0f);
            juce::ColourGradient cg (s.a3, tr.getX(), 0, s.a1, tr.getRight(), 0, false);
            cg.addColour (0.45, s.track); cg.addColour (0.55, s.track);
            g.setGradientFill (cg); g.fillRoundedRectangle (tr, 2.5f);
            g.setColour (s.muted); g.fillRect (tr.getCentreX() - 1.0f, cy - 7.5f, 2.0f, 15.0f);
            const auto th = juce::Rectangle<float> (22.0f, 22.0f).withCentre ({ pos, cy });
            const float v = (float) sl.getValue();
            const auto glowCol = std::abs (v) < 0.02f ? s.muted : (v < 0 ? s.a3 : s.a1);
            g.setColour (glowCol.withAlpha (0.3f)); g.fillEllipse (th.expanded (4.0f));
            g.setColour (s.light ? s.text : s.text); if (s.sharp) g.fillRect (th.reduced (3.0f)); else g.fillEllipse (th);
            return;
        }
        const juce::Rectangle<float> track ((float) x, cy - 2.0f, (float) w, 4.0f);
        g.setColour (trackCol); g.fillRoundedRectangle (track, 2.0f);
        g.setColour (col); g.fillRoundedRectangle (track.withWidth (juce::jmax (0.0f, pos - (float) x)), 2.0f);
        const float th = 12.0f;
        if (s.sharp) g.fillRect (juce::Rectangle<float> (5.0f, th).withCentre ({ pos, cy }));
        else g.fillEllipse (juce::Rectangle<float> (th, th).withCentre ({ pos, cy }));
        if (sl.isMouseOverOrDragging()) { g.setColour (col.withAlpha (0.35f)); g.drawEllipse (juce::Rectangle<float> (th + 6, th + 6).withCentre ({ pos, cy }), 1.0f); }
    }
};

// a chip you grab with the mouse and drop on Ableton (renders the files when you start dragging); a simple click calls onClick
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
} // namespace ui

//==============================================================================
class StyleEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::KeyListener
{
public:
    explicit StyleEditor (StyleProcessor& p)
        : juce::AudioProcessorEditor (p), proc (p), skin (ui::makeSkin (p.styleId)), look (skin)
    {
        using namespace ui;
        setLookAndFeel (&look);
        addAndMakeVisible (view);
        view.setBounds (0, 0, W, H);
        deco = svg (art::deco (proc.styleId));
        heroArt = svg (art::hero (proc.styleId));

        background.fn = [this] (juce::Graphics& g) { paintStatic (g); };
        for (auto* l : { &background, &overlay }) { l->setBounds (0, 0, W, H); l->setInterceptsMouseClicks (false, false); }
        background.setBufferedToImage (true);
        view.addAndMakeVisible (background);

        const auto& d = proc.def;
        const bool grains = proc.styleId == StyleId::Grains;
        // ---- header: listen + favourites
        play.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool down)
        {
            auto rr = r.reduced (1).translated (0, down ? 1.0f : 0.0f);
            const bool host = proc.uiHostPlaying.load();
            const auto label = on ? u8 ("■  STOP") : host ? u8 ("♪ AVEC ABLETON") : u8 ("▶  ÉCOUTER");
            paintPill (g, rr, label, on || host, over, 12.0f, on ? 0.6f + 0.4f * std::sin (phase * 3.0f) : 0.0f);
        };
        play.setClickingTogglesState (true);
        play.setTooltip (u8 ("ÉCOUTER : joue le style sans lancer Ableton, pour essayer les sons. Quand Ableton joue, le plugin joue tout seul avec lui."));
        play.setBounds (812, 35, 128, 40);
        view.addAndMakeVisible (play);
        buttonAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "play", play));

        favBtn.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            paintPill (g, r.reduced (1), "", false, over, 12.0f);
            paintHeart (g, juce::Rectangle<float> (16, 14).withCentre ({ r.getX() + 22, r.getCentreY() }), true, skin.a3);
            g.setColour (skin.text); g.setFont (skin.label (12.0f));
            g.drawText (u8 ("FAVORIS ▾"), r.withTrimmedLeft (36).withTrimmedRight (8), juce::Justification::centredLeft, false);
        };
        favBtn.onClick = [this] { showFavourites(); };
        favBtn.setTooltip (u8 ("FAVORIS : retrouve les versions que tu as gardées avec ♥ GARDER (sons, rythmes, réglages). Elles servent dans tous tes projets."));
        favBtn.setBounds (950, 35, 120, 40);
        view.addAndMakeVisible (favBtn);

        // ---- dose
        for (int i = 0; i < 3; ++i)
        {
            auto b = std::make_unique<PaintButton> (u8 (d.doseNames[i]));
            const auto name = upper (u8 (d.doseNames[i]));
            b->painter = [this, name] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool) { paintPill (g, r.reduced (1), name, on, over, 11.0f); };
            b->onClick = [this, i] { setParam ("dose", (float) i); };
            b->setTooltip (u8 (d.doseNames[i]) + " : " + u8 (d.doseHelp[i]));
            b->setBounds (30 + i * 102, 372, 96, 42);
            view.addAndMakeVisible (*b);
            dose[(size_t) i] = std::move (b);
        }
        // ---- big knobs (Grains has a fifth one: INTERF.)
        numKnobs = grains ? 5 : 4;
        for (int i = 0; i < numKnobs; ++i)
        {
            auto k = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
            k->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
            k->getProperties().set ("col", (juce::int64) skin.knobCols[i].getARGB());
            k->setPopupDisplayEnabled (true, true, &view);
            k->setBounds (knobX (i), 428, 58, 58);
            const bool isInterf = grains && i == 3, isVolume = i == numKnobs - 1;
            k->setTooltip (isVolume ? u8 ("VOLUME : le volume de sortie de tout le plugin.")
                         : isInterf ? u8 ("INTERF. : ajoute des interférences rythmées entre le kick et la caisse claire : petits bips accordés, souffles, coupures et bégaiements 8 bits. À fond = ça grésille partout, mais toujours en rythme.")
                                    : u8 (d.macroHelp[i]));
            view.addAndMakeVisible (*k);
            const auto id = isVolume ? juce::String ("volume") : isInterf ? juce::String ("interf") : pid ("m", i);
            sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *k));
            if (auto* prm = proc.apvts.getParameter (id)) k->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
            knobNames[(size_t) i] = isVolume ? juce::String ("VOLUME") : isInterf ? u8 ("INTERF.") : upper (u8 (d.macroNames[i]));
            knobs[(size_t) i] = std::move (k);
        }

        // ---- the six instruments
        for (int l = 0; l < kLayers; ++l) makeCard (l);

        // ---- live pads + DJ filter
        static const char* padNames[] = { "FILL", "DROP", "BREAK", "MONTÉE", "STUTTER" };
        static const char* padSubs[] = { "roulement de batterie", "tout coupe, puis revient", "il reste l'ambiance", "4 mesures de tension", "bégaie tant que tu tiens" };
        static const char* padHelp[] = {
            "FILL (touche A, ou Do0 en MIDI) : tant que tu tiens, la batterie fait un roulement qui monte. Tu lâches, le rythme normal revient.",
            "DROP (touche Z, ou Do#0) : il ne reste que le kick et la basse. Tu lâches : tout revient sur la mesure suivante.",
            "BREAK (touche E, ou Ré0) : la batterie, la basse et les percus se taisent, il reste les nappes et l'ambiance. Tu lâches : retour sur la mesure suivante.",
            "MONTÉE (touche R, ou Ré#0) : la tension monte (filtre qui s'ouvre, caisse claire de plus en plus rapide, souffle). Tu lâches : boum, ça retombe sur la mesure suivante.",
            "STUTTER (touche T, ou Mi0) : le son bégaie (il répète un petit morceau) tant que tu tiens." };
        for (int i = 0; i < 5; ++i)
        {
            auto& pd = pads[(size_t) i];
            pd.painter = [this, i] (juce::Graphics& g, juce::Rectangle<float> r, bool over) { paintPad (g, r, i, padNames[i], padSubs[i], over); };
            pd.onHold = [this, i] (bool down) { mousePerf = down ? (mousePerf | (1 << i)) : (mousePerf & ~(1 << i)); pushPerf(); if (down) grabKeyboardFocus(); };
            pd.setTooltip (u8 (padHelp[i]));
            pd.setBounds (41 + i * 148, 573, 144, 64);
            view.addAndMakeVisible (pd);
        }
        dj.setSliderStyle (juce::Slider::LinearHorizontal);
        dj.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        dj.getProperties().set ("dj", true);
        dj.setPopupDisplayEnabled (true, true, &view);
        dj.setTooltip (u8 ("FILTRE DJ : vers la gauche le son devient sourd (comme derrière une porte), vers la droite il devient fin et aigu. Au milieu : normal. Double-clic pour revenir au milieu."));
        dj.setBounds (790, 596, 266, 30);
        view.addAndMakeVisible (dj);
        sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "djf", dj));
        dj.setDoubleClickReturnValue (true, 0.0);

        // ---- bottom row: variations, surprise, keep, all stems
        variation.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            paintPill (g, r.reduced (1), "", false, over, 12.0f);
            g.setColour (skin.text); g.setFont (skin.label (12.0f));
            g.drawText (u8 ("NOUVELLE VARIATION"), r.withTrimmedBottom (r.getHeight() * 0.42f), juce::Justification::centredBottom, false);
            g.setColour (skin.muted); g.setFont (skin.label (10.0f, false));
            g.drawText (juce::String (proc.historyPos() + 1) + " / " + juce::String (proc.historySize()), r.withTrimmedTop (r.getHeight() * 0.62f).withTrimmedBottom (8), juce::Justification::centredTop, false);
        };
        variation.onClick = [this] { proc.newVariation(); repaintVariation(); };
        variation.setTooltip (u8 ("NOUVELLE VARIATION : change les rythmes et les mélodies de tous les instruments, sauf ceux que tu as gardés (cadenas). Les sons ne changent pas."));
        variation.setBounds (92, 660, 190, 64);
        view.addAndMakeVisible (variation);
        for (int dir = 0; dir < 2; ++dir)
        {
            auto& b = dir == 0 ? prevVar : nextVar;
            b.painter = [this, dir] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
            {
                const bool can = dir == 0 ? proc.historyPos() > 0 : proc.historyPos() + 1 < proc.historySize();
                paintPill (g, r.reduced (1), "", false, over && can, 12.0f);
                juce::Path t; const auto cc = r.getCentre();
                if (dir == 0) t.addTriangle (cc.x + 6, cc.y - 8, cc.x + 6, cc.y + 8, cc.x - 7, cc.y);
                else t.addTriangle (cc.x - 6, cc.y - 8, cc.x - 6, cc.y + 8, cc.x + 7, cc.y);
                g.setColour (can ? (over ? skin.a1 : skin.text) : skin.text.withAlpha (0.25f)); g.fillPath (t);
            };
            b.onClick = [this, dir] { if (dir == 0) proc.previousVariation(); else proc.nextVariation(); repaintVariation(); };
            b.setTooltip (dir == 0 ? u8 ("◀ : revient à la variation d'avant (marche aussi après SURPRENDS-MOI).") : u8 ("▶ : repart vers les variations plus récentes."));
            b.setBounds (dir == 0 ? 30 : 292, 660, 52, 64);
            view.addAndMakeVisible (b);
        }
        surprise.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool down) { paintSurprise (g, r, over, down); };
        surprise.onClick = [this] { proc.surprise(); diceSpin = 1.0f; repaintVariation(); };
        surprise.setTooltip (u8 ("SURPRENDS-MOI : tire au sort de nouveaux sons ET de nouveaux rythmes pour tous les instruments, sauf ceux qui ont le cadenas. Pas content ? ◀ pour revenir."));
        surprise.setBounds (350, 656, 404, 72);
        view.addAndMakeVisible (surprise);
        keep.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            auto rr = r.reduced (1);
            const float rad = juce::jmin (skin.pillR, rr.getHeight() * 0.5f);
            g.setColour (skin.panel); g.fillRoundedRectangle (rr, rad);
            g.setColour (over ? skin.a3 : skin.a3.withAlpha (0.8f)); g.drawRoundedRectangle (rr, rad, skin.light ? 2.0f : 1.2f);
            const float k = heartBeat;
            paintHeart (g, juce::Rectangle<float> (18.0f + 6.0f * k, 16.0f + 5.0f * k).withCentre ({ rr.getX() + 42, rr.getCentreY() }), k > 0.05f, skin.a3);
            g.setColour (skin.text); g.setFont (skin.label (12.0f));
            g.drawText (k > 0.05f ? u8 ("GARDÉ !") : u8 ("GARDER"), rr.withTrimmedLeft (58), juce::Justification::centredLeft, false);
        };
        keep.onClick = [this] { askFavouriteName(); };
        keep.setTooltip (u8 ("♥ GARDER : sauvegarde la version actuelle (sons, rythmes, réglages) dans tes favoris, sous un nom. Tu la retrouves avec FAVORIS, dans n'importe quel projet."));
        keep.setBounds (760, 660, 150, 64);
        view.addAndMakeVisible (keep);

        allChip.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool over, bool busy)
        {
            paintChip (g, r.reduced (1), "", over);
            auto rr = r.reduced (6);
            g.setColour (skin.text); g.setFont (skin.label (11.0f));
            g.drawText (busy ? u8 ("préparation…") : u8 ("⠿ TOUS LES STEMS"), rr.removeFromTop (rr.getHeight() * 0.55f), juce::Justification::centredBottom, false);
            paintFormat (g, rr, 10.0f);
        };
        allChip.makeFiles = [this]
        {
            juce::StringArray f;
            for (int l = 0; l < kLayers; ++l)
                if (proc.param (pid ("on", l)) > 0.5f) f.add ((exportMidi ? proc.renderMidi (l) : proc.renderWav (l)).getFullPathName());
            return f;
        };
        allChip.onClick = [this] { toggleFormat(); };
        allChip.setTooltip (u8 ("Attrape et glisse dans Ableton : un fichier par instrument allumé, 8 mesures au tempo du projet. Un simple clic choisit WAV (le son) ou MIDI (les notes). Pour une piste par fichier, maintiens Cmd en lâchant."));
        allChip.setBounds (920, 660, 150, 64);
        view.addAndMakeVisible (allChip);

        overlay.fn = [this] (juce::Graphics& g) { paintDynamic (g); };
        view.addAndMakeVisible (overlay);

        addKeyListener (this);
        setWantsKeyboardFocus (true);
        setResizable (true, true);
        setResizeLimits (660, 468, 1650, 1170);
        if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
        setSize (990, 702);
        startTimerHz (30);
    }

    ~StyleEditor() override
    {
        stopTimer();
        removeKeyListener (this);
        proc.uiPerf = 0;
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    void resized() override { view.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) ui::W)); }
    void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); }
    void visibilityChanged() override { if (isShowing()) grabKeyboardFocus(); }

private:
    struct Layer : public juce::Component
    {
        std::function<void (juce::Graphics&)> fn;
        void paint (juce::Graphics& g) override { if (fn) fn (g); }
    };
    struct Card
    {
        juce::Rectangle<int> r;
        std::unique_ptr<ui::PaintButton> power, prev, next, reroll, lock;
        std::unique_ptr<juce::Slider> vol, den;
        std::unique_ptr<ui::DragChip> chip;
    };
    struct Spark { float x, y, vx, vy, life; juce::Colour c; };

    StyleProcessor& proc;
    ui::Skin skin;
    ui::Look look;
    juce::Component view;
    Layer background, overlay;
    std::unique_ptr<juce::Drawable> deco, heroArt;
    std::array<std::unique_ptr<ui::PaintButton>, 3> dose;
    std::array<std::unique_ptr<juce::Slider>, 5> knobs;
    std::array<juce::String, 5> knobNames;
    int numKnobs = 4;
    ui::PaintButton play { "play" }, favBtn { "fav" }, variation { "variation" }, prevVar { "prev" }, nextVar { "next" }, surprise { "surprise" }, keep { "keep" };
    std::array<ui::HoldPad, 5> pads;
    juce::Slider dj;
    ui::DragChip allChip;
    std::array<Card, kLayers> cards;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAtt;
    bool exportMidi = false;
    int varTick = 0, mousePerf = 0, keyPerf = 0, lastPerfShown = -1;
    std::array<int, 5> keyCodes {};
    float phase = 0.0f, flash = 0.0f, kickEnv = 0.0f, snareEnv = 0.0f, spin = 0.0f, diceSpin = 0.0f, heartBeat = 0.0f;
    int lastDose = -1;
    juce::String help, chordName, chordSource;
    std::vector<Spark> sparks;
    juce::Random rng;
    static constexpr const char* liveKeys = "AZERT";

    static int knobX (int i, int n) { return 30 + i * (300 - 58) / (n - 1); }
    int knobX (int i) const { return knobX (i, numKnobs); }
    static juce::Rectangle<int> cardBounds (int l) { return { 352 + (l % 2) * 364, 104 + (l / 2) * 146, 354, 136 }; }
    static juce::Rectangle<float> heroBounds() { return { 30, 104, 300, 230 }; }

    void repaintVariation() { variation.repaint(); prevVar.repaint(); nextVar.repaint(); }
    void pushPerf() { proc.uiPerf = (mousePerf | keyPerf) & 31; }
    void toggleFormat()
    {
        exportMidi = ! exportMidi;
        for (auto& c : cards) c.chip->repaint();
        allChip.repaint();
    }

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
        return u8 ("Mets le plugin sur une piste MIDI : il suit tes accords et le tempo. Maintiens A Z E R T pour les effets live. Passe la souris sur un bouton pour savoir ce qu'il fait.");
    }

    //==============================================================================
    // keyboard: A Z E R T = the five live pads, while held
    using juce::Component::keyPressed;
    using juce::Component::keyStateChanged;
    bool keyPressed (const juce::KeyPress& k, juce::Component*) override
    {
        if (k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown()) return false;
        const int idx = juce::String (liveKeys).indexOfChar (juce::CharacterFunctions::toUpperCase (k.getTextCharacter()));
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
    // favourites
    void showFavourites()
    {
        juce::PopupMenu m, del;
        m.addSectionHeader (u8 ("MES FAVORIS"));
        auto x = proc.readFavourites();
        int i = 0;
        for (auto* e : x->getChildIterator())
        {
            const auto label = u8 ("♥  ") + e->getStringAttribute ("name") + "   (" + e->getStringAttribute ("date") + ")";
            m.addItem (100 + i, label);
            del.addItem (1000 + i, e->getStringAttribute ("name"));
            ++i;
        }
        if (i == 0) m.addItem (1, u8 ("(aucun pour l'instant)"), false);
        m.addSeparator();
        m.addItem (2, u8 ("+ garder la version actuelle…"));
        if (i > 0) m.addSubMenu (u8 ("Supprimer un favori"), del);
        juce::Component::SafePointer<StyleEditor> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&favBtn).withMinimumWidth (260), [safe] (int r)
        {
            if (safe == nullptr || r == 0) return;
            if (r == 2) safe->askFavouriteName();
            else if (r >= 1000) safe->proc.deleteFavourite (r - 1000);
            else if (r >= 100) { safe->proc.loadFavourite (r - 100); safe->repaintVariation(); safe->background.repaint(); }
        });
    }
    void askFavouriteName()
    {
        const auto def = u8 ("Favori ") + juce::String (proc.favouriteNames().size() + 1) + " - " + juce::Time::getCurrentTime().formatted ("%d/%m");
        auto* aw = new juce::AlertWindow (u8 ("Garder cette version"), u8 ("Donne-lui un nom (par exemple « Refrain lourd ») :"), juce::MessageBoxIconType::NoIcon, this);
        aw->setLookAndFeel (&look);
        aw->addTextEditor ("name", def);
        aw->addButton (u8 ("♥ GARDER"), 1, juce::KeyPress (juce::KeyPress::returnKey));
        aw->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<StyleEditor> safe (this);
        juce::Component::SafePointer<juce::AlertWindow> safeAw (aw);
        aw->enterModalState (true, juce::ModalCallbackFunction::create ([safe, safeAw] (int r)
        {
            if (safe == nullptr || safeAw == nullptr || r != 1) return;
            safe->proc.saveFavourite (safeAw->getTextEditorContents ("name").trim());
            safe->heartBeat = 1.0f;
        }), true);
    }

    //==============================================================================
    // painting helpers (skin aware)
    void paintPill (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, bool on, bool over, float fontSize, float glow = 0.0f)
    {
        const float rad = juce::jmin (skin.pillR, r.getHeight() * 0.5f);
        if (on)
        {
            if (glow > 0.0f) { g.setColour (skin.a1.withAlpha (0.25f * glow)); g.fillRoundedRectangle (r.expanded (4), rad + 4); }
            g.setColour (skin.a1); g.fillRoundedRectangle (r, rad);
            g.setColour (skin.ink);
        }
        else
        {
            g.setColour (skin.panel); g.fillRoundedRectangle (r, rad);
            g.setColour (over ? skin.a1 : skin.edge); g.drawRoundedRectangle (r, rad, skin.light || skin.brassKnobs ? 2.0f : 1.2f);
            g.setColour (skin.text);
        }
        g.setFont (skin.label (fontSize));
        g.drawFittedText (text, r.toNearestInt().reduced (6, 2), juce::Justification::centred, 2, 0.8f);
    }
    void paintChip (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, bool over, juce::Colour col = {})
    {
        if (col.isTransparent()) col = skin.a1;
        const float rad = juce::jmin (juce::jmax (4.0f, skin.pillR * 0.5f), r.getHeight() * 0.5f);
        juce::Path p; p.addRoundedRectangle (r, rad);
        juce::Path dsh; const float dashes[] = { 4.0f, 3.0f };
        juce::PathStrokeType (1.3f).createDashedStroke (dsh, p, dashes, 2);
        g.setColour (col.withAlpha (over ? 0.2f : 0.06f)); g.fillPath (p);
        g.setColour (over ? col : col.withAlpha (0.75f)); g.fillPath (dsh);
        if (text.isNotEmpty())
        {
            g.setColour (col); g.setFont (skin.label (10.0f));
            g.drawFittedText (text, r.toNearestInt().reduced (3, 1), juce::Justification::centred, 1, 0.8f);
        }
    }
    void paintFormat (juce::Graphics& g, juce::Rectangle<float> r, float size)
    {
        const auto f = skin.label (size);
        const float w1 = juce::GlyphArrangement::getStringWidth (f, "WAV"), w2 = juce::GlyphArrangement::getStringWidth (f, u8 (" · ")), w3 = juce::GlyphArrangement::getStringWidth (f, "MIDI");
        float x = r.getCentreX() - (w1 + w2 + w3) * 0.5f;
        g.setFont (f);
        g.setColour (exportMidi ? skin.muted : skin.a1); g.drawText ("WAV", juce::Rectangle<float> (x, r.getY(), w1 + 2, r.getHeight()), juce::Justification::centredLeft, false); x += w1;
        g.setColour (skin.muted); g.drawText (u8 (" · "), juce::Rectangle<float> (x, r.getY(), w2 + 2, r.getHeight()), juce::Justification::centredLeft, false); x += w2;
        g.setColour (exportMidi ? skin.a1 : skin.muted); g.drawText ("MIDI", juce::Rectangle<float> (x, r.getY(), w3 + 2, r.getHeight()), juce::Justification::centredLeft, false);
    }
    static void paintHeart (juce::Graphics& g, juce::Rectangle<float> r, bool filled, juce::Colour c)
    {
        juce::Path p;
        const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
        p.startNewSubPath (x + w * 0.5f, y + h);
        p.lineTo (x + w * 0.06f, y + h * 0.45f);
        p.cubicTo (x - w * 0.12f, y + h * 0.1f, x + w * 0.35f, y - h * 0.15f, x + w * 0.5f, y + h * 0.22f);
        p.cubicTo (x + w * 0.65f, y - h * 0.15f, x + w * 1.12f, y + h * 0.1f, x + w * 0.94f, y + h * 0.45f);
        p.closeSubPath();
        g.setColour (c);
        if (filled) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (1.8f));
    }
    void paintSurprise (juce::Graphics& g, juce::Rectangle<float> r, bool over, bool down)
    {
        const bool hard = ! skin.surpShadow.isTransparent();
        auto rr = r.reduced (hard ? 1.0f : 5.0f);
        if (hard) rr = rr.withTrimmedRight (skin.surpShadowOff.x).withTrimmedBottom (skin.surpShadowOff.y);
        if (down) rr = rr.translated (hard ? skin.surpShadowOff.x * 0.6f : 0.0f, hard ? skin.surpShadowOff.y * 0.6f : 1.5f);
        const float rad = juce::jmin (skin.pillR, rr.getHeight() * 0.5f);
        if (hard && ! down) { g.setColour (skin.surpShadow); g.fillRoundedRectangle (rr + skin.surpShadowOff, rad); }
        else if (! hard && ! skin.light) { g.setColour (skin.surpA.withAlpha (over ? 0.35f : 0.22f)); g.fillRoundedRectangle (rr.expanded (4), rad + 4); }
        g.setGradientFill (juce::ColourGradient (skin.surpA, rr.getX(), 0, skin.surpB, rr.getRight(), 0, false));
        g.fillRoundedRectangle (rr, rad);
        if (over) { g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillRoundedRectangle (rr, rad); }
        // the dice
        const auto f = skin.label (17.0f);
        const auto title = u8 ("SURPRENDS-MOI");
        const float tw = juce::GlyphArrangement::getStringWidth (f, title);
        const float total = 26.0f + 12.0f + tw + 12.0f + 112.0f;
        float x = rr.getCentreX() - total * 0.5f;
        {
            juce::Graphics::ScopedSaveState ss (g);
            const juce::Point<float> c (x + 13.0f, rr.getCentreY());
            g.addTransform (juce::AffineTransform::rotation (diceSpin * juce::MathConstants<float>::twoPi, c.x, c.y));
            const auto d = juce::Rectangle<float> (24.0f, 24.0f).withCentre (c);
            g.setColour (skin.surpInk); g.drawRoundedRectangle (d, 5.0f, 2.2f);
            for (auto pt : { juce::Point<float> (-6, -6), { 6, 6 }, { 0, 0 }, { 6, -6 }, { -6, 6 } }) g.fillEllipse (juce::Rectangle<float> (4, 4).withCentre (c + pt));
        }
        x += 38.0f;
        g.setColour (skin.surpInk); g.setFont (f);
        g.drawText (title, juce::Rectangle<float> (x, rr.getY(), tw + 4, rr.getHeight()), juce::Justification::centredLeft, false);
        x += tw + 12.0f;
        g.setFont (skin.body (10.5f));
        g.drawFittedText (u8 ("sons + rythmes,\nsauf les cadenas"), juce::Rectangle<float> (x, rr.getY(), 112, rr.getHeight()).toNearestInt(), juce::Justification::centredLeft, 2, 1.0f);
    }
    void paintPad (juce::Graphics& g, juce::Rectangle<float> r, int i, const char* name, const char* sub, bool over)
    {
        const bool held = (proc.uiPerfNow.load() & (1 << i)) != 0;
        const auto col = skin.padCols[i];
        auto rr = r.reduced (4).translated (0, held ? 2.0f : 0.0f);
        const float rad = juce::jmin (skin.padR, rr.getHeight() * 0.5f);
        if (held)
        {
            if (! skin.light) { g.setColour (col.withAlpha (0.3f)); g.fillRoundedRectangle (rr.expanded (3), rad + 3); }
            g.setColour (col); g.fillRoundedRectangle (rr, rad);
        }
        else
        {
            g.setColour (skin.padBg); g.fillRoundedRectangle (rr, rad);
            g.setColour (col.withAlpha (over ? 0.9f : 0.35f)); g.drawRoundedRectangle (rr, rad, skin.light ? 2.0f : 1.0f);
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip; clip.addRoundedRectangle (rr, rad); g.reduceClipRegion (clip);
            g.setColour (col); g.fillRect (rr.getX(), rr.getBottom() - 3.0f, rr.getWidth(), 3.0f);
        }
        const auto textCol = held ? (skin.light && col == skin.padCols[2] ? juce::Colours::white : skin.ink) : skin.text;
        auto inner = rr.reduced (12, 8);
        auto top = inner.removeFromTop (inner.getHeight() * 0.58f);
        const auto keyR = juce::Rectangle<float> (20, 18).withPosition (top.getX(), top.getCentreY() - 9.0f);
        g.setColour (held ? skin.ink : col.withAlpha (0.2f)); g.fillRoundedRectangle (keyR, 4);
        g.setColour (held ? col : col); g.setFont (skin.label (11.0f));
        g.drawText (juce::String::charToString ((juce::juce_wchar) liveKeys[i]), keyR, juce::Justification::centred, false);
        g.setColour (textCol); g.setFont (skin.label (14.0f));
        g.drawFittedText (u8 (name), juce::Rectangle<float> (keyR.getRight() + 8, top.getY(), top.getWidth() - 28, top.getHeight()).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
        g.setColour (textCol.withAlpha (0.8f)); g.setFont (skin.body (10.5f));
        g.drawFittedText (u8 (sub), inner.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    }

    juce::Colour layerColour (int l) const
    {
        const juce::Colour c[] = { skin.a1, skin.a2, skin.a3, skin.padCols[2], skin.padCols[3], skin.padCols[4] };
        auto col = c[l];
        if (skin.id == StyleId::NeoSoul) col = col.darker (0.25f);
        if (skin.id == StyleId::Experimental && col == ui::hex (0x111111)) col = ui::hex (0x555555);
        return col;
    }

    void makeCard (int l)
    {
        using namespace ui;
        auto& c = cards[(size_t) l];
        c.r = cardBounds (l);
        const auto name = u8 (proc.def.layerNames[l]);
        const auto col = layerColour (l);

        c.power = std::make_unique<PaintButton> (name);
        c.power->painter = [this, col] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool)
        {
            const auto dot = juce::Rectangle<float> (14, 14).withCentre ({ r.getX() + 11, r.getCentreY() });
            if (on && ! skin.light && skin.id != StyleId::NeoSoul) { g.setColour (col.withAlpha (0.3f)); g.fillEllipse (dot.expanded (4)); }
            g.setColour (on ? col : juce::Colours::transparentBlack);
            if (skin.sharp) g.fillRect (dot); else g.fillEllipse (dot);
            g.setColour (over ? skin.cardText : col);
            if (skin.sharp) g.drawRect (dot, 2.0f); else g.drawEllipse (dot, 2.0f);
        };
        c.power->setClickingTogglesState (true);
        c.power->setTooltip (name + u8 (" : clique sur le rond pour allumer ou éteindre cet instrument."));
        c.power->setBounds (c.r.getX() + 6, c.r.getY() + 8, 24, 28);
        view.addAndMakeVisible (*c.power);
        buttonAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid ("on", l), *c.power));

        c.reroll = std::make_unique<PaintButton> ("reroll");
        c.reroll->painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool down)
        {
            const auto cc = r.getCentre().translated (0, down ? 1.0f : 0.0f);
            juce::Path arc; arc.addCentredArc (cc.x, cc.y, 7, 7, 0, 0.6f, 5.6f, true);
            g.setColour (over ? skin.a1 : skin.cardMuted); g.strokePath (arc, juce::PathStrokeType (1.8f));
            const auto tip = cc.getPointOnCircumference (7, 0.6f);
            juce::Path head; head.addTriangle (tip.x - 4, tip.y - 5, tip.x + 5, tip.y - 2, tip.x - 1, tip.y + 4);
            g.fillPath (head);
        };
        c.reroll->onClick = [this, l] { proc.rerollLayer (l); repaintVariation(); };
        c.reroll->setTooltip (u8 ("↻ : nouveau rythme pour ") + name + u8 (" seulement (les autres ne bougent pas). Tu peux revenir en arrière avec ◀."));
        c.reroll->setBounds (c.r.getRight() - 62, c.r.getY() + 8, 26, 26);
        view.addAndMakeVisible (*c.reroll);

        c.lock = std::make_unique<PaintButton> ("lock");
        c.lock->painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool)
        {
            const auto cc = r.getCentre();
            const auto colr = on ? skin.a1 : (over ? skin.a1.withAlpha (0.8f) : skin.cardMuted);
            const juce::Rectangle<float> body (cc.x - 6, cc.y - 1, 12, 9);
            juce::Path sh; sh.addCentredArc (cc.x + (on ? 0.0f : 3.5f), cc.y - 2, 4, 5, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
            g.setColour (colr); g.strokePath (sh, juce::PathStrokeType (1.8f));
            if (on) g.fillRoundedRectangle (body, 2); else g.drawRoundedRectangle (body, 2, 1.6f);
        };
        c.lock->setClickingTogglesState (true);
        c.lock->setTooltip (u8 ("CADENAS : garde ") + name + u8 (" tel quel. NOUVELLE VARIATION et SURPRENDS-MOI ne le changeront plus."));
        c.lock->setBounds (c.r.getRight() - 34, c.r.getY() + 8, 26, 26);
        view.addAndMakeVisible (*c.lock);
        buttonAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid ("lock", l), *c.lock));

        for (int dir = 0; dir < 2; ++dir)
        {
            auto b = std::make_unique<PaintButton> (dir == 0 ? "prev" : "next");
            b->painter = [this, dir] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
            {
                juce::Path t; const auto cc = r.getCentre();
                if (dir == 0) { t.startNewSubPath (cc.x + 3, cc.y - 7); t.lineTo (cc.x - 4, cc.y); t.lineTo (cc.x + 3, cc.y + 7); }
                else { t.startNewSubPath (cc.x - 3, cc.y - 7); t.lineTo (cc.x + 4, cc.y); t.lineTo (cc.x - 3, cc.y + 7); }
                if (over) { g.setColour (skin.a1.withAlpha (0.15f)); g.fillEllipse (r.reduced (2)); }
                g.setColour (over ? skin.a1 : skin.cardMuted); g.strokePath (t, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            };
            b->onClick = [this, l, dir]
            {
                const int cur = (int) proc.param (pid ("snd", l));
                setParam (pid ("snd", l), (float) ((cur + (dir == 0 ? kSounds - 1 : 1)) % kSounds));
            };
            b->setTooltip (u8 ("Change le son de : ") + name + u8 (" (8 sons au choix)."));
            b->setBounds (dir == 0 ? c.r.getX() + 6 : c.r.getRight() - 34, c.r.getY() + 38, 28, 36);
            view.addAndMakeVisible (*b);
            (dir == 0 ? c.prev : c.next) = std::move (b);
        }

        for (int k = 0; k < 2; ++k)
        {
            auto s = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
            s->getProperties().set ("col", (juce::int64) (k == 0 ? col : skin.a2.withAlpha (skin.id == StyleId::NeoSoul ? 1.0f : 0.95f)).getARGB());
            if (skin.id == StyleId::NeoSoul) s->getProperties().set ("track", (juce::int64) skin.track.getARGB());
            s->setPopupDisplayEnabled (true, true, &view);
            s->setBounds (c.r.getX() + 12 + k * 128, c.r.getY() + 104, 120, 24);
            s->setTooltip (k == 0 ? u8 ("VOLUME de : ") + name : u8 ("DENSITÉ de : ") + name + u8 (" (plus ou moins de notes)."));
            view.addAndMakeVisible (*s);
            const auto id = pid (k == 0 ? "vol" : "den", l);
            sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *s));
            if (auto* prm = proc.apvts.getParameter (id)) s->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
            (k == 0 ? c.vol : c.den) = std::move (s);
        }

        c.chip = std::make_unique<DragChip>();
        c.chip->painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool over, bool busy)
        {
            paintChip (g, r.reduced (1), busy ? u8 ("…") : (u8 ("⠿ ") + (exportMidi ? "MIDI" : "WAV")), over, skin.cardMuted.interpolatedWith (skin.a1, over ? 1.0f : 0.3f));
        };
        c.chip->makeFiles = [this, l] { return juce::StringArray { (exportMidi ? proc.renderMidi (l) : proc.renderWav (l)).getFullPathName() }; };
        c.chip->onClick = [this] { toggleFormat(); };
        c.chip->setTooltip (u8 ("Attrape et glisse dans Ableton : ") + name + u8 (" seul, 8 mesures (stem). Un simple clic choisit WAV (le son) ou MIDI (les notes)."));
        c.chip->setBounds (c.r.getRight() - 78, c.r.getY() + 104, 66, 24);
        view.addAndMakeVisible (*c.chip);
    }

    //==============================================================================
    // static layer (buffered): floor, deco, title, frames, labels, cards
    void paintStatic (juce::Graphics& g)
    {
        using namespace ui;
        paintBackground (g, skin);
        if (deco != nullptr) deco->drawWithin (g, juce::Rectangle<float> (0, 0, (float) W, (float) H), juce::RectanglePlacement::stretchToFit, 1.0f);

        // title, shrunk if it would run into the chord box
        const auto title = u8 (proc.def.title);
        float ts = skin.titleSize;
        const float subW = juce::GlyphArrangement::getStringWidth (skin.label (12.0f), skin.subtitle) + 18.0f;
        while (ts > 36.0f && juce::GlyphArrangement::getStringWidth (skin.title (ts), title) + subW > 500.0f) ts -= 2.0f;
        paintTitle (g, skin, title, { 30, 16, 520, 78 }, ts);

        // hero frame
        const auto hr = heroBounds();
        fillShadowed (g, hr, skin.heroR, skin.heroGlow, {}, false);
        if (! skin.heroGlow.isTransparent()) for (int k = 4; k >= 1; --k) { g.setColour (skin.heroGlow.withAlpha (0.035f)); g.fillRoundedRectangle (hr.expanded ((float) k * 4.0f), skin.heroR + (float) k * 4.0f); }
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip; clip.addRoundedRectangle (hr, skin.heroR); g.reduceClipRegion (clip);
            g.setColour (juce::Colours::black); g.fillRect (hr);
            if (heroArt != nullptr) heroArt->drawWithin (g, hr, juce::RectanglePlacement::stretchToFit, 1.0f);
        }
        g.setColour (skin.heroEdge); g.drawRoundedRectangle (hr, skin.heroR, skin.heroEdgeW);

        // left column labels
        g.setColour (skin.text); g.setFont (skin.section (skin.sectionSize));
        g.drawText (skin.doseTitle, juce::Rectangle<float> (30, 340, 300, 28), juce::Justification::centredLeft, false);
        for (int i = 0; i < numKnobs; ++i)
        {
            g.setColour (skin.brassKnobs ? skin.text : skin.knobCols[i] == hex (0x111111) ? skin.text : skin.knobCols[i]);
            g.setFont (skin.label (10.5f));
            g.drawFittedText (knobNames[(size_t) i], juce::Rectangle<int> (knobX (i) - 12, 490, 82, 16), juce::Justification::centred, 1, 0.75f);
        }

        // instrument cards
        for (int l = 0; l < kLayers; ++l)
        {
            const auto r = cardBounds (l).toFloat();
            fillShadowed (g, r, skin.cardR, skin.cardShadow, skin.cardShadowOff, ! skin.light && skin.cardShadowOff.x == 0.0f && skin.cardShadowOff.y == 0.0f);
            g.setGradientFill (juce::ColourGradient (skin.cardTop, r.getX(), r.getY(), skin.cardBot, r.getRight(), r.getBottom(), false));
            g.fillRoundedRectangle (r, skin.cardR);
            g.setColour (skin.cardEdge); g.drawRoundedRectangle (r.reduced (skin.cardEdgeW * 0.5f), skin.cardR, skin.cardEdgeW);
            if (skin.id == StyleId::Trap) { g.setColour (l == 1 ? skin.a2 : skin.a1); g.fillRect (r.getX(), r.getY(), 3.0f, r.getHeight()); }
            if (skin.id == StyleId::Soul) { g.setColour (skin.a1.withAlpha (0.25f)); g.drawRoundedRectangle (r.reduced (5.0f), juce::jmax (0.0f, skin.cardR - 4.0f), 1.0f); }
            if (! skin.light && skin.id != StyleId::NeoSoul) { g.setColour (juce::Colours::white.withAlpha (0.05f)); g.drawLine (r.getX() + skin.cardR, r.getY() + 1.0f, r.getRight() - skin.cardR, r.getY() + 1.0f, 1.0f); }
            g.setColour (skin.cardText); g.setFont (skin.label (13.0f));
            g.drawFittedText (ui::upper (u8 (proc.def.layerNames[l])), juce::Rectangle<float> (r.getX() + 34, r.getY() + 9, 220, 24).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
        }

        // live box
        const juce::Rectangle<float> pb (30, 548, 1040, 96);
        g.setColour (skin.perfBg); g.fillRoundedRectangle (pb, skin.perfR);
        g.setColour (skin.perfEdge); g.drawRoundedRectangle (pb.reduced (skin.perfEdgeW * 0.5f), skin.perfR, skin.perfEdgeW);
        g.setColour (skin.a1); g.setFont (skin.label (12.0f));
        g.drawText (u8 ("JOUE EN LIVE"), juce::Rectangle<float> (44, 554, 140, 18), juce::Justification::centredLeft, false);
        g.setColour (skin.muted); g.setFont (skin.body (11.0f));
        g.drawText (u8 ("maintiens un pad (souris, touches A Z E R T, ou notes MIDI Do0 à Mi0) : ça part sur le temps, tu lâches, ça revient"),
                    juce::Rectangle<float> (170, 554, 610, 18), juce::Justification::centredLeft, true);
        g.setFont (skin.label (10.0f));
        const juce::Rectangle<float> djl (790, 578, 266, 16);
        g.setColour (skin.a3); g.drawText ("SOURD", djl, juce::Justification::centredLeft, false);
        g.setColour (skin.text); g.drawText ("FILTRE DJ", djl, juce::Justification::centred, false);
        g.setColour (skin.a1); g.drawText ("AIGU", djl, juce::Justification::centredRight, false);
    }

    //==============================================================================
    // dynamic layer: chord, animations, sound names, step bars, help
    void paintDynamic (juce::Graphics& g)
    {
        using namespace ui;
        const bool playing = proc.uiPlaying.load();
        // chord box
        {
            const juce::Rectangle<float> cb (556, 35, 246, 40);
            const float rad = juce::jmin (skin.chordR, 20.0f);
            g.setColour (skin.chordBg); g.fillRoundedRectangle (cb, rad);
            g.setColour (skin.chordEdge); g.drawRoundedRectangle (cb, rad, skin.id == StyleId::NeoSoul ? 2.0f : 1.0f);
            const auto dot = juce::Rectangle<float> (8, 8).withCentre ({ cb.getX() + 16, cb.getCentreY() });
            g.setColour (skin.chordDot.withAlpha (playing ? 0.3f * (0.5f + 0.5f * kickEnv) : 0.0f)); g.fillEllipse (dot.expanded (5));
            g.setColour (skin.chordDot.withAlpha (playing ? 0.6f + 0.4f * kickEnv : 0.35f)); g.fillEllipse (dot);
            g.setColour (skin.chordText); g.setFont (skin.label (14.0f));
            g.drawFittedText (u8 ("écoute : ") + chordName, juce::Rectangle<int> ((int) cb.getX() + 28, (int) cb.getY() + 2, (int) cb.getWidth() - 36, 20), juce::Justification::centredLeft, 1, 0.7f);
            g.setColour (skin.chordText.withAlpha (0.7f)); g.setFont (skin.label (10.0f, false));
            g.drawFittedText (chordSource, juce::Rectangle<int> ((int) cb.getX() + 28, (int) cb.getY() + 21, (int) cb.getWidth() - 36, 15), juce::Justification::centredLeft, 1, 0.7f);
        }

        paintHeroAnimation (g);

        // cards: sound names, step bars, off veil
        const int step = proc.engine.uiStep.load();
        for (int l = 0; l < kLayers; ++l)
        {
            const auto r = cardBounds (l).toFloat();
            const int snd = juce::jlimit (0, kSounds - 1, (int) proc.param (pid ("snd", l)));
            const bool on = proc.param (pid ("on", l)) > 0.5f;
            const auto col = layerColour (l);
            g.setColour (skin.cardText); g.setFont (skin.sound (skin.soundSize));
            g.drawFittedText (u8 (StyleProcessor::soundName (proc.def, l, snd)), juce::Rectangle<float> (r.getX() + 36, r.getY() + 38, r.getWidth() - 72, 22).toNearestInt(), juce::Justification::centred, 1, 0.75f);
            g.setColour (skin.cardMuted); g.setFont (skin.body (11.0f));
            g.drawFittedText (on ? u8 (StyleProcessor::soundDesc (proc.def, l, snd)) + u8 ("  ·  ") + juce::String (snd + 1) + "/" + juce::String (kSounds)
                                 : u8 ("éteint · clique sur le rond pour l'allumer"),
                              juce::Rectangle<float> (r.getX() + 36, r.getY() + 60, r.getWidth() - 72, 16).toNearestInt(), juce::Justification::centred, 1, 0.8f);
            // 16 steps: tall = played in the last bar, the moving cursor shows where the music is
            const uint32_t bits = on ? proc.engine.layerBar[(size_t) l].load() : 0u;
            const float sx = r.getX() + 14.0f, sw = (r.getWidth() - 28.0f - 15.0f * 3.0f) / 16.0f, base = r.getY() + 96.0f;
            const float lv = juce::jlimit (0.0f, 1.0f, proc.engine.layerLevel[(size_t) l].load() * 3.0f);
            for (int k = 0; k < 16; ++k)
            {
                const bool hit = (bits >> k) & 1u;
                const bool cur = playing && k == step;
                const float hgt = hit ? (cur ? 14.0f : 12.0f) : 4.0f;
                const auto br = juce::Rectangle<float> (sx + (float) k * (sw + 3.0f), base - hgt, sw, hgt);
                if (hit && cur && ! skin.light) { g.setColour (col.withAlpha (0.35f * (0.4f + lv))); g.fillRoundedRectangle (br.expanded (2), 3); }
                g.setColour (hit ? (cur ? col.brighter (0.3f) : col.withAlpha (playing ? 0.85f : 0.55f)) : (cur ? skin.cardMuted : skin.track));
                g.fillRoundedRectangle (br, skin.sharp ? 0.0f : 2.0f);
            }
            if (! on)
            {
                g.setColour (skin.cardBot.withAlpha (1.0f).withAlpha (0.45f));
                g.fillRoundedRectangle (r.withTrimmedLeft (32).withTrimmedTop (36).reduced (2), skin.cardR);
            }
        }

        // help bar
        const juce::Rectangle<float> hb (30, 736, 1040, 30);
        const float hr = juce::jmin (skin.pillR, 10.0f);
        g.setColour (skin.helpBg); g.fillRoundedRectangle (hb, hr);
        g.setColour (skin.helpEdge); g.drawRoundedRectangle (hb, hr, 1.0f);
        g.setColour (skin.helpText); g.setFont (skin.body (12.0f));
        g.drawFittedText (help, hb.toNearestInt().reduced (14, 2), juce::Justification::centredLeft, 2, 0.85f);

        // Botanica / Grains glitch flash (stutter moments)
        if ((skin.id == StyleId::Botanica || skin.id == StyleId::Grains) && flash > 0.01f)
        {
            for (int i = 0; i < 4; ++i)
            {
                g.setColour ((i & 1 ? skin.a2 : skin.a3).withAlpha (0.18f * flash));
                g.fillRect (0.0f, rng.nextFloat() * (float) H, (float) W, 2.0f + rng.nextFloat() * 5.0f);
            }
        }
    }

    // the illustration moves with the music
    void paintHeroAnimation (juce::Graphics& g)
    {
        using namespace ui;
        const auto hr = heroBounds();
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip; clip.addRoundedRectangle (hr, skin.heroR); g.reduceClipRegion (clip);
        auto P = [&] (float x, float y) { return juce::Point<float> (hr.getX() + x, hr.getY() + y); };
        const bool playing = proc.uiPlaying.load();
        const float k = kickEnv, sn = snareEnv;
        auto glowAt = [&] (juce::Point<float> c, float rad, juce::Colour col, float a)
        {
            if (a <= 0.005f) return;
            g.setGradientFill (juce::ColourGradient (col.withAlpha (a), c.x, c.y, col.withAlpha (0.0f), c.x + rad, c.y, true));
            g.fillEllipse (juce::Rectangle<float> (rad * 2, rad * 2).withCentre (c));
        };
        auto ring = [&] (juce::Point<float> c, float rad, juce::Colour col, float a, float th)
        {
            if (a <= 0.005f) return;
            g.setColour (col.withAlpha (a)); g.drawEllipse (juce::Rectangle<float> (rad * 2, rad * 2).withCentre (c), th);
        };
        auto sweepLines = [&] (juce::Point<float> c, float rad, int n, juce::Colour col, float a)
        {
            for (int i = 0; i < n; ++i)
            {
                const float an = spin + (float) i * juce::MathConstants<float>::twoPi / (float) n;
                juce::Path p; p.addCentredArc (c.x, c.y, rad, rad, 0, an, an + 0.5f, true);
                g.setColour (col.withAlpha (a)); g.strokePath (p, juce::PathStrokeType (1.5f));
            }
        };
        switch (skin.id)
        {
            case StyleId::Botanica:
            {
                const auto c = P (150, 150);
                glowAt (c, 30.0f + 30.0f * k, skin.a1, 0.15f + 0.5f * k);
                ring (c, 34.0f + 50.0f * (1.0f - k), skin.a1, 0.5f * k, 1.5f);
                ring (c, 52.0f + 80.0f * (1.0f - k), skin.a2, 0.3f * k, 1.0f);
                for (auto pt : { P (70, 120), P (232, 112), P (96, 210), P (214, 214), P (150, 44) }) glowAt (pt, 10.0f, skin.a1, 0.6f * k);
                glowAt (P (58, 74), 8.0f, skin.a3, 0.7f * sn); glowAt (P (254, 66), 8.0f, skin.a3, 0.7f * sn);
                break;
            }
            case StyleId::WestCoast:
                glowAt (P (150, 132), 95.0f + 12.0f * k, hex (0xffd08a), 0.12f + 0.3f * k);
                for (int i = 0; i < 6; ++i) glowAt (P (40.0f + 44.0f * (float) i, 200.0f + 6.0f * std::sin (phase * 2.0f + (float) i)), 6.0f, skin.a1, 0.4f * sn);
                break;
            case StyleId::Rnb:
            {
                glowAt (P (200, 70), 60.0f + 14.0f * k, skin.a3, 0.12f + 0.3f * k);
                for (int w = 0; w < 3; ++w)
                {
                    juce::Path p; const float y0 = 160.0f + (float) w * 18.0f;
                    for (int i = 0; i <= 60; ++i)
                    {
                        const float x = (float) i * 5.0f;
                        const float y = y0 + std::sin (x * 0.03f + phase * (1.2f + 0.3f * (float) w)) * (8.0f + 6.0f * k);
                        if (i == 0) p.startNewSubPath (P (x, y)); else p.lineTo (P (x, y));
                    }
                    g.setColour (skin.a2.withAlpha (0.35f - 0.08f * (float) w)); g.strokePath (p, juce::PathStrokeType (1.4f));
                }
                break;
            }
            case StyleId::NeoSoul:
            {
                const auto c = P (128, 116);
                sweepLines (c, 70.0f, 3, juce::Colours::white, playing ? 0.18f : 0.08f);
                sweepLines (c, 52.0f, 2, juce::Colours::white, playing ? 0.12f : 0.05f);
                glowAt (c, 30.0f, hex (0xffb347), 0.35f * k);
                // VU needles
                for (int v = 0; v < 2; ++v)
                {
                    const float lvl = juce::jlimit (0.0f, 1.0f, proc.engine.layerLevel[(size_t) v].load() * 3.0f);
                    const auto base = P (250.0f + 0.0f * (float) v, 60.0f + 80.0f * (float) v);
                    glowAt (base, 14.0f, hex (0xffb347), 0.25f + 0.4f * lvl);
                }
                break;
            }
            case StyleId::Trap:
            {
                juce::Path p;
                for (int i = 0; i <= 140; ++i)
                {
                    const float x = 10.0f + (float) i * 2.0f, t = (float) i / 140.0f;
                    const float y = 115.0f - std::sin (t * 20.0f * (1.0f - 0.45f * t) - phase * 3.0f) * std::exp (-t * 2.0f) * (30.0f + 60.0f * k);
                    if (i == 0) p.startNewSubPath (P (x, y)); else p.lineTo (P (x, y));
                }
                g.setColour (skin.a1.withAlpha (0.2f + 0.3f * k)); g.strokePath (p, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (juce::Colours::white.withAlpha (0.5f + 0.5f * k)); g.strokePath (p, juce::PathStrokeType (1.6f));
                if (sn > 0.05f) { g.setColour (skin.a2.withAlpha (0.25f * sn)); g.fillRect (hr.withHeight (3.0f).withY (hr.getY() + 115.0f - 1.5f)); }
                break;
            }
            case StyleId::Funk:
            {
                const auto c = P (150, 70);
                for (int i = 0; i < 8; ++i)
                {
                    const float an = spin * 0.6f + (float) i * juce::MathConstants<float>::twoPi / 8.0f;
                    juce::Path beam; beam.startNewSubPath (c);
                    beam.lineTo (c + juce::Point<float> (std::cos (an - 0.06f), std::sin (an - 0.06f)) * 320.0f);
                    beam.lineTo (c + juce::Point<float> (std::cos (an + 0.06f), std::sin (an + 0.06f)) * 320.0f); beam.closeSubPath();
                    g.setColour ((i & 1 ? skin.a2 : skin.text).withAlpha (playing ? 0.08f + 0.12f * k : 0.04f)); g.fillPath (beam);
                }
                for (int i = 0; i < 10; ++i)
                {
                    const float an = spin * 1.3f + (float) i * 0.63f;
                    glowAt (P (150.0f + std::cos (an) * 120.0f, 130.0f + std::sin (an * 1.7f) * 80.0f), 6.0f, skin.a2, 0.7f * sn);
                }
                break;
            }
            case StyleId::Soul:
            {
                const auto c = P (150, 115);
                sweepLines (c, 92.0f, 3, juce::Colours::white, playing ? 0.15f : 0.06f);
                sweepLines (c, 72.0f, 2, juce::Colours::white, playing ? 0.1f : 0.04f);
                glowAt (c, 40.0f, skin.a1, 0.3f * k);
                break;
            }
            case StyleId::Experimental:
            {
                const float chaos = proc.param ("m0");
                juce::Path p;
                for (int i = 0; i <= 300; ++i)
                {
                    const float t = (float) i / 300.0f * juce::MathConstants<float>::twoPi;
                    const float x = 150.0f + std::sin (t * (3.0f + chaos * 2.0f) + phase * 0.7f) * (110.0f + 10.0f * k);
                    const float y = 115.0f + std::sin (t * (2.0f + chaos) + phase * 0.4f) * (85.0f + 8.0f * sn);
                    if (i == 0) p.startNewSubPath (P (x, y)); else p.lineTo (P (x, y));
                }
                g.setColour (skin.a2.withAlpha (0.55f)); g.strokePath (p, juce::PathStrokeType (1.4f));
                if (k > 0.05f) { g.setColour (skin.a1); g.fillRect (juce::Rectangle<float> (10.0f + 10.0f * k, 10.0f + 10.0f * k).withCentre (P (270, 22))); }
                break;
            }
            case StyleId::Grains:
            {
                for (auto& s : sparks)
                {
                    g.setColour (s.c.withAlpha (juce::jlimit (0.0f, 1.0f, s.life)));
                    g.fillEllipse (juce::Rectangle<float> (3.0f, 3.0f).withCentre (P (s.x, s.y)));
                }
                glowAt (P (150, 115), 40.0f, skin.a1, 0.25f * k);
                break;
            }
        }
    }

    void timerCallback() override
    {
        phase += juce::MathConstants<float>::twoPi * 0.5f / 30.0f;
        if (phase > 1000.0f) phase = 0.0f;
        const bool playing = proc.uiPlaying.load();
        if (playing) spin += 0.06f;
        const int dv = (int) proc.param ("dose");
        if (dv != lastDose) { lastDose = dv; for (int i = 0; i < 3; ++i) dose[(size_t) i]->setToggleState (i == dv, juce::dontSendNotification); }
        if (proc.engine.flash.exchange (0.0f) > 0.5f) flash = 1.0f; else flash *= 0.8f;
        if (proc.engine.kickHit.exchange (0.0f) > 0.5f) kickEnv = 1.0f; else kickEnv *= 0.82f;
        if (proc.engine.snareHit.exchange (0.0f) > 0.5f)
        {
            snareEnv = 1.0f;
            if (skin.id == StyleId::Grains)
                for (int i = 0; i < 26; ++i)
                {
                    const float an = rng.nextFloat() * juce::MathConstants<float>::twoPi, sp = 2.0f + rng.nextFloat() * 6.0f;
                    const juce::Colour cols[] = { skin.a1, skin.a2, skin.a3, skin.text };
                    sparks.push_back ({ 150.0f, 115.0f, std::cos (an) * sp, std::sin (an) * sp, 1.0f, cols[i % 4] });
                }
        }
        else snareEnv *= 0.8f;
        for (auto& s : sparks) { s.x += s.vx; s.y += s.vy; s.vx *= 0.95f; s.vy *= 0.95f; s.life -= 0.04f; }
        sparks.erase (std::remove_if (sparks.begin(), sparks.end(), [] (const Spark& s) { return s.life <= 0.0f; }), sparks.end());
        if (sparks.size() > 300) sparks.erase (sparks.begin(), sparks.begin() + 100);
        diceSpin = diceSpin > 0.01f ? diceSpin * 0.85f : 0.0f;
        heartBeat = heartBeat > 0.01f ? heartBeat * 0.93f : 0.0f;
        if (diceSpin > 0.0f) surprise.repaint();
        if (heartBeat > 0.0f || diceSpin > 0.0f) keep.repaint();

        const int perf = proc.uiPerfNow.load();
        if (perf != lastPerfShown) { lastPerfShown = perf; for (auto& p : pads) p.repaint(); }

        const int src = proc.uiSource.load();
        chordName = StyleProcessor::chordName (proc.uiMask.load(), proc.uiRoot.load());
        chordSource = src == 1 ? u8 ("via MIDI") : src == 2 ? u8 ("via Supernova") : u8 ("joue des accords sur la piste !");

        juce::String h;
        if (auto* c = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse())
            for (auto* p = c; p != nullptr && p != this; p = p->getParentComponent())
                if (auto* tc = dynamic_cast<juce::TooltipClient*> (p)) { h = tc->getTooltip(); if (h.isNotEmpty()) break; }
        help = h.isNotEmpty() ? h : helpDefault();
        overlay.repaint();
        if (play.getToggleState() || (varTick % 15 == 0)) play.repaint();
        if (++varTick % 8 == 0) repaintVariation();   // the host can change the seeds too (undo, automation)
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StyleEditor)
};

inline juce::AudioProcessorEditor* StyleProcessor::createEditor() { return new StyleEditor (*this); }
} // namespace tstyle
