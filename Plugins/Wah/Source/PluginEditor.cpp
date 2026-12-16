#include "PluginEditor.h"

using tchk::LNF;

namespace
{
    constexpr int kW = 820, kH = 580;
    const juce::Colour cMove { 0xffffb84d }, cSound { 0xffff4fd8 }, cOut { 0xfff4ecff }, cCurve { 0xffc6ff3d };
    juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
}

WahEditor::WahEditor (WahProcessor& p)
    : tchk::ScaledEditor (p, kW, kH, 0.85f, "wah"),
      audioProcessor (p), curve (p),
      position (p.apvts, "position", "Position", cMove), amount (p.apvts, "amount", "Amplitude", cMove),
      sens (p.apvts, "sens", fr ("SENSIBILITÉ"), cMove), speed (p.apvts, "speed", "Vitesse", cMove),
      reso (p.apvts, "reso", "Couinement", cSound), keeplow (p.apvts, "keeplow", "Grave propre", cSound),
      drive (p.apvts, "drive", fr ("SALETÉ"), cSound), mix (p.apvts, "mix", "Mix", cOut), output (p.apvts, "output", "Output", cOut),
      rate (p.apvts, "rate")
{
    content.paintFn = [this] (juce::Graphics& g) { paintContent (g); };
    content.layoutFn = [this] { layout(); };
    levelDb = [&p] { return p.outputPeakDb.load(); };
    output.asRocket();

    for (int i = 0; i < WahProcessor::recipeNames().size(); ++i)
    {
        auto c = std::make_unique<tchk::Chip> (WahProcessor::recipeNames()[i], cCurve);
        c->fontSize = 11.0f; c->outline = true;
        c->onClick = [this, i] { audioProcessor.applyRecipe (i); refreshModes(); };
        content.addAndMakeVisible (*c);
        recipes.push_back (std::move (c));
    }
    const char* modeLabels[] = { "AUTO", "TEMPO", "PÉDALE" };
    for (int i = 0; i < 3; ++i)
    {
        auto c = std::make_unique<tchk::Chip> (fr (modeLabels[i]), cMove);
        c->fontSize = 12.0f;
        c->onClick = [this, i] { tchk::setParam (audioProcessor.apvts, "mode", (float) i); refreshModes(); };
        content.addAndMakeVisible (*c);
        modes.push_back (std::move (c));
    }
    const char* instLabels[] = { "GUITARE", "BASSE" };
    for (int i = 0; i < 2; ++i)
    {
        auto c = std::make_unique<tchk::Chip> (instLabels[i], cSound);
        c->fontSize = 12.0f;
        c->onClick = [this, i] { tchk::setParam (audioProcessor.apvts, "instrument", (float) i); refreshModes(); };
        content.addAndMakeVisible (*c);
        instruments.push_back (std::move (c));
    }
    for (juce::Component* c : std::initializer_list<juce::Component*> { &curve, &position, &amount, &sens, &speed, &reso, &keeplow, &drive, &mix, &output, &rate })
        content.addAndMakeVisible (c);

    layout();
    addInfo (curveArea.getX() + 160, curveArea.getY() + 14, fr ("Le filtre de la wah, en direct.||La bosse, c'est le filtre de la wah : à gauche le son « ou », à droite le son « ah ». Quand elle se promène, ça fait « ouah »."));
    addInfo (recipeArea.getX() + 66, recipeArea.getY() - 22, fr ("Des réglages tout prêts.||Clique une recette pour partir d'un bon son, puis ajuste."));
    addModuleInfo (moveArea, "Mouvement", fr ("Ce qui fait bouger la wah.||AUTO : elle suit ton jeu, chaque note fait « ouah » (SENSIBILITÉ = à partir de quelle force, VITESSE = à quelle vitesse elle se referme).||TEMPO : elle bouge au rythme de ta prod (RYTHME).||PÉDALE : le bouton POSITION est la pédale. Dans Ableton, dessine son automation ou relie-le à un contrôleur MIDI.||POSITION = d'où elle part, AMPLITUDE = jusqu'où elle monte."));
    addModuleInfo (soundArea, "Son", fr ("La couleur de la wah.||GUITARE ou BASSE règle la zone où elle se promène.||COUINEMENT = plus la bosse est pointue, plus ça « parle ».||GRAVE PROPRE = les basses restent propres sous la wah (indispensable sur une basse).||SALETÉ = une fuzz après la wah, comme Hendrix."));
    addModuleInfo (outArea, "Sortie", fr ("MIX = combien de wah par rapport au son d'origine. OUTPUT = volume."));
    finishSetup (61, { { 250, 14, 44 }, { 360, 34, 30 }, { 470, 14, 40 }, { 600, 28, 34 } });
    refreshModes();
    startTimerHz (30);
}

