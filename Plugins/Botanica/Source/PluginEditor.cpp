#include "PluginEditor.h"

namespace
{
const juce::Colour cBg (0xff08110a), cLime (0xffb6ff4a), cMagenta (0xffff3dbb), cCyan (0xff3df5ff),
                   cText (0xffe6f2d8), cMuted (0xff7fa86a), cMoss (0xff3d6a36), cPaper (0xffe8e4d2), cBark (0xff2f5a2a);
constexpr int W = 1000, H = 640;

juce::String u8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

juce::Font serif (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions ("Georgia", h, juce::Font::italic | (bold ? juce::Font::bold : 0)));
}
juce::Font mono (float h) { return juce::Font (juce::FontOptions ("Courier New", h, juce::Font::bold)); }
juce::Font sans (float h, bool bold = false) { return juce::Font (juce::FontOptions().withHeight (h).withStyle (bold ? "Bold" : "Regular")); }

void fillRotatedEllipse (juce::Graphics& g, float cx, float cy, float rx, float ry, float deg, juce::Colour c)
{
    juce::Path p;
    p.addEllipse (cx - rx, cy - ry, rx * 2.0f, ry * 2.0f);
    p.applyTransform (juce::AffineTransform::rotation (juce::degreesToRadians (deg), cx, cy));
    g.setColour (c);
    g.fillPath (p);
}

void drawPlant (juce::Graphics& g)
{
    juce::Path stem;
    stem.startNewSubPath (145, 330);
    stem.cubicTo (143, 250, 145, 160, 155, 50);
    g.setColour (cBark);
    g.strokePath (stem, juce::PathStrokeType (3.0f));
    fillRotatedEllipse (g, 112, 240, 22, 58, -40, juce::Colour (0xff5f9f45));
    fillRotatedEllipse (g, 182, 208, 22, 56, 38, juce::Colour (0xff3f7a35));
    fillRotatedEllipse (g, 118, 145, 18, 46, -35, juce::Colour (0xff8fcf4a));
    fillRotatedEllipse (g, 182, 118, 17, 44, 35, juce::Colour (0xff5f9f45));
    fillRotatedEllipse (g, 155, 52, 14, 30, 0, juce::Colour (0xff8fcf4a));
}

// text drawn three times (magenta / cyan / main) = RGB split
void glitchText (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour main, float split, juce::Justification j)
{
    g.setFont (f);
    g.setColour (cMagenta.withAlpha (0.75f)); g.drawText (t, r.translated (-split, 0), j, false);
    g.setColour (cCyan.withAlpha (0.7f));     g.drawText (t, r.translated (split, split * 0.5f), j, false);
    g.setColour (main);                       g.drawText (t, r, j, false);
}

void dashedRoundRect (juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour c)
{
    juce::Path p; p.addRoundedRectangle (r, radius);
    juce::Path d; const float dashes[] = { 5.0f, 4.0f };
    juce::PathStrokeType (1.2f).createDashedStroke (d, p, dashes, 2);
    g.setColour (c); g.fillPath (d);
}

struct Species { const char* name; const char* latin; const char* desc; bool glitch; };
const Species speciesInfo[6] = {
    { "Batterie", "percussio lignea",   "bois + snare cass\xc3\xa9" "e",      false },
    { "Basse",    "wobbulus profundus", "wobble ronde et grasse",            false },
    { "Kalimba",  "kalimba silvestris", "kalimba qui suit tes accords",      false },
    { "Souffle",  "flauta ventosa",     "nappes de souffle",                 false },
    { "Glitch",   "st-st-stutter.dgtl", "coupures, son d\xc3\xa9" "grad\xc3\xa9", true },
    { "Nature",   "aqua et avis",       "pluie, gouttes, oiseaux",           false } };
const char* speciesIds[6] = { "drums", "bass", "kalimba", "souffle", "glitchOn", "nature" };

