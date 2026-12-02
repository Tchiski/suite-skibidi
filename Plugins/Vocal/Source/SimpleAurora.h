#pragma once

// AURORA, mode Simple: a style, three big knobs (Présence, Air, Espace), the autotune that can take
// the key of Supernova, "Analyser ma voix", and the path of the voice (each step on / off).

#include "PluginProcessor.h"
#include "TchiskibidiSimple.h"
#include "TchiskibidiLink.h"

class AuroraPage : public tchk::SimplePage
{
public:
    std::function<void()> onAdvanced;

    explicit AuroraPage (VocalProcessor& p) : proc (p)
    {
        using tchk::Chip;
        paintFn = [this] (juce::Graphics& g) { draw (g); };
        analyse.onClick = [this] { proc.startAnalysis(); analyseTicks = 0; result = juce::String (juce::CharPointer_UTF8 ("J'écoute ta voix... chante ou rappe 8 secondes.")); analyse.setButtonText (juce::String (juce::CharPointer_UTF8 ("J'écoute..."))); repaint(); };
        ab.outline = true;
        ab.onClick = [this] { set ("bypass", par ("bypass") > 0.5f ? 0.0f : 1.0f); refresh(); };
        advanced.outline = true;
        advanced.onClick = [this] { if (onAdvanced) onAdvanced(); };
        for (auto* c : { &analyse, &ab, &advanced }) { c->fontSize = 12.5f; addAndMakeVisible (c); }
        tchk::styleChips ({ &analyse, &ab, &advanced, &tuneOn, &takeKey }, deep);
        for (auto* k : { &presence, &air, &space }) { k->discTop = juce::Colour (0xff1c3a44); k->discBottom = juce::Colour (0xff050e14); }

        const juce::StringArray sn { "Rap clair", "Rap sombre", "Chant pop", juce::String (juce::CharPointer_UTF8 ("R&B aérien")), "Autotune fort" };
        for (int i = 0; i < sn.size(); ++i)
        {
            auto* c = styles.add (new Chip (sn[i], mint)); c->fontSize = 12.5f; tchk::styleChips ({ c }, deep);
            c->onClick = [this, i] { applyStyle (i); };
            addAndMakeVisible (c);
        }
        auto knob = [this] (tchk::MacroKnob& k, const char* key, std::function<void (float)> fn)
        {
            k.onChange = [this, key, fn] (float v) { proc.apvts.state.setProperty (key, v, nullptr); fn (v); };
            addAndMakeVisible (k);
        };
        presence.sub = "ta voix devant le beat"; air.sub = "brillance, souffle doux"; space.sub = juce::String (juce::CharPointer_UTF8 ("écho + réverb dosés"));
        knob (presence, "a_pres", [this] (float v) { applyPresence (v); });
        knob (air, "a_air", [this] (float v) { applyAir (v); });
        knob (space, "a_space", [this] (float v) { applySpace (v); });

        tuneOn.onClick = [this] { set ("tune_on", par ("tune_on") > 0.5f ? 0.0f : 1.0f); refresh(); };
        takeKey.outline = true;
        takeKey.onClick = [this] { takeSupernovaKey(); };
        for (auto* c : { &tuneOn, &takeKey }) { c->fontSize = 11.5f; addAndMakeVisible (c); }
        tuneFeel.onChange = [this] (float v) { set ("tune_speed", 400.0f * (1.0f - v) * (1.0f - v)); set ("tune_amount", 0.5f + 0.5f * v); };
        addAndMakeVisible (tuneFeel);

        const char* ids[] = { "level_on", "tune_on", "deess_on", "eq_on", "comp_on", "verb_on" };
        const juce::StringArray pn { "Niveau", "Autotune", juce::String (juce::CharPointer_UTF8 ("« S » adoucis")), "Couleur", "Compression", "Espace" };
        for (int i = 0; i < 6; ++i)
        {
            auto* c = steps.add (new Chip (pn[i], mint)); c->fontSize = 11.5f; tchk::styleChips ({ c }, deep);
            const juce::String id (ids[i]);
            c->onClick = [this, id] { set (id.toRawUTF8(), par (id.toRawUTF8()) > 0.5f ? 0.0f : 1.0f); refresh(); };
            addAndMakeVisible (c);
        }
        refresh();
    }

