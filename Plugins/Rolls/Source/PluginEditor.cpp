#include "PluginEditor.h"

using tchk::LNF;

namespace
{
    constexpr int kW = 900, kH = 690;
    const juce::Colour cPink { 0xffff4fd8 }, cCyan { 0xff3df5ff }, cLime { 0xffc6ff3d }, cAmber { 0xffffb84d };
    juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
}

RollsEditor::RollsEditor (RollsProcessor& p)
    : tchk::ScaledEditor (p, kW, kH, 0.85f, "rolls"),
      audioProcessor (p), grid (p), drag (p),
      sound (p.apvts, "sound"), division (p.apvts, "division"), velcurve (p.apvts, "velcurve"), panmode (p.apvts, "panmode"),
      every (p.apvts, "every"), outnote (p.apvts, "outnote"),
      volume (p.apvts, "volume", "Volume", cPink), accel (p.apvts, "accel", fr ("ACCÉLÉRATION"), cAmber, true),
      veldepth (p.apvts, "veldepth", fr ("VÉLOCITÉ"), cAmber, true), pitch (p.apvts, "pitch", "Hauteur", cAmber, true),
      panwidth (p.apvts, "panwidth", "Pano", cCyan, true), humtime (p.apvts, "humtime", "Humain temps", cCyan, true),
      humvel (p.apvts, "humvel", fr ("HUMAIN VÉLO."), cCyan, true), prob (p.apvts, "prob", fr ("PROBABILITÉ"), cLime, true)
{
    content.paintFn = [this] (juce::Graphics& g) { paintContent (g); };
    content.layoutFn = [this] { layout(); };
    levelDb = [&p] { return p.outputPeakDb.load(); };

    for (int i = 0; i < RollsProcessor::typeNames().size(); ++i)
    {
        auto c = std::make_unique<tchk::Chip> (RollsProcessor::typeNames()[i], cPink);
        c->fontSize = 15.0f;
        c->onClick = [this, i] { tchk::setParam (audioProcessor.apvts, "type", (float) i); refreshChips(); };
        content.addAndMakeVisible (*c); types.push_back (std::move (c));
    }
    for (int i = 0; i < RollsProcessor::lengthNames().size(); ++i)
    {
        auto c = std::make_unique<tchk::Chip> (RollsProcessor::lengthNames()[i], cCyan);
        c->fontSize = 14.0f;
        c->onClick = [this, i] { tchk::setParam (audioProcessor.apvts, "length", (float) i); refreshChips(); };
        content.addAndMakeVisible (*c); lengths.push_back (std::move (c));
    }
    const char* trig[] = { "NOTE JOUÉE", "AUTO" };
    for (int i = 0; i < 2; ++i)
    {
        auto c = std::make_unique<tchk::Chip> (fr (trig[i]), cLime);
        c->fontSize = 12.0f;
        c->onClick = [this, i] { tchk::setParam (audioProcessor.apvts, "trigger", (float) i); refreshChips(); };
        content.addAndMakeVisible (*c); triggers.push_back (std::move (c));
    }
    varyBtn.fontSize = 22.0f;
    varyBtn.setToggleState (true, juce::dontSendNotification);   // always lit: the big button
    varyBtn.onClick = [this] { audioProcessor.vary(); varyBtn.setToggleState (true, juce::dontSendNotification); };
    advBtn.fontSize = 12.0f; advBtn.outline = true;
    advBtn.onClick = [this] { setAdvanced (! advanced); };
    presetBtn.fontSize = 12.0f; presetBtn.outline = true;
    presetBtn.onClick = [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader ("PRESETS");
        for (int i = 0; i < RollsProcessor::presetNames().size(); ++i) m.addItem (i + 1, RollsProcessor::presetNames()[i]);
        juce::Component::SafePointer<RollsEditor> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBtn), [safe] (int r)
        {
            if (safe != nullptr && r > 0) { safe->audioProcessor.applyPreset (r - 1); safe->refreshChips(); }
        });
    };
    drag.setTooltip (fr ("Glisse ce bouton sur une piste MIDI d'Ableton : le roll devient un clip MIDI."));

    for (juce::Component* c : std::initializer_list<juce::Component*> { &grid, &drag, &varyBtn, &advBtn, &presetBtn, &sound, &volume,
                                                                        &division, &velcurve, &panmode, &every, &outnote,
                                                                        &accel, &veldepth, &pitch, &panwidth, &humtime, &humvel, &prob })
        content.addAndMakeVisible (c);

    layout();
    addInfo (gridArea.getX() + 112, gridArea.getY() + 8, fr ("Le roll, coup par coup.||Chaque barre est un coup : plus elle est haute, plus le son est aigu ; plus elle est claire, plus elle tape fort. Le trait blanc montre où en est le roll quand il joue."));
    addModuleInfo (typeArea, "Type", fr ("Le genre de roll.||TRIOLETS : en 3. RAFALE : très rapide (1/32). GRAVE : le son descend. MONTÉE : le son monte. TRAP : mélange de vitesses, comme dans la trap. ALÉATOIRE : surprise.||🎲 VARIER : un nouveau roll du même type à chaque clic."));
    addModuleInfo (lengthArea, "Longueur", fr ("Combien de temps dure le roll.||DÉCLENCHEMENT : NOTE JOUÉE = chaque note que tu joues ou que tu écris lance un roll. AUTO = un roll arrive tout seul à la fin de chaque groupe de mesures (réglage dans AVANCÉ)."));
    soundInfo = &addModuleInfo (soundArea, "Son", fr ("Le son qui joue le roll.||Choisis un son d'exemple, ou glisse ton propre son de snare / charley n'importe où sur la fenêtre. « Aucun » : le plugin ne fait que du MIDI pour ton Drum Rack."));
    outInfo = &addModuleInfo (outArea, "Vers Ableton", fr ("Utiliser le roll dans Ableton.||⠿ GLISSER : le roll devient un clip MIDI sur une piste.||Pour jouer ton Drum Rack : sur la piste du Drum Rack, MIDI From = cette piste (Tchiskibidi Rolls), et choisis la NOTE MIDI de ton pad (dans AVANCÉ)."));
    finishSetup (83, { { 300, 14, 40 }, { 520, 30, 32 }, { 720, 16, 36 } });
    setAdvanced (false);
    refreshChips();
    startTimerHz (30);
}