const juce::Rectangle<float> cardArea (44, 136, 290, 420);
juce::Rectangle<int> doseBounds (int i)    { return { 364 + i * 200, 174, 190, 58 }; }
juce::Rectangle<int> speciesBounds (int i) { return { 364 + (i % 3) * 200, 288 + (i / 3) * 80, 190, 70 }; }
juce::Rectangle<int> knobBounds (int i)    { return { 364 + i * 78, 448, 62, 62 }; }
const juce::Rectangle<int> playBounds (756, 458, 200, 58);
} // namespace

//==============================================================================
void botui::KnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto col = juce::Colour ((juce::uint32) (juce::int64) s.getProperties().getWithDefault ("col", (juce::int64) 0xffb6ff4a));
    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (5.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    // glow
    g.setColour (col.withAlpha (0.12f));
    g.fillEllipse (juce::Rectangle<float> (r * 2.5f, r * 2.5f).withCentre (c));
    // body
    juce::ColourGradient body (col.interpolatedWith (juce::Colours::black, 0.62f), c.x - r * 0.3f, c.y - r * 0.4f,
                               juce::Colour (0xff0a0f0a), c.x + r, c.y + r, true);
    g.setGradientFill (body);
    g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    g.setColour (col.withAlpha (0.55f));
    g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c), 2.5f);
    // value arc
    const float ang = a0 + pos * (a1 - a0);
    juce::Path arc; arc.addCentredArc (c.x, c.y, r + 5.0f, r + 5.0f, 0.0f, a0, ang, true);
    g.setColour (col);
    g.strokePath (arc, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // pixel indicator
    const float pr = r - 9.0f;
    const auto p = c.getPointOnCircumference (pr, ang);
    g.fillRect (juce::Rectangle<float> (7.0f, 7.0f).withCentre (p));
    if (s.isMouseOverOrDragging())
    {
        g.setColour (cText.withAlpha (0.3f));
        g.drawEllipse (juce::Rectangle<float> (r * 2.0f + 4.0f, r * 2.0f + 4.0f).withCentre (c), 1.0f);
    }
}

