#pragma once

// ZÉNITH, mode Simple: where the song goes (loudness), its style, one big "Puissance",
// and two modes: Prod seule / Prod + voix. Everything here only moves the master's parameters.

#include "PluginProcessor.h"
#include "TchiskibidiSimple.h"

class ZenithPage : public tchk::SimplePage
{
public:
    std::function<void()> onAdvanced;

    explicit ZenithPage (MasterProcessor& p) : proc (p)
    {
        using tchk::Chip;
        const juce::Colour sun (0xffffc85a);
        paintFn = [this] (juce::Graphics& g) { draw (g); };

        for (auto* c : { &modeProd, &modeVoice }) { c->fontSize = 14.0f; addAndMakeVisible (c); }
        modeProd.onClick = [this] { setVoice (false); };
        modeVoice.onClick = [this] { setVoice (true); };

        analyse.onClick = [this] { startAnalyse(); };
        ab.outline = true;
        ab.onClick = [this] { tchk::setParam (proc.apvts, "match", 1.0f); tchk::setParam (proc.apvts, "bypass", bypassed() ? 0.0f : 1.0f); refresh(); };
        advanced.outline = true;
        advanced.onClick = [this] { if (onAdvanced) onAdvanced(); };
        for (auto* c : { &analyse, &ab, &advanced }) { c->fontSize = 12.5f; addAndMakeVisible (c); }

        const juce::StringArray dn { "Spotify", "Apple Music", "YouTube", "SoundCloud / club" };
        for (int i = 0; i < dn.size(); ++i)
        {
            auto* c = dests.add (new Chip (dn[i], sun)); c->fontSize = 12.5f;
            c->onClick = [this, i] { setState ("z_dest", i); tchk::setParam (proc.apvts, "target", (float) destTarget (i)); refresh(); };
            addAndMakeVisible (c);
        }
        const juce::StringArray sn { "Rap", "Drill", "Pop", "R&B", "Lo-fi" };
        for (int i = 0; i < sn.size(); ++i)
        {
            auto* c = styles.add (new Chip (sn[i], sun)); c->fontSize = 12.5f;
            c->onClick = [this, i]
            {
                static const int presetOf[] = { 1, 6, 2, 5, 4 };   // Rap / Trap, Instru 808, Pop / Voix, Doux & naturel, Lo-fi / Chill
                proc.applyPreset (presetOf[i]);
                setState ("z_style", i);
                tchk::setParam (proc.apvts, "target", (float) destTarget (getState ("z_dest", 0)));
                applyPower();
                refresh();
            };
            addAndMakeVisible (c);
        }
        power.discTop = juce::Colour (0xfffff0c0); power.discBottom = juce::Colour (0xffff8a2a); power.ink = juce::Colour (0xff3a1206);
        power.showLabel = false; power.caption = "PUISSANCE";
        power.defaultValue = 0.5f;
        power.valueText = [] (float v) { return juce::String (juce::roundToInt (v * 10.0f)); };
        power.onChange = [this] (float v) { proc.apvts.state.setProperty ("z_power", v, nullptr); applyPower(); };
        addAndMakeVisible (power);
        refresh();
    }

    void resized() override
    {
        analyse.setBounds (300, 24, 150, 32); ab.setBounds (458, 24, 64, 32);
        modeProd.setBounds (28, 84, 290, 44); modeVoice.setBounds (322, 84, 290, 44);
        power.setBounds (210, 220, 220, 220);
        for (int i = 0; i < dests.size(); ++i) dests[i]->setBounds (28 + i * 148, 590, 140, 34);
        for (int i = 0; i < styles.size(); ++i) styles[i]->setBounds (28 + i * 118, 666, 110, 34);
        advanced.setBounds (500, 980, 112, 32);
    }

    // called by the editor's timer
    void tick()
    {
        if (analysing)
        {
            if (proc.outputLoudness.momentary.load() > -45.0f) analyseTicks++;
            if (analyseTicks > 30 * 10)   // 10 s of music heard
            {
                analysing = false; tchk::setParam (proc.apvts, "auto", 0.0f);
                analyse.setButtonText (juce::String (juce::CharPointer_UTF8 ("Réglé \xe2\x9c\x93")));
            }
        }
        if (++frame % 2 == 0) repaint();
    }

