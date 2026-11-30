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

        const juce::StringArray sn { "Rap clair", "Rap sombre", "Chant pop", juce::String (juce::CharPointer_UTF8 ("R&B aérien")), "Autotune fort" };
        for (int i = 0; i < sn.size(); ++i)
        {
            auto* c = styles.add (new Chip (sn[i], mint)); c->fontSize = 12.5f;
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
            auto* c = steps.add (new Chip (pn[i], mint)); c->fontSize = 11.5f;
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
        tuneOn.setBounds (560, 376, 86, 26); takeKey.setBounds (560, 444, 190, 26);
        tuneFeel.setBounds (560, 478, 190, 44);
        for (int i = 0; i < steps.size(); ++i) steps[i]->setBounds (28 + i * 122, 590, 114, 32);
        advanced.setBounds (640, 738, 112, 30);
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
    const juce::Colour mint { 0xff7dffd0 };
    tchk::Chip analyse { juce::String (juce::CharPointer_UTF8 ("\xe2\x97\x8e Analyser ma voix")), juce::Colour (0xff7dffd0) }, ab { "A / B", juce::Colour (0xff7dffd0) };
    tchk::Chip advanced { juce::String (juce::CharPointer_UTF8 ("Avancé \xe2\x96\xb8")), juce::Colour (0xff7dffd0) };
    tchk::Chip tuneOn { "OFF", juce::Colour (0xff7dffd0) }, takeKey { juce::String (juce::CharPointer_UTF8 ("Prendre la tonalité de Supernova")), juce::Colour (0xff7dffd0) };
    juce::OwnedArray<tchk::Chip> styles, steps;
    tchk::MacroKnob presence { juce::String (juce::CharPointer_UTF8 ("Présence")), juce::Colour (0xff7dffd0), juce::Colour (0xff3ac8a0) };
    tchk::MacroKnob air { "Air", juce::Colour (0xffa8a8ff), juce::Colour (0xffd0d0ff) };
    tchk::MacroKnob space { "Espace", juce::Colour (0xffff8ae0), juce::Colour (0xffb48cff) };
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
        const juce::Colour dim (0xff9ad8c8), card (0xd80a2a3a);
        // aurora curtains
        const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
        for (int k = 0; k < 3; ++k)
        {
            juce::Path p;
            for (int x = 0; x <= 780; x += 20)
            {
                const juce::Point<float> q ((float) x, 150.0f + 12.0f * (float) k + 14.0f * std::sin ((float) x * 0.012f + (float) t * (0.3f + 0.1f * (float) k) + (float) k));
                if (x == 0) p.startNewSubPath (q); else p.lineTo (q);
            }
            const juce::Colour cols[] = { juce::Colour (0xff7dffd0), juce::Colour (0xffa8a8ff), juce::Colour (0xffff8ae0) };
            g.setColour (cols[k].withAlpha (0.08f)); g.strokePath (p, juce::PathStrokeType (30.0f));
            g.setColour (cols[k].withAlpha (0.35f)); g.strokePath (p, juce::PathStrokeType (1.5f));
        }
        g.setColour (dim); g.setFont (LNF::font (10.5f)); g.drawText ("T C H I S K I B I D I", 28, 20, 260, 14, juce::Justification::centredLeft);
        g.setColour (mint); g.setFont (LNF::font (32.0f)); g.drawText ("AURORA", 26, 32, 260, 36, juce::Justification::centredLeft);
        // the microphone, lit by the voice
        const float lv = juce::jlimit (0.0f, 1.0f, (proc.outputPeakDb.load() + 40.0f) / 40.0f);
        const juce::Rectangle<float> head (320, 170, 140, 200);
        g.setGradientFill (juce::ColourGradient (mint.withAlpha (0.25f + 0.4f * lv), head.getCentreX(), head.getCentreY(), mint.withAlpha (0.0f), head.getCentreX() + 170, head.getCentreY(), true));
        g.fillEllipse (head.expanded (70));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe0fff6), head.getX() + 40, head.getY() + 40, juce::Colour (0xff0a4a3a), head.getRight(), head.getBottom(), true));
        g.fillRoundedRectangle (head, 70.0f);
        g.saveState(); { juce::Path hp; hp.addRoundedRectangle (head, 70.0f); g.reduceClipRegion (hp); }
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        for (float x = head.getX(); x < head.getRight(); x += 9.0f) g.drawVerticalLine ((int) x, head.getY(), head.getBottom());
        for (float y = head.getY(); y < head.getBottom(); y += 9.0f) g.drawHorizontalLine ((int) y, head.getX(), head.getRight());
        g.restoreState();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a3a4a), 310, 0, juce::Colour (0xffa8c8d8), 390, 0, true));
        g.fillRoundedRectangle (310, 360, 160, 24, 12); g.fillRect (382.0f, 384.0f, 16.0f, 50.0f); g.fillRoundedRectangle (345, 430, 90, 12, 6);
        // autotune card
        tchk::drawCard (g, { 548, 362, 214, 168 }, card, mint.withAlpha (0.35f), 16.0f);
        tchk::drawTag (g, "AUTOTUNE", 656, 382, dim);
        const int key = (int) par ("tune_key"), sc = (int) par ("tune_scale");
        g.setColour (LNF::text); g.setFont (LNF::font (13.5f));
        g.drawText (tchk::AutoTune::keyNames()[key] + " " + tchk::AutoTune::scaleNames()[sc].toLowerCase(), 560, 410, 196, 20, juce::Justification::centredLeft);
        if (! link.ok) { g.setColour (dim); g.setFont (LNF::font (10.5f, false)); g.drawText (juce::String (juce::CharPointer_UTF8 ("Change la tonalité dans Avancé")), 560, 446, 196, 18, juce::Justification::centredLeft); }
        tchk::drawTag (g, "LE CHEMIN DE TA VOIX", 28, 568, dim);
        // what I did, in words
        tchk::drawCard (g, { 28, 640, 724, 86 }, card, mint.withAlpha (0.35f), 22.0f);
        tchk::drawTag (g, "CE QUE J'AI FAIT", 48, 652, dim);
        g.setColour (LNF::text); g.setFont (LNF::font (13.0f, false));
        g.drawFittedText (result.isNotEmpty() ? result : juce::String (juce::CharPointer_UTF8 ("Choisis un style, puis clique « Analyser ma voix » pendant que ta voix joue : je règle le reste.")),
                          48, 672, 684, 44, juce::Justification::topLeft, 2);
        if (par ("bypass") > 0.5f) { g.setColour (juce::Colour (0xff8ac8ff)); g.setFont (LNF::font (12.0f)); g.drawText (juce::String (juce::CharPointer_UTF8 ("Tu écoutes ta voix BRUTE")), 380, 60, 260, 16, juce::Justification::centredLeft); }
    }
};