//==============================================================================
BotanicaEditor::BotanicaEditor (BotanicaProcessor& p) : juce::AudioProcessorEditor (p), audioProcessor (p)
{
    addAndMakeVisible (view);
    view.setBounds (0, 0, W, H);

    background.fn = [this] (juce::Graphics& g) { paintBackground (g); };
    background.setBounds (0, 0, W, H);
    background.setBufferedToImage (true);
    background.setInterceptsMouseClicks (false, false);
    view.addAndMakeVisible (background);

    // ---- dose: une graine / une pousse / une forêt
    const char* doseNames[3] = { "une graine", "une pousse", "une for\xc3\xaat" };
    for (int i = 0; i < 3; ++i)
    {
        auto b = std::make_unique<botui::PaintButton> (u8 (doseNames[i]));
        const juce::String label = u8 (doseNames[i]);
        b->painter = [i, label] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool)
        {
            const auto pill = r.reduced (5.0f, 2.0f);
            const float rad = pill.getHeight() * 0.5f;
            if (on)
            {
                g.setColour (cMagenta); g.fillRoundedRectangle (pill.translated (3, 0), rad);
                g.setColour (cCyan);    g.fillRoundedRectangle (pill.translated (-3, 0), rad);
                g.setColour (cLime);    g.fillRoundedRectangle (pill, rad);
            }
            else
            {
                g.setColour (juce::Colour (0xb30a180c)); g.fillRoundedRectangle (pill, rad);
                g.setColour (over ? cLime.withAlpha (0.6f) : cMoss); g.drawRoundedRectangle (pill, rad, 1.2f);
            }
            const auto ink = on ? cBg : juce::Colour (0xffcfe3bd);
            // icon
            const float ix = pill.getX() + 34.0f, iy = pill.getCentreY();
            if (i == 0) { g.setColour (juce::Colour (0xffc98a55)); g.fillEllipse (ix - 5, iy - 4, 10, 12); }
            else if (i == 1)
            {
                g.setColour (on ? cBg : cLime); g.fillRect (ix - 1.0f, iy - 4.0f, 2.0f, 13.0f);
                g.fillRect (ix - 9.0f, iy - 7.0f, 6.0f, 5.0f); g.fillRect (ix + 3.0f, iy - 10.0f, 6.0f, 5.0f);
            }
            else
            {
                g.setColour (juce::Colour (0xff8a6a4a)); g.fillRect (ix - 1.0f, iy + 1.0f, 2.0f, 9.0f);
                g.setColour (juce::Colour (0xff5f9f45)); g.fillEllipse (ix - 8, iy - 12, 16, 15);
            }
            g.setColour (ink);
            g.setFont (sans (15.0f, true));
            g.drawText (label, pill.withTrimmedLeft (52.0f), juce::Justification::centredLeft, false);
        };
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { setDose (i); };
        b->setBounds (doseBounds (i));
        b->setTitle (label);
        view.addAndMakeVisible (*b);
        doseButtons[(size_t) i] = std::move (b);
    }

    // ---- the six species (layers)
    for (int i = 0; i < 6; ++i)
    {
        const auto info = speciesInfo[i];
        auto b = std::make_unique<botui::PaintButton> (info.name);
        b->painter = [info] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool)
        {
            const auto box = r.reduced (1.0f);
            const auto accent = info.glitch ? cMagenta : cLime;
            if (on)
            {
                g.setColour (info.glitch ? juce::Colour (0xd9280c24) : juce::Colour (0xd9122412));
                g.fillRoundedRectangle (box, 10.0f);
                g.setColour (over ? accent.withAlpha (0.8f) : (info.glitch ? juce::Colour (0xff6a2a5a) : cMoss));
                g.drawRoundedRectangle (box, 10.0f, 1.2f);
                g.setColour (accent);
                g.fillRect (box.getX(), box.getY() + 8.0f, 3.0f, box.getHeight() - 16.0f);
            }
            else dashedRoundRect (g, box, 10.0f, over ? cLime.withAlpha (0.6f) : cMoss);

            auto t = box.reduced (14.0f, 8.0f);
            g.setColour (on ? cText : juce::Colour (0xff6f8a62));
            g.setFont (sans (15.0f, true));
            g.drawText (u8 (info.name), t.removeFromTop (19.0f), juce::Justification::centredLeft, false);
            if (on)
            {
                g.setColour (accent);
                g.setFont (info.glitch ? mono (16.0f) : serif (16.0f));
                g.drawText (u8 (info.latin), t.removeFromTop (20.0f), juce::Justification::centredLeft, false);
                g.setColour (info.glitch ? juce::Colour (0xffc99abb) : juce::Colour (0xff9bb88a));
                g.setFont (sans (12.0f));
                g.drawText (u8 (info.desc), t, juce::Justification::centredLeft, false);
            }
            else
            {
                g.setFont (serif (16.0f));
                g.drawText ("en dormance", t.removeFromTop (20.0f), juce::Justification::centredLeft, false);
                g.setFont (sans (12.0f));
                g.drawText (u8 ("\xc3\xa9teint \xc2\xb7 clique pour r\xc3\xa9veiller"), t, juce::Justification::centredLeft, false);
            }
        };
        b->setClickingTogglesState (true);
        b->setBounds (speciesBounds (i));
        b->setTitle (u8 (info.name));
        view.addAndMakeVisible (*b);
        buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, speciesIds[i], *b));
        species[(size_t) i] = std::move (b);
    }

    // ---- knobs
    const char* knobIds[4] = { "mousse", "glitch", "wobble", "volume" };
    const juce::uint32 knobCols[4] = { 0xffb6ff4a, 0xffff3dbb, 0xff3df5ff, 0xffe6f2d8 };
    for (int i = 0; i < 4; ++i)
    {
        auto k = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
        k->setLookAndFeel (&knobLook);
        k->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        k->getProperties().set ("col", (juce::int64) knobCols[i]);
        k->setPopupDisplayEnabled (true, true, &view);
        k->setBounds (knobBounds (i));
        view.addAndMakeVisible (*k);
        sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, knobIds[i], *k));
        if (auto* prm = p.apvts.getParameter (knobIds[i])) k->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
        knobs[(size_t) i] = std::move (k);
    }

    // ---- play
    playButton.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool down)
    {
        const auto pill = r.reduced (6.0f, 1.0f).translated (0.0f, down ? 1.0f : 0.0f);
        const float rad = pill.getHeight() * 0.5f;
        const float wob = on ? 2.0f * std::sin (phase * 3.0f) : 0.0f;
        g.setColour (cLime.withAlpha (on ? 0.25f + 0.15f * std::sin (phase * 2.0f) : (over ? 0.25f : 0.15f)));
        g.fillRoundedRectangle (pill.expanded (6.0f), rad + 6.0f);
        g.setColour (cMagenta); g.fillRoundedRectangle (pill.translated (4.0f + wob, 0), rad);
        g.setColour (cCyan);    g.fillRoundedRectangle (pill.translated (-4.0f - wob, 0), rad);
        g.setColour (cLime);    g.fillRoundedRectangle (pill, rad);
        g.setColour (cBg);
        g.setFont (serif (23.0f, true));
        g.drawText (on ? u8 ("\xc3\x87" "a pousse\xe2\x80\xa6") : juce::String ("Faire pousser"), pill, juce::Justification::centred, false);
    };
    playButton.setClickingTogglesState (true);
    playButton.setBounds (playBounds);
    playButton.setTooltip (u8 ("Joue Botanica sans lancer Ableton. Quand Ableton joue, Botanica joue tout seul avec lui."));
    view.addAndMakeVisible (playButton);
    buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "play", playButton));

    overlay.fn = [this] (juce::Graphics& g) { paintOverlay (g); };
    overlay.setBounds (0, 0, W, H);
    overlay.setInterceptsMouseClicks (false, false);
    view.addAndMakeVisible (overlay);

    scan.fn = [this] (juce::Graphics& g) { paintScanlines (g); };
    scan.setBounds (0, 0, W, H);
    scan.setInterceptsMouseClicks (false, false);
    scan.setBufferedToImage (true);
    view.addAndMakeVisible (scan);

    setResizable (true, true);
    setResizeLimits (600, 384, 1500, 960);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    setSize (900, 576);
    startTimerHz (30);
}

