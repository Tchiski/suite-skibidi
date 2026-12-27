#pragma once

// TCHISKI SPLIT: the window, laid out at 1100 x 760 inside "view", scaled to the window.
// Redraws only what moves (the progress bar, the playhead), and only while something happens.

#include <juce_gui_basics/juce_gui_basics.h>
#include "TchiskibidiVersion.h"
#include "SplitProcessor.h"

namespace split
{
namespace ui
{
constexpr int W = 1100, H = 760;
inline juce::Colour col (juce::uint32 c) { return juce::Colour (0xff000000 | c); }
const juce::Colour ink = col (0x1a0d2e), text = col (0xf3eeff), muted = col (0xa99ad0), lime = col (0xc6ff3d), coral = col (0xff5f4d),
                   amber = col (0xffb84d), pink = col (0xff4fd8), cyan = col (0x3de8ff), card = col (0x20123a), deep = col (0x0c0716), plum = col (0x2c1e48), soft = col (0xd9cff0);

inline juce::Font font (float h, bool bold = true)
{
    static const juce::String f = []
    {
        const auto installed = juce::Font::findAllTypefaceNames();
        for (auto* n : { "Inter", "Avenir Next", "Helvetica Neue", "Segoe UI", "Arial" }) if (installed.contains (n, true)) return juce::String (n);
        return juce::Font::getDefaultSansSerifFontName();
    }();
    return juce::Font (juce::FontOptions (f, h, bold ? juce::Font::bold : juce::Font::plain));
}

struct PaintButton : public juce::Button
{
    PaintButton() : juce::Button ({}) {}
    std::function<void (juce::Graphics&, juce::Rectangle<float>, bool on, bool over, bool down)> painter;
    void paintButton (juce::Graphics& g, bool over, bool down) override { if (painter) painter (g, getLocalBounds().toFloat(), getToggleState(), over, down); }
};

inline void chip (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool on, bool over, juce::Colour c, float size = 12.0f)
{
    g.setColour (on ? c : plum); g.fillRoundedRectangle (r.reduced (1), 10);
    if (over && ! on) { g.setColour (c.withAlpha (0.7f)); g.drawRoundedRectangle (r.reduced (1), 10, 1.2f); }
    g.setColour (on ? ink : soft); g.setFont (font (size));
    g.drawFittedText (t, r.toNearestInt().reduced (6, 0), juce::Justification::centred, 1, 0.75f);
}

inline void drawWave (juce::Graphics& g, juce::Rectangle<float> r, const std::vector<float>& peaks, juce::Colour c)
{
    if (peaks.empty()) return;
    juce::Path p;
    const float mid = r.getCentreY(), h = r.getHeight() * 0.5f;
    const int n = (int) peaks.size();
    p.startNewSubPath (r.getX(), mid);
    for (int i = 0; i < n; ++i) p.lineTo (r.getX() + r.getWidth() * (float) i / (float) (n - 1), mid - juce::jmax (0.6f, peaks[(size_t) i] * h));
    for (int i = n - 1; i >= 0; --i) p.lineTo (r.getX() + r.getWidth() * (float) i / (float) (n - 1), mid + juce::jmax (0.6f, peaks[(size_t) i] * h));
    p.closeSubPath();
    g.setColour (c); g.fillPath (p);
}

// grab it and drop it on Ableton; a simple click calls onClick
struct DragChip : public juce::Component, public juce::SettableTooltipClient
{
    std::function<juce::StringArray()> files;
    std::function<void (juce::Graphics&, juce::Rectangle<float>, bool over)> painter;
    void paint (juce::Graphics& g) override { if (painter) painter (g, getLocalBounds().toFloat(), isMouseOver()); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6 || ! files) return;
        const auto f = files();
        if (f.isEmpty()) return;
        dragging = true;
        juce::DragAndDropContainer::performExternalDragDropOfFiles (f, false, this, [this] { dragging = false; });
    }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
private:
    bool dragging = false;
};
} // namespace ui