    void refresh()
    {
        const bool voice = getState ("z_voice", 0) != 0;
        modeProd.setToggleState (! voice, juce::dontSendNotification);
        modeVoice.setToggleState (voice, juce::dontSendNotification);
        for (int i = 0; i < dests.size(); ++i) dests[i]->setToggleState (i == getState ("z_dest", 0), juce::dontSendNotification);
        for (int i = 0; i < styles.size(); ++i) styles[i]->setToggleState (i == getState ("z_style", -1), juce::dontSendNotification);
        ab.setToggleState (bypassed(), juce::dontSendNotification);
        ab.setButtonText (bypassed() ? "A (avant)" : "A / B");
        power.setValue ((float) (double) proc.apvts.state.getProperty ("z_power", 0.5));
        repaint();
    }

private:
    MasterProcessor& proc;
    tchk::Chip modeProd { "PROD SEULE", juce::Colour (0xffffc85a) }, modeVoice { "PROD + VOIX", juce::Colour (0xffffc85a) };
    tchk::Chip analyse { juce::String (juce::CharPointer_UTF8 ("\xe2\x97\x8e Analyser 10 s")), juce::Colour (0xffffc85a) }, ab { "A / B", juce::Colour (0xffffc85a) };
    tchk::Chip advanced { juce::String (juce::CharPointer_UTF8 ("Avancé \xe2\x96\xb8")), juce::Colour (0xffffc85a) };
    juce::OwnedArray<tchk::Chip> dests, styles;
    tchk::MacroKnob power { "PUISSANCE", juce::Colour (0xffffffff), juce::Colour (0xffffe08a) };
    bool analysing = false; int analyseTicks = 0, frame = 0;

    bool bypassed() const { return proc.apvts.getRawParameterValue ("bypass")->load() > 0.5f; }
    int getState (const char* id, int def) const { return (int) proc.apvts.state.getProperty (id, def); }
    void setState (const char* id, int v) { proc.apvts.state.setProperty (id, v, nullptr); }
    static int destTarget (int d) { static const int t[] = { 0, 1, 2, 4 }; return t[juce::jlimit (0, 3, d)]; }   // index in getTargetNames()
    static float destLufs (int d) { static const float t[] = { -14.0f, -16.0f, -13.0f, -8.0f }; return t[juce::jlimit (0, 3, d)]; }

    void setVoice (bool v) { setState ("z_voice", v ? 1 : 0); applyPower(); refresh(); }

    // PUISSANCE: how dense and coloured the master is (the loudness itself comes from the destination + Analyser)
    void applyPower()
    {
        const float a = (float) (double) proc.apvts.state.getProperty ("z_power", 0.5);
        const bool voice = getState ("z_voice", 0) != 0;
        auto mix = [a] (float lo, float hi) { return lo + (hi - lo) * a; };
        auto set = [this] (const char* id, float v) { tchk::setParam (proc.apvts, id, v); };
        for (auto* id : { "spec_on", "comp_on", "eq_on", "stereo_on", "analog_on", "clip_on", "lim_on" }) set (id, 1.0f);
        set ("spec_amt", mix (0.25f, 0.75f));
        set ("detail", mix (0.15f, 0.55f));
        set ("color", mix (0.10f, 0.60f));
        if (voice)
        {
            // the voice stays clear: gentler glue and clipping, a slower limiter, a centred low end
            set ("glue", mix (0.15f, 0.50f));
            set ("clip_gain", mix (0.0f, 1.5f));
            set ("release", 170.0f);
            set ("bass_mono", 1.0f);
            if (proc.apvts.getRawParameterValue ("width")->load() > 1.08f) set ("width", 1.08f);
        }
        else
        {
            set ("glue", mix (0.20f, 0.70f));
            set ("clip_gain", mix (0.0f, 4.0f));
            set ("release", 70.0f);
        }
    }

    void startAnalyse()
    {
        analysing = true; analyseTicks = 0;
        tchk::setParam (proc.apvts, "target", (float) destTarget (getState ("z_dest", 0)));
        tchk::setParam (proc.apvts, "auto", 1.0f);
        analyse.setButtonText (juce::String (juce::CharPointer_UTF8 ("J'écoute...")));
    }

