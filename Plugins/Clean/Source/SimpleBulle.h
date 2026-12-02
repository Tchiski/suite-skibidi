#pragma once

// BULLE, mode Simple: 1) learn the noise, 2) one "Nettoyage" slider, 3) listen to what is removed.

#include "PluginProcessor.h"
#include "TchiskibidiSimple.h"

class BullePage : public tchk::SimplePage
{
public:
    std::function<void()> onAdvanced;

    explicit BullePage (CleanProcessor& p) : proc (p)
    {
        paintFn = [this] (juce::Graphics& g) { draw (g); };
        learn.fontSize = 18.0f;
        learn.onClick = [this] { set ("learn", 1.0f); };
        listen.outline = true; listen.fontSize = 13.5f;
        listen.onClick = [this] { set ("listen", par ("listen") > 0.5f ? 0.0f : 1.0f); refresh(); };
        hum.outline = true; clicks.outline = true;
        hum.onClick = [this] { set ("hum_on", par ("hum_on") > 0.5f ? 0.0f : 1.0f); refresh(); };
        clicks.onClick = [this] { set ("click_on", par ("click_on") > 0.5f ? 0.0f : 1.0f); refresh(); };
        advanced.outline = true;
        advanced.onClick = [this] { if (onAdvanced) onAdvanced(); };
        for (auto* c : { &learn, &listen, &hum, &clicks, &advanced }) addAndMakeVisible (c);
        for (auto* c : { &hum, &clicks, &advanced }) c->fontSize = 12.5f;
        tchk::styleChips ({ &learn, &listen, &hum, &clicks, &advanced }, juce::Colour (0xff0a3a3a));
        amount.valueText = [] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; };
        amount.onChange = [this] (float v) { set ("dn_on", 1.0f); set ("dn_amount", 30.0f * v); set ("dn_sens", 0.2f + 0.5f * v); };
        addAndMakeVisible (amount);
        refresh();
    }

    void resized() override
    {
        learn.setBounds (440, 116, 302, 48);
        amount.setBounds (440, 266, 302, 50);
        hum.setBounds (440, 326, 148, 28); clicks.setBounds (594, 326, 148, 28);
        listen.setBounds (440, 398, 302, 40);
        advanced.setBounds (634, 518, 118, 30);
    }

    void tick() { phase += 1.0f / 30.0f; if (learn.getToggleState() != (par ("learn") > 0.5f)) refresh(); repaint(); }

    void refresh()
    {
        amount.setValue (juce::jlimit (0.0f, 1.0f, par ("dn_amount") / 30.0f));
        learn.setToggleState (par ("learn") > 0.5f, juce::dontSendNotification);
        learn.setButtonText (par ("learn") > 0.5f ? juce::String (juce::CharPointer_UTF8 ("J'apprends le bruit...")) : juce::String (juce::CharPointer_UTF8 ("\xe2\x97\x8e Apprends le bruit")));
        listen.setToggleState (par ("listen") > 0.5f, juce::dontSendNotification);
        listen.setButtonText (par ("listen") > 0.5f ? juce::String (juce::CharPointer_UTF8 ("Tu entends ce que j'enlève (reclique)")) : juce::String (juce::CharPointer_UTF8 ("Écouter ce que j'enlève")));
        hum.setToggleState (par ("hum_on") > 0.5f, juce::dontSendNotification);
        clicks.setToggleState (par ("click_on") > 0.5f, juce::dontSendNotification);
        repaint();
    }

