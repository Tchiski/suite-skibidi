#pragma once

// TCHISKI SPLIT: drop a loop (or a sample), get each instrument back as its own loop,
// or cut a sample made of several loops into separate loops.
//
// Tempo, the important part:
//  - "the tempo of the sample" is the tempo the sample was played at: read in its file name when the pack wrote it
//    ("..._86BPM_..."), else found by listening; it can be corrected
//  - a pack loop is often N bars + the tail of the last notes (16 bars + 1): the tail is laid back over the start,
//    so each track is a seamless loop of exactly 1, 2, 4, 8 or 16 bars
//  - the tracks come out AT THE TEMPO OF THE PROD (time-stretched, pitch kept), in whole bars:
//    Ableton reads them as loops already at its tempo and puts them right on the grid.
//    (With the odd length of the original, 17 bars, Ableton treats a file as a "long sample" and guesses its tempo by
//    listening: on a voice or a bass alone it guesses wrong, that was the "too fast / too slow" problem.)
// The work runs in a background thread; the plugin passes its input through and can play the result.

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "SplitCore.h"

namespace split
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
// 95 -> "95", 95.5 -> "95.5"
inline juce::String num (double v) { const double r = std::round (v * 10.0) / 10.0; return std::abs (r - std::round (r)) < 0.05 ? juce::String ((int) std::round (r)) : juce::String (r, 1); }
using tsplit::Stereo;
using tsplit::kRate;

struct Lane
{
    juce::String name, sub, fileBase;
    juce::Colour colour;
    int stem = -1;               // which instrument (-1 for a loop cut from a row of loops)
    double bars = 0.0;           // whole bars of the sample (0 = not a whole number)
    Stereo raw, rawClean;        // at the sample's tempo
    Stereo audio;                // what comes out (at the chosen tempo)
    juce::File rawFile, rawCleanFile, file;
    double renderedBpm = 0.0, fromBpm = 0.0;
    int renderedSemis = -99;   // the transposition it came out with (to the key of the prod)   // the tempo it came out at, and the sample's tempo it was made from
    bool cleaned = false;
    std::vector<float> peaks;
};

inline std::vector<float> makePeaks (const Stereo& s, int n = 600)
{
    std::vector<float> p ((size_t) n, 0.0f);
    if (s.size() == 0) return p;
    for (int i = 0; i < s.size(); ++i)
    {
        const int k = (int) ((int64_t) i * n / s.size());
        p[(size_t) k] = std::max ({ p[(size_t) k], std::abs (s.l[(size_t) i]), std::abs (s.r[(size_t) i]) });
    }
    float mx = 1.0e-6f; for (auto v : p) mx = std::max (mx, v);
    for (auto& v : p) v = std::sqrt (v / mx);
    return p;
}

class SplitProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    SplitProcessor()
        : juce::AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "SplitState", createLayout())
    {
        formats.registerBasicFormats();
        startTimerHz (2);
    }
    ~SplitProcessor() override { stopTimer(); cancel = true; worker.stopThread (60000); }

    juce::AudioProcessorValueTreeState apvts;

    enum State { Empty, Reading, Ready, Working, Done, Failed };
    std::atomic<int> state { Empty };
    std::atomic<float> progress { 0.0f };
    std::atomic<double> playPos { 0.0 };   // in 44.1 kHz samples, for the playhead
    std::atomic<int> playLen { 1 };
    std::atomic<int> generation { 0 };     // bumps when the lanes change, the window redraws them
    std::atomic<int> infoGen { 0 };        // bumps when the tempo / key / name change
    std::array<std::atomic<bool>, 16> solo {}, mute {};

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, u8 ("Ce qu'on sépare"), juce::StringArray { u8 ("Les instruments empilés"), u8 ("Les boucles à la suite") }, 0));
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "six", 1 }, "6 instruments", false));
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "bars", 1 }, u8 ("Où couper"), juce::StringArray { "Auto", "1 mesure", "2 mesures", "4 mesures", "8 mesures" }, 0));
        {
            juce::StringArray keys { u8 ("Comme le sample") };
            for (int m = 0; m < 2; ++m) for (int r = 0; r < 12; ++r) keys.add (keyName (r, m == 1));
            l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "prodkey", 1 }, u8 ("Tonalité de la prod"), keys, 0));
        }
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "play", 1 }, u8 ("Écouter"), false));
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, u8 ("Volume de l'écoute"), juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f));
        return l;
    }
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    //==============================================================================
    const juce::String getName() const override { return "Tchiski SPLIT"; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "TCHISKI SPLIT"; }
    void changeProgramName (int, const juce::String&) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && (l.getMainInputChannelSet().isDisabled() || l.getMainInputChannelSet() == juce::AudioChannelSet::stereo());
    }
    void prepareToPlay (double sampleRate, int) override { hostRate = sampleRate; }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals nd;
        midi.clear();
        const int n = buffer.getNumSamples();
        double ppq = 0.0; bool hostPlaying = false;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) hostBpm = *b;
                if (auto p = pos->getPpqPosition()) { ppq = *p; hostPlaying = pos->getIsPlaying(); }
            }
        if (param ("play") < 0.5f) return;   // the input passes through untouched
        const juce::SpinLock::ScopedTryLockType tl (laneLock);
        if (! tl.isLocked()) return;
        if (lanes.empty())
        {
            // before the cut: the chop is heard on repeat, to choose the right piece
            const int len = preview.size();
            if (len < 2) return;
            playLen = len;
            const double step = (double) kRate / juce::jmax (8000.0, hostRate);
            const float vol = param ("volume"), g = vol * vol * 1.4f;
            double pos = playPos.load();
            auto* L = buffer.getWritePointer (0);
            auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
            for (int k = 0; k < n; ++k)
            {
                while (pos >= len) pos -= len;
                const int i0 = (int) pos;
                L[k] += preview.l[(size_t) i0] * g;
                if (R != nullptr) R[k] += preview.r[(size_t) i0] * g; else L[k] += preview.r[(size_t) i0] * g;
                pos += step;
            }
            playPos = pos;
            return;
        }
        const bool loops = lanesAreLoops;
        bool anySolo = false;
        for (size_t i = 0; i < lanes.size() && i < solo.size(); ++i) anySolo |= solo[i].load();
        // loops: the soloed loop (or the first one heard) plays on repeat; instruments: all together
        int only = -1;
        if (loops)
        {
            for (size_t i = 0; i < lanes.size() && i < solo.size(); ++i) if (solo[i].load()) { only = (int) i; break; }
            if (only < 0) for (size_t i = 0; i < lanes.size() && i < mute.size(); ++i) if (! mute[i].load()) { only = (int) i; break; }
            if (only < 0) return;
        }
        int len = 0; double bars = 0.0, rendered = 0.0;
        for (size_t i = 0; i < lanes.size(); ++i)
            if (! loops || (int) i == only) { len = std::max (len, lanes[i].audio.size()); bars = lanes[i].bars; rendered = lanes[i].renderedBpm; }
        if (len < 2) return;
        playLen = len;
        const double step = (double) kRate / juce::jmax (8000.0, hostRate);
        const float vol = param ("volume"), g = vol * vol * 1.4f;
        double pos = playPos.load();
        // when Ableton plays and the result is at its tempo, the listening follows Ableton's bars
        const double hb = hostBpm.load();
        if (hostPlaying && bars > 0.0 && hb > 30.0 && std::abs (rendered - hb) < 0.01)
        {
            const double beats = bars * 4.0;
            pos = std::fmod (std::fmod (ppq, beats) + beats, beats) / beats * len;
        }
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        for (int k = 0; k < n; ++k)
        {
            while (pos >= len) pos -= len;
            const int i0 = (int) pos; const int i1 = (i0 + 1) % len; const float fr = (float) (pos - i0);
            float l = 0.0f, r = 0.0f;
            for (size_t j = 0; j < lanes.size(); ++j)
            {
                if (loops ? (int) j != only : (j < mute.size() && mute[j].load()) || (anySolo && j < solo.size() && ! solo[j].load())) continue;
                const auto& a = lanes[j].audio;
                if (i1 >= a.size() || i0 >= a.size()) continue;
                l += a.l[(size_t) i0] + (a.l[(size_t) i1] - a.l[(size_t) i0]) * fr;
                r += a.r[(size_t) i0] + (a.r[(size_t) i1] - a.r[(size_t) i0]) * fr;
            }
            L[k] += l * g;
            if (R != nullptr) R[k] += r * g; else L[k] += r * g;
            pos += step;
        }
        playPos = pos;
    }

    //==============================================================================
    // the window asks for these (message thread)
    juce::String sourceName() const { const juce::ScopedLock sl (infoLock); return srcName; }
    juce::String sourceInfo() const
    {
        const juce::ScopedLock sl (infoLock);
        if (source.size() == 0) return {};
        const double secs = (double) source.size() / kRate;
        const int m = (int) secs / 60, sec = (int) secs % 60;
        if (hasSelection())
            return juce::String (m) + ":" + juce::String (sec).paddedLeft ('0', 2) + u8 (" · tu gardes ") + num (selectionBars()) + (selectionBars() > 1.0 ? " mesures" : " mesure");
        return juce::String (m) + ":" + juce::String (sec).paddedLeft ('0', 2)
             + (loopBarsNow() > 0.0 ? u8 (" · boucle de ") + num (loopBarsNow()) + " mesures" + (analysis.bars - loopBarsNow() > 0.1 ? u8 (" + la fin qui résonne") : juce::String())
                                     : u8 (" · ") + num (analysis.bars) + " mesures");
    }
    double bpm() const { const juce::ScopedLock sl (infoLock); return analysis.bpm; }
    bool bpmWasTyped() const { return bpmTyped; }
    // where the tempo / key come from: 0 heard, 1 typed, 2 read in the file name
    int tempoFrom() const { return bpmTyped ? 1 : bpmFromName ? 2 : 0; }
    int keyFrom() const { return keyTyped ? 1 : keyFromName ? 2 : 0; }
    //==============================================================================
    // CHOP: keep only a piece of the sample (whole bars, on the beat grid), so a long sample is not separated whole
    bool hasSelection() const { return selB.load() > selA.load(); }
    int selectionStart() const { return selA.load(); }
    int selectionEnd() const { return selB.load(); }
    int sourceLength() const { const juce::ScopedLock sl (infoLock); return source.size(); }
    double barSamples() const { const double b = bpm(); return b > 0.0 ? 240.0 / b * kRate : 0.0; }
    // the nearest bar line (on the grid of the sample's tempo)
    int snapToBar (double pos) const
    {
        const double bar = barSamples();
        if (bar <= 0.0) return (int) pos;
        const double first = (double) gridFirst.load();
        double x = first + std::round ((pos - first) / bar) * bar;
        while (x < -0.5) x += bar;
        return (int) std::round (x);
    }
    void setSelection (int a, int b)
    {
        const int n = sourceLength();
        a = juce::jlimit (0, n, a); b = juce::jlimit (0, n, b);
        if (b - a < (int) (barSamples() * 0.5)) { clearSelection(); return; }
        selA = a; selB = b;
        updatePreview();
        ++infoGen;
    }
    // n bars from where the selection starts (or the first bar)
    void selectBars (int n)
    {
        const int start = hasSelection() ? selA.load() : snapToBar ((double) gridFirst.load());
        int end = (int) std::round (start + n * barSamples());
        const int len = sourceLength();
        if (end > len) { end = len; }
        setSelection (start, end);
    }
    void clearSelection() { selA = 0; selB = 0; updatePreview(); ++infoGen; }
    double selectionBars() const { const double bar = barSamples(); return hasSelection() && bar > 0.0 ? std::max (1.0, std::round ((selB.load() - selA.load()) / bar)) : 0.0; }
    // what is cut into a loop: the chop if there is one, else the loop found in the file
    double currentLoopBars() const { return hasSelection() ? selectionBars() : loopBarsNow(); }

    // bars of music of the loop at the tempo shown (0: not a loop)
    double loopBarsNow() const { const juce::ScopedLock sl (infoLock); return source.size() > 0 && analysis.bpm > 0.0 ? tsplit::loopBars (analysis.bars) : 0.0; }
    double sessionBpm() const { return hostBpm.load(); }
    bool outAtProd() const { return hostBpm.load() > 30.0; }
    double outputBpm() const { return outAtProd() ? hostBpm.load() : bpm(); }
    int keyRoot() const { const juce::ScopedLock sl (infoLock); return analysis.key; }
    bool keyMinor() const { const juce::ScopedLock sl (infoLock); return analysis.minor; }
    // the key of the prod (0 = like the sample): the tracks are transposed to it (a sample pitched by Splice, say)
    int prodKeyIndex() const { return (int) param ("prodkey"); }
    void setProdKey (int index) { if (auto* p = apvts.getParameter ("prodkey")) p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (0, 24, index))); forceRender = true; }
    int outKeyRoot() const { const int k = prodKeyIndex(); return k > 0 ? (k - 1) % 12 : keyRoot(); }
    bool outKeyMinor() const { const int k = prodKeyIndex(); return k > 0 ? k > 12 : keyMinor(); }
    // the shortest way from the key of the sample to the key of the prod (-5..+6 semitones);
    // major / minor are compared through their relative major (Ré mineur -> Fa majeur)
    int transposeSemis() const
    {
        const int k = prodKeyIndex();
        if (k <= 0 || keyRoot() < 0) return 0;
        const int from = (keyRoot() + (keyMinor() ? 3 : 0)) % 12, to = ((k - 1) % 12 + (k > 12 ? 3 : 0)) % 12;
        int t = ((to - from) % 12 + 12) % 12;
        return t > 6 ? t - 12 : t;
    }
    // the key Supernova plays in, if it is used in this project (-1: none)
    static int supernovaKeyIndex()
    {
        const auto f = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Tchiskibidi").getChildFile ("Lien-accords.txt");
        if (! f.existsAsFile()) return -1;
        const auto parts = juce::StringArray::fromTokens (f.loadFileAsString(), "|", "");
        if (parts.size() < 4) return -1;
        const int root = juce::jlimit (0, 11, parts[1].getIntValue()), scale = parts[2].getIntValue();
        const bool minor = scale >= 1 && scale <= 4;   // mineur, dorien, phrygien, mineur harmonique
        return 1 + root + (minor ? 12 : 0);
    }
    static juce::String keyName (int root, bool minor) { return root < 0 ? juce::String ("?") : u8 (tsplit::noteName (root)) + (minor ? " mineur" : " majeur"); }
    juce::String message() const { const juce::ScopedLock sl (infoLock); return msg; }
    std::vector<float> sourcePeaks() const { const juce::ScopedLock sl (infoLock); return srcPeaks; }
    juce::File outputFolder() const { const juce::ScopedLock sl (infoLock); return outFolder; }
    bool resultIsLoops() const { return lanesAreLoops; }

    // corrections by hand
    void setBpm (double v)
    {
        if (busy() || source.size() == 0 || v < 40.0 || v > 250.0) return;
        { const juce::ScopedLock sl (infoLock); tsplit::setTempo (analysis, v, source.size(), true); updateGrid(); }
        bpmTyped = true; savedBpm = v;
        if (hasSelection()) clearSelection();   // the bars moved: choose the piece again
        juce::MessageManager::callAsync ([this, v] { apvts.state.setProperty ("bpm", v, nullptr); });
        ++infoGen;
        if (lanesAreLoops && ! lanes.empty()) cut();   // the loops are cut on the beat grid: cut again with the right tempo
    }
    void setKey (int root, bool minor)
    {
        if (source.size() == 0) return;
        { const juce::ScopedLock sl (infoLock); analysis.key = root; analysis.minor = minor; }
        savedKey = root + (minor ? 12 : 0); keyTyped = true;
        juce::MessageManager::callAsync ([this, k = savedKey] { apvts.state.setProperty ("key", k, nullptr); });
        ++infoGen;
        forceRender = true;   // the key is in the file names
    }

    struct LaneView { juce::String name, sub; juce::Colour colour; juce::File file; bool cleaned; std::vector<float> peaks; };
    std::vector<LaneView> laneViews() const
    {
        const juce::ScopedLock sl (laneMsgLock);
        std::vector<LaneView> v;
        for (auto& l : lanes)
            v.push_back ({ l.name, l.sub + (l.renderedBpm > 0.0 ? u8 (" · ") + num (l.renderedBpm) + " BPM" : juce::String()), l.colour, l.file, l.cleaned, l.peaks });
        return v;
    }

    static bool isAudioFile (const juce::String& path) { return juce::File (path).hasFileExtension ("wav;aif;aiff;mp3;flac;ogg;m4a"); }

    void load (const juce::File& f)
    {
        if (busy()) return;
        start ([this, f] { readSource (f); });
    }
    void unload()
    {
        if (busy()) return;
        setLanes ({}, false);
        { const juce::ScopedLock sl (infoLock); srcName = {}; srcPeaks.clear(); msg = {}; sourceFile = juce::File(); source = Stereo(); }
        savedBpm = 0.0; savedKey = -1; lastSourcePath = {}; bpmTyped = false; keyTyped = false; bpmFromName = keyFromName = false;
        apvts.state.setProperty ("bpm", 0.0, nullptr); apvts.state.setProperty ("key", -1, nullptr);
        apvts.state.setProperty ("source", "", nullptr); apvts.state.setProperty ("lanes", "", nullptr);
        ++infoGen;
        state = Empty;
    }
    void cut()
    {
        if (busy() || state.load() == Empty || source.size() == 0) return;
        const bool loops = param ("mode") > 0.5f, six = param ("six") > 0.5f;
        const int barsChoice = (int) param ("bars");
        start ([this, loops, six, barsChoice] { if (loops) cutLoops (barsChoice); else splitInstruments (six); });
    }
    void stop() { cancel = true; }
    bool busy() const { return worker.isThreadRunning(); }

    // ✨: removes from this stem what belongs to the others
    void toggleClean (int i)
    {
        if (busy() || lanesAreLoops) return;
        start ([this, i]
        {
            std::vector<Stereo> raws;
            bool wasClean = false, have = false;
            {
                const juce::ScopedLock sl (laneMsgLock);
                if (i < 0 || i >= (int) lanes.size()) return;
                for (auto& l : lanes) raws.push_back (l.raw);
                wasClean = lanes[(size_t) i].cleaned;
                have = lanes[(size_t) i].rawClean.size() > 0;
            }
            if (! wasClean && ! have)
            {
                state = Working; setMessage (u8 ("nettoyage…"));
                Stereo m; m.resize (raws[0].size());
                for (auto& o : raws) for (int k = 0; k < m.size(); ++k) { m.l[(size_t) k] += o.l[(size_t) k]; m.r[(size_t) k] += o.r[(size_t) k]; }
                auto result = tsplit::clean (m, raws, i);
                const juce::ScopedLock sl (laneMsgLock);
                lanes[(size_t) i].rawClean = std::move (result);
            }
            { const juce::ScopedLock sl (laneMsgLock); lanes[(size_t) i].cleaned = ! wasClean; }
            renderLanes (true, i);
            state = Done; setMessage ({});
        });
    }

    juce::File modelFile (bool six) const
    {
        const auto name = six ? "demucs-6.bin" : "demucs-4.bin";
       #if JUCE_MAC
        const auto shared = juce::File ("/Library/Application Support/Tchiskibidi/Split");
       #else
        const auto shared = juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory).getChildFile ("Tchiskibidi").getChildFile ("Split");
       #endif
        for (auto dir : { shared,
                          juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Tchiskibidi").getChildFile ("Split"),
                          juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Tchiskibidi").getChildFile ("Split") })
            if (dir.getChildFile (name).existsAsFile()) return dir.getChildFile (name);
        return {};
    }

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override
    {
        if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, destData);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (apvts.state.getType()))
            {
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
                const juce::File src (apvts.state.getProperty ("source").toString());
                lastSourcePath = src.getFullPathName();
                savedBpm = (double) apvts.state.getProperty ("bpm", 0.0);
                savedKey = (int) apvts.state.getProperty ("key", -1);
                const auto saved = apvts.state.getProperty ("lanes").toString();
                if (src.existsAsFile() && ! busy())
                    start ([this, src, saved] { readSource (src); restoreLanes (saved); });
            }
    }