    void draw (juce::Graphics& g)
    {
        using tchk::LNF;
        const juce::Colour sun (0xffffc85a), dim (0xffd8b89a), card (0xd82a1208);
        const auto c = juce::Point<float> (320.0f, 330.0f);
        const float shortL = proc.outputLoudness.shortTerm.load();
        const float lvl = juce::jlimit (0.0f, 1.0f, (shortL + 30.0f) / 24.0f);
        // the corona grows with the loudness
        const float coronaR = 150.0f + 70.0f * lvl;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffc85a).withAlpha (0.55f), c.x, c.y, juce::Colour (0xffff5020).withAlpha (0.0f), c.x + coronaR + 40.0f, c.y, true));
        g.fillEllipse (juce::Rectangle<float> ((coronaR + 40.0f) * 2, (coronaR + 40.0f) * 2).withCentre (c));
        for (int i = 0; i < 48; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 48.0f;
            const float l = (i % 2 ? 0.75f : 1.0f) * coronaR;
            g.setColour (juce::Colour (0xffffd27a).withAlpha (0.35f));
            g.drawLine (c.x + std::cos (a) * 118.0f, c.y + std::sin (a) * 118.0f, c.x + std::cos (a) * l, c.y + std::sin (a) * l, 2.0f);
        }

        // title
        g.setColour (dim); g.setFont (LNF::font (10.5f)); g.drawText ("T C H I S K I B I D I", 28, 20, 260, 14, juce::Justification::centredLeft);
        g.setColour (sun); g.setFont (LNF::font (32.0f)); g.drawText (juce::String (juce::CharPointer_UTF8 ("ZÉNITH")), 26, 32, 260, 36, juce::Justification::centredLeft);

        tchk::drawTag (g, juce::String (juce::CharPointer_UTF8 ("ÇA PART OÙ ?")), 28, 568, dim);
        tchk::drawTag (g, "STYLE", 28, 644, dim);

        // what the mode does
        const bool voice = getState ("z_voice", 0) != 0;
        tchk::drawCard (g, { 28, 722, 584, 96 }, card, sun.withAlpha (0.35f));
        g.setColour (sun); g.setFont (LNF::font (13.0f));
        g.drawText (voice ? "PROD + VOIX" : "PROD SEULE", 46, 734, 300, 18, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xffffe2b8)); g.setFont (LNF::font (13.0f, false));
        g.drawFittedText (voice ? juce::String (juce::CharPointer_UTF8 ("Pour un morceau complet. La voix reste claire même fort : la compression et la saturation sont plus douces, le limiteur respire plus lentement et le grave reste au centre."))
                                : juce::String (juce::CharPointer_UTF8 ("Pour tes instrus. Punch des kicks, basses tenues et largeur : la compression, la saturation et le limiteur poussent plus fort.")),
                          46, 756, 548, 52, juce::Justification::topLeft, 3);

        // results, in words
        tchk::drawCard (g, { 28, 836, 584, 126 }, card, sun.withAlpha (0.35f), 24.0f);
        const float tp = proc.truePeakHoldDb.load();
        const bool heard = shortL > -60.0f;
        auto stat = [&] (const juce::String& t, const juce::String& v, int x)
        {
            g.setColour (dim); g.setFont (LNF::font (10.5f)); g.drawText (t, x, 852, 160, 14, juce::Justification::centredLeft);
            g.setColour (sun); g.setFont (LNF::font (24.0f)); g.drawText (v, x, 868, 180, 30, juce::Justification::centredLeft);
        };
        stat ("VOLUME", heard ? juce::String (shortL, 1) + " LUFS" : juce::String (juce::CharPointer_UTF8 ("—")), 50);
        stat (juce::String (juce::CharPointer_UTF8 ("CRÊTES")), tp > -90.0f ? juce::String (tp, 1) + " dB" : juce::String (juce::CharPointer_UTF8 ("—")), 240);
        stat ("DYNAMIQUE", heard && tp > -90.0f ? juce::String (juce::jmax (0.0f, tp - shortL), 0) + " dB" : juce::String (juce::CharPointer_UTF8 ("—")), 410);
        const int d = getState ("z_dest", 0);
        const juce::StringArray dn { "Spotify", "Apple Music", "YouTube", "SoundCloud" };
        const float target = destLufs (d);
        juce::String msg; juce::Colour mc = sun;
        if (bypassed()) { msg = juce::String (juce::CharPointer_UTF8 ("Tu écoutes AVANT le master (même volume)")); mc = juce::Colour (0xff8ac8ff); }
        else if (! heard) msg = juce::String (juce::CharPointer_UTF8 ("Lance la lecture, puis clique Analyser"));
        else if (std::abs (shortL - target) < 1.5f && tp <= -0.8f) { msg = juce::String (juce::CharPointer_UTF8 ("Prêt pour ")) + dn[d] + juce::String (juce::CharPointer_UTF8 (" \xe2\x9c\x93")); mc = juce::Colour (0xff2fd27a); }
        else if (shortL > target + 1.5f) msg = juce::String (juce::CharPointer_UTF8 ("Un peu trop fort pour ")) + dn[d] + " : clique Analyser";
        else msg = juce::String (juce::CharPointer_UTF8 ("Encore un peu bas pour ")) + dn[d] + " : clique Analyser";
        g.setColour (mc); g.setFont (LNF::font (15.0f));
        g.drawText (msg, 50, 914, 540, 22, juce::Justification::centredLeft);
    }
};