void RollsEditor::layout()
{
    gridArea   = { 18, 64, 864, 170 };
    typeArea   = { 18, 244, 640, 96 };
    lengthArea = { 18, 350, 640, 92 };
    soundArea  = { 18, 452, 420, 220 };
    outArea    = { 446, 452, 436, 220 };
    advArea    = { 18, 452, 864, 220 };

    grid.setBounds (gridArea.reduced (12, 28).withTrimmedTop (-6));
    const int tw = (typeArea.getWidth() - 24 - 5 * 8) / 6;
    for (size_t i = 0; i < types.size(); ++i) types[i]->setBounds (typeArea.getX() + 12 + (int) i * (tw + 8), typeArea.getY() + 40, tw, 44);
    const int lw = 100;
    for (size_t i = 0; i < lengths.size(); ++i) lengths[i]->setBounds (lengthArea.getX() + 12 + (int) i * (lw + 8), lengthArea.getY() + 40, lw, 40);
    for (size_t i = 0; i < triggers.size(); ++i) triggers[i]->setBounds (lengthArea.getX() + 456 + (int) i * 88, lengthArea.getY() + 46, 82, 28);
    varyBtn.setBounds (670, 244, 212, 198);

    sound.setBounds (soundArea.getX() + 16, soundArea.getY() + 46, 200, 28);
    volume.setBounds (soundArea.getRight() - 104, soundArea.getY() + 34, 92, 118);
    drag.setBounds (outArea.getX() + 16, outArea.getY() + 44, 250, 60);
    presetBtn.setBounds (outArea.getX() + 284, outArea.getY() + 44, 136, 28);
    advBtn.setBounds (outArea.getX() + 284, outArea.getY() + 80, 136, 28);

    // advanced: two rows over the bottom panels
    const int ky = advArea.getY() + 38, kw = 72;
    int x = advArea.getX() + 12;
    auto choiceAt = [&] (tchk::Choice& c, int y) { c.setBounds (x, y + 28, 104, 26); x += 112; };
    auto knobAt = [&] (tchk::Knob& k, int y) { k.setBounds (x, y, kw, 92); x += kw + 6; };
    choiceAt (division, ky); knobAt (accel, ky); choiceAt (velcurve, ky); knobAt (veldepth, ky); knobAt (pitch, ky);
    choiceAt (panmode, ky); knobAt (panwidth, ky); knobAt (humtime, ky); knobAt (humvel, ky);
    const int ky2 = advArea.getY() + 132;
    x = advArea.getX() + 12;
    choiceAt (every, ky2); knobAt (prob, ky2);
    x += 40;
    outnote.setBounds (x, ky2 + 28, 190, 26);
}