void WahEditor::layout()
{
    curveArea  = { 18, 64, 784, 176 };
    recipeArea = { 18, 252, 784, 30 };
    moveArea   = { 18, 296, 404, 266 };
    soundArea  = { 430, 296, 252, 266 };
    outArea    = { 690, 296, 112, 266 };

    curve.setBounds (curveArea.reduced (10));
    const int rw = (recipeArea.getWidth() - 5 * 8) / 6;
    for (size_t i = 0; i < recipes.size(); ++i) recipes[i]->setBounds (recipeArea.getX() + (int) i * (rw + 8), recipeArea.getY(), rw, 28);

    for (size_t i = 0; i < modes.size(); ++i) modes[i]->setBounds (moveArea.getX() + 14 + (int) i * 98, moveArea.getY() + 40, 90, 26);
    const int ky = moveArea.getY() + 80;
    position.setBounds (moveArea.getX() + 8, ky, 94, 116);
    amount.setBounds (moveArea.getX() + 106, ky, 94, 116);
    sens.setBounds (moveArea.getX() + 204, ky, 94, 116);
    speed.setBounds (moveArea.getX() + 302, ky, 94, 116);
    rate.setBounds (moveArea.getX() + 110, moveArea.getBottom() - 46, 120, 26);

    for (size_t i = 0; i < instruments.size(); ++i) instruments[i]->setBounds (soundArea.getX() + 14 + (int) i * 110, soundArea.getY() + 40, 102, 26);
    reso.setBounds (soundArea.getX() + 6, ky, 80, 116);
    keeplow.setBounds (soundArea.getX() + 86, ky, 80, 116);
    drive.setBounds (soundArea.getX() + 166, ky, 80, 116);

    mix.setBounds (outArea.getX() + 10, outArea.getY() + 36, 92, 108);
    output.setBounds (outArea.getX() + 10, outArea.getY() + 148, 92, 108);
}

void WahEditor::refreshModes()
{
    const int mode = (int) audioProcessor.apvts.getRawParameterValue ("mode")->load();
    const int inst = (int) audioProcessor.apvts.getRawParameterValue ("instrument")->load();
    for (int i = 0; i < (int) modes.size(); ++i) modes[(size_t) i]->setToggleState (i == mode, juce::dontSendNotification);
    for (int i = 0; i < (int) instruments.size(); ++i) instruments[(size_t) i]->setToggleState (i == inst, juce::dontSendNotification);
    // only what matters in this mode is lit
    sens.setEnabled (mode == 0); speed.setEnabled (mode == 0);
    amount.setEnabled (mode != 2);
    rate.setEnabled (mode == 1);
    sens.setAlpha (mode == 0 ? 1.0f : 0.35f); speed.setAlpha (mode == 0 ? 1.0f : 0.35f);
    amount.setAlpha (mode != 2 ? 1.0f : 0.35f); rate.setAlpha (mode == 1 ? 1.0f : 0.35f);
    shownMode = mode; shownInst = inst;
    content.repaint();
}

void WahEditor::paintContent (juce::Graphics& g)
{
    paintBackgroundAndHeader (g, "Wah", fr ("pour tes basses et tes guitares"));
    drawPanelT (g, curveArea, cCurve);
    drawModuleT (g, moveArea, "Mouvement", cMove);
    drawModuleT (g, soundArea, "Son", cSound);
    drawModuleT (g, outArea, "Sortie", cOut, true);
    g.setColour (LNF::textDim);
    g.setFont (LNF::font (10.0f));
    g.drawText ("RECETTES", recipeArea.getX(), recipeArea.getY() - 14, 200, 12, juce::Justification::centredLeft);
    g.drawText ("RYTHME", moveArea.getX() + 20, moveArea.getBottom() - 46, 84, 26, juce::Justification::centredRight);
    g.setFont (LNF::font (9.5f, false));
    const int mode = shownMode < 0 ? 0 : shownMode;
    const char* hint[] = { "La wah suit ton jeu : chaque note fait « ouah ».",
                           "La wah bouge au rythme de ta prod.",
                           "POSITION est ta pédale : automatise-la dans Ableton." };
    g.drawText (fr (hint[mode]), moveArea.getX() + 14, moveArea.getY() + 68, moveArea.getWidth() - 28, 12, juce::Justification::centredLeft);
}