    void resized() override
    {
        analyse.setBounds (380, 24, 176, 32); ab.setBounds (564, 24, 74, 32);
        for (int i = 0; i < styles.size(); ++i) styles[i]->setBounds (28 + i * 146, 92, 140, 32);
        presence.setBounds (40, 156, 170, 186);
        air.setBounds (40, 356, 170, 186);
        space.setBounds (570, 156, 170, 186);
        tuneOn.setBounds (664, 372, 76, 26); takeKey.setBounds (560, 440, 190, 26);
        tuneFeel.setBounds (560, 474, 190, 44);
        for (int i = 0; i < steps.size(); ++i) steps[i]->setBounds (40 + i * 117, 594, 112, 30);
        advanced.setBounds (634, 674, 118, 30);
    }

    void tick()
    {
        if (proc.analysing.load())
        {
            ++analyseTicks;
            if (proc.anSamples.load() > (int) (proc.getSampleRate() * 8.0) || analyseTicks > 30 * 25) finishAnalysis();
        }
        if (++frame % 3 == 0) repaint();
    }

    void refresh()
    {
        auto st = [this] (const char* k, float def) { return (float) (double) proc.apvts.state.getProperty (k, def); };
        presence.setValue (st ("a_pres", juce::jlimit (0.0f, 1.0f, (par ("presence") + 1.0f) / 8.0f)));
        air.setValue (st ("a_air", juce::jlimit (0.0f, 1.0f, (par ("air") + 2.0f) / 9.0f)));
        space.setValue (st ("a_space", juce::jlimit (0.0f, 1.0f, par ("verb_mix") / 0.35f)));
        tuneFeel.setValue (juce::jlimit (0.0f, 1.0f, 1.0f - std::sqrt (par ("tune_speed") / 400.0f)));
        const int style = (int) proc.apvts.state.getProperty ("a_style", -1);
        for (int i = 0; i < styles.size(); ++i) styles[i]->setToggleState (i == style, juce::dontSendNotification);
        tuneOn.setToggleState (par ("tune_on") > 0.5f, juce::dontSendNotification);
        tuneOn.setButtonText (par ("tune_on") > 0.5f ? "ON" : "OFF");
        const char* ids[] = { "level_on", "tune_on", "deess_on", "eq_on", "comp_on", "verb_on" };
        for (int i = 0; i < steps.size(); ++i) steps[i]->setToggleState (par (ids[i]) > 0.5f, juce::dontSendNotification);
        ab.setToggleState (par ("bypass") > 0.5f, juce::dontSendNotification);
        ab.setButtonText (par ("bypass") > 0.5f ? "A (brut)" : "A / B");
        link = tchk::link::read();
        takeKey.setVisible (link.ok);
        repaint();
    }

private:
    VocalProcessor& proc;
    const juce::Colour mint { 0xff7dffd0 }, deep { 0xff0c3038 };
    tchk::Chip analyse { juce::String (juce::CharPointer_UTF8 ("\xe2\x97\x8e Analyser ma voix")), juce::Colour (0xff7dffd0) }, ab { "A / B", juce::Colour (0xff7dffd0) };
    tchk::Chip advanced { juce::String (juce::CharPointer_UTF8 ("Avancé \xe2\x96\xb8")), juce::Colour (0xff7dffd0) };
    tchk::Chip tuneOn { "OFF", juce::Colour (0xff7dffd0) }, takeKey { juce::String (juce::CharPointer_UTF8 ("Prendre la tonalité de Supernova")), juce::Colour (0xff7dffd0) };
    juce::OwnedArray<tchk::Chip> styles, steps;
    tchk::MacroKnob presence { juce::String (juce::CharPointer_UTF8 ("PRÉSENCE")), juce::Colour (0xff7dffd0), juce::Colour (0xff3ac8a0) };
    tchk::MacroKnob air { "AIR", juce::Colour (0xffa8a8ff), juce::Colour (0xffd0d0ff) };
    tchk::MacroKnob space { "ESPACE", juce::Colour (0xffff8ae0), juce::Colour (0xffb48cff) };
    tchk::MacroSlider tuneFeel { "naturel", "robot", juce::Colour (0xff7dffd0), juce::Colour (0xffa8a8ff) };
    tchk::link::Data link;
    juce::String result;
    int analyseTicks = 0, frame = 0;

