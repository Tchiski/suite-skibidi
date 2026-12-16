#pragma once

// TCHISKI BRRR: every creative sound of the suite in one plugin, Incredibox style.
// 12 cassettes; drop a sound (a style's instrument) on a cassette and it plays in time and in tune
// with the session (tempo from the host, chords from the MIDI track or from Supernova).
// Each cassette runs a light copy of the style engine with only its instrument switched on;
// one shared reverb, one DJ filter and one volume for the whole box.

#include <juce_audio_processors/juce_audio_processors.h>
#include "TchiskibidiReverb.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include "TchiskibidiStyleProcessor.h"

namespace brrr
{
using namespace tstyle;

constexpr int kSlots = 12;
constexpr int kElems = kStyles * kLayers;   // one sticker = one instrument of one style
constexpr int kCats = 7;

// categories of the sound bin
inline int categoryOf (int elem)
{
    const auto st = (StyleId) (elem / kLayers);
    const int layer = elem % kLayers;
    if (layer < 5) return layer;   // 0 drums, 1 bass, 2 keys, 3 pads, 4 percussion
    return (st == StyleId::Botanica || st == StyleId::Trap || st == StyleId::Experimental || st == StyleId::Grains) ? 6 : 5;
}
inline const char* categoryName (int c)
{
    static const char* n[] = { "BATTERIE", "BASSES & SUBS", "CLAVIERS", "NAPPES", "PERCUS", "MÉLODIES & VOIX", "AMBIANCES & GLITCH" };
    return n[juce::jlimit (0, kCats - 1, c)];
}
inline juce::String styleName (int s)
{
    static const char* n[] = { "Botanica", "West Coast", "R&B", "Neo Soul", "Trap", "Funk", "Soul", "Expérimental", "Grains" };
    return u8 (n[juce::jlimit (0, kStyles - 1, s)]);
}
inline juce::Colour styleColour (int s)
{
    static const juce::uint32 c[] = { 0xffb6ff4a, 0xffffb35c, 0xffff9fd2, 0xffe3a23b, 0xff9ff3ff, 0xffff8c1a, 0xfff2c14e, 0xffff5f4d, 0xffa98bff };
    return juce::Colour (c[juce::jlimit (0, kStyles - 1, s)]);
}
inline juce::String elemName (int elem)   { return u8 (styleDef ((StyleId) (elem / kLayers)).layerNames[elem % kLayers]); }
inline juce::String soundOf (int elem, int k) { return u8 (StyleProcessor::soundName (styleDef ((StyleId) (elem / kLayers)), elem % kLayers, k)); }
inline juce::String soundDescOf (int elem, int k) { return u8 (StyleProcessor::soundDesc (styleDef ((StyleId) (elem / kLayers)), elem % kLayers, k)); }

inline juce::String sid (const char* base, int i) { return juce::String (base) + juce::String (i); }

// the chords every cassette follows (a copy is used for the stems)
struct SharedChords : public ChordSource
{
    std::atomic<int> mask { 0 }, root { 9 };
    void chordAt (long, int& m, int& r) override { m = mask.load(); r = root.load(); }
};

class BrrrProcessor : public juce::AudioProcessor, public ChordSource, private juce::Timer
{
public:
    BrrrProcessor()
        : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "BrrrState", createLayout())
    {
        resetHistory();
        timerCallback();
        startTimerHz (15);
    }
    ~BrrrProcessor() override { stopTimer(); }

    juce::AudioProcessorValueTreeState apvts;

    // window <-> sound
    std::atomic<int> uiMask { 0 }, uiRoot { 9 }, uiSource { 0 };   // 0 none (La m7 by default), 1 MIDI, 2 Supernova
    std::atomic<bool> uiPlaying { false }, uiHostPlaying { false };
    std::atomic<double> lastBpm { 0.0 };
    std::atomic<int> uiPerf { 0 }, uiPerfNow { 0 }, uiStep { -1 };
    std::array<std::atomic<float>, kSlots> slotLevel {};
    std::array<std::atomic<uint32_t>, kSlots> slotBar {};
    std::atomic<float> outLevel { 0.0f };

