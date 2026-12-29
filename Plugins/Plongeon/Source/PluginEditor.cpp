#include "PluginEditor.h"

using tchk::LNF;

namespace
{
    constexpr int kW = 900, kH = 640;
    const juce::Colour cPink { 0xffff4fd8 }, cCyan { 0xff3df5ff }, cLime { 0xffc6ff3d }, cAmber { 0xffffb84d }, cOut { 0xfff4ecff };
    juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
}

PlongeonEditor::PlongeonEditor (PlongeonProcessor& p)
    : tchk::ScaledEditor (p, kW, kH, 0.85f, "plongeon"),
      audioProcessor (p), graph (p),
      progress (p.apvts, "progress", "Progression", cLime), mix (p.apvts, "mix", "Mix", cOut), output (p.apvts, "output", "Output", cOut),
      copy (p.apvts, "copy", fr ("COPIE AIGUË"), cCyan), chopfrom (p.apvts, "chopfrom", fr ("HACHE DÉPART"), cPink),
      chopto (p.apvts, "chopto", fr ("HACHE ARRIVÉE"), cPink), depth (p.apvts, "depth", "Profondeur", cPink), grain (p.apvts, "grain", "GRAIN", cAmber),
      start (p.apvts, "start"), curve (p.apvts, "curve"), shape (p.apvts, "shape"), target (p.apvts, "target")
{
    content.paintFn = [this] (juce::Graphics& g) { paintContent (g); };
    content.layoutFn = [this] { layout(); };
    levelDb = [&p] { return p.outputPeakDb.load(); };
    output.asRocket();

    const char* tl[] = { "MANUEL", "À CHAQUE NOTE", "TEMPO" };
    for (int i = 0; i < 3; ++i)
    {
        auto c = std::make_unique<tchk::Chip> (fr (tl[i]), cLime);
        c->fontSize = 13.0f;
        c->onClick = [this, i] { tchk::setParam (audioProcessor.apvts, "trigger", (float) i); refreshChips(); };
        content.addAndMakeVisible (*c); trigs.push_back (std::move (c));
    }
    const char* bl[] = { "1", "2", "4", "8" };
    for (int i = 0; i < 4; ++i)
    {
        auto c = std::make_unique<tchk::Chip> (juce::String (bl[i]) + (i == 0 ? " MES." : " MES."), cCyan);
        c->fontSize = 12.0f;
        c->onClick = [this, i] { tchk::setParam (audioProcessor.apvts, "bars", (float) i); refreshChips(); };
        content.addAndMakeVisible (*c); bars.push_back (std::move (c));
    }
    advBtn.fontSize = 12.0f; advBtn.outline = true;
    advBtn.onClick = [this] { setAdvanced (! advanced); };
    presetBtn.fontSize = 12.0f; presetBtn.outline = true;
    presetBtn.onClick = [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader ("PRESETS");
        for (int i = 0; i < PlongeonProcessor::presetNames().size(); ++i) m.addItem (i + 1, PlongeonProcessor::presetNames()[i]);
        juce::Component::SafePointer<PlongeonEditor> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBtn), [safe] (int r)
        {
            if (safe != nullptr && r > 0) { safe->audioProcessor.applyPreset (r - 1); safe->refreshChips(); }
        });
    };
    for (juce::Component* c : std::initializer_list<juce::Component*> { &graph, &progress, &mix, &output, &advBtn, &presetBtn,
                                                                        &copy, &chopfrom, &chopto, &depth, &grain, &start, &curve, &shape, &target })
        content.addAndMakeVisible (c);

    layout();
    addInfo (graphArea.getX() + 190, graphArea.getY() + 8, fr ("Ce que fait l'effet.||À gauche (0 à 50 %) : la copie aiguë descend jusqu'à la note (courbe cyan). À droite (50 à 100 %) : le son est haché de plus en plus vite (vagues roses). Le trait blanc, c'est où tu en es."));
    moveInfo = &addModuleInfo (moveArea, fr ("DÉCLENCHEMENT"), fr ("Qui fait avancer l'effet.||MANUEL : seulement le gros bouton PROGRESSION. Dessine son automation dans Ableton.||À CHAQUE NOTE : l'effet repart de zéro à chaque fois que le son revient après un silence, et dure la DURÉE choisie.||TEMPO : l'effet dure la DURÉE choisie, calé sur les mesures d'Ableton, puis recommence."));
    outInfo = &addModuleInfo (outArea, "Sortie", fr ("MIX : combien d'effet par rapport au son d'origine. OUTPUT : volume (un limiteur de sécurité empêche de dépasser -1 dB). GRAIN : une saturation qui monte avec le hachage.||AVANCÉ ▸ : la hauteur de départ, la forme de la chute, la vitesse et la forme du hachage, le grain."));
    finishSetup (97, { { 260, 16, 40 }, { 560, 30, 32 }, { 760, 18, 36 } });
    setAdvanced (false);
    refreshChips();
    startTimerHz (30);
}

