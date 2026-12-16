#pragma once

// PRISME, mode Simple: what is on the track, its place in the mix (back / front),
// Punch, Chaleur, Largeur, and the EQ drawn as a rainbow over what comes out.

#include "PluginProcessor.h"
#include "TchiskibidiVersion.h"
#include "TchiskibidiSimple.h"

class PrismePage : public tchk::SimplePage
{
public:
    std::function<void()> onAdvanced;

    explicit PrismePage (MixProcessor& p) : proc (p)
    {
        using tchk::Chip;
        paintFn = [this] (juce::Graphics& g) { draw (g); };
        analyse.onClick = [this] { analysing = true; peaks.clear(); result = juce::String (juce::CharPointer_UTF8 ("J'écoute la piste... laisse jouer 8 secondes.")); analyse.setButtonText (juce::String (juce::CharPointer_UTF8 ("J'écoute..."))); };
        ab.outline = true;
        ab.onClick = [this] { set ("bypass", par ("bypass") > 0.5f ? 0.0f : 1.0f); refresh(); };
        advanced.outline = true;
        advanced.onClick = [this] { if (onAdvanced) onAdvanced(); };
        for (auto* c : { &analyse, &ab, &advanced }) { c->fontSize = 12.5f; addAndMakeVisible (c); }
        tchk::styleChips ({ &analyse, &ab, &advanced }, deep);

        const juce::StringArray in { "Kick", "808", "Snare", "Hi-hat", "Piano", "Guitare", juce::String (juce::CharPointer_UTF8 ("Synthé")), "Sample" };
        for (int i = 0; i < in.size(); ++i)
        {
            auto* c = instr.add (new Chip (in[i], juce::Colour (0xffffb84d))); c->fontSize = 12.5f; tchk::styleChips ({ c }, deep);
            c->onClick = [this, i] { chooseInstrument (i); };
            addAndMakeVisible (c);
        }
        place.valueText = [] (float v) { return v < 0.4f ? juce::String (juce::CharPointer_UTF8 ("en arrière")) : v > 0.6f ? juce::String ("en avant") : juce::String ("au milieu"); };
        place.onChange = [this] (float v) { proc.apvts.state.setProperty ("p_place", v, nullptr); applyPlace (v); };
        addAndMakeVisible (place);
        auto knob = [this] (tchk::MacroKnob& k, const char* key, std::function<void (float)> fn)
        {
            k.onChange = [this, key, fn] (float v) { proc.apvts.state.setProperty (key, v, nullptr); fn (v); };
            addAndMakeVisible (k);
        };
        knob (punch, "p_punch", [this] (float v) { set ("trans_on", 1); set ("punch", -0.2f + v); set ("attack", 30.0f - 25.0f * v); });
        knob (warm, "p_warm", [this] (float v) { set ("eq_on", 1); set ("exc_on", 1); set ("low_gain", base ("p_bl", 0.0f) + (v - 0.3f) * 5.0f); set ("exc_drive", 0.1f + 0.6f * v); });
        knob (wide, "p_wide", [this] (float v) { set ("width", 0.5f + 1.1f * v); });
        punch.sub = "attaque des coups"; warm.sub = "rondeur, grain"; wide.sub = "image stereo";
        refresh();
    }

    void resized() override
    {
        analyse.setBounds (540, 24, 150, 32); ab.setBounds (698, 24, 74, 32);
        for (int i = 0; i < instr.size(); ++i) instr[i]->setBounds (28 + i * 101, 92, 97, 30);
        place.setBounds (48, 446, 360, 50);
        punch.setBounds (450, 410, 120, 150); warm.setBounds (580, 410, 120, 150); wide.setBounds (710, 410, 120, 150);
        advanced.setBounds (708, 608, 118, 30);
    }

    void tick()
    {
        proc.spectrum.wanted = true;
        proc.spectrum.update (proc.getSampleRateForDisplay(), 160);
        if (analysing)
        {
            const float pk = proc.inputPeakDb.load();
            if (pk > -60.0f) peaks.push_back (pk);
            if (peaks.size() > 30 * 8) finishAnalysis();
        }
        repaint (eqArea.expanded (4).toNearestInt());
        if (++frame % 6 == 0) repaint();
    }

