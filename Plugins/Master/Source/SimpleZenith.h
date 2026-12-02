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
        tchk::styleChips ({ &modeProd, &modeVoice, &analyse, &ab, &advanced }, juce::Colour (0xff3a1a0c));
        ab.outline = true;
        ab.onClick = [this] { tchk::setParam (proc.apvts, "match", 1.0f); tchk::setParam (proc.apvts, "bypass", bypassed() ? 0.0f : 1.0f); refresh(); };
        advanced.outline = true;
        advanced.onClick = [this] { if (onAdvanced) onAdvanced(); };
        for (auto* c : { &analyse, &ab, &advanced }) { c->fontSize = 12.5f; addAndMakeVisible (c); }

        const juce::StringArray dn { "Spotify", "Apple Music", "YouTube", "SoundCloud / club" };
        for (int i = 0; i < dn.size(); ++i)
        {
            auto* c = dests.add (new Chip (dn[i], sun)); c->fontSize = 12.5f;
            c->onClick = [this, i] { setState ("z_dest", i); tchk::setParam (proc.apvts, "target", (float) destTarget (i)); startAnalyse(); refresh(); };
            tchk::styleChips ({ c }, juce::Colour (0xff3a1a0c));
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
                proc.matchState = 0;   // the loudness has to be measured again
                refresh();
            };
            tchk::styleChips ({ c }, juce::Colour (0xff3a1a0c));
            addAndMakeVisible (c);
        }
        power.ink = juce::Colour (0xff3a1206);
        power.showLabel = false; power.caption = "PUISSANCE"; power.ringOnly = true;
        power.defaultValue = 0.5f;
        power.valueText = [] (float v) { return juce::String (juce::roundToInt (v * 10.0f)); };
        power.onChange = [this] (float v) { proc.apvts.state.setProperty ("z_power", v, nullptr); applyPower(); proc.matchState = 0; };
        addAndMakeVisible (power);
        refresh();
    }

    void resized() override
    {
        analyse.setBounds (300, 24, 150, 32); ab.setBounds (458, 24, 64, 32);
        modeProd.setBounds (40, 88, 276, 40); modeVoice.setBounds (324, 88, 276, 40);
        power.setBounds (180, 190, 280, 280);
        for (int i = 0; i < dests.size(); ++i) dests[i]->setBounds (46 + i * 138, 600, 134, 32);
        for (int i = 0; i < styles.size(); ++i) styles[i]->setBounds (46 + i * 110, 676, 106, 32);
        advanced.setBounds (488, 984, 120, 30);
    }

    // called by the editor's timer
    void tick()
    {
        const int st = proc.matchState.load();
        if (st != lastMatch)
        {
            lastMatch = st;
            analyse.setButtonText (st == 1 ? juce::String (juce::CharPointer_UTF8 ("Je règle...")) : juce::String (juce::CharPointer_UTF8 ("\xe2\x97\x8e Analyser")));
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
    tchk::Chip analyse { juce::String (juce::CharPointer_UTF8 ("\xe2\x97\x8e Analyser")), juce::Colour (0xffffc85a) }, ab { "A / B", juce::Colour (0xffffc85a) };
    tchk::Chip advanced { juce::String (juce::CharPointer_UTF8 ("Avancé \xe2\x96\xb8")), juce::Colour (0xffffc85a) };
    juce::OwnedArray<tchk::Chip> dests, styles;
    tchk::MacroKnob power { "PUISSANCE", juce::Colour (0xffffffff), juce::Colour (0xffffe08a) };
    int frame = 0, lastMatch = -1;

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

    // the master listens to the loud part and sets its gain until the loudness of the destination is reached
    void startAnalyse()
    {
        tchk::setParam (proc.apvts, "target", (float) destTarget (getState ("z_dest", 0)));
        proc.startLoudnessMatch();
    }

    void draw (juce::Graphics& g)
    {
        using tchk::LNF;
        namespace sh = tchk::shapes;
        const juce::Colour gold (0xffffc85a), amber (0xffff9a3d), dim (0xffd8b89a), ink (0xffffe9c8);
        const juce::Colour panelTop (0xff3a1a0c), panelBottom (0xff160804);
        const auto c = juce::Point<float> (320.0f, 330.0f);
        const float shortL = proc.outputLoudness.shortTerm.load();
        const float lvl = juce::jlimit (0.0f, 1.0f, (shortL + 30.0f) / 24.0f);
        const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;

        tchk::drawTitle (g, juce::String (juce::CharPointer_UTF8 ("ZÉNITH")), 26.0f, 20.0f, juce::Colour (0xfffff0c8), gold.darker (0.3f), dim);

        // the sun: bloom, a fine corona that grows with the loudness, a polished disc
        g.setGradientFill (juce::ColourGradient (gold.withAlpha (0.40f + 0.25f * lvl), c.x, c.y, amber.withAlpha (0.0f), c.x + 230.0f, c.y, true));
        g.fillEllipse (juce::Rectangle<float> (460, 460).withCentre (c));
        juce::Random rr (7);
        for (int i = 0; i < 160; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 160.0f + rr.nextFloat() * 0.02f;
            const float len = (18.0f + rr.nextFloat() * 60.0f) * (0.55f + 0.7f * lvl) * (0.85f + 0.15f * std::sin ((float) t * 1.3f + (float) i));
            const auto p1 = c.getPointOnCircumference (112.0f, a), p2 = c.getPointOnCircumference (112.0f + len, a);
            g.setColour (juce::Colour (0xffffe0a0).withAlpha (0.08f + 0.22f * rr.nextFloat()));
            g.drawLine ({ p1, p2 }, 1.0f);
        }
        {
            const float R = 104.0f;
            juce::ColourGradient disc (juce::Colour (0xfffffbea), c.x - R * 0.35f, c.y - R * 0.45f, juce::Colour (0xff9a3410), c.x + R * 0.8f, c.y + R, true);
            disc.addColour (0.25, juce::Colour (0xffffe39a)); disc.addColour (0.6, juce::Colour (0xffff9a3d));
            g.setGradientFill (disc); g.fillEllipse (juce::Rectangle<float> (R * 2, R * 2).withCentre (c));
            // slow granulation on the surface
            for (int k = 0; k < 9; ++k)
            {
                const float ang = (float) t * 0.05f + (float) k * 0.7f, d = 20.0f + 55.0f * (float) ((k * 37) % 10) / 10.0f;
                const auto q = c + juce::Point<float> (std::cos (ang), std::sin (ang)) * d;
                g.setColour (juce::Colour (0xffffffff).withAlpha (0.06f)); g.fillEllipse (juce::Rectangle<float> (34, 22).withCentre (q));
            }
            g.setColour (juce::Colour (0xfffff3d0).withAlpha (0.8f)); g.drawEllipse (juce::Rectangle<float> (R * 2, R * 2).withCentre (c), 1.2f);
        }

        // panels, cut like Supernova's
        sh::drawFacetPanel (g, { 28, 556, 584, 160 }, gold, 18.0f, 4, 0.82f, panelTop, panelBottom);
        sh::drawFacetPanel (g, { 28, 734, 584, 92 }, gold, 16.0f, 9, 0.82f, panelTop, panelBottom);
        sh::drawFacetPanel (g, { 28, 842, 584, 128 }, gold, 18.0f, 13, 0.88f, panelTop, panelBottom);
        tchk::drawTag (g, juce::String (juce::CharPointer_UTF8 ("ÇA PART OÙ ?")), 48, 576, dim);
        tchk::drawTag (g, "STYLE", 48, 652, dim);

        const bool voice = getState ("z_voice", 0) != 0;
        g.setColour (gold); g.setFont (LNF::font (12.0f));
        g.drawText (voice ? "PROD + VOIX" : "PROD SEULE", 48, 746, 300, 16, juce::Justification::centredLeft);
        g.setColour (ink); g.setFont (LNF::font (12.5f, false));
        g.drawFittedText (voice ? juce::String (juce::CharPointer_UTF8 ("Pour un morceau complet. La voix reste claire même fort : compression et saturation plus douces, limiteur plus lent, grave au centre."))
                                : juce::String (juce::CharPointer_UTF8 ("Pour tes instrus. Punch des kicks, basses tenues et largeur : compression, saturation et limiteur poussent plus fort.")),
                          48, 766, 544, 50, juce::Justification::topLeft, 3);

        // results
        const float tp = proc.truePeakHoldDb.load();
        const bool heard = shortL > -60.0f;
        auto stat = [&] (const juce::String& tt, const juce::String& v, int x)
        {
            g.setColour (dim); g.setFont (LNF::font (10.0f)); g.drawText (tt, x, 858, 160, 14, juce::Justification::centredLeft);
            g.setColour (ink); g.setFont (LNF::font (22.0f)); g.drawText (v, x, 874, 180, 28, juce::Justification::centredLeft);
        };
        const juce::String dash (juce::CharPointer_UTF8 ("\xe2\x80\x94"));
        stat ("VOLUME", heard ? juce::String (shortL, 1) + " LUFS" : dash, 50);
        stat (juce::String (juce::CharPointer_UTF8 ("CRÊTES")), tp > -90.0f ? juce::String (tp, 1) + " dB" : dash, 236);
        stat ("DYNAMIQUE", heard && tp > -90.0f ? juce::String (juce::jmax (0.0f, tp - shortL), 0) + " dB" : dash, 404);
        g.setColour (gold.withAlpha (0.25f)); g.drawHorizontalLine (912, 48.0f, 592.0f);

        const int d = getState ("z_dest", 0);
        const juce::StringArray dn { "Spotify", "Apple Music", "YouTube", "SoundCloud" };
        const float target = destLufs (d);
        const int st = proc.matchState.load();
        juce::String msg; juce::Colour mc = gold;
        if (bypassed()) { msg = juce::String (juce::CharPointer_UTF8 ("Tu écoutes AVANT le master (même volume)")); mc = juce::Colour (0xff8ac8ff); }
        else if (st == 1) msg = juce::String (juce::CharPointer_UTF8 ("Je règle le volume pour ")) + dn[d] + juce::String (juce::CharPointer_UTF8 ("... laisse jouer le passage le plus fort"));
        else if (st == 3) msg = juce::String (juce::CharPointer_UTF8 ("Je n'ai rien entendu : lance la lecture puis Analyser"));
        else if (st == 2 && (! heard || shortL <= target + 1.0f)) { msg = juce::String (juce::CharPointer_UTF8 ("Prêt pour ")) + dn[d] + juce::String (juce::CharPointer_UTF8 (" \xe2\x9c\x93  (réglé à ")) + juce::String (proc.matchLufs.load(), 1) + " LUFS)"; mc = juce::Colour (0xff3ee08a); }
        else if (! heard) msg = juce::String (juce::CharPointer_UTF8 ("Lance la lecture sur le passage le plus fort, puis Analyser"));
        else if (shortL > target + 1.0f) msg = juce::String (juce::CharPointer_UTF8 ("Trop fort pour ")) + dn[d] + juce::String (juce::CharPointer_UTF8 (" : clique Analyser"));
        else msg = juce::String (juce::CharPointer_UTF8 ("Pas encore réglé pour ")) + dn[d] + juce::String (juce::CharPointer_UTF8 (" : clique Analyser"));
        g.setColour (mc); g.setFont (LNF::font (14.0f));
        g.drawFittedText (msg, 50, 922, 540, 36, juce::Justification::centredLeft, 2);
    }
};
