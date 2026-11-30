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
        amount.valueText = [] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; };
        amount.onChange = [this] (float v) { set ("dn_on", 1.0f); set ("dn_amount", 30.0f * v); set ("dn_sens", 0.2f + 0.5f * v); };
        addAndMakeVisible (amount);
        refresh();
    }

    void resized() override
    {
        learn.setBounds (430, 118, 322, 52);
        amount.setBounds (430, 268, 322, 50);
        hum.setBounds (430, 330, 156, 30); clicks.setBounds (596, 330, 156, 30);
        listen.setBounds (430, 400, 322, 42);
        advanced.setBounds (640, 520, 112, 30);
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
        const juce::Colour dim (0xff9ad8d0), card (0xd8073a38);
        g.setColour (dim); g.setFont (LNF::font (10.5f)); g.drawText ("T C H I S K I B I D I", 28, 20, 260, 14, juce::Justification::centredLeft);
        g.setColour (aqua); g.setFont (LNF::font (32.0f)); g.drawText ("BULLE", 26, 32, 260, 36, juce::Justification::centredLeft);

        // the bubble: the sound inside, the dust floating away
        const juce::Point<float> c (210.0f, 270.0f + 6.0f * std::sin (phase * 0.8f));
        const float R = 160.0f;
        juce::ColourGradient film (juce::Colours::white.withAlpha (0.28f), c.x - R * 0.4f, c.y - R * 0.5f, juce::Colour (0xffff8ae0).withAlpha (0.25f), c.x + R, c.y + R, true);
        film.addColour (0.6, aqua.withAlpha (0.06f));
        g.setGradientFill (film); g.fillEllipse (c.x - R, c.y - R, R * 2, R * 2);
        juce::ColourGradient rim (aqua, c.x - R, c.y - R, juce::Colour (0xff8aa8ff), c.x + R, c.y + R, false);
        rim.addColour (0.35, juce::Colour (0xffffd27a)); rim.addColour (0.7, juce::Colour (0xffff8ae0));
        g.setGradientFill (rim); g.drawEllipse (c.x - R, c.y - R, R * 2, R * 2, 4.0f);
        // the sound wave, clean, inside
        const float lv = juce::jlimit (0.0f, 1.0f, (proc.outputPeakDb.load() + 50.0f) / 50.0f);
        juce::Path w;
        for (int i = 0; i <= 120; ++i)
        {
            const float x = c.x - R * 0.75f + R * 1.5f * (float) i / 120.0f;
            const float y = c.y + std::sin ((float) i * 0.22f + phase * 4.0f) * (10.0f + 26.0f * lv) * std::sin ((float) i / 120.0f * juce::MathConstants<float>::pi);
            if (i == 0) w.startNewSubPath (x, y); else w.lineTo (x, y);
        }
        g.setColour (aqua); g.strokePath (w, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // dust: inside it drifts, then leaves through the side
        juce::Random r (3);
        const float strength = par ("dn_amount") / 30.0f;
        for (int i = 0; i < 34; ++i)
        {
            const float a = r.nextFloat() * 6.28f, d0 = r.nextFloat() * R * 0.9f, sp = 0.15f + r.nextFloat() * 0.3f;
            const float u = std::fmod (phase * sp * (0.4f + strength) + r.nextFloat(), 1.0f);   // 0 inside -> 1 far away
            const float d = d0 + u * u * 260.0f;
            const auto p = c + juce::Point<float> (std::cos (a), std::sin (a)) * d;
            g.setColour (juce::Colour (0xff8a7a68).withAlpha (0.8f * (1.0f - u)));
            g.fillEllipse (p.x - 2.5f, p.y - 2.5f, 5.0f, 5.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.fillEllipse (juce::Rectangle<float> (70, 30).withCentre (c.translated (-R * 0.42f, -R * 0.55f)));

        // steps
        tchk::drawTag (g, juce::String (juce::CharPointer_UTF8 ("1 \xc2\xb7 APPRENDS LE BRUIT")), 430, 96, dim);
        g.setColour (juce::Colour (0xffc8fff6)); g.setFont (LNF::font (12.0f, false));
        g.drawFittedText (juce::String (juce::CharPointer_UTF8 ("Lance un passage où on n'entend que le bruit (souffle, frigo, ronflement). 2 secondes suffisent.")), 430, 176, 322, 34, juce::Justification::topLeft, 2);
        const bool learnt = proc.hasLearnedProfile();
        if (par ("learn") > 0.5f)
        {
            const float pr = proc.learnProgress.load();
            g.setColour (aqua.withAlpha (0.25f)); g.fillRoundedRectangle (430, 212, 322, 8, 4);
            g.setColour (aqua); g.fillRoundedRectangle (430, 212, 322 * pr, 8, 4);
        }
        else
        {
            g.setColour (learnt ? aqua : dim); g.setFont (LNF::font (12.5f));
            g.drawText (learnt ? juce::String (juce::CharPointer_UTF8 ("Bruit appris \xe2\x9c\x93")) : juce::String (juce::CharPointer_UTF8 ("Pas encore appris : je devine le bruit tout seul")), 430, 208, 322, 18, juce::Justification::centredLeft);
        }
        tchk::drawTag (g, juce::String (juce::CharPointer_UTF8 ("2 \xc2\xb7 NETTOYAGE")), 430, 248, dim);
        tchk::drawTag (g, juce::String (juce::CharPointer_UTF8 ("3 · VÉRIFIE")), 430, 380, dim);
        g.setColour (juce::Colour (0xffc8fff6)); g.setFont (LNF::font (12.0f, false));
        g.drawFittedText (juce::String (juce::CharPointer_UTF8 ("Si tu entends ta voix là-dedans, baisse le nettoyage : tu vas trop loin.")), 430, 448, 322, 34, juce::Justification::topLeft, 2);

        tchk::drawCard (g, { 28, 500, 724, 64 }, card, aqua.withAlpha (0.3f), 22.0f);
        g.setColour (LNF::text); g.setFont (LNF::font (13.0f, false));
        g.drawText (juce::String (juce::CharPointer_UTF8 ("Jusqu'à ")) + juce::String (juce::roundToInt (par ("dn_amount"))) + juce::String (juce::CharPointer_UTF8 (" dB de bruit en moins, la voix n'est pas touchée.")), 48, 512, 580, 40, juce::Justification::centredLeft);
    }
};