BotanicaEditor::~BotanicaEditor()
{
    stopTimer();
    for (auto& k : knobs) if (k) k->setLookAndFeel (nullptr);
}

void BotanicaEditor::resized()
{
    view.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W));
}

void BotanicaEditor::setDose (int d)
{
    if (auto* prm = audioProcessor.apvts.getParameter ("dose"))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) d));
        prm->endChangeGesture();
    }
}

void BotanicaEditor::timerCallback()
{
    phase += 1.0f / 30.0f * juce::MathConstants<float>::twoPi * 0.5f;
    if (phase > 1000.0f) phase = 0.0f;

    const int dose = (int) audioProcessor.apvts.getRawParameterValue ("dose")->load();
    if (dose != lastDose)
    {
        lastDose = dose;
        for (int i = 0; i < 3; ++i) doseButtons[(size_t) i]->setToggleState (i == dose, juce::dontSendNotification);
    }

    if (audioProcessor.engine.stutterFlash.exchange (0.0f) > 0.5f) flash = 1.0f;
    else flash *= 0.82f;

    const int src = audioProcessor.uiSource.load();
    const auto name = BotanicaProcessor::chordName (audioProcessor.uiMask.load(), audioProcessor.uiRoot.load());
    chordText = u8 ("\xc3\xa9" "coute : ") + name
              + (src == 1 ? u8 ("  \xc2\xb7  via MIDI") : src == 2 ? u8 ("  \xc2\xb7  via Supernova") : u8 ("  \xc2\xb7  joue des accords !"));

    const bool playing = audioProcessor.uiPlaying.load();
    if (flash > 0.01f || chordText != lastChordText || playing) overlay.repaint();
    lastChordText = chordText;
    if (playButton.getToggleState()) playButton.repaint();
}