    float par (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void set (const char* id, float v) { tchk::setParam (proc.apvts, id, v); }

    void applyPresence (float v) { set ("eq_on", 1); set ("comp_on", 1); set ("presence", -1.0f + 8.0f * v); set ("mud", 0.15f + 0.35f * v); set ("comp_amt", 0.35f + 0.4f * v); set ("level_amt", 0.4f + 0.3f * v); }
    void applyAir (float v) { set ("eq_on", 1); set ("deess_on", 1); set ("air", -2.0f + 9.0f * v); set ("deess_amt", 0.3f + 0.35f * v); }
    void applySpace (float v)
    {
        set ("verb_on", v > 0.03f ? 1.0f : 0.0f); set ("verb_mix", 0.35f * v); set ("verb_size", 0.35f + 0.5f * v);
        set ("delay_on", v > 0.45f ? 1.0f : 0.0f); set ("delay_mix", juce::jlimit (0.0f, 0.25f, (v - 0.45f) * 0.45f));
        set ("dbl_on", v > 0.7f ? 1.0f : 0.0f); set ("dbl_amt", 0.3f);
    }

    void applyStyle (int i)
    {
        static const int presetOf[] = { 0, 0, 2, 1, 7 };   // Rap lead, Rap lead (darker), Chant pop, Rap douce / melo, Travis-style autotune
        proc.applyPreset (presetOf[i]);
        if (i == 1) { set ("air", 0.5f); set ("presence", 1.5f); set ("warmth", 0.45f); }
        if (i == 3) { set ("air", 5.0f); set ("verb_mix", 0.3f); }
        proc.apvts.state.setProperty ("a_style", i, nullptr);
        for (auto* k : { "a_pres", "a_air", "a_space" }) proc.apvts.state.removeProperty (k, nullptr);   // knobs follow the new style
        refresh();
    }

    void takeSupernovaKey()
    {
        if (! link.ok) return;
        set ("tune_key", (float) link.root);
        set ("tune_scale", (link.scale == 0 || link.scale == 5) ? 1.0f : 2.0f);   // major-like -> Majeur, the others -> Mineur
        set ("tune_on", 1.0f);
        refresh();
    }

    void finishAnalysis()
    {
        proc.analysing = false;
        analyse.setButtonText (juce::String (juce::CharPointer_UTF8 ("\xe2\x97\x8e Analyser ma voix")));
        const float lo = proc.anLow.load(), mid = proc.anMid.load(), hi = proc.anHigh.load();
        if (proc.anSamples.load() < (int) (proc.getSampleRate() * 2.0) || mid <= 0.0f || lo <= 0.0f)
        { result = juce::String (juce::CharPointer_UTF8 ("Je n'ai pas assez entendu ta voix : lance la lecture et réessaie.")); repaint(); return; }
        const float midLow = 10.0f * std::log10 (mid / lo), highMid = 10.0f * std::log10 (juce::jmax (1e-9f, hi) / mid);
        juce::StringArray did;
        float pres = presence.getValue(), a = air.getValue();
        if (midLow < -12.0f) { pres = juce::jmin (1.0f, pres + 0.2f); did.add (juce::String (juce::CharPointer_UTF8 ("Ta voix était un peu sombre : + présence."))); }
        else if (midLow > -4.0f) { pres = juce::jmax (0.0f, pres - 0.15f); did.add (juce::String (juce::CharPointer_UTF8 ("Ta voix était déjà très en avant : présence adoucie."))); }
        if (highMid > -6.0f) { a = juce::jmax (0.0f, a - 0.15f); set ("deess_amt", 0.65f); did.add (juce::String (juce::CharPointer_UTF8 ("Beaucoup de « s » : adoucis."))); }
        else if (highMid < -16.0f) { a = juce::jmin (1.0f, a + 0.2f); did.add (juce::String (juce::CharPointer_UTF8 ("Peu d'aigus : + air."))); }
        set ("level_on", 1.0f); did.add (juce::String (juce::CharPointer_UTF8 ("Niveau égalisé automatiquement.")));
        presence.setValue (pres, true); air.setValue (a, true);
        result = did.joinIntoString (" ");
        refresh();
    }

    void draw (juce::Graphics& g)
    {
        using tchk::LNF;
        namespace sh = tchk::shapes;
        const juce::Colour dim (0xff9ad8c8), panelTop (0xff0e3440), panelBottom (0xff04121a), violet (0xffa8a8ff), rose (0xffff8ae0);
        const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
        // aurora: hundreds of fine rays of light, drifting slowly
        juce::Random ar (11);
        for (int i = 0; i < 220; ++i)
        {
            const float base = ar.nextFloat() * 780.0f;
            const float x = base + 14.0f * std::sin ((float) t * 0.2f + base * 0.01f);
            const float top = 30.0f + 30.0f * std::sin (base * 0.008f + (float) t * 0.15f);
            const float h = 90.0f + 110.0f * (0.5f + 0.5f * std::sin (base * 0.013f + (float) t * 0.3f));
            const float hue = 0.5f + 0.5f * std::sin (base * 0.006f);
            const juce::Colour col = mint.interpolatedWith (hue > 0.6f ? violet : rose, juce::jlimit (0.0f, 1.0f, (hue - 0.4f) * 1.4f));
            g.setGradientFill (juce::ColourGradient (col.withAlpha (0.0f), x, top, col.withAlpha (0.05f + 0.12f * ar.nextFloat()), x, top + h, false));
            g.fillRect (x, top, 1.6f, h);
        }
        tchk::drawTitle (g, "AURORA", 26.0f, 20.0f, juce::Colour (0xffe0fff4), mint.darker (0.35f), dim);

        // the microphone: chrome, a domed grille lit by the voice
        const float lv = juce::jlimit (0.0f, 1.0f, (proc.outputPeakDb.load() + 40.0f) / 40.0f);
        const juce::Rectangle<float> head (322, 164, 136, 196);
        g.setGradientFill (juce::ColourGradient (mint.withAlpha (0.18f + 0.35f * lv), head.getCentreX(), head.getCentreY(), mint.withAlpha (0.0f), head.getCentreX() + 190, head.getCentreY(), true));
        g.fillEllipse (head.expanded (90));
        juce::Path hp; hp.addRoundedRectangle (head, 68.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillPath (hp, juce::AffineTransform::translation (0, 6));
        {
            juce::ColourGradient dome (juce::Colour (0xffd8f6ee), head.getX() + 34, head.getY() + 40, juce::Colour (0xff0c2a30), head.getRight(), head.getBottom(), true);
            dome.addColour (0.5, juce::Colour (0xff4a8a84));
            g.setGradientFill (dome); g.fillPath (hp);
            g.saveState(); g.reduceClipRegion (hp);
            // woven grille: two diagonal meshes, darker towards the edges
            for (int k = -20; k < 40; ++k)
            {
                const float o = (float) k * 8.0f;
                g.setColour (juce::Colours::black.withAlpha (0.22f));
                g.drawLine (head.getX() + o, head.getY(), head.getX() + o - 200.0f, head.getY() + 200.0f, 0.8f);
                g.drawLine (head.getX() + o - 200.0f, head.getY(), head.getX() + o, head.getY() + 200.0f, 0.8f);
            }
            g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.0f), head.getCentreX(), head.getCentreY() - 20, juce::Colours::black.withAlpha (0.55f), head.getRight() + 10, head.getCentreY(), true));
            g.fillRect (head);
            g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillEllipse (head.getX() + 26, head.getY() + 22, 34, 60);
            g.restoreState();
            g.setColour (juce::Colours::white.withAlpha (0.6f)); g.strokePath (hp, juce::PathStrokeType (1.2f));
        }
        auto chrome = [&] (juce::Rectangle<float> r, float rad)
        {
            juce::ColourGradient cg (juce::Colour (0xff2a3640), r.getX(), 0, juce::Colour (0xff1a2228), r.getRight(), 0, false);
            cg.addColour (0.3, juce::Colour (0xffe8f2f6)); cg.addColour (0.5, juce::Colour (0xff8aa0aa)); cg.addColour (0.7, juce::Colour (0xffc8d8de));
            g.setGradientFill (cg); g.fillRoundedRectangle (r, rad);
            g.setColour (juce::Colours::white.withAlpha (0.4f)); g.drawRoundedRectangle (r, rad, 0.8f);
        };
        chrome ({ 312, 352, 156, 22 }, 11.0f);
        chrome ({ 382, 374, 16, 52 }, 3.0f);
        chrome ({ 342, 424, 96, 12 }, 6.0f);

