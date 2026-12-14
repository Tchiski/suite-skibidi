#pragma once

// Tchiskibidi STYLE plugins: the plugin itself (parameters, chords from MIDI or Supernova,
// "Écouter" without the host, and the stems export used by drag & drop).

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "TchiskibidiStyleEngine.h"

namespace tstyle
{
inline juce::String u8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }
inline juce::String pid (const char* base, int l) { return juce::String (base) + juce::String (l); }

// what the chords were when a stem is exported (copied, so the audio thread is never touched)
struct ChordSnapshot : public ChordSource
{
    int liveMask = 0, liveRoot = 0; bool useLive = false;
    std::array<int, 256> mask {}, root {}; int steps = 0;
    void chordAt (long step, int& m, int& r) override
    {
        if (useLive && liveMask != 0) { m = liveMask; r = liveRoot; return; }
        if (steps > 0) { const int i = (int) (((step % steps) + steps) % steps); m = mask[(size_t) i]; r = root[(size_t) i]; return; }
        m = liveMask; r = liveRoot;
    }
};

class StyleProcessor : public juce::AudioProcessor, public ChordSource, private juce::Timer
{
public:
    explicit StyleProcessor (StyleId s)
        : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          styleId (s), def (styleDef (s)), apvts (*this, nullptr, "StyleState", createLayout (styleDef (s))), engine (s)
    {
        engine.chords = this;
        resetHistory();
        startTimerHz (4);
    }

    //==============================================================================
    // Variations: one seed per instrument. Every change is remembered, so you can go back and
    // forward. A "kept" (locked) instrument never changes when you ask for a new variation.
    using Seeds = std::array<int, 2 * kLayers>;   // the rhythm (seed) then the sound of each instrument
    Seeds seedsNow() const
    {
        Seeds a {};
        for (int i = 0; i < kLayers; ++i) { a[(size_t) i] = (int) param (pid ("seed", i)); a[(size_t) (kLayers + i)] = (int) param (pid ("snd", i)); }
        return a;
    }
    // SURPRENDS-MOI: new sounds and new rhythms for every instrument that is not locked
    void surprise()
    {
        auto a = seedsNow();
        bool changed = false;
        for (int i = 0; i < kLayers; ++i)
            if (! isLocked (i))
            {
                a[(size_t) i] = randomSeed();
                int snd = seedRng.nextInt (kSounds);
                if (snd == a[(size_t) (kLayers + i)]) snd = (snd + 1 + seedRng.nextInt (kSounds - 1)) % kSounds;
                a[(size_t) (kLayers + i)] = snd;
                changed = true;
            }
        if (changed) applyAndRemember (a);
    }
    bool isLocked (int l) const { return param (pid ("lock", l)) > 0.5f; }
    int historyPos() const { return histPos; }
    int historySize() const { return (int) history.size(); }

    void newVariation()
    {
        auto a = seedsNow();
        bool changed = false;
        for (int i = 0; i < kLayers; ++i) if (! isLocked (i)) { a[(size_t) i] = randomSeed(); changed = true; }
        if (changed) applyAndRemember (a);
    }
    void rerollLayer (int l)
    {
        auto a = seedsNow();
        a[(size_t) l] = randomSeed();
        applyAndRemember (a);
    }
    void previousVariation() { if (histPos > 0) { --histPos; applySeeds (history[(size_t) histPos], true); saveHistory(); } }
    void nextVariation()     { if (histPos + 1 < (int) history.size()) { ++histPos; applySeeds (history[(size_t) histPos], true); saveHistory(); } }
    ~StyleProcessor() override { stopTimer(); }

    const StyleId styleId;
    const StyleDef& def;
    juce::AudioProcessorValueTreeState apvts;
    Engine engine;

    std::atomic<int> uiMask { 0 }, uiRoot { 0 }, uiSource { 0 };   // 0 none, 1 MIDI, 2 Supernova
    std::atomic<bool> uiPlaying { false }, uiHostPlaying { false };
    std::atomic<double> lastBpm { 0.0 };
    std::atomic<int> uiPerf { 0 }, uiPerfNow { 0 };   // live pads held in the window / with the computer keyboard