//==============================================================================
void BotanicaEditor::paintBackground (juce::Graphics& g)
{
    g.fillAll (cBg);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d3b1c), 220, 380, cBg.withAlpha (0.0f), 740, 380, true));
    g.fillRect (0, 0, W, H);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a1236), 850, 95, cBg.withAlpha (0.0f), 1270, 95, true));
    g.fillRect (0, 0, W, H);

    // vine on the right
    juce::Path vine;
    vine.startNewSubPath (960, -10);
    vine.cubicTo (930, 80, 950, 160, 920, 250);
    vine.cubicTo (900, 310, 930, 360, 910, 420);
    g.setColour (cBark); g.strokePath (vine, juce::PathStrokeType (3.0f));
    fillRotatedEllipse (g, 935, 80, 14, 34, 35, juce::Colour (0xff3f7a35));
    fillRotatedEllipse (g, 948, 160, 13, 30, -30, juce::Colour (0xff5f9f45));
    fillRotatedEllipse (g, 912, 240, 12, 28, 40, juce::Colour (0xff3f7a35));
    // pixels "eating" the plants
    g.setColour (cLime); g.fillRect (928, 300, 10, 10);
    g.setColour (cMagenta); g.fillRect (940, 310, 6, 6);
    g.setColour (cLime.withAlpha (0.6f)); g.fillRect (918, 322, 8, 8);
    g.setColour (cLime.withAlpha (0.5f)); g.fillRect (40, 590, 14, 14);
    g.setColour (cCyan.withAlpha (0.7f)); g.fillRect (58, 604, 8, 8);
    g.setColour (cMagenta.withAlpha (0.6f)); g.fillRect (600, 28, 120, 3);
    g.setColour (cCyan.withAlpha (0.6f)); g.fillRect (640, 34, 60, 2);
    g.setColour (cLime);
    for (auto pt : { juce::Point<float> (300, 610), { 470, 20 }, { 860, 560 }, { 690, 600 }, { 345, 120 } }) g.fillEllipse (pt.x - 2, pt.y - 2, 4, 4);

    // title "Botanica" with RGB split and a sliced band
    const juce::Rectangle<float> title (44, 18, 440, 86);
    glitchText (g, "Botanica", title, serif (76.0f, true), juce::Colour (0xffeaf7d6), 4.0f, juce::Justification::centredLeft);
    {
        const juce::Rectangle<int> band (140, 62, 160, 9);
        g.setColour (cBg); g.fillRect (band);
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (band.translated (16, 0));
        g.setColour (cLime); g.setFont (serif (76.0f, true));
        g.drawText ("Botanica", title.translated (16, 0), juce::Justification::centredLeft, false);
    }
    g.setFont (mono (16.0f));
    g.setColour (cMuted);
    g.drawText (u8 ("TCHISKIBIDI_STYLE  \xc2\xb7  herbier.glitch"), juce::Rectangle<float> (480, 30, 476, 22), juce::Justification::centredRight, false);

    // herbarium card, slightly turned
    {
        juce::Graphics::ScopedSaveState s (g);
        g.addTransform (juce::AffineTransform::rotation (juce::degreesToRadians (-2.0f), cardArea.getCentreX(), cardArea.getCentreY()));
        g.addTransform (juce::AffineTransform::translation (cardArea.getX(), cardArea.getY()));
        const juce::Rectangle<float> card (0, 0, cardArea.getWidth(), cardArea.getHeight());
        g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (card.translated (0, 14).expanded (4), 8.0f);
        g.setColour (cMagenta.withAlpha (0.55f)); g.fillRoundedRectangle (card.translated (6, 0), 4.0f);
        g.setColour (cCyan.withAlpha (0.45f));    g.fillRoundedRectangle (card.translated (-6, 0), 4.0f);
        g.setColour (cPaper); g.fillRoundedRectangle (card, 4.0f);

        // plant cut in bands, some of them shifted (glitch)
        struct Band { float y, h, dx; bool tint; };
        const Band bands[] = { { 0, 120, 0, false }, { 120, 26, 22, true }, { 146, 70, 0, false }, { 216, 16, -18, false }, { 232, 108, 0, false } };
        for (auto& b : bands)
        {
            juce::Graphics::ScopedSaveState s2 (g);
            g.reduceClipRegion (juce::Rectangle<float> (0, b.y, card.getWidth(), b.h).toNearestInt());
            g.addTransform (juce::AffineTransform::translation (b.dx, 0));
            drawPlant (g);
            if (b.tint) { g.setColour (cMagenta.withAlpha (0.25f)); g.fillRect (juce::Rectangle<float> (-30, b.y, card.getWidth() + 60, b.h)); }
        }
        g.setColour (cMagenta.withAlpha (0.6f)); g.fillRect (0.0f, 126.0f, card.getWidth(), 3.0f);
        g.setColour (cCyan.withAlpha (0.8f));    g.fillRect (0.0f, 222.0f, card.getWidth(), 2.0f);
        const struct { float x, y, s; juce::uint32 c; } px[] = { { 160, 34, 10, 0xff8fcf4a }, { 170, 26, 8, 0xffb6ff4a }, { 178, 20, 6, 0xffff3dbb },
                                                                 { 186, 14, 4, 0xff3df5ff }, { 66, 270, 8, 0xff5f9f45 }, { 56, 280, 6, 0xff8fcf4a } };
        for (auto& q : px) { g.setColour (juce::Colour (q.c)); g.fillRect (q.x, q.y, q.s, q.s); }

        // tape
        {
            juce::Graphics::ScopedSaveState s3 (g);
            g.addTransform (juce::AffineTransform::rotation (juce::degreesToRadians (3.0f), 142, 2));
            g.setColour (cLime.withAlpha (0.55f)); g.fillRect (100.0f, -10.0f, 84.0f, 24.0f);
        }
        g.setColour (juce::Colour (0xffb9b398)); g.drawHorizontalLine (380, 16.0f, card.getWidth() - 16.0f);
        g.setColour (juce::Colour (0xff3d4a33)); g.setFont (serif (15.0f));
        g.drawText (u8 ("Specimen n\xc2\xb0 07 \xc2\xb7 kalimba silvestris"), juce::Rectangle<float> (16, 386, 210, 22), juce::Justification::centredLeft, false);
        g.setColour (juce::Colour (0xffc4207f)); g.setFont (mono (14.0f));
        g.drawText ("[CORRUPT]", juce::Rectangle<float> (180, 386, card.getWidth() - 196, 22), juce::Justification::centredRight, false);
    }

    // section titles
    auto section = [&g] (float y, const juce::String& t, const juce::String& hint)
    {
        g.setColour (cText); g.setFont (serif (23.0f));
        g.drawText (t, juce::Rectangle<float> (364, y, 300, 30), juce::Justification::centredLeft, false);
        g.setColour (cMuted); g.setFont (mono (15.0f));
        g.drawText (hint, juce::Rectangle<float> (364 + juce::GlyphArrangement::getStringWidth (serif (23.0f), t) + 14.0f, y + 3, 300, 30), juce::Justification::centredLeft, false);
    };
    section (138, "Combien de nature ?", "// dose");
    section (252, u8 ("Les esp\xc3\xa8" "ces du jardin"), u8 ("// clique pour r\xc3\xa9veiller"));

    // knob labels
    const char* names[4] = { "MOUSSE", "GLITCH", "WOBBLE", "VOLUME" };
    const juce::uint32 cols[4] = { 0xffb6ff4a, 0xffff3dbb, 0xff3df5ff, 0xffe6f2d8 };
    g.setFont (mono (14.0f));
    for (int i = 0; i < 4; ++i)
    {
        g.setColour (juce::Colour (cols[i]));
        g.drawText (names[i], knobBounds (i).withY (512).withHeight (18).expanded (8, 0), juce::Justification::centred, false);
    }

    // how to use it, in two lines
    g.setColour (juce::Colour (0xff9bb88a)); g.setFont (sans (13.0f));
    g.drawFittedText (u8 ("Ableton : mets Botanica sur une piste MIDI, puis dans \xc2\xab MIDI From \xc2\xbb choisis ta piste d'accords (Monitor sur In).\n"
                          "Avec Tchiskibidi Supernova ouvert, Botanica suit ses accords tout seul. Lance la lecture : \xc3\xa7" "a pousse avec toi."),
                      juce::Rectangle<int> (364, 556, 592, 44), juce::Justification::topLeft, 3, 1.0f);
}