    void refresh()
    {
        auto st = [this] (const char* k, float def) { return (float) (double) proc.apvts.state.getProperty (k, def); };
        place.setValue (st ("p_place", 0.5f));
        punch.setValue (st ("p_punch", juce::jlimit (0.0f, 1.0f, par ("punch") + 0.2f)));
        warm.setValue (st ("p_warm", 0.3f));
        wide.setValue (st ("p_wide", juce::jlimit (0.0f, 1.0f, (par ("width") - 0.5f) / 1.1f)));
        const int ins = (int) proc.apvts.state.getProperty ("p_instr", -1);
        for (int i = 0; i < instr.size(); ++i) instr[i]->setToggleState (i == ins, juce::dontSendNotification);
        ab.setToggleState (par ("bypass") > 0.5f, juce::dontSendNotification);
        ab.setButtonText (par ("bypass") > 0.5f ? "A (brut)" : "A / B");
        repaint();
    }

private:
    MixProcessor& proc;
    tchk::Chip analyse { juce::String (juce::CharPointer_UTF8 ("\xe2\x97\x8e Analyser 8 s")), juce::Colour (0xfff2f2ff) }, ab { "A / B", juce::Colour (0xfff2f2ff) };
    tchk::Chip advanced { juce::String (juce::CharPointer_UTF8 ("Avancé \xe2\x96\xb8")), juce::Colour (0xfff2f2ff) };
    juce::OwnedArray<tchk::Chip> instr;
    tchk::MacroSlider place { juce::String (juce::CharPointer_UTF8 ("Derrière")), "Devant", juce::Colour (0xff5db8ff), juce::Colour (0xffffb84d) };
    tchk::MacroKnob punch { "PUNCH", juce::Colour (0xffff5a5a), juce::Colour (0xffffb84d) };
    tchk::MacroKnob warm { "CHALEUR", juce::Colour (0xffffb84d), juce::Colour (0xfff6ff5d) };
    tchk::MacroKnob wide { "LARGEUR", juce::Colour (0xff5db8ff), juce::Colour (0xffb48cff) };
    const juce::Rectangle<float> eqArea { 190, 150, 632, 232 };
    const juce::Colour deep { 0xff1e1c36 };
    std::vector<float> peaks;
    bool analysing = false;
    juce::String result;
    int frame = 0;