void WahEditor::CurveView::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (4.0f, 6.0f);
    const float sr = 48000.0f, fMin = 60.0f, fMax = 8000.0f;
    auto xOf = [&] (float f) { return r.getX() + r.getWidth() * std::log (f / fMin) / std::log (fMax / fMin); };
    auto yOf = [&] (float db) { return r.getBottom() - r.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 24.0f) / 42.0f); };

    // grid
    g.setColour (LNF::textDim.withAlpha (0.15f));
    for (float f : { 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f }) g.drawVerticalLine ((int) xOf (f), r.getY(), r.getBottom());
    g.setFont (LNF::font (9.0f, false));
    g.setColour (LNF::textDim.withAlpha (0.6f));
    for (auto [f, t] : { std::pair<float, const char*> { 100.0f, "100" }, { 200.0f, "200" }, { 500.0f, "500" }, { 1000.0f, "1k" }, { 2000.0f, "2k" }, { 5000.0f, "5k" } })
        g.drawText (t, (int) xOf (f) - 20, (int) r.getBottom() - 12, 40, 12, juce::Justification::centred);

    // the zone where the wah walks
    const float lo = proc.lowHz(), hi = proc.highHz();
    g.setColour (cCurve.withAlpha (0.07f));
    g.fillRect (juce::Rectangle<float> (xOf (lo), r.getY(), xOf (hi) - xOf (lo), r.getHeight()));
    g.setColour (LNF::textDim);
    g.setFont (LNF::font (13.0f));
    g.drawText (fr ("« OU »"), (int) xOf (lo) - 30, (int) r.getY() + 2, 60, 16, juce::Justification::centred);
    g.drawText (fr ("« AH »"), (int) xOf (hi) - 30, (int) r.getY() + 2, 60, 16, juce::Justification::centred);

    // the curve
    juce::Path p;
    for (int i = 0; i <= 200; ++i)
    {
        const float f = fMin * std::pow (fMax / fMin, (float) i / 200.0f);
        const float y = yOf (WahProcessor::responseDb (f, shownF, shownQ, sr));
        if (i == 0) p.startNewSubPath (xOf (f), y); else p.lineTo (xOf (f), y);
    }
    juce::Path fill (p);
    fill.lineTo (r.getRight(), r.getBottom()); fill.lineTo (r.getX(), r.getBottom()); fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (cCurve.withAlpha (0.35f), xOf (shownF), r.getY(), cCurve.withAlpha (0.0f), xOf (shownF), r.getBottom(), false));
    g.fillPath (fill);
    g.setColour (cCurve);
    g.strokePath (p, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // the "pedal" dot
    const float px = xOf (shownF), py = yOf (WahProcessor::responseDb (shownF, shownF, shownQ, sr));
    g.setColour (juce::Colours::white);
    g.fillEllipse (px - 5.0f, py - 5.0f, 10.0f, 10.0f);
    g.setFont (LNF::font (10.0f));
    g.drawText (juce::String (juce::roundToInt (shownF)) + " Hz", (int) px - 40, (int) py - 22, 80, 14, juce::Justification::centred);
}

void WahEditor::timerCallback()
{
    const int mode = (int) audioProcessor.apvts.getRawParameterValue ("mode")->load();
    const int inst = (int) audioProcessor.apvts.getRawParameterValue ("instrument")->load();
    if (mode != shownMode || inst != shownInst) refreshModes();
    const float f = audioProcessor.currentFreq.load(), q = audioProcessor.currentQ.load();
    if (std::abs (f - curve.shownF) > 0.5f || std::abs (q - curve.shownQ) > 0.01f)
    {
        curve.shownF = f; curve.shownQ = q;
        curve.repaint();
    }
}