void BotanicaEditor::paintScanlines (juce::Graphics& g)
{
    g.setColour (juce::Colours::black.withAlpha (0.16f));
    for (int y = 0; y < H; y += 3) g.fillRect (0, y, W, 1);
}

void BotanicaEditor::paintOverlay (juce::Graphics& g)
{
    // what Botanica is hearing
    const bool playing = audioProcessor.uiPlaying.load();
    g.setFont (mono (19.0f));
    g.setColour (cLime);
    const juce::Rectangle<float> line (420, 58, 536, 26);
    g.drawText (chordText, line, juce::Justification::centredRight, false);
    const float tw = juce::GlyphArrangement::getStringWidth (mono (19.0f), chordText);
    const float dotX = line.getRight() - tw - 16.0f;
    const float pulse = playing ? 0.55f + 0.45f * std::sin (phase * 4.0f) : 0.25f;
    g.setColour (cLime.withAlpha (pulse));
    g.fillRect (dotX - 5.0f, line.getCentreY() - 5.0f, 10.0f, 10.0f);

    if (audioProcessor.uiHostPlaying.load())
    {
        g.setColour (cMuted); g.setFont (mono (13.0f));
        g.drawText (u8 ("\xe2\x96\xb6 joue avec Ableton"), playBounds.toFloat().withY (520).withHeight (18), juce::Justification::centred, false);
    }

    // glitch flash when a stutter happens
    if (flash > 0.01f)
    {
        const juce::Rectangle<float> title (44, 18, 440, 86);
        const float dx = (rng.nextFloat() * 2.0f - 1.0f) * 10.0f * flash;
        g.setFont (serif (76.0f, true));
        g.setColour (cMagenta.withAlpha (0.7f * flash)); g.drawText ("Botanica", title.translated (dx - 6.0f, 0), juce::Justification::centredLeft, false);
        g.setColour (cCyan.withAlpha (0.6f * flash));    g.drawText ("Botanica", title.translated (-dx + 6.0f, 2), juce::Justification::centredLeft, false);
        for (int i = 0; i < 4; ++i)
        {
            const float y = rng.nextFloat() * (float) H;
            const float h = 2.0f + rng.nextFloat() * 6.0f;
            g.setColour ((i & 1 ? cMagenta : cCyan).withAlpha (0.28f * flash));
            g.fillRect (0.0f, y, (float) W, h);
        }
        g.setColour (cLime.withAlpha (0.8f * flash));
        for (int i = 0; i < 6; ++i)
        {
            const float s = 4.0f + rng.nextFloat() * 8.0f;
            g.fillRect (rng.nextFloat() * (float) W, rng.nextFloat() * (float) H, s, s);
        }
    }
}