    //==============================================================================
    const juce::String getName() const override { return "Tchiski BRRR"; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "TCHISKI BRRR"; }
    void changeProgramName (int, const juce::String&) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        auto pct = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; });
        auto tone = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return std::abs (v - 0.5f) < 0.02f ? juce::String ("neutre") : (v < 0.5f ? u8 ("sombre ") : u8 ("clair ")) + juce::String (juce::roundToInt (std::abs (v - 0.5f) * 200.0f)) + " %"; });
        juce::StringArray elems { "(vide)" };
        for (int e = 0; e < kElems; ++e) elems.add (elemName (e) + " - " + styleName (e / kLayers));
        // the default box: a trap beat, an 808, a Botanica kalimba and its rain
        const int defElem[kSlots] = { 4 * kLayers + 0, 4 * kLayers + 1, 0 * kLayers + 2, 0 * kLayers + 5, -1, -1, -1, -1, -1, -1, -1, -1 };
        for (int i = 0; i < kSlots; ++i)
        {
            const auto n = "Cassette " + juce::String (i + 1);
            l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { sid ("elem", i), 1 }, n + " - son", elems, defElem[i] + 1));
            l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { sid ("snd", i), 1 }, n + " - variante", 0, kSounds - 1, 0));
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { sid ("vol", i), 1 }, n + " - volume", juce::NormalisableRange<float> (0.0f, 1.0f), 0.7f, pct));
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { sid ("den", i), 1 }, n + u8 (" - densité"), juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { sid ("ton", i), 1 }, n + " - couleur", juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f, tone));
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { sid ("esp", i), 1 }, n + " - espace", juce::NormalisableRange<float> (0.0f, 1.0f), 0.3f, pct));
            l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { sid ("mute", i), 1 }, n + " - muet", false));
            l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { sid ("solo", i), 1 }, n + " - solo", false));
            l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { sid ("lock", i), 1 }, n + " - cadenas", false));
            l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { sid ("seed", i), 1 }, n + " - rythme", 0, 9999, 7 * i + 1));
        }
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "groove", 1 }, "Groove (swing)", juce::NormalisableRange<float> (0.0f, 1.0f), 0.3f, pct));
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volume", juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f, pct));
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "djf", 1 }, "Filtre DJ", juce::NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return std::abs (v) < 0.02f ? juce::String ("neutre") : (v < 0 ? u8 ("sourd ") : u8 ("aigu ")) + juce::String (juce::roundToInt (std::abs (v) * 100.0f)) + " %"; })));
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "play", 1 }, u8 ("Jouer (sans Ableton)"), false));
        return l;
    }

    float param (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    int elemAt (int slot) const { return (int) param (sid ("elem", slot)) - 1; }   // -1 = empty
    int soundAt (int slot) const { return juce::jlimit (0, kSounds - 1, (int) param (sid ("snd", slot))); }
    bool isLocked (int slot) const { return param (sid ("lock", slot)) > 0.5f; }

    void setParam (const juce::String& id, float value)
    {
        if (auto* prm = apvts.getParameter (id))
        {
            if (std::abs (prm->convertFrom0to1 (prm->getValue()) - value) < 1.0e-4f) return;
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (value));
            prm->endChangeGesture();
        }
    }

    //==============================================================================
    // the window asks for these
    void dropOn (int slot, int elem)
    {
        auto a = configNow();
        const bool same = a[(size_t) slot * 3] == elem + 1;
        a[(size_t) slot * 3] = elem + 1;
        if (! same) { a[(size_t) slot * 3 + 1] = 0; a[(size_t) slot * 3 + 2] = randomSeed(); }
        setParam (sid ("mute", slot), 0.0f);
        applyAndRemember (a);
    }
    void clearSlot (int slot)
    {
        auto a = configNow(); a[(size_t) slot * 3] = 0;
        setParam (sid ("lock", slot), 0.0f); setParam (sid ("solo", slot), 0.0f); setParam (sid ("mute", slot), 0.0f);
        applyAndRemember (a);
    }
    void moveSlot (int from, int to)   // drag a cassette onto another one: they swap
    {
        if (from == to) return;
        auto a = configNow();
        for (int k = 0; k < 3; ++k) std::swap (a[(size_t) from * 3 + (size_t) k], a[(size_t) to * 3 + (size_t) k]);
        for (auto* base : { "vol", "den", "ton", "esp", "mute", "solo", "lock" })
        {
            const float x = param (sid (base, from)), y = param (sid (base, to));
            setParam (sid (base, from), y); setParam (sid (base, to), x);
        }
        applyAndRemember (a);
    }
    void setSound (int slot, int k) { auto a = configNow(); a[(size_t) slot * 3 + 1] = juce::jlimit (0, kSounds - 1, k); applyAndRemember (a); }
    void rerollSlot (int slot) { auto a = configNow(); a[(size_t) slot * 3 + 2] = randomSeed(); applyAndRemember (a); }

    // SURPRENDS-MOI: a new box (sounds, variants and rhythms), the cassettes under padlock stay
    void surprise()
    {
        auto a = configNow();
        int count[kCats] {}, filled = 0;
        for (int i = 0; i < kSlots; ++i) if (isLocked (i) && a[(size_t) i * 3] > 0) { ++count[categoryOf (a[(size_t) i * 3] - 1)]; ++filled; }
        const int target = 5 + rng.nextInt (4);
        const int maxPerCat[kCats] = { 2, 1, 2, 2, 2, 2, 2 };
        auto pickCat = [&]
        {
            for (int c : { 0, 1, 2 }) if (count[c] == 0) return c;   // a beat, a bass and some chords first
            for (int tries = 0; tries < 30; ++tries) { const int c = rng.nextInt (kCats); if (count[c] < maxPerCat[c]) return c; }
            return 3 + rng.nextInt (4);
        };
        for (int i = 0; i < kSlots; ++i)
        {
            if (isLocked (i) && a[(size_t) i * 3] > 0) continue;
            if (filled >= target) { a[(size_t) i * 3] = 0; continue; }
            const int c = pickCat();
            juce::Array<int> choices;
            for (int e = 0; e < kElems; ++e) if (categoryOf (e) == c) choices.add (e);
            const int e = choices[rng.nextInt (choices.size())];
            a[(size_t) i * 3] = e + 1; a[(size_t) i * 3 + 1] = rng.nextInt (kSounds); a[(size_t) i * 3 + 2] = randomSeed();
            ++count[c]; ++filled;
        }
        for (int i = 0; i < kSlots; ++i) if (! isLocked (i)) { setParam (sid ("mute", i), 0.0f); setParam (sid ("solo", i), 0.0f); }
        applyAndRemember (a);
    }

    int historyPos() const { return histPos; }
    int historySize() const { return (int) history.size(); }
    void previousVariation() { if (histPos > 0) { --histPos; applyConfig (history[(size_t) histPos]); saveHistory(); } }
    void nextVariation()     { if (histPos + 1 < (int) history.size()) { ++histPos; applyConfig (history[(size_t) histPos]); saveHistory(); } }

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override
    {
        const juce::SpinLock::ScopedLockType sl (prepLock);
        sr = sampleRate;
        maxBlock = juce::jmax (64, juce::jmin (samplesPerBlock, 1024));
        for (auto* b : { &mixL, &mixR, &spL, &spR, &tmpL, &tmpR }) b->assign ((size_t) maxBlock, 0.0f);
        for (int i = 0; i < kSlots; ++i)
        {
            const juce::SpinLock::ScopedLockType l (slotLock[(size_t) i]);
            if (auto& e = slots[(size_t) i].eng) e->prepare (sr, maxBlock);
            slots[(size_t) i].toneL.reset(); slots[(size_t) i].toneR.reset(); slots[(size_t) i].quiet = 0;
        }
        space.setSampleRate (sr); space.setPreDelay (20.0f); space.setLowCut (220.0f); space.reset();
        juce::Reverb::Parameters p; p.roomSize = 0.7f; p.damping = 0.55f; p.wetLevel = 1.0f; p.dryLevel = 0.0f; p.width = 1.0f;
        space.setParameters (p);
        djL.reset(); djR.reset();
        prepared = true;
    }

    // ChordSource (audio thread): MIDI notes held on the track, else Supernova's progression, else La m7
    void chordAt (long step, int& mask, int& root) override
    {
        if (midiHoldSamples > 0 && liveMask != 0) { mask = liveMask; root = liveRoot; uiSource = 1; }
        else if (const int n = linkSteps.load(); n > 0)
        {
            const int i = (int) (((step % n) + n) % n);
            mask = linkMask[(size_t) i].load(); root = linkRoot[(size_t) i].load(); uiSource = 2;
        }
        else if (liveMask != 0) { mask = liveMask; root = liveRoot; uiSource = 1; }
        else { mask = maskOf ({ 9, 0, 4, 7 }); root = 9; uiSource = 0; }
        uiMask = mask; uiRoot = root;
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals;
        const int n = buffer.getNumSamples();
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
        const juce::SpinLock::ScopedTryLockType pl (prepLock);
        if (! pl.isLocked() || ! prepared) { midi.clear(); return; }

        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            const int nn = m.getNoteNumber();
            if ((m.isNoteOn() || m.isNoteOff()) && nn >= 24 && nn <= 28)   // Do0..Mi0: the live pads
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
        if (mask != 0) { liveMask = mask; liveRoot = lowest % 12; midiHoldSamples = (juce::int64) (sr * 60.0 / juce::jmax (40.0, bpm) * 8.0); }
        else midiHoldSamples = juce::jmax ((juce::int64) 0, midiHoldSamples - n);

        const bool preview = param ("play") > 0.5f;
        if (preview && ! previewWasOn) previewPpq = 0.0;
        previewWasOn = preview;
        const bool playing = hostPlaying || preview;
        if (! hostPlaying) ppq = previewPpq;
        uiPlaying = playing; uiHostPlaying = hostPlaying;
        const int perf = (uiPerf.load() | midiPerf) & 31;
        uiPerfNow = perf;

        bool anySolo = false;
        for (int i = 0; i < kSlots; ++i) if (elemAt (i) >= 0 && param (sid ("solo", i)) > 0.5f) anySolo = true;
        const float groove = param ("groove");
        const double ppqPerSample = bpm / 60.0 / sr;
        float* outL = buffer.getWritePointer (0);
        float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        float peakAll = 0.0f;
        // nothing plays and the reverb has died out: the whole box sleeps
        if (! playing && outQuiet > sr * 3.0 && perf == 0)
        {
            bool allAsleep = true;
            for (int i = 0; i < kSlots; ++i) if (elemAt (i) >= 0 && slots[(size_t) i].quiet <= (int) (sr * 2.0)) allAsleep = false;
            if (allAsleep) { outLevel = 0.0f; for (auto& v : slotLevel) v = 0.0f; return; }
        }

        for (int off = 0; off < n; off += maxBlock)
        {
            const int len = juce::jmin (maxBlock, n - off);
            std::fill (mixL.begin(), mixL.begin() + len, 0.0f); std::fill (mixR.begin(), mixR.begin() + len, 0.0f);
            std::fill (spL.begin(), spL.begin() + len, 0.0f);   std::fill (spR.begin(), spR.begin() + len, 0.0f);
            const double blockPpq = ppq + off * ppqPerSample;
            for (int i = 0; i < kSlots; ++i)
            {
                auto& sl = slots[(size_t) i];
                const juce::SpinLock::ScopedTryLockType lk (slotLock[(size_t) i]);
                const int elem = elemAt (i);
                if (! lk.isLocked() || sl.eng == nullptr || elem < 0 || sl.elem != elem) { slotLevel[(size_t) i] = 0.0f; continue; }
                const int layer = elem % kLayers;
                const bool heard = param (sid ("mute", i)) < 0.5f && (! anySolo || param (sid ("solo", i)) > 0.5f);
                // stopped and silent for a while: the cassette sleeps (no CPU)
                if (! playing && sl.quiet > (int) (sr * 2.0)) { slotLevel[(size_t) i] = 0.0f; continue; }
                auto& s = sl.eng->settings;
                const auto& d = styleDef ((StyleId) (elem / kLayers));
                s.on.fill (false); s.audible.fill (true);
                s.on[(size_t) layer] = heard;
                feedGrains (s, elem, heard);
                s.sound[(size_t) layer] = soundAt (i);
                s.vol[(size_t) layer] = param (sid ("vol", i));
                s.dens[(size_t) layer] = param (sid ("den", i));
                s.seeds[(size_t) layer] = (int) param (sid ("seed", i));
                s.dose = 1;
                for (int m = 0; m < 3; ++m) s.macro[(size_t) m] = d.macroDefaults[m];
                s.volume = 0.8f; s.djf = 0.0f; s.interf = 0.0f; s.perf = perf;
                s.sharedSpace = true; s.swingOverride = groove;
                sl.eng->process (tmpL.data(), tmpR.data(), len, blockPpq, bpm, playing);
                // COULEUR: darker to the left, brighter to the right
                const float ton = param (sid ("ton", i));
                if (std::abs (ton - sl.lastTon) > 0.002f)
                {
                    sl.lastTon = ton;
                    const float lp = ton < 0.5f ? 20000.0f * std::pow (0.04f, (0.5f - ton) * 2.0f) : 20000.0f;
                    const float hp = ton > 0.5f ? 20.0f * std::pow (30.0f, (ton - 0.5f) * 2.0f) : 20.0f;
                    sl.toneL.set (lp, hp, (float) sr); sl.toneR.set (lp, hp, (float) sr);
                }
                const bool toneOn = std::abs (ton - 0.5f) > 0.01f;
                const float esp = param (sid ("esp", i));
                const float espGain = 2.0f * esp * esp + 0.15f;
                float pk = 0.0f;
                for (int k = 0; k < len; ++k)
                {
                    float l = tmpL[(size_t) k], r = tmpR[(size_t) k];
                    if (toneOn) { l = sl.toneL.tick (l); r = sl.toneR.tick (r); }
                    mixL[(size_t) k] += l; mixR[(size_t) k] += r;
                    spL[(size_t) k] += sl.eng->spaceOutL[(size_t) k] * espGain + l * esp * 0.25f;
                    spR[(size_t) k] += sl.eng->spaceOutR[(size_t) k] * espGain + r * esp * 0.25f;
                    pk = juce::jmax (pk, std::abs (l), std::abs (r));
                }
                sl.quiet = pk > 1.0e-4f ? 0 : sl.quiet + len;
                slotLevel[(size_t) i] = juce::jmax (pk, slotLevel[(size_t) i].load() * 0.9f);
                slotBar[(size_t) i] = sl.eng->layerBar[(size_t) layer].load();
                if (sl.eng->uiStep.load() >= 0) uiStep = sl.eng->uiStep.load();
            }
            space.processStereo (spL.data(), spR.data(), len);
            // DJ filter + volume + a gentle safety
            const float djf = param ("djf"), vol = param ("volume");
            for (int k = 0; k < len; ++k)
            {
                djSm += (djf - djSm) * 0.0015f; volSm += (vol - volSm) * 0.002f;
                if (--djCount <= 0)
                {
                    djCount = 16;
                    const float lp = djSm < 0.0f ? 20000.0f * std::pow (0.0075f, -djSm) : 20000.0f;
                    const float hp = djSm > 0.0f ? 20.0f * std::pow (350.0f, djSm) : 20.0f;
                    djL.set (lp, hp, (float) sr); djR.set (lp, hp, (float) sr);
                }
                float l = mixL[(size_t) k] + spL[(size_t) k], r = mixR[(size_t) k] + spR[(size_t) k];
                if (std::abs (djSm) > 0.003f) { l = djL.tick (l); r = djR.tick (r); }
                const float g = volSm * volSm * 1.1f;
                l = std::tanh (l * g); r = std::tanh (r * g);
                if (! std::isfinite (l) || ! std::isfinite (r)) { l = r = 0.0f; }
                peakAll = juce::jmax (peakAll, std::abs (l), std::abs (r));
                if (outR != nullptr) { outL[off + k] = l; outR[off + k] = r; }
                else outL[off + k] = 0.5f * (l + r);
            }
        }
        outLevel = juce::jmax (peakAll, outLevel.load() * 0.9f);
        outQuiet = peakAll > 1.0e-5f ? 0.0 : outQuiet + n;
        if (! hostPlaying && preview) previewPpq += n * ppqPerSample;
    }

    //==============================================================================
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

    //==============================================================================
    // Stems (message thread): a fresh engine renders 8 bars of one cassette
    juce::File stemFolder()
    {
        if (! currentStemFolder.isDirectory() || juce::Time::getCurrentTime().toMilliseconds() - stemFolderTime > 4000)
        {
            const auto stamp = juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S");
            currentStemFolder = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Tchiskibidi").getChildFile ("Stems")
                                    .getChildFile ("Tchiski BRRR " + stamp);
            currentStemFolder.createDirectory();
        }
        stemFolderTime = juce::Time::getCurrentTime().toMilliseconds();
        return currentStemFolder;
    }
    double exportBpm() const { const double b = lastBpm.load(); return b > 20.0 ? b : 110.0; }
    juce::String stemName (int slot) const
    {
        const int e = elemAt (slot);
        return juce::String (slot + 1).paddedLeft ('0', 2) + " " + elemName (e) + " " + styleName (e / kLayers) + " (" + soundOf (e, soundAt (slot)) + ")";
    }
    Settings stemSettings (int slot, int elem) const
    {
        Settings s;
        const int layer = elem % kLayers;
        const auto& d = styleDef ((StyleId) (elem / kLayers));
        s.on.fill (false); s.audible.fill (false);
        s.on[(size_t) layer] = true; s.audible[(size_t) layer] = true;
        feedGrains (s, elem, true);
        s.sound[(size_t) layer] = soundAt (slot);
        s.vol[(size_t) layer] = param (sid ("vol", slot));
        s.dens[(size_t) layer] = param (sid ("den", slot));
        s.seeds[(size_t) layer] = (int) param (sid ("seed", slot));
        s.dose = 1;
        for (int m = 0; m < 3; ++m) s.macro[(size_t) m] = m == 1 ? juce::jlimit (0.0f, 1.0f, param (sid ("esp", slot)) * 1.2f) : d.macroDefaults[m];
        s.volume = 0.8f; s.swingOverride = param ("groove");
        return s;
    }
    void chordCopy (ChordSnapshot& c)
    {
        c.liveMask = liveMask; c.liveRoot = liveRoot; c.useLive = midiHoldSamples > 0;
        if (c.liveMask == 0) { c.liveMask = maskOf ({ 9, 0, 4, 7 }); c.liveRoot = 9; }
        c.steps = linkSteps.load();
        for (int i = 0; i < c.steps; ++i) { c.mask[(size_t) i] = linkMask[(size_t) i].load(); c.root[(size_t) i] = linkRoot[(size_t) i].load(); }
    }
    juce::File renderWav (int slot, int bars = 8)
    {
        const int elem = elemAt (slot);
        if (elem < 0) return {};
        const double rate = sr > 1000.0 ? sr : 44100.0, bpm = exportBpm();
        ChordSnapshot chords; chordCopy (chords);
        Engine eng ((StyleId) (elem / kLayers));
        eng.chords = &chords;
        eng.settings = stemSettings (slot, elem);
        const int bs = 512;
        eng.prepare (rate, bs);
        const double qPerSample = bpm / 60.0 / rate;
        const int total = (int) std::round ((double) bars * 4.0 / qPerSample), pre = (int) std::round (8.0 / qPerSample);
        juce::AudioBuffer<float> out (2, total);
        std::vector<float> l ((size_t) bs), r ((size_t) bs);
        double ppq = -8.0;
        const float ton = param (sid ("ton", slot));
        BiquadTone tl, tr;
        const float lp = ton < 0.5f ? 20000.0f * std::pow (0.04f, (0.5f - ton) * 2.0f) : 20000.0f, hp = ton > 0.5f ? 20.0f * std::pow (30.0f, (ton - 0.5f) * 2.0f) : 20.0f;
        tl.set (lp, hp, (float) rate); tr.set (lp, hp, (float) rate);
        const float g = param ("volume") * param ("volume") * 1.1f;
        for (int pos = -pre; pos < total;)
        {
            const int len = juce::jmin (bs, total - pos);
            eng.process (l.data(), r.data(), len, ppq, bpm, true);
            for (int i = 0; i < len; ++i)
                if (pos + i >= 0) { out.setSample (0, pos + i, std::tanh (tl.tick (l[(size_t) i]) * g)); out.setSample (1, pos + i, std::tanh (tr.tick (r[(size_t) i]) * g)); }
            pos += len; ppq += len * qPerSample;
        }
        auto f = stemFolder().getChildFile (juce::File::createLegalFileName (stemName (slot)) + ".wav");
        f.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> os (new juce::FileOutputStream (f));
        if (auto* fos = dynamic_cast<juce::FileOutputStream*> (os.get()); fos != nullptr && fos->openedOk())
            if (std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), rate, 2, 24, {}, 0)); w != nullptr)
            {
                os.release();
                w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
            }
        return f;
    }
    juce::File renderMidi (int slot, int bars = 8)
    {
        const int elem = elemAt (slot);
        if (elem < 0) return {};
        const int layer = elem % kLayers;
        const double bpm = exportBpm();
        ChordSnapshot chords; chordCopy (chords);
        Engine eng ((StyleId) (elem / kLayers));
        eng.chords = &chords;
        eng.settings = stemSettings (slot, elem);
        eng.settings.notesOnly = true;
        std::vector<NoteRec> notes;
        eng.recorder = &notes;
        const int bs = 512; const double rate = 44100.0;
        eng.prepare (rate, bs);
        std::vector<float> l ((size_t) bs), r ((size_t) bs);
        const double qPerSample = bpm / 60.0 / rate;
        for (double ppq = 0.0; ppq < bars * 4.0; ppq += bs * qPerSample) eng.process (l.data(), r.data(), bs, ppq, bpm, true);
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
        auto f = stemFolder().getChildFile (juce::File::createLegalFileName (stemName (slot)) + ".mid");
        f.deleteFile();
        juce::FileOutputStream os (f);
        if (os.openedOk()) mf.writeTo (os);
        return f;
    }

    //==============================================================================
    // Favourites (Music/Tchiskibidi/Favoris/Tchiski BRRR.xml), shared by all your projects
    juce::File favouritesFile() const
    {
        return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Tchiskibidi").getChildFile ("Favoris").getChildFile ("Tchiski BRRR.xml");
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
                        setParam (rp->getParameterID(), (float) (double) ch.getProperty ("value"));
                }
            }
        applyAndRemember (configNow());
    }
    void deleteFavourite (int index)
    {
        auto x = readFavourites();
        if (auto* e = x->getChildElement (index)) { x->removeChildElement (e, true); x->writeTo (favouritesFile()); }
    }

    // the Grains cloud granulates its own keys and pads (computed, not heard): alone on a cassette it still sings
    static void feedGrains (Settings& s, int elem, bool heard)
    {
        if (elem != (int) StyleId::Grains * kLayers + 5) return;
        s.on[2] = s.on[3] = heard;
        s.audible[2] = s.audible[3] = false;
    }

    // for the tests
    bool slotReady (int i) { const juce::SpinLock::ScopedLockType l (slotLock[(size_t) i]); return elemAt (i) < 0 || (slots[(size_t) i].eng != nullptr && slots[(size_t) i].elem == elemAt (i)); }
    void syncEngines() { timerCallback(); }