void PlongeonEditor::layout()
{
    graphArea = { 18, 64, 864, 170 };
    moveArea  = { 18, 246, 300, 230 };
    bigArea   = { 330, 246, 240, 230 };
    outArea   = { 582, 246, 300, 230 };
    advArea   = { 18, 488, 864, 136 };

    graph.setBounds (graphArea.reduced (12, 26).withTrimmedTop (-4));
    for (size_t i = 0; i < trigs.size(); ++i) trigs[i]->setBounds (moveArea.getX() + 14, moveArea.getY() + 42 + (int) i * 38, 272, 32);
    for (size_t i = 0; i < bars.size(); ++i) bars[i]->setBounds (moveArea.getX() + 14 + (int) i * 69, moveArea.getY() + 184, 63, 30);
    progress.setBounds (bigArea.reduced (10, 6));
    mix.setBounds (outArea.getX() + 10, outArea.getY() + 40, 90, 116);
    output.setBounds (outArea.getX() + 105, outArea.getY() + 40, 90, 116);
    presetBtn.setBounds (outArea.getX() + 14, outArea.getBottom() - 46, 120, 32);
    advBtn.setBounds (outArea.getX() + 142, outArea.getBottom() - 46, 144, 32);

    const int ky = advArea.getY() + 36;
    int x = advArea.getX() + 12;
    auto choiceAt = [&] (tchk::Choice& c) { c.setBounds (x, ky + 30, 124, 26); x += 132; };
    auto knobAt = [&] (tchk::Knob& k) { k.setBounds (x, ky - 4, 80, 96); x += 84; };
    choiceAt (start); choiceAt (curve); knobAt (copy);
    x += 8;
    knobAt (chopfrom); knobAt (chopto); knobAt (depth); choiceAt (shape); choiceAt (target);
    // the grain sits in the Sortie panel (next to MIX), always visible
    grain.setBounds (outArea.getX() + 200, outArea.getY() + 40, 90, 116);
}

void PlongeonEditor::setAdvanced (bool on)
{
    advanced = on;
    advBtn.setButtonText (on ? fr ("◂ SIMPLE") : fr ("AVANCÉ ▸"));
    for (juce::Component* c : std::initializer_list<juce::Component*> { &copy, &chopfrom, &chopto, &depth, &start, &curve, &shape, &target })
        c->setVisible (on);
    content.repaint();
}

void PlongeonEditor::refreshChips()
{
    const int tr = (int) audioProcessor.apvts.getRawParameterValue ("trigger")->load();
    const int b = (int) audioProcessor.apvts.getRawParameterValue ("bars")->load();
    for (int i = 0; i < (int) trigs.size(); ++i) trigs[(size_t) i]->setToggleState (i == tr, juce::dontSendNotification);
    for (int i = 0; i < (int) bars.size(); ++i) { bars[(size_t) i]->setToggleState (i == b, juce::dontSendNotification); bars[(size_t) i]->setAlpha (tr == 0 ? 0.4f : 1.0f); }
    shownTrig = tr; shownBars = b;
    content.repaint();
}

void PlongeonEditor::paintContent (juce::Graphics& g)
{
    paintBackgroundAndHeader (g, "Plongeon", fr ("la chute et le hachage des vieux synthés"));
    tchk::drawMascot (g, juce::Rectangle<float> (440.0f, 6.0f, 54.0f, 54.0f), 0.0f, { -0.2f, 0.4f }, 0.6f);
    drawPanelT (g, graphArea, cLime);
    g.setColour (LNF::textDim); g.setFont (LNF::font (11.0f));
    g.drawText (fr ("CHUTE  ·  HACHE"), graphArea.getX() + 14, graphArea.getY() + 10, 170, 14, juce::Justification::centredLeft);
    drawModuleT (g, moveArea, fr ("DÉCLENCHEMENT"), cLime);
    drawModuleT (g, outArea, "Sortie", cOut);
    g.setColour (LNF::textDim); g.setFont (LNF::font (10.0f));
    g.drawText (fr ("DURÉE (À CHAQUE NOTE, TEMPO)"), moveArea.getX() + 14, moveArea.getY() + 168, 272, 12, juce::Justification::centredLeft);
    if (advanced)
    {
        drawModuleT (g, advArea, fr ("AVANCÉ"), cAmber);
        g.setColour (LNF::textDim); g.setFont (LNF::font (9.5f));
        g.drawText (fr ("CHUTE : DÉPART"), start.getX(), start.getY() - 14, 124, 12, juce::Justification::centredLeft);
        g.drawText ("FORME DE LA CHUTE", curve.getX(), curve.getY() - 14, 130, 12, juce::Justification::centredLeft);
        g.drawText ("FORME DU HACHAGE", shape.getX(), shape.getY() - 14, 130, 12, juce::Justification::centredLeft);
        g.drawText ("HACHE : CIBLE", target.getX(), target.getY() - 14, 130, 12, juce::Justification::centredLeft);
    }
    else
    {
        g.setColour (LNF::textDim); g.setFont (LNF::font (11.0f, false));
        g.drawFittedText (fr ("Tourne PROGRESSION (ou automatise-le dans Ableton) : de 0 à 50 % la copie aiguë plonge vers la note, de 50 à 100 % le son se fait hacher de plus en plus vite."),
                          advArea.reduced (20, 30), juce::Justification::centred, 3);
    }
}