private:
    CleanProcessor& proc;
    const juce::Colour aqua { 0xff8ffff0 };
    tchk::Chip learn { "", juce::Colour (0xff8ffff0) }, listen { "", juce::Colour (0xff8ffff0) };
    tchk::Chip hum { "Ronflement 50 Hz", juce::Colour (0xff8ffff0) }, clicks { "Clics", juce::Colour (0xff8ffff0) };
    tchk::Chip advanced { juce::String (juce::CharPointer_UTF8 ("Avancé \xe2\x96\xb8")), juce::Colour (0xff8ffff0) };
    tchk::MacroSlider amount { juce::String (juce::CharPointer_UTF8 ("léger")), "fort", juce::Colour (0xff8ffff0), juce::Colour (0xffff8ae0) };
    float phase = 0.0f;

    float par (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void set (const char* id, float v) { tchk::setParam (proc.apvts, id, v); }

    void draw (juce::Graphics& g)
    {
        using tchk::LNF;
        namespace sh = tchk::shapes;
        const juce::Colour dim (0xff9ad8d0), panelTop (0xff0c3a3c), panelBottom (0xff031416);
        tchk::drawTitle (g, "BULLE", 26.0f, 20.0f, juce::Colour (0xffe8fffb), aqua.darker (0.3f), dim);

        // the bubble: a thin iridescent film, the clean sound inside, the dust leaving
        const juce::Point<float> c (214.0f, 272.0f + 5.0f * std::sin (phase * 0.8f));
        const float R = 158.0f;
        g.setGradientFill (juce::ColourGradient (aqua.withAlpha (0.10f), c.x, c.y, aqua.withAlpha (0.0f), c.x + R * 1.4f, c.y, true));
        g.fillEllipse (juce::Rectangle<float> (R * 2.8f, R * 2.8f).withCentre (c));
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.02f), c.x, c.y, juce::Colours::white.withAlpha (0.10f), c.x + R, c.y, true));
        g.fillEllipse (juce::Rectangle<float> (R * 2, R * 2).withCentre (c));
        // thin film: arcs of colour along the edge, slowly turning
        const juce::Colour film[] = { aqua, juce::Colour (0xffffd27a), juce::Colour (0xffff8ae0), juce::Colour (0xff8aa8ff) };
        for (int k = 0; k < 96; ++k)
        {
            // continuous rainbow sheen, turning slowly
            const float u = (float) k / 96.0f;
            const float a0 = phase * 0.15f + u * juce::MathConstants<float>::twoPi;
            const float seg = juce::MathConstants<float>::twoPi / 96.0f + 0.01f;
            const float q = std::fmod (u * 4.0f, 4.0f);
            const auto col = film[(int) q % 4].interpolatedWith (film[((int) q + 1) % 4], q - std::floor (q));
            juce::Path arc; arc.addCentredArc (c.x, c.y, R - 3.0f, R - 3.0f, 0, a0, a0 + seg, true);
            g.setColour (col.withAlpha (0.5f)); g.strokePath (arc, juce::PathStrokeType (2.4f));
            juce::Path arc2; arc2.addCentredArc (c.x, c.y, R - 11.0f, R - 11.0f, 0, a0 + 0.6f, a0 + 0.6f + seg, true);
            g.setColour (col.withAlpha (0.10f)); g.strokePath (arc2, juce::PathStrokeType (12.0f));
        }
        g.setColour (juce::Colours::white.withAlpha (0.55f)); g.drawEllipse (juce::Rectangle<float> (R * 2, R * 2).withCentre (c), 0.8f);
        // reflections: a window and a small spot
        {
            juce::Path refl; refl.addCentredArc (c.x, c.y, R * 0.8f, R * 0.8f, 0, -1.9f, -0.9f, true);
            g.setColour (juce::Colours::white.withAlpha (0.45f)); g.strokePath (refl, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (juce::Colours::white.withAlpha (0.6f)); g.fillEllipse (juce::Rectangle<float> (10, 10).withCentre (c.translated (R * 0.5f, R * 0.58f)));
        }
        // the clean sound inside
        const float lv = juce::jlimit (0.0f, 1.0f, (proc.outputPeakDb.load() + 50.0f) / 50.0f);
        juce::Path w;
        for (int i = 0; i <= 140; ++i)
        {
            const float u = (float) i / 140.0f;
            const float x = c.x - R * 0.72f + R * 1.44f * u;
            const float y = c.y + std::sin ((float) i * 0.2f + phase * 4.0f) * (8.0f + 26.0f * lv) * std::sin (u * juce::MathConstants<float>::pi);
            if (i == 0) w.startNewSubPath (x, y); else w.lineTo (x, y);
        }
        g.setColour (aqua.withAlpha (0.25f)); g.strokePath (w, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (aqua); g.strokePath (w, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // dust: fine grains leaving the bubble
        juce::Random r (3);
        const float strength = par ("dn_amount") / 30.0f;
        for (int i = 0; i < 46; ++i)
        {
            const float a = r.nextFloat() * 6.28f, d0 = r.nextFloat() * R * 0.85f, sp = 0.15f + r.nextFloat() * 0.3f;
            const float u = std::fmod (phase * sp * (0.4f + strength) + r.nextFloat(), 1.0f);
            const float d = d0 + u * u * 240.0f;
            const auto p = c + juce::Point<float> (std::cos (a), std::sin (a)) * d;
            const float sz = 1.2f + 1.8f * r.nextFloat();
            g.setColour (juce::Colour (0xffc8b8a0).withAlpha (0.55f * (1.0f - u)));
            g.fillEllipse (p.x - sz * 0.5f, p.y - sz * 0.5f, sz, sz);
        }

        // the three steps
        sh::drawFacetPanel (g, { 424, 84, 334, 152 }, aqua, 16.0f, 3, 0.84f, panelTop, panelBottom);
        sh::drawFacetPanel (g, { 424, 240, 334, 124 }, aqua, 16.0f, 7, 0.84f, panelTop, panelBottom);
        sh::drawFacetPanel (g, { 424, 368, 334, 116 }, aqua, 16.0f, 11, 0.84f, panelTop, panelBottom);
        tchk::drawTag (g, juce::String (juce::CharPointer_UTF8 ("1 \xc2\xb7 APPRENDS LE BRUIT")), 442, 96, dim);
        g.setColour (juce::Colour (0xffc8fff6)); g.setFont (LNF::font (11.5f, false));
        g.drawFittedText (juce::String (juce::CharPointer_UTF8 ("Lance un passage où on n'entend que le bruit (souffle, frigo, ronflement). 2 secondes suffisent.")), 442, 170, 300, 32, juce::Justification::topLeft, 2);
        const bool learnt = proc.hasLearnedProfile();
        if (par ("learn") > 0.5f)
        {
            const float pr = proc.learnProgress.load();
            g.setColour (aqua.withAlpha (0.25f)); g.fillRoundedRectangle (442, 210, 300, 6, 3);
            g.setColour (aqua); g.fillRoundedRectangle (442, 210, 300 * pr, 6, 3);
        }
        else
        {
            g.setColour (learnt ? aqua : dim); g.setFont (LNF::font (12.0f));
            g.drawText (learnt ? juce::String (juce::CharPointer_UTF8 ("Bruit appris \xe2\x9c\x93")) : juce::String (juce::CharPointer_UTF8 ("Pas encore appris : je devine le bruit tout seul")), 442, 204, 300, 18, juce::Justification::centredLeft);
        }
        tchk::drawTag (g, juce::String (juce::CharPointer_UTF8 ("2 \xc2\xb7 NETTOYAGE")), 442, 250, dim);
        tchk::drawTag (g, juce::String (juce::CharPointer_UTF8 ("3 · VÉRIFIE")), 442, 380, dim);
        g.setColour (juce::Colour (0xffc8fff6)); g.setFont (LNF::font (11.5f, false));
        g.drawFittedText (juce::String (juce::CharPointer_UTF8 ("Si tu entends ta voix là-dedans, baisse le nettoyage : tu vas trop loin.")), 442, 444, 300, 32, juce::Justification::topLeft, 2);

        sh::drawFacetPanel (g, { 28, 500, 590, 64 }, aqua, 14.0f, 15, 0.84f, panelTop, panelBottom);
        g.setColour (LNF::text); g.setFont (LNF::font (12.5f, false));
        g.drawText (juce::String (juce::CharPointer_UTF8 ("Jusqu'à ")) + juce::String (juce::roundToInt (par ("dn_amount"))) + juce::String (juce::CharPointer_UTF8 (" dB de bruit en moins, la voix n'est pas touchée.")), 48, 512, 560, 40, juce::Justification::centredLeft);
    }
};