    const juce::String getName() const override { return "Tchiskibidi " + u8 (def.title); }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }   // the styles now live inside TCHISKI BRRR
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return u8 (def.title); }
    void changeProgramName (int, const juce::String&) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override
    {
        sr = sampleRate;
        maxBlock = juce::jmax (64, samplesPerBlock);
        engine.prepare (sampleRate, maxBlock);
    }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout (const StyleDef& d)
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        auto pct = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; });
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "dose", 1 }, "Dose", juce::StringArray { u8 (d.doseNames[0]), u8 (d.doseNames[1]), u8 (d.doseNames[2]) }, 1));
        for (int i = 0; i < kLayers; ++i)
        {
            const auto name = u8 (d.layerNames[i]);
            juce::StringArray sounds;
            for (int k = 0; k < kSounds; ++k) sounds.add (u8 (soundName (d, i, k)));
            l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { pid ("on", i), 1 }, name, true));
            l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { pid ("snd", i), 1 }, name + " - son", sounds, 0));
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid ("vol", i), 1 }, name + " - volume", juce::NormalisableRange<float> (0.0f, 1.0f), 0.7f, pct));
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid ("den", i), 1 }, name + u8 (" - densité"), juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
        }
        for (int m = 0; m < 3; ++m)
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid ("m", m), 1 }, u8 (d.macroNames[m]), juce::NormalisableRange<float> (0.0f, 1.0f), d.macroDefaults[m], pct));
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volume", juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f, pct));
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "djf", 1 }, "Filtre DJ", juce::NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return std::abs (v) < 0.02f ? juce::String ("neutre") : (v < 0 ? u8 ("sourd ") : u8 ("aigu ")) + juce::String (juce::roundToInt (std::abs (v) * 100.0f)) + " %"; })));
        if (d.id == StyleId::Grains)
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "interf", 1 }, u8 ("Interférences"), juce::NormalisableRange<float> (0.0f, 1.0f), 0.3f, pct));
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "play", 1 }, u8 ("Écouter (sans Ableton)"), false));
        for (int i = 0; i < kLayers; ++i)
        {
            const auto name = u8 (d.layerNames[i]);
            l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { pid ("seed", i), 1 }, name + " - variation", 0, 9999, 0));
            l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { pid ("lock", i), 1 }, name + u8 (" - gardée"), false));
        }
        return l;
    }

    static const char* soundName (const StyleDef& d, int layer, int k)
    {
        switch (layer)
        {
            case 0: return d.kits[k].name;
            case 1: return d.bass[k].name;
            case 2: return d.keys[k].name;
            case 3: return d.pads[k].name;
            case 4: return d.percs[k].name;
            default: return d.fx[k].name;
        }
    }
    static const char* soundDesc (const StyleDef& d, int layer, int k)
    {
        switch (layer)
        {
            case 0: return d.kits[k].desc;
            case 1: return d.bass[k].desc;
            case 2: return d.keys[k].desc;
            case 3: return d.pads[k].desc;
            case 4: return d.percs[k].desc;
            default: return d.fx[k].desc;
        }
    }

    float param (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }

    Settings currentSettings() const
    {
        Settings s;
        s.dose = juce::jlimit (0, 2, (int) param ("dose"));
        for (int i = 0; i < kLayers; ++i)
        {
            s.on[(size_t) i] = param (pid ("on", i)) > 0.5f;
            s.sound[(size_t) i] = juce::jlimit (0, kSounds - 1, (int) param (pid ("snd", i)));
            s.vol[(size_t) i] = param (pid ("vol", i));
            s.dens[(size_t) i] = param (pid ("den", i));
        }
        for (int m = 0; m < 3; ++m) s.macro[(size_t) m] = param (pid ("m", m));
        s.volume = param ("volume");
        s.djf = param ("djf");
        if (styleId == StyleId::Grains) s.interf = param ("interf");
        s.perf = (uiPerf.load() | midiPerf) & 31;
        for (int i = 0; i < kLayers; ++i) s.seeds[(size_t) i] = (int) param (pid ("seed", i));
        return s;
    }

    // ChordSource (audio thread)
    void chordAt (long step, int& mask, int& root) override
    {
        if (midiHoldSamples > 0 && liveMask != 0) { mask = liveMask; root = liveRoot; uiSource = 1; }
        else if (const int n = linkSteps.load(); n > 0)
        {
            const int i = (int) (((step % n) + n) % n);
            mask = linkMask[(size_t) i].load(); root = linkRoot[(size_t) i].load();
            uiSource = 2;
        }
        else if (liveMask != 0) { mask = liveMask; root = liveRoot; uiSource = 1; }
        else { mask = 0; root = 0; uiSource = 0; }
        if (mask != 0) { uiMask = mask; uiRoot = root; }
        else { uiMask = def.defaultMask; uiRoot = def.defaultRoot; }
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals;
        const int n = buffer.getNumSamples();
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            const int nn = m.getNoteNumber();
            if ((m.isNoteOn() || m.isNoteOff()) && nn >= 24 && nn <= 28)   // Do0..Mi0: FILL, DROP, BREAK, MONTEE, STUTTER
            {
                const int bit = 1 << (nn - 24);
                if (m.isNoteOn()) midiPerf |= bit; else midiPerf &= ~bit;
                continue;
            }
            if (m.isNoteOn()) held[nn] = true;
            else if (m.isNoteOff()) held[nn] = false;
            else if (m.isAllNotesOff() || m.isAllSoundOff()) std::fill (std::begin (held), std::end (held), false);
        }
        midi.clear();

        double bpm = 110.0, ppq = 0.0;
        bool hostPlaying = false;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) { bpm = *b; lastBpm = bpm; }
                if (auto p = pos->getPpqPosition()) { ppq = *p; hostPlaying = pos->getIsPlaying(); }
            }

        int mask = 0, lowest = -1;
        for (int k = 0; k < 128; ++k) if (held[k]) { mask |= 1 << (k % 12); if (lowest < 0) lowest = k; }
        if (mask != 0)
        {
            liveMask = mask; liveRoot = lowest % 12;
            midiHoldSamples = (juce::int64) (sr * 60.0 / juce::jmax (40.0, bpm) * 8.0);
        }
        else midiHoldSamples = juce::jmax ((juce::int64) 0, midiHoldSamples - n);

        const bool preview = param ("play") > 0.5f;
        if (preview && ! previewWasOn) previewPpq = 0.0;
        previewWasOn = preview;
        const bool playing = hostPlaying || preview;
        if (! hostPlaying) ppq = previewPpq;
        uiPlaying = playing; uiHostPlaying = hostPlaying;

        engine.settings = currentSettings();
        uiPerfNow = engine.settings.perf;

        for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
        float* L = buffer.getWritePointer (0);
        float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        const double ppqPerSample = bpm / 60.0 / sr;
        for (int off = 0; off < n; off += maxBlock)
        {
            const int len = juce::jmin (maxBlock, n - off);
            if (R != nullptr) engine.process (L + off, R + off, len, ppq + off * ppqPerSample, bpm, playing);
            else
                for (int o2 = 0; o2 < len; o2 += 32)
                {
                    const int l2 = juce::jmin (32, len - o2);
                    engine.process (L + off + o2, scratch.data(), l2, ppq + (off + o2) * ppqPerSample, bpm, playing);
                    for (int i = 0; i < l2; ++i) L[off + o2 + i] = 0.5f * (L[off + o2 + i] + scratch[(size_t) i]);
                }
        }
        if (! hostPlaying && preview) previewPpq += n * ppqPerSample;
    }

    void getStateInformation (juce::MemoryBlock& destData) override
    {
        saveHistory();
        if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, destData);
    }
    void setStateInformation (const void* data, int sizeInBytes) override
    {
        if (auto xml = getXmlFromBinary (data, sizeInBytes))
            if (xml->hasTagName (apvts.state.getType())) { apvts.replaceState (juce::ValueTree::fromXml (*xml)); loadHistory(); }
    }

    static juce::String chordName (int mask, int root)
    {
        static const char* names[] = { "Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" };
        auto has = [mask, root] (int iv) { return (mask & (1 << ((root + iv) % 12))) != 0; };
        juce::String q;
        if (has (3) && ! has (4)) q = "m";
        else if (! has (3) && ! has (4) && (has (5) || has (2))) q = "sus";
        if (has (10)) q += "7";
        else if (has (11)) q += "maj7";
        if (has (2) && q.isNotEmpty() && q != "sus") q += "(9)";
        return u8 (names[root % 12]) + (q.isEmpty() ? juce::String() : " " + q);
    }

    //==============================================================================
    // Stems: rendered offline with a fresh engine (message thread). layer = -1 renders the full mix.
    juce::File stemFolder()
    {
        if (! currentStemFolder.isDirectory() || juce::Time::getCurrentTime().toMilliseconds() - stemFolderTime > 4000)
        {
            const auto stamp = juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S");
            currentStemFolder = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Tchiskibidi").getChildFile ("Stems")
                                    .getChildFile (juce::File::createLegalFileName (getName() + " " + stamp));
            currentStemFolder.createDirectory();
        }
        stemFolderTime = juce::Time::getCurrentTime().toMilliseconds();
        return currentStemFolder;
    }

    double exportBpm() const { const double b = lastBpm.load(); return b > 20.0 ? b : 110.0; }

    ChordSnapshot snapshot()
    {
        ChordSnapshot c;
        c.liveMask = liveMask; c.liveRoot = liveRoot;
        c.useLive = midiHoldSamples > 0;
        if (c.liveMask == 0) { c.liveMask = def.defaultMask; c.liveRoot = def.defaultRoot; }
        c.steps = linkSteps.load();
        for (int i = 0; i < c.steps; ++i) { c.mask[(size_t) i] = linkMask[(size_t) i].load(); c.root[(size_t) i] = linkRoot[(size_t) i].load(); }
        return c;
    }

    juce::String stemName (int layer) const
    {
        if (layer < 0) return getName() + " - Mix";
        const auto s = currentSettings();
        return getName() + " - " + u8 (def.layerNames[layer]) + " (" + u8 (soundName (def, layer, s.sound[(size_t) layer])) + ")";
    }

    juce::File renderWav (int layer, int bars = 8)
    {
        const double rate = sr > 1000.0 ? sr : 44100.0;
        const double bpm = exportBpm();
        auto chordsCopy = snapshot();
        Engine eng (styleId);
        eng.chords = &chordsCopy;
        eng.settings = currentSettings();
        if (layer >= 0) for (int i = 0; i < kLayers; ++i) { eng.settings.audible[(size_t) i] = (i == layer); if (i == layer) eng.settings.on[(size_t) i] = true; }
        const int bs = 512;
        eng.prepare (rate, bs);
        const int preBars = 2;
        const double qPerSample = bpm / 60.0 / rate;
        const int total = (int) std::round ((double) bars * 4.0 / qPerSample);
        const int pre = (int) std::round ((double) preBars * 4.0 / qPerSample);
        juce::AudioBuffer<float> out (2, total);
        std::vector<float> l ((size_t) bs), r ((size_t) bs);
        double ppq = -(double) preBars * 4.0;
        for (int pos = -pre; pos < total;)
        {
            const int len = juce::jmin (bs, total - pos);
            eng.process (l.data(), r.data(), len, ppq, bpm, true);
            for (int i = 0; i < len; ++i)
                if (pos + i >= 0) { out.setSample (0, pos + i, l[(size_t) i]); out.setSample (1, pos + i, r[(size_t) i]); }
            pos += len; ppq += len * qPerSample;
        }
        auto f = stemFolder().getChildFile (juce::File::createLegalFileName (stemName (layer)) + ".wav");
        f.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> os (new juce::FileOutputStream (f));
        if (auto* fos = dynamic_cast<juce::FileOutputStream*> (os.get()); fos != nullptr && fos->openedOk())
            if (std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), rate, 2, 24, {}, 0)); w != nullptr)
            {
                os.release();   // the writer owns the stream now
                w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
            }
        return f;
    }

    juce::File renderMidi (int layer, int bars = 8)
    {
        const double bpm = exportBpm();
        auto chordsCopy = snapshot();
        Engine eng (styleId);
        eng.chords = &chordsCopy;
        eng.settings = currentSettings();
        eng.settings.on[(size_t) layer] = true;
        eng.settings.notesOnly = true;
        std::vector<NoteRec> notes;
        eng.recorder = &notes;
        const int bs = 512; const double rate = 44100.0;
        eng.prepare (rate, bs);
        std::vector<float> l ((size_t) bs), r ((size_t) bs);
        const double qPerSample = bpm / 60.0 / rate;
        for (double ppq = 0.0; ppq < bars * 4.0; ppq += bs * qPerSample)
            eng.process (l.data(), r.data(), bs, ppq, bpm, true);

        juce::MidiMessageSequence seq;
        const int tpq = 960;
        seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / bpm)), 0);
        for (auto& nr : notes)
        {
            if (nr.layer != layer || nr.startQ < 0.0 || nr.startQ >= bars * 4.0) continue;
            const double t0 = nr.startQ * tpq, t1 = juce::jmin ((double) bars * 4.0, nr.startQ + nr.lenQ) * tpq - 1.0;
            seq.addEvent (juce::MidiMessage::noteOn (1, juce::jlimit (0, 127, nr.pitch), (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (nr.vel * 127.0f))), t0);
            seq.addEvent (juce::MidiMessage::noteOff (1, juce::jlimit (0, 127, nr.pitch)), juce::jmax (t0 + 1.0, t1));
        }
        seq.updateMatchedPairs();
        juce::MidiFile mf; mf.setTicksPerQuarterNote (tpq); mf.addTrack (seq);
        auto f = stemFolder().getChildFile (juce::File::createLegalFileName (stemName (layer)) + ".mid");
        f.deleteFile();
        juce::FileOutputStream os (f);
        if (os.openedOk()) mf.writeTo (os);
        return f;
    }

    //==============================================================================
    // Favourites: whole settings saved under a name, in Music/Tchiskibidi/Favoris (shared by all your projects)
    juce::File favouritesFile() const
    {
        return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Tchiskibidi").getChildFile ("Favoris")
                   .getChildFile (juce::File::createLegalFileName (getName()) + ".xml");
    }
    std::unique_ptr<juce::XmlElement> readFavourites() const
    {
        auto x = juce::XmlDocument::parse (favouritesFile());
        if (x == nullptr || ! x->hasTagName ("FAVORIS")) x = std::make_unique<juce::XmlElement> ("FAVORIS");
        return x;
    }
    juce::StringArray favouriteNames() const
    {
        juce::StringArray n;
        auto x = readFavourites();
        for (auto* e : x->getChildIterator()) n.add (e->getStringAttribute ("name"));
        return n;
    }
    void saveFavourite (const juce::String& name)
    {
        auto x = readFavourites();
        auto* e = x->createNewChildElement ("FAV");
        e->setAttribute ("name", name.isNotEmpty() ? name : u8 ("Favori ") + juce::String (x->getNumChildElements()));
        e->setAttribute ("date", juce::Time::getCurrentTime().formatted ("%d/%m %H:%M"));
        if (auto st = apvts.copyState().createXml()) e->addChildElement (st.release());
        favouritesFile().getParentDirectory().createDirectory();
        x->writeTo (favouritesFile());
    }
    void loadFavourite (int index)
    {
        auto x = readFavourites();
        auto* e = x->getChildElement (index);
        if (e == nullptr) return;
        auto* st = e->getChildByName (apvts.state.getType());
        if (st == nullptr) return;
        const auto saved = juce::ValueTree::fromXml (*st);
        for (auto* prm : getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            {
                if (rp->getParameterID() == "play") continue;
                for (int c = 0; c < saved.getNumChildren(); ++c)
                {
                    const auto ch = saved.getChild (c);
                    if (ch.getProperty ("id").toString() == rp->getParameterID())
                    {
                        rp->beginChangeGesture();
                        rp->setValueNotifyingHost (rp->convertTo0to1 ((float) (double) ch.getProperty ("value")));
                        rp->endChangeGesture();
                    }
                }
            }
        applyAndRemember (seedsNow());
    }
    void deleteFavourite (int index)
    {
        auto x = readFavourites();
        if (auto* e = x->getChildElement (index)) { x->removeChildElement (e, true); x->writeTo (favouritesFile()); }
    }

private:
    std::vector<Seeds> history; int histPos = 0;
    int midiPerf = 0;
    juce::Random seedRng { juce::Time::currentTimeMillis() };
    int randomSeed() { return 1 + seedRng.nextInt (9998); }

    void applySeeds (const Seeds& a, bool includeLocked)
    {
        for (int i = 0; i < kLayers; ++i)
        {
            if (! includeLocked && isLocked (i)) continue;
            for (int k = 0; k < 2; ++k)
                if (auto* prm = apvts.getParameter (pid (k == 0 ? "seed" : "snd", i)))
                {
                    const float v = (float) a[(size_t) (k * kLayers + i)];
                    if (std::abs (prm->convertFrom0to1 (prm->getValue()) - v) < 0.5f) continue;
                    prm->beginChangeGesture();
                    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
                    prm->endChangeGesture();
                }
        }
    }
    void applyAndRemember (const Seeds& a)
    {
        applySeeds (a, true);
        if (histPos + 1 < (int) history.size()) history.erase (history.begin() + histPos + 1, history.end());
        history.push_back (a);
        if (history.size() > 100) history.erase (history.begin());
        histPos = (int) history.size() - 1;
        saveHistory();
    }
    void resetHistory() { history.clear(); history.push_back (seedsNow()); histPos = 0; }
    void saveHistory()
    {
        juce::StringArray rows;
        for (auto& a : history) { juce::StringArray r; for (int v : a) r.add (juce::String (v)); rows.add (r.joinIntoString (",")); }
        apvts.state.setProperty ("history", rows.joinIntoString (";"), nullptr);
        apvts.state.setProperty ("historyPos", histPos, nullptr);
    }
    void loadHistory()
    {
        history.clear();
        for (auto& row : juce::StringArray::fromTokens (apvts.state.getProperty ("history").toString(), ";", ""))
        {
            auto f = juce::StringArray::fromTokens (row, ",", "");
            if (f.size() != kLayers && f.size() != 2 * kLayers) continue;
            Seeds a = seedsNow();
            for (int i = 0; i < f.size(); ++i) a[(size_t) i] = juce::jlimit (0, i < kLayers ? 9999 : kSounds - 1, f[i].getIntValue());
            history.push_back (a);
        }
        if (history.empty()) { resetHistory(); return; }
        histPos = juce::jlimit (0, (int) history.size() - 1, (int) apvts.state.getProperty ("historyPos", (int) history.size() - 1));
    }

    double sr = 44100.0;
    int maxBlock = 512;
    std::array<float, 64> scratch {};
    bool held[128] {};
    int liveMask = 0, liveRoot = 0;
    juce::int64 midiHoldSamples = 0;
    double previewPpq = 0.0;
    bool previewWasOn = false;
    juce::File currentStemFolder; juce::int64 stemFolderTime = 0;

    std::array<std::atomic<int>, 256> linkMask {}, linkRoot {};
    std::atomic<int> linkSteps { 0 };
    juce::int64 lastLinkHash = 0;

    // Tchiskibidi Supernova writes its progression here (see TchiskibidiLink.h)
    void timerCallback() override
    {
        const auto f = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Tchiskibidi").getChildFile ("Lien-accords.txt");
        if (! f.existsAsFile()) { linkSteps = 0; lastLinkHash = 0; return; }
        const auto text = f.loadFileAsString();
        const auto h = text.hashCode64();
        if (h == lastLinkHash) return;
        lastLinkHash = h;
        const auto parts = juce::StringArray::fromTokens (text, "|", "");
        if (parts.size() < 4) { linkSteps = 0; return; }
        const int steps = juce::jlimit (16, 256, parts[0].getIntValue());
        std::array<int, 256> m {}, lo {};
        lo.fill (200);
        for (auto& tok : juce::StringArray::fromTokens (parts[3], ";", ""))
        {
            auto fl = juce::StringArray::fromTokens (tok, ":", "");
            if (fl.size() < 3) continue;
            const int pitch = juce::jlimit (0, 127, fl[0].getIntValue());
            const int start = fl[1].getIntValue(), len = juce::jmax (1, fl[2].getIntValue());
            for (int t = juce::jmax (0, start); t < juce::jmin (steps, start + len); ++t)
            {
                m[(size_t) t] |= 1 << (pitch % 12);
                lo[(size_t) t] = juce::jmin (lo[(size_t) t], pitch);
            }
        }
        int lastM = 0, lastLo = 0;
        for (int t = 0; t < steps; ++t) if (m[(size_t) t] != 0) { lastM = m[(size_t) t]; lastLo = lo[(size_t) t]; }
        if (lastM == 0) { linkSteps = 0; return; }
        linkSteps = 0;
        for (int t = 0; t < steps; ++t)
        {
            if (m[(size_t) t] == 0) { m[(size_t) t] = lastM; lo[(size_t) t] = lastLo; }
            lastM = m[(size_t) t]; lastLo = lo[(size_t) t];
            linkMask[(size_t) t] = m[(size_t) t];
            linkRoot[(size_t) t] = lo[(size_t) t] % 12;
        }
        linkSteps = steps;
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StyleProcessor)
};
} // namespace tstyle