void PlongeonEditor::Graph::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const float mid = r.getX() + r.getWidth() * 0.5f;
    g.setColour (LNF::textDim.withAlpha (0.25f));
    g.drawVerticalLine ((int) mid, r.getY(), r.getBottom());
    g.setFont (LNF::font (9.5f, false));
    g.drawText ("0 %", (int) r.getX(), (int) r.getBottom() - 12, 40, 12, juce::Justification::centredLeft);
    g.drawText ("50 %", (int) mid - 20, (int) r.getBottom() - 12, 40, 12, juce::Justification::centred);
    g.drawText ("100 %", (int) r.getRight() - 40, (int) r.getBottom() - 12, 40, 12, juce::Justification::centredRight);
    // the fall: semitones of the copy
    const float top = proc.semitonesAt (0.0f);
    juce::Path fall;
    for (int i = 0; i <= 100; ++i)
    {
        const float p = 0.5f * i / 100.0f;
        const float y = r.getBottom() - 16.0f - (r.getHeight() - 30.0f) * proc.semitonesAt (p) / juce::jmax (1.0f, top);
        const float x = r.getX() + r.getWidth() * p;
        if (i == 0) fall.startNewSubPath (x, y); else fall.lineTo (x, y);
    }
    g.setColour (juce::Colour (0xff3df5ff));
    g.strokePath (fall, juce::PathStrokeType (2.5f));
    g.setFont (LNF::font (10.0f));
    g.drawText ("+" + juce::String (juce::roundToInt (top)), (int) r.getX() + 4, (int) r.getY(), 40, 12, juce::Justification::centredLeft);
    // the chop: a wave whose speed follows the chop rate
    juce::Path wave;
    double ph = 0.0;
    const int steps = 400;
    const float fromHz = proc.chopHzAt (0.5f), toHz = proc.chopHzAt (1.0f);
    for (int i = 0; i <= steps; ++i)
    {
        const float p = 0.5f + 0.5f * i / steps;
        const float hz = proc.chopHzAt (p);
        ph += hz / 40.0 * 0.06;   // drawn slower than real, so the eye can follow
        const float amp = juce::jlimit (0.0f, 1.0f, (p - 0.5f) / 0.06f);
        const float y = r.getCentreY() + 6.0f - amp * (r.getHeight() * 0.32f) * (float) std::sin (juce::MathConstants<double>::twoPi * ph);
        const float x = r.getX() + r.getWidth() * p;
        if (i == 0) wave.startNewSubPath (x, y); else wave.lineTo (x, y);
    }
    g.setColour (juce::Colour (0xffff4fd8));
    g.strokePath (wave, juce::PathStrokeType (2.0f));
    g.drawText (juce::String (fromHz, 1) + " Hz", (int) mid + 6, (int) r.getY(), 80, 12, juce::Justification::centredLeft);
    g.drawText (juce::String (toHz, 0) + " Hz", (int) r.getRight() - 80, (int) r.getY(), 80, 12, juce::Justification::centredRight);
    // where we are
    g.setColour (juce::Colours::white);
    g.fillRect (r.getX() + pos * r.getWidth() - 1.0f, r.getY(), 2.0f, r.getHeight());
}

void PlongeonEditor::timerCallback()
{
    const int tr = (int) audioProcessor.apvts.getRawParameterValue ("trigger")->load();
    const int b = (int) audioProcessor.apvts.getRawParameterValue ("bars")->load();
    if (tr != shownTrig || b != shownBars) refreshChips();
    const float p = audioProcessor.shownProgress.load();
    juce::String sig;
    for (auto* id : { "start", "curve", "chopfrom", "chopto" }) sig << audioProcessor.apvts.getRawParameterValue (id)->load() << "|";
    if (std::abs (p - graph.pos) > 0.002f || sig != signature) { graph.pos = p; signature = sig; graph.repaint(); }
}