void RollsEditor::setAdvanced (bool on)
{
    advanced = on;
    advBtn.setButtonText (on ? fr ("◂ SIMPLE") : fr ("AVANCÉ ▸"));
    for (juce::Component* c : std::initializer_list<juce::Component*> { &division, &velcurve, &panmode, &every, &outnote, &accel, &veldepth, &pitch, &panwidth, &humtime, &humvel, &prob })
        c->setVisible (on);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &sound, &volume, &drag, &presetBtn })
        c->setVisible (! on);
    // the button to come back stays reachable
    advBtn.setBounds (on ? juce::Rectangle<int> (advArea.getRight() - 130, advArea.getBottom() - 40, 116, 28) : juce::Rectangle<int> (outArea.getX() + 284, outArea.getY() + 80, 136, 28));
    if (soundInfo != nullptr) soundInfo->setVisible (! on);
    if (outInfo != nullptr) outInfo->setVisible (! on);
    content.repaint();
}

void RollsEditor::refreshChips()
{
    const int ty = (int) audioProcessor.apvts.getRawParameterValue ("type")->load();
    const int l = (int) audioProcessor.apvts.getRawParameterValue ("length")->load();
    const int tr = (int) audioProcessor.apvts.getRawParameterValue ("trigger")->load();
    for (int i = 0; i < (int) types.size(); ++i) types[(size_t) i]->setToggleState (i == ty, juce::dontSendNotification);
    for (int i = 0; i < (int) lengths.size(); ++i) lengths[(size_t) i]->setToggleState (i == l, juce::dontSendNotification);
    for (int i = 0; i < (int) triggers.size(); ++i) triggers[(size_t) i]->setToggleState (i == tr, juce::dontSendNotification);
    shownType = ty; shownLength = l; shownTrig = tr;
}

void RollsEditor::paintContent (juce::Graphics& g)
{
    paintBackgroundAndHeader (g, "Rolls", fr ("rolls de snare, charley et percus"));
    tchk::drawMascot (g, juce::Rectangle<float> (400.0f, 6.0f, 54.0f, 54.0f), 0.0f, { 0.3f, 0.1f }, 0.5f);
    drawPanelT (g, gridArea, cLime);
    g.setColour (LNF::textDim); g.setFont (LNF::font (11.0f));
    g.drawText ("LE ROLL", gridArea.getX() + 14, gridArea.getY() + 10, 100, 14, juce::Justification::centredLeft);
    drawModuleT (g, typeArea, "Type", cPink);
    drawModuleT (g, lengthArea, "Longueur", cCyan);
    g.setColour (LNF::textDim); g.setFont (LNF::font (10.0f));
    g.drawText (fr ("DÉCLENCHEMENT"), lengthArea.getX() + 456, lengthArea.getY() + 30, 180, 12, juce::Justification::centredLeft);
    if (advanced)
    {
        drawModuleT (g, advArea, fr ("AVANCÉ"), cAmber);
        g.setColour (LNF::textDim); g.setFont (LNF::font (9.5f));
        g.drawText ("DIVISION", division.getX(), division.getY() - 14, 104, 12, juce::Justification::centredLeft);
        g.drawText (fr ("COURBE VÉLOCITÉ"), velcurve.getX(), velcurve.getY() - 14, 110, 12, juce::Justification::centredLeft);
        g.drawText ("PANORAMIQUE", panmode.getX(), panmode.getY() - 14, 110, 12, juce::Justification::centredLeft);
        g.drawText ("AUTO : TOUTES LES", every.getX(), every.getY() - 14, 140, 12, juce::Justification::centredLeft);
        g.drawText (fr ("NOTE MIDI (AUTO ET EXPORT)"), outnote.getX(), outnote.getY() - 14, 200, 12, juce::Justification::centredLeft);
        g.setFont (LNF::font (9.5f, false));
        g.drawFittedText (fr ("AUTO : un roll arrive tout seul à la fin de chaque groupe de mesures, si le hasard (PROBABILITÉ) le veut."), outnote.getX(), outnote.getBottom() + 8, 300, 26, juce::Justification::topLeft, 2);
    }
    else
    {
        drawModuleT (g, soundArea, "Son", cPink);
        drawModuleT (g, outArea, "Vers Ableton", cLime);
        g.setColour (LNF::textDim); g.setFont (LNF::font (10.5f, false));
        g.drawFittedText (fr ("Glisse ton propre son (snare, charley…) n'importe où sur la fenêtre."), soundArea.getX() + 16, soundArea.getY() + 86, 230, 40, juce::Justification::topLeft, 3);
        g.drawFittedText (fr ("Pour piloter ton Drum Rack : MIDI From = cette piste."), outArea.getX() + 16, outArea.getY() + 116, 260, 34, juce::Justification::topLeft, 2);
    }
}