        // panels
        sh::drawFacetPanel (g, { 548, 358, 214, 170 }, mint, 16.0f, 6, 0.86f, panelTop, panelBottom);
        sh::drawFacetPanel (g, { 28, 560, 724, 76 }, mint, 14.0f, 3, 0.7f, panelTop, panelBottom);
        sh::drawFacetPanel (g, { 28, 648, 594, 82 }, mint, 16.0f, 12, 0.86f, panelTop, panelBottom);
        tchk::drawTag (g, "AUTOTUNE", 566, 378, dim);
        const int key = (int) par ("tune_key"), sc = (int) par ("tune_scale");
        g.setColour (LNF::text); g.setFont (LNF::font (14.0f));
        g.drawText (tchk::AutoTune::keyNames()[key] + " " + tchk::AutoTune::scaleNames()[sc].toLowerCase(), 566, 404, 180, 22, juce::Justification::centredLeft);
        if (! link.ok) { g.setColour (dim); g.setFont (LNF::font (10.5f, false)); g.drawText (juce::String (juce::CharPointer_UTF8 ("Change la tonalité dans Avancé")), 566, 442, 180, 18, juce::Justification::centredLeft); }
        tchk::drawTag (g, "LE CHEMIN DE TA VOIX", 46, 572, dim);
        tchk::drawTag (g, "CE QUE J'AI FAIT", 48, 662, dim);
        g.setColour (LNF::text); g.setFont (LNF::font (12.5f, false));
        g.drawFittedText (result.isNotEmpty() ? result : juce::String (juce::CharPointer_UTF8 ("Choisis un style, puis clique « Analyser ma voix » pendant que ta voix joue : je règle le reste.")),
                          48, 680, 560, 44, juce::Justification::topLeft, 2);
        if (par ("bypass") > 0.5f) { g.setColour (juce::Colour (0xff8ac8ff)); g.setFont (LNF::font (12.0f)); g.drawText (juce::String (juce::CharPointer_UTF8 ("Tu écoutes ta voix BRUTE")), 380, 62, 260, 16, juce::Justification::centredLeft); }
    }
};