private:
    struct Worker : public juce::Thread
    {
        Worker() : juce::Thread ("Tchiski Split") {}
        std::function<void()> job;
        void run() override { if (job) job(); }
    } worker;

    juce::AudioFormatManager formats;
    double hostRate = 44100.0;
    std::atomic<bool> cancel { false }, forceRender { false };
    double lastWant = 0.0; int stableTicks = 0;
    std::atomic<int> selA { 0 }, selB { 0 }, gridFirst { 0 };
    Stereo preview;   // what ÉCOUTER plays before the cut: the chop (or the whole sample)
    void updateGrid()   // where the bars start in the sample (call with infoLock held)
    {
        gridFirst = 0;
        if (source.size() == 0 || analysis.bpm <= 0.0 || analysis.onset.empty()) return;
        // the bar line: the offset (within one bar) where the hits land, the first beat of each bar counting more
        const auto& on = analysis.onset;              // 100 frames per second
        const int nf = (int) on.size();
        const double beatF = 6000.0 / analysis.bpm, barF = 4.0 * beatF;
        double best = -1.0; int bestPh = 0;
        for (int ph = 0; ph < (int) barF; ++ph)
        {
            double sc = 0.0; int j = 0;
            for (double t = ph; t < nf; t += beatF, ++j)
            {
                const int i = (int) std::round (t);
                float v = 0.0f; for (int d = -1; d <= 1; ++d) v = std::max (v, on[(size_t) juce::jlimit (0, nf - 1, i + d)]);
                sc += v * (j % 4 == 0 ? 1.6 : 1.0);
            }
            if (sc > best + 1.0e-9) { best = sc; bestPh = ph; }
        }
        // a frame is a 2048-sample window starting at frame * 441: the hit sits near its middle
        double first = bestPh * (double) kRate / 100.0 + 1024.0;
        const double bar = 240.0 / analysis.bpm * kRate;
        while (first >= bar) first -= bar;
        gridFirst = (int) std::round (first);
    }
    void updatePreview()
    {
        Stereo p;
        {
            const juce::ScopedLock sl (infoLock);
            if (source.size() > 0) p = hasSelection() ? source.slice (selA.load(), selB.load()) : Stereo();
        }
        const juce::SpinLock::ScopedLockType lk (laneLock);
        std::swap (preview, p);
        playPos = 0.0;
    }
    juce::CriticalSection infoLock, laneMsgLock;
    juce::SpinLock laneLock;
    juce::String srcName, msg;
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<bool> bpmTyped { false }, keyTyped { false }, bpmFromName { false }, keyFromName { false };
    double savedBpm = 0.0; int savedKey = -1; juce::String lastSourcePath;
    std::vector<float> srcPeaks;
    juce::File sourceFile, outFolder;
    Stereo source;
    tsplit::Analysis analysis;
    std::vector<Lane> lanes;
    std::atomic<bool> lanesAreLoops { false };
    std::unique_ptr<demucscpp::demucs_model> model4, model6;

    void start (std::function<void()> job)
    {
        if (worker.isThreadRunning()) return;
        worker.waitForThreadToExit (1000);
        cancel = false;
        worker.job = std::move (job);
        worker.startThread (juce::Thread::Priority::low);
    }
    void setMessage (const juce::String& m) { const juce::ScopedLock sl (infoLock); msg = m; }
    void fail (const juce::String& m) { setMessage (m); state = source.size() > 0 ? (lanes.empty() ? Ready : Done) : Empty; }

    void setLanes (std::vector<Lane>&& v, bool loops)
    {
        const juce::SpinLock::ScopedLockType a (laneLock);
        const juce::ScopedLock sl (laneMsgLock);
        lanes = std::move (v);
        lanesAreLoops = loops;
        for (auto& s : solo) s = false;
        for (auto& m : mute) m = false;
        playPos = 0.0;
        ++generation;
    }

    // message thread: when the tempo of the prod, the choice of tempo or the sample's tempo changes, the results follow
    void timerCallback() override
    {
        if (busy()) return;
        const bool forced = forceRender.exchange (false);
        bool need = forced;
        {
            const juce::ScopedLock sl (laneMsgLock);
            if (lanes.empty()) return;
            const double want = outputBpm();
            const double from = bpm();
            const int semis = transposeSemis();
            for (auto& l : lanes) if (! l.file.existsAsFile()) need = true;
            for (auto& l : lanes) if (l.renderedSemis != semis || std::abs (l.renderedBpm - want) > 0.005 || (l.stem >= 0 && std::abs (l.fromBpm - from) > 0.005)) need = true;
        }
        // wait until the tempo stops moving (tempo automation, typing a new tempo in Ableton)
        const double want = outputBpm();
        if (std::abs (want - lastWant) > 0.005) { lastWant = want; stableTicks = 0; if (forced) forceRender = true; return; }
        if (++stableTicks < 4 && ! forced) return;   // 2 s without moving
        if (need) start ([this] { state = Working; setMessage (u8 ("mise au tempo…")); renderLanes (false, -1); state = Done; setMessage ({}); });
    }

    void readSource (const juce::File& f)
    {
        state = Reading; progress = 0.0f; setMessage (u8 ("lecture du fichier…"));
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
        if (r == nullptr) { fail (u8 ("Je n'arrive pas à lire ce fichier (essaie un WAV ou un AIFF).")); return; }
        if (r->lengthInSamples > (juce::int64) r->sampleRate * 600) { fail (u8 ("Ce fichier est trop long (10 minutes au maximum).")); return; }
        const int n = (int) r->lengthInSamples;
        juce::AudioBuffer<float> buf (2, n);
        r->read (&buf, 0, n, 0, true, true);
        if (r->numChannels == 1) buf.copyFrom (1, 0, buf, 0, 0, n);
        // to 44.1 kHz, the rate of the model
        Stereo s;
        const double ratio = r->sampleRate / kRate;
        const int outN = (int) std::floor (n / ratio);
        s.resize (outN);
        for (int ch = 0; ch < 2; ++ch)
        {
            juce::WindowedSincInterpolator interp;
            auto& dst = ch == 0 ? s.l : s.r;
            if (std::abs (ratio - 1.0) < 1.0e-9) std::copy (buf.getReadPointer (ch), buf.getReadPointer (ch) + outN, dst.begin());
            else interp.process (ratio, buf.getReadPointer (ch), dst.data(), outN, n, 0);
        }
        // between two tempos an octave apart (86 / 172), the one nearer the prod's tempo wins
        auto an = tsplit::analyze (s, true, hostBpm.load());
        bpmTyped = false; keyTyped = false; bpmFromName = false; keyFromName = false;
        // what the pack wrote in the file name ("..._86BPM_D-MINOR"): trusted when the sound agrees
        const auto tags = tsplit::readName (f.getFileNameWithoutExtension().toStdString());
        if (tags.bpm > 0.0)
        {
            const double secs = (double) outN / kRate, barsAtName = secs * tags.bpm / 240.0;
            bool agrees = false;
            for (double m : { 1.0, 0.5, 2.0 }) agrees |= std::abs (an.bpm / (tags.bpm * m) - 1.0) < 0.04;
            agrees |= tsplit::loopBars (barsAtName) > 0.0 && std::abs (barsAtName - std::round (barsAtName)) < 0.03;
            if (agrees) { tsplit::setTempo (an, tags.bpm, outN, true); bpmFromName = true; }
        }
        if (tags.key >= 0)
        {
            double best = -1.0; for (double v : an.keyFit) best = std::max (best, v);
            if (an.keyFit[(tags.minor ? 12 : 0) + tags.key] > best - 0.15) { an.key = tags.key; an.minor = tags.minor; keyFromName = true; }
        }
        if (f.getFullPathName() == lastSourcePath)
        {
            if (savedBpm > 0.0) { tsplit::setTempo (an, savedBpm, outN, true); bpmTyped = true; }
            if (savedKey >= 0) { an.key = savedKey % 12; an.minor = savedKey >= 12; keyTyped = true; }
        }
        else { savedBpm = 0.0; savedKey = -1; }
        lastSourcePath = f.getFullPathName();
        {
            const juce::ScopedLock sl (infoLock);
            source = std::move (s);
            analysis = an;
            sourceFile = f;
            srcName = f.getFileName();
            srcPeaks = makePeaks (source, 800);
            msg = {};
            updateGrid();
        }
        selA = 0; selB = 0;
        updatePreview();
        juce::MessageManager::callAsync ([this, path = f.getFullPathName()] { apvts.state.setProperty ("source", path, nullptr); });
        ++infoGen;
        setLanes ({}, false);
        state = Ready;
    }

    juce::File newOutputFolder()
    {
        const auto stamp = juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S");
        juce::String base;
        { const juce::ScopedLock sl (infoLock); base = sourceFile.getFileNameWithoutExtension(); }
        auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Tchiskibidi").getChildFile ("Stems")
                       .getChildFile (juce::File::createLegalFileName ("Split " + base + " " + stamp));
        dir.createDirectory();
        { const juce::ScopedLock sl (infoLock); outFolder = dir; }
        return dir;
    }
    juce::String tag (double bpmValue) const
    {
        const juce::ScopedLock sl (infoLock);
        return " - " + num (bpmValue) + " BPM - " + keyName (analysis.key, analysis.minor);
    }
    juce::String outTag (double bpmValue) const   // the files that come out: the tempo and the key of the prod
    {
        return " - " + num (bpmValue) + " BPM - " + keyName (outKeyRoot(), outKeyMinor());
    }
    static bool writeWav (const juce::File& f, const Stereo& s)
    {
        f.getParentDirectory().createDirectory();
        f.deleteFile();
        juce::AudioBuffer<float> b (2, s.size());
        for (int i = 0; i < s.size(); ++i) { b.setSample (0, i, s.l[(size_t) i]); b.setSample (1, i, s.r[(size_t) i]); }
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> os (new juce::FileOutputStream (f));
        if (auto* fos = dynamic_cast<juce::FileOutputStream*> (os.get()); fos == nullptr || ! fos->openedOk()) return false;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), kRate, 2, 24, {}, 0));
        if (w == nullptr) return false;
        os.release();
        return w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }
    static Stereo readWav (juce::AudioFormatManager& fm, const juce::File& f)
    {
        Stereo s;
        std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
        if (r == nullptr) return s;
        const int n = (int) r->lengthInSamples;
        juce::AudioBuffer<float> b (2, n);
        r->read (&b, 0, n, 0, true, true);
        s.resize (n);
        for (int i = 0; i < n; ++i) { s.l[(size_t) i] = b.getSample (0, i); s.r[(size_t) i] = b.getSample (r->numChannels > 1 ? 1 : 0, i); }
        return s;
    }

    // the results at the chosen tempo: time-stretched to whole bars of the prod (pitch kept), written as WAV
    void renderLanes (bool onlyOne, int which)
    {
        const double sampleBpm = bpm(), want = outputBpm();
        const auto dir = outputFolder();
        std::vector<Lane> work;
        { const juce::ScopedLock sl (laneMsgLock); work = lanes; }
        const double stemBars = currentLoopBars();
        const int semis = transposeSemis();
        for (size_t i = 0; i < work.size(); ++i)
        {
            auto& l = work[i];
            if (l.stem >= 0) l.bars = stemBars;   // the instruments last as long as the sample: its loop follows the tempo of the sample
            if (onlyOne && (int) i != which && l.renderedSemis == semis && std::abs (l.renderedBpm - want) < 0.005 && std::abs (l.fromBpm - sampleBpm) < 0.005) continue;
            const Stereo& full = l.cleaned && l.rawClean.size() > 0 ? l.rawClean : l.raw;
            // the tail laid back over the start: a seamless loop of exactly the bars of music, at the sample's tempo
            const Stereo src = l.bars > 0.0 ? tsplit::fold (full, tsplit::barsLength (l.bars, sampleBpm)) : full;
            if (l.stem >= 0 && l.rawFile != juce::File()) writeWav (l.rawFile.getSiblingFile (l.fileBase + tag (sampleBpm) + ".wav"), src);
            const int target = l.bars > 0.0 ? tsplit::barsLength (l.bars, want)
                                            : (std::abs (want - sampleBpm) > 0.005 ? (int) std::round (src.size() * sampleBpm / want) : src.size());
            l.audio = tsplit::stretch (src, target, l.bars > 0.0, semis);
            const auto newFile = dir.getChildFile (l.fileBase + (l.cleaned ? u8 (" (nettoyé)") : juce::String()) + outTag (want)
                                                   + (l.stem >= 0 && l.bars > 0.0 ? " - " + num (l.bars) + " mesures" : juce::String()) + ".wav");
            // the new file is written fully first (a temporary file, then renamed): if anything stops the work,
            // the previous file is still there, never a missing track
            const auto tmp = newFile.getSiblingFile ("." + newFile.getFileNameWithoutExtension() + ".tmp.wav");
            if (writeWav (tmp, l.audio) && tmp.moveFileTo (newFile))
            {
                if (l.file != newFile && l.file.getParentDirectory() == dir) l.file.deleteFile();
                l.file = newFile;
            }
            else tmp.deleteFile();
            l.renderedBpm = want; l.fromBpm = sampleBpm; l.renderedSemis = semis;
            l.peaks = makePeaks (l.audio);
            progress = (float) (i + 1) / (float) work.size();
        }
        {
            const juce::SpinLock::ScopedLockType a (laneLock);
            const juce::ScopedLock sl (laneMsgLock);
            if (lanes.size() == work.size()) for (size_t i = 0; i < work.size(); ++i) { lanes[i].audio = std::move (work[i].audio); lanes[i].file = work[i].file; lanes[i].renderedBpm = work[i].renderedBpm; lanes[i].renderedSemis = work[i].renderedSemis; lanes[i].fromBpm = work[i].fromBpm; lanes[i].bars = work[i].bars; lanes[i].peaks = std::move (work[i].peaks); }
        }
        ++generation;
        saveLanes();
    }

    static juce::Colour stemColour (int i)
    {
        static const juce::uint32 c[] = { 0xffffb84d, 0xffff5f4d, 0xff3de8ff, 0xffff4fd8, 0xffc6ff3d, 0xffa98bff };
        return juce::Colour (c[(i % 6 + 6) % 6]);
    }
    static const char* stemSub (int i)
    {
        static const char* s[] = { "kick, caisse, charley", "basse, 808", "claviers, nappes, cuivres…", "chant, chops", "guitares", "piano, rhodes" };
        return s[(i % 6 + 6) % 6];
    }
    // the raw files (at the sample's tempo) are kept in a sub-folder
    juce::File rawFolder() const { return outputFolder().getChildFile (u8 ("tempo d'origine")); }

    void splitInstruments (bool six)
    {
        state = Working; progress = 0.0f;
        auto& model = six ? model6 : model4;
        if (model == nullptr)
        {
            setMessage (u8 ("chargement du cerveau (une seule fois)…"));
            const auto f = modelFile (six);
            if (! f.existsAsFile()) { fail (u8 ("Le cerveau de TCHISKI SPLIT n'est pas installé : relance l'installateur Tchiskibidi.")); return; }
            auto m = std::make_unique<demucscpp::demucs_model>();
            if (! demucscpp::load_demucs_model (f.getFullPathName().toStdString(), m.get())) { fail (u8 ("Le fichier du cerveau est abîmé : relance l'installateur Tchiskibidi.")); return; }
            model = std::move (m);
        }
        if (cancel.load()) { fail ({}); return; }
        setMessage (u8 ("découpage…"));
        std::vector<Stereo> stems;
        const double bars = currentLoopBars();
        double fileBars = 0.0;
        { const juce::ScopedLock sl (infoLock); fileBars = analysis.bars; }
        // a chop, or an exact loop: separated as a loop (no seam)
        const bool chop = hasSelection();
        const bool seamless = chop || (bars > 0.0 && std::abs (fileBars - bars) < 0.05);
        const Stereo piece = chop ? source.slice (selA.load(), selB.load()) : Stereo();
        const Stereo& input = chop ? piece : source;
        // a quarter of the cores at most: the computer (and Ableton) stay usable while it works
        const int threads = juce::jlimit (1, 2, juce::SystemStats::getNumPhysicalCpus() / 4);
        try
        {
            stems = tsplit::separate (*model, input, seamless, threads, [this] (float p) { progress = 0.9f * p; return ! cancel.load() && ! worker.threadShouldExit(); });
        }
        catch (const tsplit::Cancelled&) { fail (u8 ("Découpage annulé.")); return; }
        catch (const std::exception& e) { fail (u8 ("Problème pendant le découpage : ") + e.what()); return; }
        setMessage (u8 ("mise au tempo et écriture des fichiers…"));
        newOutputFolder();
        std::vector<Lane> v;
        // the order shown: voice, drums, bass, (guitar, piano), the rest
        std::vector<int> order = six ? std::vector<int> { 3, 0, 1, 4, 5, 2 } : std::vector<int> { 3, 0, 1, 2 };
        int idx = 1;
        for (int s : order)
        {
            if (s >= (int) stems.size()) continue;
            Lane l;
            l.stem = s; l.bars = bars;
            l.name = u8 (tsplit::stemName (s)); l.colour = stemColour (s);
            l.sub = stems[(size_t) s].rms() < 3.0e-4 ? u8 ("presque vide : cet instrument ne joue pas ici") : u8 (stemSub (s));
            l.fileBase = juce::String (idx++).paddedLeft ('0', 2) + " " + u8 (tsplit::stemFile (s));
            l.raw = std::move (stems[(size_t) s]);   // the whole stem; the loop is made from it at each render
            l.rawFile = rawFolder().getChildFile (l.fileBase + " (complet).wav");
            writeWav (l.rawFile, l.raw);
            v.push_back (std::move (l));
        }
        setLanes (std::move (v), false);
        renderLanes (false, -1);
        progress = 1.0f; state = Done; setMessage ({});
    }

    void cutLoops (int barsChoice)
    {
        state = Working; progress = 0.1f; setMessage (u8 ("recherche des boucles…"));
        const int barsEach[] = { 0, 1, 2, 4, 8 };
        // here the file is a row of loops: the beat grid of the tempo shown
        const int offset = hasSelection() ? selA.load() : 0;
        const Stereo region = hasSelection() ? source.slice (selA.load(), selB.load()) : source;
        auto grid = tsplit::analyze (region, false, bpm());
        tsplit::setTempo (grid, bpm(), region.size(), false);
        auto pieces = tsplit::findLoops (region, grid, barsEach[juce::jlimit (0, 4, barsChoice)]);
        for (auto& pc : pieces) { pc.start += offset; pc.end += offset; }
        if (pieces.empty()) { fail (u8 ("Je n'ai pas trouvé de boucle dans ce fichier.")); return; }
        newOutputFolder();
        std::vector<Lane> v;
        const juce::Colour cols[] = { juce::Colour (0xff3de8ff), juce::Colour (0xffc6ff3d), juce::Colour (0xffff4fd8), juce::Colour (0xffffb84d), juce::Colour (0xffa98bff), juce::Colour (0xffff5f4d) };
        auto clock = [] (int samples) { const int s = samples / kRate; return juce::String (s / 60) + ":" + juce::String (s % 60).paddedLeft ('0', 2); };
        const double sampleBpm = bpm();
        int k = 0;
        for (auto& p : pieces)
        {
            if (k >= 16) break;
            Lane l;
            l.name = "BOUCLE " + juce::String (k + 1);
            l.sub = juce::String (p.bars) + (p.bars > 1 ? " mesures" : " mesure") + u8 (" · ") + clock (p.start) + u8 (" → ") + clock (p.end);
            l.colour = cols[k % 6];
            l.bars = p.bars;
            l.raw = source.slice (p.start, p.end);
            l.fileBase = juce::String (k + 1).paddedLeft ('0', 2) + " boucle " + juce::String (k + 1) + " (" + juce::String (p.bars) + " mesures)";
            l.rawFile = rawFolder().getChildFile (l.fileBase + tag (sampleBpm) + ".wav");
            writeWav (l.rawFile, l.raw);
            v.push_back (std::move (l));
            ++k;
        }
        setLanes (std::move (v), true);
        setMessage (u8 ("mise au tempo…"));
        renderLanes (false, -1);
        progress = 1.0f; state = Done; setMessage ({});
    }

    void saveLanes()
    {
        juce::StringArray rows;
        {
            const juce::ScopedLock sl (laneMsgLock);
            for (auto& l : lanes)
                rows.add (l.name + "|" + l.sub + "|" + l.colour.toString() + "|" + l.rawFile.getFullPathName() + "|" + juce::String (l.bars) + "|"
                          + juce::String (l.stem) + "|" + l.fileBase + "|" + (l.cleaned ? "1" : "0") + "|" + l.file.getFullPathName() + "|" + juce::String (l.renderedBpm) + "|" + juce::String (l.renderedSemis));
        }
        juce::MessageManager::callAsync ([this, rows, loops = lanesAreLoops.load()]
        {
            apvts.state.setProperty ("lanes", rows.joinIntoString ("\n"), nullptr);
            apvts.state.setProperty ("lanesLoops", loops, nullptr);
        });
    }
    void restoreLanes (const juce::String& saved)
    {
        if (saved.isEmpty()) return;
        std::vector<Lane> v;
        for (auto& row : juce::StringArray::fromLines (saved))
        {
            auto f = juce::StringArray::fromTokens (row, "|", "");
            if (f.size() < 10) continue;
            Lane l;
            l.name = f[0]; l.sub = f[1]; l.colour = juce::Colour::fromString (f[2]);
            l.rawFile = juce::File (f[3]);
            if (! l.rawFile.existsAsFile()) return;   // the files were moved: start again
            l.bars = f[4].getDoubleValue(); l.stem = f[5].getIntValue(); l.fileBase = f[6]; l.cleaned = f[7] == "1";
            l.raw = readWav (formats, l.rawFile);
            l.file = juce::File (f[8]);
            if (l.file.existsAsFile()) { l.audio = readWav (formats, l.file); l.renderedBpm = f[9].getDoubleValue(); l.renderedSemis = f.size() > 10 ? f[10].getIntValue() : 0; l.fromBpm = bpm(); l.peaks = makePeaks (l.audio); }
            v.push_back (std::move (l));
        }
        if (v.empty()) return;
        { const juce::ScopedLock sl (infoLock); outFolder = v.front().rawFile.getParentDirectory().getParentDirectory(); }
        const bool loops = (bool) apvts.state.getProperty ("lanesLoops", false);
        // a cleaned stem is cleaned again from the raw stems (quick)
        bool anyClean = false;
        for (auto& l : v) anyClean |= l.cleaned;
        if (anyClean && ! loops)
        {
            std::vector<Stereo> raws; for (auto& l : v) raws.push_back (l.raw);
            Stereo m; m.resize (raws[0].size());
            for (auto& o : raws) for (int k = 0; k < m.size(); ++k) { m.l[(size_t) k] += o.l[(size_t) k]; m.r[(size_t) k] += o.r[(size_t) k]; }
            for (size_t i = 0; i < v.size(); ++i) if (v[i].cleaned) v[i].rawClean = tsplit::clean (m, raws, (int) i);
        }
        setLanes (std::move (v), loops);
        state = Done;
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SplitProcessor)
};
} // namespace split