private:
    // a gentle tone control (two one-pole filters: low-pass then high-pass)
    struct BiquadTone
    {
        float lpA = 1.0f, hpA = 0.0f, lpZ = 0.0f, hpZ = 0.0f;
        void set (float lp, float hp, float rate)
        {
            lpA = 1.0f - std::exp (-kTwoPi * juce::jmin (lp, rate * 0.45f) / rate);
            hpA = 1.0f - std::exp (-kTwoPi * hp / rate);
        }
        void reset() { lpZ = hpZ = 0.0f; }
        float tick (float x)
        {
            lpZ += (x - lpZ) * lpA;
            hpZ += (lpZ - hpZ) * hpA;
            return lpZ - hpZ;
        }
    };
    struct Slot
    {
        std::unique_ptr<Engine> eng;
        int elem = -1, quiet = 0;
        float lastTon = -1.0f;
        BiquadTone toneL, toneR;
    };
    std::array<Slot, kSlots> slots;
    std::array<juce::SpinLock, kSlots> slotLock;
    juce::SpinLock prepLock;
    bool prepared = false;
    double sr = 44100.0;
    int maxBlock = 512;
    std::vector<float> mixL, mixR, spL, spR, tmpL, tmpR;
    tchk::Reverb space;
    BiquadTone djL, djR; float djSm = 0.0f, volSm = 0.8f; int djCount = 0; double outQuiet = 0.0;

    bool held[128] {};
    int liveMask = 0, liveRoot = 0, midiPerf = 0;
    juce::int64 midiHoldSamples = 0;
    double previewPpq = 0.0;
    bool previewWasOn = false;
    juce::File currentStemFolder; juce::int64 stemFolderTime = 0;
    std::array<std::atomic<int>, 256> linkMask {}, linkRoot {};
    std::atomic<int> linkSteps { 0 };
    juce::int64 lastLinkHash = 0; int linkTick = 0;
    juce::Random rng { juce::Time::currentTimeMillis() };
    int randomSeed() { return 1 + rng.nextInt (9998); }

    // the box = for each cassette: sound (elem + 1, 0 = empty), variant, rhythm
    using Config = std::array<int, kSlots * 3>;
    std::vector<Config> history; int histPos = 0;
    Config configNow() const
    {
        Config a {};
        for (int i = 0; i < kSlots; ++i)
        {
            a[(size_t) i * 3] = elemAt (i) + 1; a[(size_t) i * 3 + 1] = soundAt (i); a[(size_t) i * 3 + 2] = (int) param (sid ("seed", i));
        }
        return a;
    }
    void applyConfig (const Config& a)
    {
        for (int i = 0; i < kSlots; ++i)
        {
            setParam (sid ("elem", i), (float) a[(size_t) i * 3]);
            setParam (sid ("snd", i), (float) a[(size_t) i * 3 + 1]);
            setParam (sid ("seed", i), (float) a[(size_t) i * 3 + 2]);
        }
        timerCallback();   // the new engines are ready right away
    }
    void applyAndRemember (const Config& a)
    {
        applyConfig (a);
        if (histPos + 1 < (int) history.size()) history.erase (history.begin() + histPos + 1, history.end());
        history.push_back (a);
        if (history.size() > 100) history.erase (history.begin());
        histPos = (int) history.size() - 1;
        saveHistory();
    }
    void resetHistory() { history.clear(); history.push_back (configNow()); histPos = 0; }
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
            if (f.size() != kSlots * 3) continue;
            Config a {};
            for (int i = 0; i < f.size(); ++i)
                a[(size_t) i] = juce::jlimit (0, i % 3 == 0 ? kElems : i % 3 == 1 ? kSounds - 1 : 9999, f[i].getIntValue());
            history.push_back (a);
        }
        if (history.empty()) { resetHistory(); return; }
        histPos = juce::jlimit (0, (int) history.size() - 1, (int) apvts.state.getProperty ("historyPos", (int) history.size() - 1));
    }

    // message thread: build the engine of each cassette when its sound changes, read Supernova's link
    void timerCallback() override
    {
        for (int i = 0; i < kSlots; ++i)
        {
            const int want = elemAt (i);
            auto& sl = slots[(size_t) i];
            if (want == sl.elem && (want < 0 || sl.eng != nullptr)) continue;
            std::unique_ptr<Engine> fresh;
            if (want >= 0)
            {
                if (sl.eng != nullptr && sl.elem >= 0 && sl.elem / kLayers == want / kLayers)
                {
                    // same style, other instrument: keep the engine, just switch
                    const juce::SpinLock::ScopedLockType l (slotLock[(size_t) i]);
                    sl.elem = want; sl.quiet = 0;
                    continue;
                }
                fresh = std::make_unique<Engine> ((StyleId) (want / kLayers));
                fresh->chords = this;
                double rate; int bs;
                { const juce::SpinLock::ScopedLockType pl (prepLock); rate = sr; bs = maxBlock; }
                fresh->prepare (rate, bs);   // done outside any lock: the sound never waits
            }
            {
                const juce::SpinLock::ScopedLockType l (slotLock[(size_t) i]);
                std::swap (sl.eng, fresh);
                sl.elem = want; sl.quiet = 0; sl.lastTon = -1.0f;
            }
            // the old engine is freed here, outside the audio thread
        }
        if (++linkTick % 4 == 0) readLink();
    }

    void readLink()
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
            for (int t = juce::jmax (0, start); t < juce::jmin (steps, start + len); ++t) { m[(size_t) t] |= 1 << (pitch % 12); lo[(size_t) t] = juce::jmin (lo[(size_t) t], pitch); }
        }
        int lastM = 0, lastLo = 0;
        for (int t = 0; t < steps; ++t) if (m[(size_t) t] != 0) { lastM = m[(size_t) t]; lastLo = lo[(size_t) t]; }
        if (lastM == 0) { linkSteps = 0; return; }
        linkSteps = 0;
        for (int t = 0; t < steps; ++t)
        {
            if (m[(size_t) t] == 0) { m[(size_t) t] = lastM; lo[(size_t) t] = lastLo; }
            lastM = m[(size_t) t]; lastLo = lo[(size_t) t];
            linkMask[(size_t) t] = m[(size_t) t]; linkRoot[(size_t) t] = lo[(size_t) t] % 12;
        }
        linkSteps = steps;
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrrrProcessor)
};
} // namespace brrr