    float par (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void set (const char* id, float v) { tchk::setParam (proc.apvts, id, v); }
    float base (const char* k, float def) const { return (float) (double) proc.apvts.state.getProperty (k, def); }

    void chooseInstrument (int i)
    {
        static const int presetOf[] = { 1, 2, 3, 4, 5, 5, 6, 0 };
        proc.applyPreset (presetOf[i]);
        auto& st = proc.apvts.state;
        st.setProperty ("p_instr", i, nullptr);
        // the starting point of the macros is the instrument's own setting
        st.setProperty ("p_bh", par ("hmid_gain"), nullptr); st.setProperty ("p_bo", par ("output"), nullptr);
        st.setProperty ("p_be", par ("exc_amount"), nullptr); st.setProperty ("p_bl", par ("low_gain"), nullptr);
        for (auto* k : { "p_place", "p_punch", "p_warm", "p_wide" }) st.removeProperty (k, nullptr);
        result = juce::String (juce::CharPointer_UTF8 ("Réglages faits pour : ")) + instr[i]->getButtonText() + juce::String (juce::CharPointer_UTF8 (". Ajuste la place et les 3 boutons à l'oreille."));
        refresh();
    }

    void applyPlace (float v)
    {
        set ("eq_on", 1); set ("exc_on", 1);
        set ("hmid_gain", juce::jlimit (-12.0f, 12.0f, base ("p_bh", 0.0f) + (v - 0.5f) * 7.0f));
        set ("output", juce::jlimit (-18.0f, 18.0f, base ("p_bo", 0.0f) + (v - 0.5f) * 5.0f));
        set ("exc_amount", juce::jlimit (0.0f, 1.0f, base ("p_be", 0.0f) + juce::jmax (0.0f, v - 0.5f) * 0.4f));
        set ("high_gain", juce::jlimit (-12.0f, 12.0f, (v - 0.5f) * 4.0f));
    }

    void finishAnalysis()
    {
        analysing = false;
        analyse.setButtonText (juce::String (juce::CharPointer_UTF8 ("\xe2\x97\x8e Analyser 8 s")));
        std::sort (peaks.begin(), peaks.end());
        const float typical = peaks[peaks.size() * 3 / 4];   // the loud moments, without the rare spikes
        const float in = juce::jlimit (-18.0f, 18.0f, -10.0f - typical + par ("input"));
        set ("input", in);
        set ("comp_on", 1.0f); set ("threshold", -20.0f);
        result = juce::String (juce::CharPointer_UTF8 ("Niveau d'entrée ajusté (")) + (in >= 0 ? "+" : "") + juce::String (in, 1)
                 + juce::String (juce::CharPointer_UTF8 (" dB) et compression calée sur ta piste."));
        refresh();
    }

    void draw (juce::Graphics& g)
    {
        using tchk::LNF;
        namespace sh = tchk::shapes;
        const juce::Colour dim (0xffb8b8d8), silver (0xffd8d8f0), panelTop (0xff262640), panelBottom (0xff0c0c18);
        g.setColour (dim); g.setFont (LNF::font (10.0f)); g.drawText (tchk::headerText(), 28, 20, 260, 12, juce::Justification::centredLeft);
        {
            juce::GlyphArrangement ga; ga.addLineOfText (LNF::font (30.0f), "PRISME", 26.0f, 62.0f);
            juce::Path tp; ga.createPath (tp);
            g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillPath (tp, juce::AffineTransform::translation (0, 2));
            g.setGradientFill (rainbow (26.0f, 160.0f)); g.fillPath (tp);
            g.setColour (juce::Colours::white.withAlpha (0.35f)); g.strokePath (tp, juce::PathStrokeType (0.6f));
        }
        // panels
        sh::drawFacetPanel (g, { 28, 136, 804, 262 }, silver, 20.0f, 2, 0.78f, panelTop, panelBottom);
        sh::drawFacetPanel (g, { 28, 410, 400, 110 }, silver, 16.0f, 5, 0.78f, panelTop, panelBottom);
        sh::drawFacetPanel (g, { 28, 586, 804, 70 }, silver, 16.0f, 8, 0.86f, panelTop, panelBottom);
        // the prism: a glass triangle, a white beam in, the colours fanning out into the EQ
        {
            g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (40.0f, 268.0f, 96.0f, 262.0f, 2.5f);
            g.setColour (juce::Colours::white.withAlpha (0.25f)); g.drawLine (40.0f, 268.0f, 96.0f, 262.0f, 7.0f);
            juce::Path pr; pr.addTriangle (122, 182, 172, 340, 72, 340);
            juce::ColourGradient glass (juce::Colour (0x66e8eeff), 100, 190, juce::Colour (0x22a0a8ff), 170, 340, false);
            g.setGradientFill (glass); g.fillPath (pr);
            juce::Path inner; inner.addTriangle (122, 206, 160, 330, 84, 330);
            g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillPath (inner);
            g.setColour (juce::Colours::white.withAlpha (0.85f)); g.strokePath (pr, juce::PathStrokeType (1.4f));
            g.setColour (juce::Colours::white.withAlpha (0.5f)); g.drawLine (122, 182, 108, 340, 0.8f);
            const juce::Colour rb[] = { juce::Colour (0xffff5a5a), juce::Colour (0xffffb84d), juce::Colour (0xfff6ff5d), juce::Colour (0xff5dff9a), juce::Colour (0xff5db8ff), juce::Colour (0xffb48cff) };
            for (int k = 0; k < 6; ++k)
            {
                const float y1 = 248.0f + 6.0f * (float) k, y2 = 170.0f + 40.0f * (float) k;
                g.setColour (rb[k].withAlpha (0.18f)); g.drawLine (140.0f, y1, eqArea.getX(), y2, 6.0f);
                g.setColour (rb[k].withAlpha (0.8f)); g.drawLine (140.0f, y1, eqArea.getX(), y2, 1.2f);
            }
        }
        // EQ: what comes out (spectrum) + the curve, in rainbow colours
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (eqArea, 12.0f);
        for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            const float x = eqArea.getX() + eqArea.getWidth() * std::log (f / 20.0f) / std::log (1000.0f);
            g.setColour (juce::Colours::white.withAlpha (0.05f)); g.drawVerticalLine ((int) x, eqArea.getY() + 6, eqArea.getBottom() - 6);
        }
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawHorizontalLine ((int) eqArea.getCentreY(), eqArea.getX() + 6, eqArea.getRight() - 6);
        auto xOf = [this] (float f) { return eqArea.getX() + eqArea.getWidth() * std::log (f / 20.0f) / std::log (1000.0f); };
        auto yOf = [this] (float db) { return eqArea.getCentreY() - db / 15.0f * eqArea.getHeight() * 0.45f; };
        const auto& lv = proc.spectrum.levels;
        if (! lv.empty())
        {
            juce::Path sp; sp.startNewSubPath (eqArea.getX(), eqArea.getBottom());
            for (size_t i = 0; i < lv.size(); ++i)
            {
                const float x = eqArea.getX() + eqArea.getWidth() * (float) i / (float) (lv.size() - 1);
                sp.lineTo (x, juce::jlimit (eqArea.getY(), eqArea.getBottom(), eqArea.getBottom() - (lv[i] + 90.0f) / 90.0f * eqArea.getHeight()));
            }
            sp.lineTo (eqArea.getRight(), eqArea.getBottom()); sp.closeSubPath();
            g.setGradientFill (rainbow (eqArea.getX(), eqArea.getRight())); g.setOpacity (0.18f); g.fillPath (sp); g.setOpacity (1.0f);
        }
        const auto coeffs = MixProcessor::makeEqCoeffs (proc.apvts, 48000.0);
        juce::Path curve;
        for (int i = 0; i <= 200; ++i)
        {
            const float f = 20.0f * std::pow (1000.0f, (float) i / 200.0f);
            float db = 0; for (auto& cf : coeffs) db += cf.magnitudeDb (f, 48000.0);
            const juce::Point<float> q (xOf (f), juce::jlimit (eqArea.getY() + 4, eqArea.getBottom() - 4, yOf (db)));
            if (i == 0) curve.startNewSubPath (q); else curve.lineTo (q);
        }
        g.setGradientFill (rainbow (eqArea.getX(), eqArea.getRight())); g.setOpacity (0.3f);
        g.strokePath (curve, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setOpacity (1.0f);
        g.setGradientFill (rainbow (eqArea.getX(), eqArea.getRight()));
        g.strokePath (curve, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (dim); g.setFont (LNF::font (10.0f));
        g.drawText ("GRAVE", (int) eqArea.getX() + 12, (int) eqArea.getBottom() - 20, 80, 14, juce::Justification::centredLeft);
        g.drawText (juce::String (juce::CharPointer_UTF8 ("MÉDIUM")), (int) eqArea.getCentreX() - 40, (int) eqArea.getBottom() - 20, 80, 14, juce::Justification::centred);
        g.drawText ("AIGU", (int) eqArea.getRight() - 92, (int) eqArea.getBottom() - 20, 80, 14, juce::Justification::centredRight);
        tchk::drawTag (g, "SUR CETTE PISTE", 28, 72, dim);
        tchk::drawTag (g, "PLACE DANS LE MIX", 48, 424, dim);
        g.setColour (LNF::text); g.setFont (LNF::font (12.5f, false));
        g.drawFittedText (result.isNotEmpty() ? result : juce::String (juce::CharPointer_UTF8 ("Dis-moi ce qu'il y a sur la piste, puis place-la devant ou derrière. « Analyser » cale le niveau et la compression.")),
                          50, 596, 640, 50, juce::Justification::centredLeft, 2);
        if (par ("bypass") > 0.5f) { g.setColour (juce::Colour (0xff8ac8ff)); g.setFont (LNF::font (12.0f)); g.drawText (juce::String (juce::CharPointer_UTF8 ("Tu écoutes la piste BRUTE")), 540, 62, 240, 16, juce::Justification::centredLeft); }
    }

    static juce::ColourGradient rainbow (float x0, float x1)
    {
        juce::ColourGradient cg (juce::Colour (0xffff5a5a), x0, 0, juce::Colour (0xffb48cff), x1, 0, false);
        cg.addColour (0.2, juce::Colour (0xffffb84d)); cg.addColour (0.4, juce::Colour (0xfff6ff5d)); cg.addColour (0.6, juce::Colour (0xff5dff9a)); cg.addColour (0.8, juce::Colour (0xff5db8ff));
        return cg;
    }
};