//==============================================================================
struct LaneComp : public juce::Component
{
    LaneComp (SplitProcessor& p, int index) : proc (p), idx (index)
    {
        using namespace ui;
        for (int k = 0; k < 2; ++k)
        {
            auto& b = k == 0 ? soloBtn : muteBtn;
            const auto c = k == 0 ? amber : coral;
            const juce::String t = k == 0 ? "S" : "M";
            b.painter = [c, t] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool) { chip (g, r, t, on, over, c, 11.0f); };
            b.setClickingTogglesState (true);
            b.onClick = [this, k] { (k == 0 ? proc.solo : proc.mute)[(size_t) idx] = (k == 0 ? soloBtn : muteBtn).getToggleState(); };
            b.setTooltip (k == 0 ? u8 ("S (solo) : n'écoute que celle-ci.") : u8 ("M : coupe celle-ci à l'écoute."));
            addAndMakeVisible (b);
        }
        cleanBtn.painter = [] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool) { chip (g, r, on ? u8 ("✨ nettoyée") : u8 ("✨ nettoyer"), on, over, lime, 10.5f); };
        cleanBtn.onClick = [this] { proc.toggleClean (idx); };
        cleanBtn.setTooltip (u8 ("NETTOYER : enlève de cette piste les petits restes des autres instruments (un peu plus sec, mais plus propre). Re-clique pour revenir."));
        addAndMakeVisible (cleanBtn);
        drag.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool over)
        {
            g.setColour (colour.withAlpha (over ? 0.25f : 0.0f)); g.fillRoundedRectangle (r.reduced (1), 7);
            g.setColour (colour); g.drawRoundedRectangle (r.reduced (1), 7, 1.5f);
            g.setFont (font (10.5f)); g.drawText (u8 ("⠿ glisser"), r, juce::Justification::centred, false);
        };
        drag.files = [this] { return file.existsAsFile() ? juce::StringArray { file.getFullPathName() } : juce::StringArray(); };
        drag.setTooltip (u8 ("Attrape et glisse dans Ableton (un fichier WAV)."));
        addAndMakeVisible (drag);
    }

    void set (const SplitProcessor::LaneView& v, bool loops)
    {
        name = v.name; sub = v.sub; colour = v.colour; file = v.file; peaks = v.peaks;
        cleanBtn.setToggleState (v.cleaned, juce::dontSendNotification);
        cleanBtn.setVisible (! loops);
        soloBtn.setToggleState (proc.solo[(size_t) idx].load(), juce::dontSendNotification);
        muteBtn.setToggleState (proc.mute[(size_t) idx].load(), juce::dontSendNotification);
        resized(); repaint();
    }

    void resized() override
    {
        const int h = getHeight(), bh = juce::jmin (26, h - 6), y = (h - bh) / 2;
        int x = getWidth() - 10 - 84;
        drag.setBounds (x, y, 84, bh); x -= 90;
        cleanBtn.setBounds (x, y, 84, bh); if (cleanBtn.isVisible()) x -= 34; else x += 56;
        muteBtn.setBounds (x, y, 28, bh); x -= 32;
        soloBtn.setBounds (x, y, 28, bh);
        waveArea = juce::Rectangle<float> (162.0f, 6.0f, (float) soloBtn.getX() - 172.0f, (float) h - 12.0f);
    }

    void paint (juce::Graphics& g) override
    {
        using namespace ui;
        const auto r = getLocalBounds().toFloat();
        const bool silent = proc.mute[(size_t) idx].load() || (anySolo && ! proc.solo[(size_t) idx].load());
        g.setColour (card); g.fillRoundedRectangle (r, 12);
        g.setColour (colour.withAlpha (silent ? 0.27f : 0.67f)); g.drawRoundedRectangle (r.reduced (0.75f), 12, 1.5f);
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip; clip.addRoundedRectangle (r, 12); g.reduceClipRegion (clip);
            g.setColour (colour.withAlpha (silent ? 0.35f : 1.0f)); g.fillRect (r.withWidth (150));
        }
        g.setColour (ink); g.setFont (font (juce::jmin (14.0f, r.getHeight() * 0.4f)));
        const float th = juce::jmin (18.0f, r.getHeight() * 0.45f);
        g.drawFittedText (name, juce::Rectangle<float> (12, r.getCentreY() - th, 132, th).toNearestInt(), juce::Justification::bottomLeft, 1, 0.8f);
        if (r.getHeight() > 30)
        {
            g.setColour (ink.withAlpha (0.7f)); g.setFont (font (9.5f));
            g.drawFittedText (sub, juce::Rectangle<float> (12, r.getCentreY() + 1, 134, 14).toNearestInt(), juce::Justification::topLeft, 1, 0.75f);
        }
        drawWave (g, waveArea, peaks, colour.withAlpha (silent ? 0.3f : 0.9f));
    }

    bool anySolo = false;
private:
    SplitProcessor& proc;
    const int idx;
    juce::String name, sub;
    juce::Colour colour;
    juce::File file;
    std::vector<float> peaks;
    juce::Rectangle<float> waveArea;
    ui::PaintButton soloBtn, muteBtn, cleanBtn;
    ui::DragChip drag;
};

//==============================================================================
// CHOP: drag on the waveform to keep only some bars (snapped to the bars), click to move the piece, double-click = everything
struct ChopArea : public juce::Component, public juce::SettableTooltipClient
{
    explicit ChopArea (SplitProcessor& p) : proc (p)
    {
        setTooltip (juce::String::fromUTF8 ("Glisse sur le son pour ne garder que quelques mesures (ça se cale sur les mesures). Clique pour déplacer le morceau gardé, double-clique pour tout reprendre."));
        setMouseCursor (juce::MouseCursor::IBeamCursor);
    }
    double toSample (float x) const { return juce::jlimit (0.0, 1.0, (double) x / juce::jmax (1, getWidth())) * proc.sourceLength(); }
    float toX (double smp) const { const int n = juce::jmax (1, proc.sourceLength()); return (float) (smp / n * getWidth()); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (proc.busy() || proc.sourceLength() == 0) return;
        anchor = proc.snapToBar (toSample (e.position.x));
        moved = false;
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (proc.busy() || proc.sourceLength() == 0 || e.getDistanceFromDragStart() < 4) return;
        moved = true;
        int b = proc.snapToBar (toSample (e.position.x));
        const int bar = (int) std::round (proc.barSamples());
        if (std::abs (b - anchor) < bar) b = b >= anchor ? anchor + bar : anchor - bar;
        proc.setSelection (std::min (anchor, b), std::max (anchor, b));
        repaint();
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (moved || proc.busy() || proc.sourceLength() == 0 || e.getNumberOfClicks() > 1) return;
        // a click: the kept piece starts here (same length), or 4 bars from here
        const int len = proc.hasSelection() ? proc.selectionEnd() - proc.selectionStart() : (int) std::round (4.0 * proc.barSamples());
        proc.setSelection (anchor, anchor + len);
        repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (! proc.busy()) { proc.clearSelection(); repaint(); } }
    void paint (juce::Graphics& g) override
    {
        if (proc.sourceLength() == 0) return;
        const auto r = getLocalBounds().toFloat();
        // the bars, faintly
        const double bar = proc.barSamples();
        if (bar > 0.0 && toX (bar) - toX (0) > 5.0f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.10f));
            for (double x = proc.snapToBar (0.0); x < proc.sourceLength(); x += bar) g.drawVerticalLine ((int) toX (x), r.getY(), r.getBottom());
        }
        if (! proc.hasSelection()) return;
        const float a = toX (proc.selectionStart()), b = toX (proc.selectionEnd());
        g.setColour (juce::Colour (0xcc120a20));
        g.fillRect (r.withRight (a)); g.fillRect (r.withLeft (b));
        g.setColour (ui::lime); g.drawRect (juce::Rectangle<float> (a, r.getY(), b - a, r.getHeight()), 2.0f);
        g.setColour (ui::lime); g.setFont (ui::font (10.0f));
        const double n = proc.selectionBars();
        g.drawText (num (n) + (n > 1.0 ? " mesures" : " mesure"), juce::Rectangle<float> (a + 4, r.getY() + 2, juce::jmax (60.0f, b - a - 8), 12), juce::Justification::topLeft, false);
    }
    SplitProcessor& proc;
    int anchor = 0; bool moved = false;
};

class SplitEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit SplitEditor (SplitProcessor& p) : juce::AudioProcessorEditor (p), proc (p), chop (p)
    {
        using namespace ui;
        addAndMakeVisible (view);
        view.setBounds (0, 0, W, H);
        bg.fn = [this] (juce::Graphics& g) { paintStatic (g); };
        bg.setBounds (0, 0, W, H); bg.setBufferedToImage (true); bg.setInterceptsMouseClicks (false, false);
        view.addAndMakeVisible (bg);
        source.fn = [this] (juce::Graphics& g) { paintSource (g); };
        source.setBounds (14, 116, 1072, 110); source.setInterceptsMouseClicks (false, false);
        view.addAndMakeVisible (source);
        status.fn = [this] (juce::Graphics& g) { paintStatus (g); };
        status.setBounds (14, 336, 1072, 340); status.setInterceptsMouseClicks (false, false);
        view.addAndMakeVisible (status);

        chooseBtn.painter = [] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            g.setColour (over ? lime.brighter (0.2f) : lime); g.fillRoundedRectangle (r.reduced (1), 12);
            g.setColour (ink); g.setFont (font (13.0f)); g.drawText ("CHOISIR UN FICHIER", r, juce::Justification::centred, false);
        };
        chooseBtn.onClick = [this] { choose(); };
        chooseBtn.setBounds (886, 149, 184, 44);
        view.addAndMakeVisible (chooseBtn);
        changeBtn.painter = [] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool) { chip (g, r, u8 ("✕ changer"), false, over, coral, 10.0f); };
        changeBtn.onClick = [this] { proc.unload(); refreshLanes(); };
        changeBtn.setBounds (340, 126, 76, 22);
        view.addAndMakeVisible (changeBtn);

        // tempo and key: found by listening, but you can correct them
        bpmBox.setEditable (true, true, false);
        bpmBox.setJustificationType (juce::Justification::centred);
        bpmBox.setFont (font (14.0f));
        bpmBox.setColour (juce::Label::textColourId, text);
        bpmBox.setColour (juce::Label::backgroundColourId, plum);
        bpmBox.setColour (juce::Label::outlineColourId, cyan.withAlpha (0.6f));
        bpmBox.setColour (juce::Label::textWhenEditingColourId, text);
        bpmBox.setColour (juce::TextEditor::backgroundColourId, ink);
        bpmBox.setColour (juce::TextEditor::textColourId, text);
        bpmBox.setColour (juce::TextEditor::highlightColourId, cyan.withAlpha (0.4f));
        bpmBox.setTooltip (u8 ("TEMPO : clique et tape le bon tempo si celui trouvé n'est pas le bon."));
        bpmBox.onTextChange = [this]
        {
            const double v = bpmBox.getText().retainCharacters ("0123456789.,").replaceCharacter (',', '.').getDoubleValue();
            if (v >= 40.0 && v <= 250.0) proc.setBpm (v); else refreshInfo();
        };
        bpmBox.setBounds (90, 172, 64, 24);
        view.addAndMakeVisible (bpmBox);
        const char* bt[] = { "÷2", "×2" };
        for (int k = 0; k < 2; ++k)
        {
            auto& b = tempoBtns[(size_t) k];
            const juce::String t = u8 (bt[k]);
            b.painter = [t] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool) { chip (g, r, t, false, over, cyan, 11.0f); };
            b.onClick = [this, k] { proc.setBpm (proc.bpm() * (k == 0 ? 0.5 : 2.0)); };
            b.setTooltip (k == 0 ? u8 ("÷2 : si le tempo trouvé est le double du vrai tempo du sample.")
                                 : u8 ("×2 : si le tempo trouvé est la moitié du vrai tempo du sample."));
            b.setBounds (158 + k * 34, 172, 30, 24);
            view.addAndMakeVisible (b);
        }
        keyBtn.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            chip (g, r, u8 ("SAMPLE : ") + SplitProcessor::keyName (proc.keyRoot(), proc.keyMinor()) + u8 (" ▾"), false, over, cyan, 10.0f);
        };
        keyBtn.onClick = [this] { showKeys(); };
        keyBtn.setTooltip (u8 ("La tonalité du sample (lue dans le nom du fichier ou trouvée à l'écoute). Clique pour la corriger si ce n'est pas la bonne."));
        keyBtn.setBounds (24, 200, 196, 22);
        view.addAndMakeVisible (keyBtn);
        prodBtn.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            const int k = proc.prodKeyIndex();
            chip (g, r, u8 ("TA PROD : ") + (k > 0 ? SplitProcessor::keyName (proc.outKeyRoot(), proc.outKeyMinor()) : u8 ("pareil")) + u8 (" ▾"), k > 0, over, lime, 10.0f);
        };
        prodBtn.onClick = [this] { showProdKeys(); };
        prodBtn.setTooltip (u8 ("La tonalité de ta prod. Si Splice (ou toi) a changé la hauteur du sample dans ta prod, choisis-la ici : les pistes sortent transposées dans cette tonalité."));
        prodBtn.setBounds (226, 200, 196, 22);
        view.addAndMakeVisible (prodBtn);

        // CHOP: keep only a few bars of the sample
        chop.setBounds (14 + 430, 116 + 6, 626, 34);
        view.addAndMakeVisible (chop);
        {
            static const char* labels[] = { "TOUT", "1", "2", "4", "8", "16" };
            int x = 14 + 430 + 58;
            for (int k = 0; k < 6; ++k)
            {
                auto& b = chopBtns[(size_t) k];
                const juce::String t = k == 0 ? juce::String ("TOUT") : juce::String (labels[k]) + (k == 1 ? " MESURE" : " MESURES");
                b.painter = [this, k, t] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
                {
                    const bool on = k == 0 ? ! proc.hasSelection() : proc.hasSelection() && (int) proc.selectionBars() == juce::String (labels[k]).getIntValue();
                    chip (g, r, t, on, over, lime, 9.0f);
                };
                b.onClick = [this, k] { if (proc.busy()) return; if (k == 0) proc.clearSelection(); else proc.selectBars (juce::String (labels[k]).getIntValue()); chop.repaint(); for (auto& c : chopBtns) c.repaint(); source.repaint(); };
                b.setTooltip (k == 0 ? juce::String::fromUTF8 ("Garder tout le sample.") : juce::String::fromUTF8 ("Ne garder que ce nombre de mesures (glisse ou clique sur le son pour choisir lesquelles)."));
                const int w = k == 0 ? 50 : 74;
                b.setBounds (x, 116 + 42, w, 17);
                x += w + 4;
                view.addAndMakeVisible (b);
            }
        }

        static const char* modeNames[] = { "LES INSTRUMENTS EMPILÉS", "LES BOUCLES À LA SUITE" };
        for (int k = 0; k < 2; ++k)
        {
            auto& b = modeBtns[(size_t) k];
            b.painter = [this, k] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool) { chip (g, r, u8 (modeNames[k]), (int) proc.param ("mode") == k, over, cyan); };
            b.onClick = [this, k] { setParam ("mode", (float) k); refreshOptions(); };
            b.setTooltip (k == 0 ? u8 ("Les instruments joués ensemble (batterie, basse, voix…) ressortent chacun en boucle séparée, au tempo de ta prod.")
                                 : u8 ("Ton sample contient plusieurs boucles l'une après l'autre : chacune ressort dans son propre fichier, coupée sur la mesure."));
            b.setBounds (30 + k * 212, 286, 206, 36);
            view.addAndMakeVisible (b);
        }
        static const char* optNames[] = { "4 INSTRUMENTS", "6 INSTRUMENTS", "AUTO", "1", "2", "4", "8" };
        for (int k = 0; k < 7; ++k)
        {
            auto& b = optBtns[(size_t) k];
            b.painter = [this, k] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
            {
                const bool on = k < 2 ? ((int) proc.param ("six") == k) : ((int) proc.param ("bars") == k - 2);
                chip (g, r, u8 (optNames[k]) + (k >= 3 ? juce::String (k == 3 ? " MESURE" : " MES.") : juce::String()), on, over, lime, 11.5f);
            };
            b.onClick = [this, k] { if (k < 2) setParam ("six", (float) k); else setParam ("bars", (float) (k - 2)); for (auto& o : optBtns) o.repaint(); repaintHint(); };
            view.addChildComponent (b);
        }
        optBtns[0].setTooltip (u8 ("4 : batterie, basse, voix, et le reste ensemble."));
        optBtns[1].setTooltip (u8 ("6 : en plus, la guitare et le piano à part (un peu moins précis)."));
        optBtns[2].setTooltip (u8 ("AUTO : le plugin coupe là où le son change."));
        refreshOptions();

        cutBtn.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool down)
        {
            const bool working = proc.busy();
            const bool can = working || proc.state.load() >= SplitProcessor::Ready;
            auto rr = r.reduced (2).withTrimmedRight (4).withTrimmedBottom (4);
            if (! down) { g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (rr.translated (4, 4), 14); } else rr = rr.translated (3, 3);
            if (! can) g.setColour (col (0x4a3a6a));
            else if (working) g.setColour (amber);
            else g.setGradientFill (juce::ColourGradient (cyan, rr.getX(), 0, lime, rr.getRight(), 0, false));
            g.fillRoundedRectangle (rr, 14);
            if (over && can) { g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillRoundedRectangle (rr, 14); }
            g.setColour (ink); g.setFont (font (16.0f));
            g.drawText (working ? juce::String ("ANNULER") : proc.state.load() == SplitProcessor::Done ? u8 ("↻ REDÉCOUPER") : u8 ("✂ DÉCOUPER"), rr, juce::Justification::centred, false);
        };
        cutBtn.onClick = [this] { if (proc.busy()) proc.stop(); else proc.cut(); cutBtn.repaint(); };
        cutBtn.setBounds (898, 266, 176, 62);
        view.addAndMakeVisible (cutBtn);

        for (int i = 0; i < 16; ++i)
        {
            auto l = std::make_unique<LaneComp> (proc, i);
            view.addChildComponent (*l);
            laneComps[(size_t) i] = std::move (l);
        }

        play.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool over, bool)
        {
            const bool can = ! laneViewsCache.empty() || proc.hasSelection();
            g.setColour (! can ? col (0x4a3a6a) : on ? lime : amber); g.fillRoundedRectangle (r.reduced (1), 14);
            if (over && can) { g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillRoundedRectangle (r.reduced (1), 14); }
            g.setColour (ink); g.setFont (font (14.0f)); g.drawText (on ? u8 ("■ STOP") : u8 ("▶ ÉCOUTER"), r, juce::Justification::centred, false);
        };
        play.setClickingTogglesState (true);
        play.setTooltip (u8 ("ÉCOUTER : joue le résultat en boucle (avec S et M). Avant de découper : joue le morceau que tu gardes, en boucle."));
        play.setBounds (14, 688, 150, 62);
        view.addAndMakeVisible (play);
        playAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "play", play);
        folderBtn.painter = [] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool over, bool)
        {
            g.setColour (ink); g.fillRoundedRectangle (r.reduced (1), 14);
            g.setColour (over ? lime : juce::Colours::white.withAlpha (0.15f)); g.drawRoundedRectangle (r.reduced (1), 14, 1.2f);
            g.setColour (soft); g.setFont (font (12.5f)); g.drawText (u8 ("📂 OUVRIR LE DOSSIER"), r, juce::Justification::centred, false);
        };
        folderBtn.onClick = [this] { const auto d = proc.outputFolder(); if (d.isDirectory()) d.revealToUser(); };
        folderBtn.setTooltip (u8 ("Ouvre le dossier où les fichiers sont rangés (Musique / Tchiskibidi / Stems)."));
        folderBtn.setBounds (176, 688, 300, 62);
        view.addAndMakeVisible (folderBtn);
        allChip.painter = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool over)
        {
            g.setColour (over ? lime : juce::Colours::white.withAlpha (0.25f)); g.drawRoundedRectangle (r.reduced (1.5f), 14, 2.0f);
            g.setColour (laneViewsCache.empty() ? muted : soft); g.setFont (font (13.0f));
            g.drawText (u8 ("⠿ TOUTES LES PISTES DANS ABLETON"), r.withTrimmedBottom (r.getHeight() * 0.4f), juce::Justification::centredBottom, false);
            g.setColour (muted); g.setFont (font (10.0f, false));
            g.drawText (u8 ("maintiens ⌘ Cmd en lâchant : une piste Ableton par instrument (sinon elles se mettent à la suite sur une seule piste)"), r.withTrimmedTop (r.getHeight() * 0.62f), juce::Justification::centredTop, false);
        };
        allChip.files = [this]
        {
            juce::StringArray f;
            for (auto& v : laneViewsCache) if (v.file.existsAsFile()) f.add (v.file.getFullPathName());
            return f;
        };
        allChip.setBounds (488, 688, 598, 62);
        view.addAndMakeVisible (allChip);

        setResizable (true, true);
        setResizeLimits (660, 456, 1650, 1140);
        if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
        setSize (990, 684);
        refreshLanes();
        startTimerHz (15);
    }
    ~SplitEditor() override { stopTimer(); }

    void paint (juce::Graphics& g) override { g.fillAll (ui::col (0x120a20)); }
    void resized() override { view.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) ui::W)); }

    bool isInterestedInFileDrag (const juce::StringArray& files) override { for (auto& f : files) if (SplitProcessor::isAudioFile (f)) return true; return false; }
    void fileDragEnter (const juce::StringArray&, int, int) override { dropHot = true; source.repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropHot = false; source.repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override
    {
        dropHot = false;
        for (auto& f : files) if (SplitProcessor::isAudioFile (f)) { proc.load (juce::File (f)); break; }
        source.repaint();
    }

private:
    struct Layer : public juce::Component
    {
        std::function<void (juce::Graphics&)> fn;
        void paint (juce::Graphics& g) override { if (fn) fn (g); }
    };
    SplitProcessor& proc;
    juce::Component view;
    Layer bg, source, status;
    ui::PaintButton chooseBtn, changeBtn, cutBtn, play, folderBtn, keyBtn, prodBtn;
    std::array<ui::PaintButton, 2> tempoBtns;
    juce::Label bpmBox;
    int shownInfo = -1, shownOut = -1; bool infoBusy = false;
    std::array<ui::PaintButton, 2> modeBtns;
    std::array<ui::PaintButton, 7> optBtns;
    std::array<std::unique_ptr<LaneComp>, 16> laneComps;
    ui::DragChip allChip;
    ChopArea chop;
    std::array<ui::PaintButton, 6> chopBtns;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> playAtt;
    std::unique_ptr<juce::FileChooser> chooser;
    std::vector<SplitProcessor::LaneView> laneViewsCache;
    int shownGen = -1, shownState = -1, shownMode = -1; float shownProg = -1.0f; double shownPos = -1.0; bool dropHot = false, shownBusy = false;
    juce::String shownMsg, shownName;
    std::vector<float> srcPeaks;

    void setParam (const char* id, float v)
    {
        if (auto* p = proc.apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
    }
    void choose()
    {
        chooser = std::make_unique<juce::FileChooser> (u8 ("Choisis une boucle ou un sample"), juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg;*.m4a");
        juce::Component::SafePointer<SplitEditor> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
        {
            if (safe != nullptr && fc.getResult().existsAsFile()) safe->proc.load (fc.getResult());
        });
    }
    void refreshInfo()
    {
        const bool has = proc.state.load() != SplitProcessor::Empty && shownName.isNotEmpty();
        const bool can = has && ! proc.busy();
        bpmBox.setVisible (has); keyBtn.setVisible (has); prodBtn.setVisible (has); prodBtn.repaint();
        chop.setVisible (has); chop.repaint();
        for (auto& c : chopBtns) { c.setVisible (has); c.repaint(); }
        for (auto& b : tempoBtns) { b.setVisible (has); b.setEnabled (can); b.repaint(); }
        bpmBox.setEditable (can, can, false);
        const double v = proc.bpm();
        if (! bpmBox.isBeingEdited()) bpmBox.setText (v > 0.0 ? num (v) : juce::String ("?"), juce::dontSendNotification);
        bpmBox.setColour (juce::Label::outlineColourId, (proc.bpmWasTyped() ? ui::lime : ui::cyan).withAlpha (0.7f));
        keyBtn.repaint();
        source.repaint();
    }
    void showKeys()
    {
        juce::PopupMenu m;
        m.addSectionHeader (u8 ("LA BONNE TONALITÉ"));
        for (int minor = 0; minor < 2; ++minor)
        {
            juce::PopupMenu sub;
            for (int r = 0; r < 12; ++r) sub.addItem (1 + r + minor * 12, SplitProcessor::keyName (r, minor == 1), true, r == proc.keyRoot() && (minor == 1) == proc.keyMinor());
            m.addSubMenu (minor ? "Mineur" : "Majeur", sub);
        }
        juce::Component::SafePointer<SplitEditor> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&keyBtn), [safe] (int r)
        {
            if (safe != nullptr && r > 0) safe->proc.setKey ((r - 1) % 12, r > 12);
        });
    }

    void showProdKeys()
    {
        juce::PopupMenu m;
        m.addSectionHeader (u8 ("LA TONALITÉ DE TA PROD"));
        const int cur = proc.prodKeyIndex();
        m.addItem (100, u8 ("Comme le sample (pas de changement)"), true, cur == 0);
        if (const int sn = SplitProcessor::supernovaKeyIndex(); sn > 0)
            m.addItem (200 + sn, u8 ("Celle de Supernova : ") + SplitProcessor::keyName ((sn - 1) % 12, sn > 12), true, false);
        for (int minor = 0; minor < 2; ++minor)
        {
            juce::PopupMenu sub;
            for (int r = 0; r < 12; ++r) sub.addItem (1 + r + minor * 12, SplitProcessor::keyName (r, minor == 1), true, cur == 1 + r + minor * 12);
            m.addSubMenu (minor ? "Mineur" : "Majeur", sub);
        }
        juce::Component::SafePointer<SplitEditor> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&prodBtn), [safe] (int r)
        {
            if (safe == nullptr || r <= 0) return;
            safe->proc.setProdKey (r == 100 ? 0 : r > 200 ? r - 200 : r);
            safe->prodBtn.repaint(); safe->source.repaint();
        });
    }

    void refreshOptions()
    {
        const bool loops = proc.param ("mode") > 0.5f;
        for (int k = 0; k < 7; ++k) optBtns[(size_t) k].setVisible (loops ? k >= 2 : k < 2);
        optBtns[0].setBounds (476, 286, 128, 36); optBtns[1].setBounds (608, 286, 128, 36);
        const int w[] = { 0, 0, 70, 82, 66, 66, 66 };
        int x = 476; for (int k = 2; k < 7; ++k) { optBtns[(size_t) k].setBounds (x, 286, w[k], 36); x += w[k] + 4; }
        for (auto& b : modeBtns) b.repaint();
        repaintHint();
    }
    void repaintHint() { bg.repaint(); }

    void refreshLanes()
    {
        laneViewsCache = proc.laneViews();
        const bool loops = proc.resultIsLoops();
        const int n = juce::jmin (16, (int) laneViewsCache.size());
        const int top = 378, avail = 290, gap = n > 8 ? 4 : 8;
        const int lh = n > 0 ? juce::jmin (64, (avail - gap * (n - 1)) / n) : 0;
        bool anySolo = false;
        for (int i = 0; i < n; ++i) anySolo |= proc.solo[(size_t) i].load();
        for (int i = 0; i < 16; ++i)
        {
            auto& c = *laneComps[(size_t) i];
            if (i < n)
            {
                c.setBounds (26, top + i * (lh + gap), 1048, lh);
                c.anySolo = anySolo;
                c.set (laneViewsCache[(size_t) i], loops);
                c.setVisible (true);
            }
            else c.setVisible (false);
        }
        play.repaint(); allChip.repaint(); folderBtn.setVisible (proc.outputFolder().isDirectory());
    }

    //==============================================================================
    void paintStatic (juce::Graphics& g)
    {
        using namespace ui;
        g.setGradientFill (juce::ColourGradient (col (0x2c1e48), 0, 0, col (0x120a20), 0, (float) H, false)); g.fillAll();
        const juce::Colour stripes[] = { cyan, pink, lime };
        for (int k = 0; k < 3; ++k) { g.setColour (stripes[k]); g.fillRect (264, 22 + k * 7, 200, 4); }
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.addTransform (juce::AffineTransform::rotation (-0.05f, 20, 12));
            g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (24, 16, 232, 46, 10);
            g.setColour (juce::Colours::white); g.fillRoundedRectangle (20, 12, 232, 46, 10);
            g.setColour (cyan); g.fillRoundedRectangle (23, 15, 226, 40, 7);
            g.setColour (ink); g.setFont (font (25.0f));
            g.drawFittedText ("TCHISKI SPLIT", juce::Rectangle<int> (23, 15, 226, 40), juce::Justification::centred, 1, 0.8f);
        }
        g.setColour (muted); g.setFont (font (11.5f));
        g.drawText (u8 ("dépose une boucle (ou un sample), récupère chaque instrument en boucle séparée, déjà au tempo de ta prod · tout se passe sur ton Mac · v") + TCHISKIBIDI_VERSION, juce::Rectangle<int> (24, 64, 1050, 16), juce::Justification::centredLeft, false);
        auto section = [&] (int y, const char* t) { g.setColour (muted); g.setFont (font (10.0f)); g.drawText (u8 (t), juce::Rectangle<int> (30, y, 400, 14), juce::Justification::centredLeft, false); };
        section (96, "1 · LA BOUCLE");
        section (240, "2 · COMMENT DÉCOUPER");
        section (350, "3 · LE RÉSULTAT");
        g.setColour (ink); g.fillRoundedRectangle (14, 258, 1072, 78, 18);
        g.setColour (juce::Colours::white.withAlpha (0.1f)); g.drawRoundedRectangle (14, 258, 1072, 78, 18, 1.0f);
        g.setColour (muted); g.setFont (font (10.0f));
        g.drawText (u8 ("QUE VEUX-TU SÉPARER ?"), juce::Rectangle<int> (30, 266, 300, 14), juce::Justification::centredLeft, false);
        const bool loops = proc.param ("mode") > 0.5f;
        g.drawText (loops ? u8 ("OÙ COUPER ?") : u8 ("EN COMBIEN ?"), juce::Rectangle<int> (476, 266, 300, 14), juce::Justification::centredLeft, false);
        g.setFont (font (10.5f, false));
        if (! loops)
            g.drawFittedText (u8 ("Chaque instrument ressort en boucle séparée, au tempo de ta prod, en mesures entières."),
                              juce::Rectangle<int> (748, 270, 144, 56), juce::Justification::centredLeft, 4, 0.9f);
        g.setColour (deep); g.fillRoundedRectangle (14, 368, 1072, 308, 18);
        g.setColour (juce::Colours::white.withAlpha (0.14f)); g.drawRoundedRectangle (14, 368, 1072, 308, 18, 2.0f);
    }

    void paintSource (juce::Graphics& g)
    {
        using namespace ui;
        const auto r = source.getLocalBounds().toFloat();
        const int st = proc.state.load();
        const bool empty = st == SplitProcessor::Empty || (st == SplitProcessor::Reading && shownName.isEmpty());
        g.setColour (deep); g.fillRoundedRectangle (r.reduced (1), 18);
        if (empty)
        {
            juce::Path p; p.addRoundedRectangle (r.reduced (2), 18);
            juce::Path d; const float dash[] = { 7.0f, 6.0f };
            juce::PathStrokeType (2.0f).createDashedStroke (d, p, dash, 2);
            g.setColour (dropHot ? lime : lime.withAlpha (0.55f)); g.fillPath (d);
            if (dropHot) { g.setColour (lime.withAlpha (0.08f)); g.fillRoundedRectangle (r.reduced (2), 18); }
            const auto ic = juce::Rectangle<float> (84, 50).withPosition (24, 30);
            g.setColour (lime); g.drawRoundedRectangle (ic, 8, 2.0f);
            juce::Path arrow; arrow.startNewSubPath (ic.getCentreX(), ic.getY() + 12); arrow.lineTo (ic.getCentreX(), ic.getBottom() - 14);
            arrow.startNewSubPath (ic.getCentreX() - 10, ic.getBottom() - 24); arrow.lineTo (ic.getCentreX(), ic.getBottom() - 14); arrow.lineTo (ic.getCentreX() + 10, ic.getBottom() - 24);
            g.strokePath (arrow, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (text); g.setFont (font (17.0f));
            g.drawText (st == SplitProcessor::Reading ? u8 ("lecture…") : dropHot ? u8 ("lâche-la !") : u8 ("Glisse une boucle ou un sample ici"), juce::Rectangle<int> (128, 32, 700, 24), juce::Justification::centredLeft, false);
            g.setColour (muted); g.setFont (font (12.0f, false));
            g.drawText (u8 ("depuis Ableton (un clip), le Finder ou ton navigateur · WAV, AIFF, MP3, FLAC"), juce::Rectangle<int> (128, 58, 700, 18), juce::Justification::centredLeft, false);
            return;
        }
        g.setColour (cyan.withAlpha (0.5f)); g.drawRoundedRectangle (r.reduced (1), 18, 2.0f);
        g.setColour (cyan); g.fillRoundedRectangle (16, 24, 46, 46, 12);
        g.setColour (ink); g.setFont (font (22.0f)); g.drawText (u8 ("♪"), juce::Rectangle<int> (16, 24, 46, 46), juce::Justification::centred, false);
        g.setColour (text); g.setFont (font (14.0f));
        g.drawFittedText (shownName, juce::Rectangle<int> (76, 10, 246, 20), juce::Justification::centredLeft, 1, 0.75f);
        g.setColour (muted); g.setFont (font (10.5f, false));
        g.drawFittedText (proc.sourceInfo(), juce::Rectangle<int> (76, 30, 246, 16), juce::Justification::centredLeft, 1, 0.8f);
        g.setFont (font (9.0f));
        const int tf = proc.tempoFrom();
        g.setColour (tf == 0 ? muted : lime);
        g.drawText (tf == 1 ? u8 ("TEMPO DU SAMPLE (corrigé) :") : tf == 2 ? u8 ("TEMPO DU SAMPLE (lu dans le nom du fichier) :") : u8 ("TEMPO DU SAMPLE (trouvé à l'écoute) :"),
                    juce::Rectangle<int> (76, 44, 270, 12), juce::Justification::centredLeft, false);
        // what comes out: always the same rule, written plainly
        {
            const double bars = proc.currentLoopBars();
            const bool prod = proc.outAtProd();
            g.setColour (muted); g.setFont (font (9.5f));
            g.drawText (u8 ("GARDER :"), juce::Rectangle<int> (430, 43, 56, 16), juce::Justification::centredLeft, false);
            g.drawText (u8 ("LES PISTES SORTENT :"), juce::Rectangle<int> (430, 62, 300, 12), juce::Justification::centredLeft, false);
            const juce::Rectangle<float> badge (430.0f, 76.0f, 626.0f, 20.0f);
            g.setColour (lime.withAlpha (prod ? 1.0f : 0.5f)); g.fillRoundedRectangle (badge, 10.0f);
            g.setColour (ink); g.setFont (font (10.5f));
            const juce::String what = (prod ? u8 ("AU TEMPO DE TA PROD · ") + num (proc.sessionBpm()) + " BPM"
                                            : u8 ("AU TEMPO DU SAMPLE · ") + num (proc.bpm()) + u8 (" BPM (lance la lecture dans Ableton pour avoir le tempo de ta prod)"))
                                    + (bars > 0.0 ? u8 (" · BOUCLES DE ") + num (bars) + (bars > 1.0 ? " MESURES" : " MESURE") : juce::String())
                                    + (proc.prodKeyIndex() > 0 ? u8 (" · EN ") + SplitProcessor::keyName (proc.outKeyRoot(), proc.outKeyMinor()).toUpperCase()
                                                                 + (proc.transposeSemis() != 0 ? " (" + juce::String (proc.transposeSemis() > 0 ? "+" : "") + juce::String (proc.transposeSemis()) + (std::abs (proc.transposeSemis()) > 1 ? u8 (" demi-tons)") : u8 (" demi-ton)")) : juce::String())
                                                               : juce::String());
            g.drawFittedText (what, badge.toNearestInt().reduced (10, 0), juce::Justification::centred, 1, 0.7f);
            g.setColour (muted.withAlpha (0.85f)); g.setFont (font (9.0f, false));
            g.drawFittedText (u8 ("Glisse-les dans Ableton à la mesure du sample : elles tombent pile sur la grille. Si une piste n'est pas calée, coupe son Warp : elle est déjà au bon tempo."),
                              juce::Rectangle<int> (430, 97, 626, 12), juce::Justification::centredLeft, 1, 0.7f);
        }
        const juce::Rectangle<float> wr (430, 6, 626, 34);
        drawWave (g, wr, srcPeaks, text.withAlpha (0.85f));
        if (proc.param ("play") > 0.5f && shownPos >= 0.0)
        {
            g.setColour (lime); g.fillRect ((float) (wr.getX() + wr.getWidth() * shownPos), wr.getY() - 4, 2.0f, wr.getHeight() + 8);
        }
        if (dropHot) { g.setColour (lime.withAlpha (0.12f)); g.fillRoundedRectangle (r.reduced (2), 18); }
    }

    void paintStatus (juce::Graphics& g)
    {
        using namespace ui;
        // progress bar under the settings, and the message in the empty result area
        const bool working = proc.busy();
        if (working)
        {
            g.setColour (juce::Colours::white.withAlpha (0.1f)); g.fillRoundedRectangle (0, 2, 1072, 4, 2);
            g.setColour (amber); g.fillRoundedRectangle (0, 2, 1072.0f * juce::jlimit (0.02f, 1.0f, shownProg), 4, 2);
        }
        if (! laneViewsCache.empty()) return;
        const int st = proc.state.load();
        juce::String t = shownMsg;
        if (t.isEmpty())
            t = st == SplitProcessor::Empty ? u8 ("dépose d'abord une boucle en haut")
              : working ? u8 ("découpage en cours… tu peux continuer à travailler dans Ableton")
              : u8 ("choisis ce que tu veux séparer, puis ✂ DÉCOUPER");
        if (working && shownProg > 0.01f) t += "  " + juce::String (juce::roundToInt (shownProg * 100.0f)) + " %";
        g.setColour (soft.withAlpha (0.6f)); g.setFont (font (15.0f));
        g.drawFittedText (t, juce::Rectangle<int> (40, 32, 992, 308), juce::Justification::centred, 3, 0.9f);
    }

    void timerCallback() override
    {
        const int gen = proc.generation.load(), st = proc.state.load();
        const bool busy = proc.busy();
        if (gen != shownGen) { shownGen = gen; refreshLanes(); }
        const auto msg = proc.message(), name = proc.sourceName();
        const float prog = proc.progress.load();
        if (st != shownState || busy != shownBusy || msg != shownMsg || name != shownName || std::abs (prog - shownProg) > 0.004f)
        {
            if (name != shownName || st != shownState) srcPeaks = proc.sourcePeaks();
            shownState = st; shownBusy = busy; shownMsg = msg; shownName = name; shownProg = prog;
            source.repaint(); status.repaint(); cutBtn.repaint(); play.repaint();
            changeBtn.setVisible (st != SplitProcessor::Empty && ! busy && name.isNotEmpty());
            refreshInfo();
            chooseBtn.setVisible (st == SplitProcessor::Empty);
            folderBtn.setVisible (proc.outputFolder().isDirectory());
        }
        const int outKey = (int) std::round (proc.sessionBpm() * 100.0) * 2 + (proc.outAtProd() ? 1 : 0);
        if (outKey != shownOut) { shownOut = outKey; source.repaint(); }
        const int ig = proc.infoGen.load();
        if (ig != shownInfo || busy != infoBusy) { shownInfo = ig; infoBusy = busy; refreshInfo(); }
        const int mode = (int) proc.param ("mode");
        if (mode != shownMode) { shownMode = mode; refreshOptions(); for (auto& b : modeBtns) b.repaint(); }
        // the playhead (only while playing)
        if (proc.param ("play") > 0.5f && ! laneViewsCache.empty() && ! proc.resultIsLoops())
        {
            const double pos = std::fmod (proc.playPos.load() / (double) juce::jmax (1, proc.playLen.load()), 1.0);
            if (std::abs (pos - shownPos) > 0.001) { shownPos = pos; source.repaint (juce::Rectangle<int> (420, 0, 652, 44)); chop.repaint(); }
        }
        else if (shownPos >= 0.0) { shownPos = -1.0; source.repaint(); }
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SplitEditor)
};

inline juce::AudioProcessorEditor* SplitProcessor::createEditor() { return new SplitEditor (*this); }
} // namespace split