void RollsEditor::Grid::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    // beats
    g.setColour (LNF::textDim.withAlpha (0.18f));
    const int beats = (int) std::ceil (length * 4.0 - 1e-6);
    for (int b = 0; b <= beats; ++b) g.drawVerticalLine ((int) (r.getX() + r.getWidth() * (b / 4.0) / length), r.getY(), r.getBottom());
    g.setColour (LNF::textDim.withAlpha (0.35f));
    for (int b = 0; b <= (int) std::ceil (length); ++b) g.drawVerticalLine ((int) (r.getX() + r.getWidth() * b / length), r.getY(), r.getBottom());
    const float midY = r.getCentreY();
    g.setColour (LNF::textDim.withAlpha (0.25f));
    g.drawHorizontalLine ((int) midY, r.getX(), r.getRight());
    // hits
    const float w = juce::jlimit (2.0f, 10.0f, r.getWidth() / juce::jmax (8.0f, (float) hits.size()) * 0.6f);
    for (auto& h : hits)
    {
        const float x = r.getX() + (float) (h.beat / length) * r.getWidth();
        const float y = midY - (h.pitch / 12.0f) * (r.getHeight() * 0.42f);
        const float hh = 8.0f + 26.0f * h.vel;
        const auto c = h.pitch < -0.5f ? juce::Colour (0xff3df5ff) : h.pitch > 0.5f ? juce::Colour (0xffff4fd8) : juce::Colour (0xffc6ff3d);
        g.setColour (c.withAlpha (0.35f + 0.65f * h.vel));
        g.fillRoundedRectangle (x, y - hh * 0.5f, w, hh, 2.0f);
    }
    if (pos >= 0.0f)
    {
        g.setColour (juce::Colours::white);
        g.fillRect (r.getX() + pos * r.getWidth() - 1.0f, r.getY(), 2.0f, r.getHeight());
    }
    g.setColour (LNF::textDim); g.setFont (LNF::font (10.0f));
    g.drawText (juce::String ((int) hits.size()) + " coups", getLocalBounds().removeFromTop (14), juce::Justification::topRight);
}

void RollsEditor::MidiDrag::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colour (0xffc6ff3d).withAlpha (isMouseOver() ? 1.0f : 0.85f));
    g.fillRoundedRectangle (r, 14.0f);
    g.setColour (juce::Colour (0xff120a20));
    g.setFont (LNF::font (15.0f));
    g.drawText (juce::String::fromUTF8 ("⠿ GLISSER LE ROLL"), r.withTrimmedBottom (16), juce::Justification::centredBottom);
    g.setFont (LNF::font (10.0f, false));
    g.drawText (juce::String::fromUTF8 ("vers une piste MIDI d'Ableton"), r.withTrimmedTop (30), juce::Justification::centred);
}

void RollsEditor::MidiDrag::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    const auto f = proc.exportMidi();
    if (! f.existsAsFile()) return;
    dragging = true;
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; });
}

bool RollsEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg")) return true;
    return false;
}

void RollsEditor::filesDropped (const juce::StringArray& files, int, int)
{
    for (auto& f : files)
        if (audioProcessor.loadSample (juce::File (f))) break;
}

void RollsEditor::timerCallback()
{
    const int ty = (int) audioProcessor.apvts.getRawParameterValue ("type")->load();
    const int l = (int) audioProcessor.apvts.getRawParameterValue ("length")->load();
    const int tr = (int) audioProcessor.apvts.getRawParameterValue ("trigger")->load();
    if (ty != shownType || l != shownLength || tr != shownTrig) refreshChips();
    auto hits = audioProcessor.currentHits();
    const float pos = audioProcessor.playingPos.load();
    bool changed = std::abs (pos - grid.pos) > 0.002f || hits.size() != grid.hits.size() || grid.length != audioProcessor.currentLengthBeats();
    if (! changed)
        for (size_t i = 0; i < hits.size(); ++i)
            if (hits[i].beat != grid.hits[i].beat || hits[i].vel != grid.hits[i].vel || hits[i].pitch != grid.hits[i].pitch) { changed = true; break; }
    if (changed)
    {
        grid.hits = std::move (hits); grid.length = audioProcessor.currentLengthBeats(); grid.pos = pos;
        grid.repaint();
    }
    const auto name = audioProcessor.sampleName();
    if (name != shownSample) { shownSample = name; content.repaint(); }
}
