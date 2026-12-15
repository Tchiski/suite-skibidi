#pragma once

// TCHISKI SPLIT: drop a loop (or a sample), get each instrument back as its own loop,
// or cut a sample made of several loops into separate loops.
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
    juce::String name, sub;
    juce::Colour colour;
    Stereo audio, original;
    juce::File file, originalFile;
    bool cleaned = false;
    std::vector<float> peaks;   // for the drawing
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

class SplitProcessor : public juce::AudioProcessor
{
public:
    SplitProcessor()
        : juce::AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "SplitState", createLayout())
    {
        formats.registerBasicFormats();
    }
    ~SplitProcessor() override { cancel = true; worker.stopThread (60000); }

    juce::AudioProcessorValueTreeState apvts;

    enum State { Empty, Reading, Ready, Working, Done, Failed };
    std::atomic<int> state { Empty };
    std::atomic<float> progress { 0.0f };
    std::atomic<double> playPos { 0.0 };   // in 44.1 kHz samples, for the playhead
    std::atomic<int> playLen { 1 };
    std::atomic<int> generation { 0 };     // bumps when the lanes change, the window redraws them
    std::array<std::atomic<bool>, 16> solo {}, mute {};

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, u8 ("Ce qu'on sépare"), juce::StringArray { u8 ("Les instruments empilés"), u8 ("Les boucles à la suite") }, 0));
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "six", 1 }, "6 instruments", false));
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "bars", 1 }, u8 ("Où couper"), juce::StringArray { "Auto", "1 mesure", "2 mesures", "4 mesures", "8 mesures" }, 0));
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
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto b = pos->getBpm()) hostBpm = *b;
        if (param ("play") < 0.5f) return;   // the input passes through untouched
        const juce::SpinLock::ScopedTryLockType tl (laneLock);
        if (! tl.isLocked() || lanes.empty()) return;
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
        int len = 0;
        for (size_t i = 0; i < lanes.size(); ++i) if (! loops || (int) i == only) len = std::max (len, lanes[i].audio.size());
        if (len < 2) return;
        playLen = len;
        const double step = (double) kRate / juce::jmax (8000.0, hostRate);
        const float vol = param ("volume"), g = vol * vol * 1.4f;
        double pos = playPos.load();
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        for (int k = 0; k < n; ++k)
        {
            if (pos >= len) pos -= len;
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
        return juce::String (m) + ":" + juce::String (sec).paddedLeft ('0', 2)
             + (srcIsLoop ? u8 (" · ") + num (std::abs (analysis.bars - std::round (analysis.bars)) < 0.15 ? std::round (analysis.bars) : analysis.bars) + " mesures" : juce::String());
    }
    double bpm() const { const juce::ScopedLock sl (infoLock); return analysis.bpm; }
    int tempoSource() const { return tempoFrom; }   // 0 found by listening, 1 typed, 2 the session's tempo
    double sessionBpm() const { return hostBpm.load(); }
    int keyRoot() const { const juce::ScopedLock sl (infoLock); return analysis.key; }
    bool keyMinor() const { const juce::ScopedLock sl (infoLock); return analysis.minor; }
    bool keyWasEdited() const { return keyEdited; }
    static juce::String keyName (int root, bool minor) { return root < 0 ? juce::String ("?") : u8 (tsplit::noteName (root)) + (minor ? " mineur" : " majeur"); }

    // corrections by hand
    void setBpm (double v, int from = 1)
    {
        if (busy() || source.size() == 0 || v < 40.0 || v > 250.0) return;
        { const juce::ScopedLock sl (infoLock); tsplit::setTempo (analysis, v, source.size(), srcIsLoop); }
        tempoFrom = from; savedBpm = v;
        juce::MessageManager::callAsync ([this, v] { apvts.state.setProperty ("bpm", v, nullptr); });
        ++infoGen;
    }
    void setKey (int root, bool minor)
    {
        if (source.size() == 0) return;
        { const juce::ScopedLock sl (infoLock); analysis.key = root; analysis.minor = minor; }
        keyEdited = true; savedKey = root + (minor ? 12 : 0);
        juce::MessageManager::callAsync ([this, k = savedKey] { apvts.state.setProperty ("key", k, nullptr); });
        ++infoGen;
    }
    std::atomic<int> infoGen { 0 };
    juce::String message() const { const juce::ScopedLock sl (infoLock); return msg; }
    std::vector<float> sourcePeaks() const { const juce::ScopedLock sl (infoLock); return srcPeaks; }
    juce::File outputFolder() const { const juce::ScopedLock sl (infoLock); return outFolder; }
    bool resultIsLoops() const { return lanesAreLoops; }

    struct LaneView { juce::String name, sub; juce::Colour colour; juce::File file; bool cleaned; std::vector<float> peaks; };
    std::vector<LaneView> laneViews() const
    {
        const juce::ScopedLock sl (laneMsgLock);
        std::vector<LaneView> v;
        for (auto& l : lanes) v.push_back ({ l.name, l.sub, l.colour, l.file, l.cleaned, l.peaks });
        return v;
    }

    static bool isAudioFile (const juce::String& path)
    {
        return juce::File (path).hasFileExtension ("wav;aif;aiff;mp3;flac;ogg;m4a");
    }

    void load (const juce::File& f)
    {
        if (busy()) return;
        start ([this, f] { readSource (f); });
    }
    void unload()
    {
        if (busy()) return;
        setLanes ({}, false);
        { const juce::ScopedLock sl (infoLock); srcName = {}; srcInfo = {}; srcPeaks.clear(); msg = {}; sourceFile = juce::File(); source = Stereo(); }
        savedBpm = 0.0; savedKey = -1; lastSourcePath = {};
        apvts.state.setProperty ("bpm", 0.0, nullptr); apvts.state.setProperty ("key", -1, nullptr);
        ++infoGen;
        state = Empty;
        apvts.state.setProperty ("source", "", nullptr);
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
            std::vector<Stereo> originals; Stereo mix;
            juce::File target; bool wasClean = false;
            {
                const juce::ScopedLock sl (laneMsgLock);
                if (i < 0 || i >= (int) lanes.size()) return;
                for (auto& l : lanes) originals.push_back (l.original);
                wasClean = lanes[(size_t) i].cleaned;
                target = lanes[(size_t) i].originalFile.getSiblingFile (lanes[(size_t) i].originalFile.getFileNameWithoutExtension() + u8 (" (nettoyé).wav"));
            }
            Stereo result;
            if (! wasClean)
            {
                setMessage (u8 ("nettoyage…"));
                Stereo m; m.resize (originals[0].size());
                for (auto& o : originals) for (int k = 0; k < m.size(); ++k) { m.l[(size_t) k] += o.l[(size_t) k]; m.r[(size_t) k] += o.r[(size_t) k]; }
                result = tsplit::clean (m, originals, i);
                writeWav (target, result);
            }
            {
                const juce::SpinLock::ScopedLockType a (laneLock);
                const juce::ScopedLock sl (laneMsgLock);
                auto& l = lanes[(size_t) i];
                l.cleaned = ! wasClean;
                l.audio = wasClean ? l.original : result;
                l.file = wasClean ? l.originalFile : target;
                l.peaks = makePeaks (l.audio);
            }
            ++generation; saveLanes();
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
        Worker() : juce::Thread ("Tchiskibidi Split") {}
        std::function<void()> job;
        void run() override { if (job) job(); }
    } worker;

    juce::AudioFormatManager formats;
    double hostRate = 44100.0;
    std::atomic<bool> cancel { false };
    juce::CriticalSection infoLock, laneMsgLock;
    juce::SpinLock laneLock;
    juce::String srcName, srcInfo, msg;
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<int> tempoFrom { 0 };
    std::atomic<bool> keyEdited { false };
    bool srcIsLoop = true;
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
    void fail (const juce::String& m) { setMessage (m); state = source.size() > 0 ? Ready : Empty; }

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
        { const juce::ScopedLock sl (infoLock); source = std::move (s); }
        const double secs = (double) source.size() / kRate;
        srcIsLoop = secs <= 40.0;
        auto an = tsplit::analyze (source, srcIsLoop);
        tempoFrom = 0;
        // if it is the tempo of the session (or its double / half), take exactly the session's tempo
        const double host = hostBpm.load();
        if (host > 30.0)
            for (double mult : { 1.0, 0.5, 2.0 })
                if (std::abs (an.bpm / (host * mult) - 1.0) < 0.04) { tsplit::setTempo (an, host, source.size(), srcIsLoop); tempoFrom = 2; break; }
        {
            const juce::ScopedLock sl (infoLock);
            analysis = an;
            sourceFile = f;
            srcName = f.getFileName();
            srcPeaks = makePeaks (source, 800);
            msg = {};
        }
        // a value corrected by hand earlier for this same file comes back
        if (f.getFullPathName() == lastSourcePath)
        {
            if (savedBpm > 0.0) { const juce::ScopedLock sl (infoLock); tsplit::setTempo (analysis, savedBpm, source.size(), srcIsLoop); tempoFrom = 1; }
            if (savedKey >= 0) { const juce::ScopedLock sl (infoLock); analysis.key = savedKey % 12; analysis.minor = savedKey >= 12; keyEdited = true; }
        }
        else { savedBpm = 0.0; savedKey = -1; keyEdited = false; }
        lastSourcePath = f.getFullPathName();
        juce::MessageManager::callAsync ([this, path = f.getFullPathName()] { apvts.state.setProperty ("source", path, nullptr); });
        ++infoGen;
        setLanes ({}, false);
        state = Ready;
    }

    juce::String fileTag() const
    {
        const juce::ScopedLock sl (infoLock);
        return " - " + num (analysis.bpm) + " BPM - " + keyName (analysis.key, analysis.minor);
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
    static bool writeWav (const juce::File& f, const Stereo& s)
    {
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

    static juce::Colour stemColour (int i)
    {
        static const juce::uint32 c[] = { 0xffffb84d, 0xffff5f4d, 0xff3de8ff, 0xffff4fd8, 0xffc6ff3d, 0xffa98bff };
        return juce::Colour (c[i % 6]);
    }
    static const char* stemSub (int i)
    {
        static const char* s[] = { "kick, caisse, charley", "basse, 808", "claviers, nappes, cuivres…", "chant, chops", "guitares", "piano, rhodes" };
        return s[i % 6];
    }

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
        const bool isLoop = source.size() <= 30 * kRate;
        const int threads = juce::jlimit (1, 4, juce::SystemStats::getNumPhysicalCpus() / 2);
        try
        {
            stems = tsplit::separate (*model, source, isLoop, threads, [this] (float p) { progress = p; return ! cancel.load() && ! worker.threadShouldExit(); });
        }
        catch (const tsplit::Cancelled&) { fail (u8 ("Découpage annulé.")); return; }
        catch (const std::exception& e) { fail (u8 ("Problème pendant le découpage : ") + e.what()); return; }
        setMessage (u8 ("écriture des fichiers…"));
        const auto dir = newOutputFolder();
        std::vector<Lane> v;
        // the order shown: voice, drums, bass, (guitar, piano), the rest
        std::vector<int> order = six ? std::vector<int> { 3, 0, 1, 4, 5, 2 } : std::vector<int> { 3, 0, 1, 2 };
        int idx = 1;
        for (int s : order)
        {
            if (s >= (int) stems.size()) continue;
            Lane l;
            l.name = u8 (tsplit::stemName (s)); l.sub = u8 (stemSub (s)); l.colour = stemColour (s);
            const bool nearlyEmpty = stems[(size_t) s].rms() < 3.0e-4;
            if (nearlyEmpty) l.sub = u8 ("presque vide : cet instrument ne joue pas ici");
            l.audio = l.original = stems[(size_t) s];
            l.file = l.originalFile = dir.getChildFile (juce::String (idx++).paddedLeft ('0', 2) + " " + u8 (tsplit::stemFile (s)) + fileTag() + ".wav");
            writeWav (l.file, l.audio);
            l.peaks = makePeaks (l.audio);
            v.push_back (std::move (l));
        }
        setLanes (std::move (v), false);
        saveLanes();
        progress = 1.0f; state = Done; setMessage ({});
    }

    void cutLoops (int barsChoice)
    {
        state = Working; progress = 0.2f; setMessage (u8 ("recherche des boucles…"));
        const int barsEach[] = { 0, 1, 2, 4, 8 };
        // here the file is a row of loops: find the beat grid again, without assuming it is one loop
        auto grid = tsplit::analyze (source, false);
        tsplit::setTempo (grid, bpm(), source.size(), false);
        const auto pieces = tsplit::findLoops (source, grid, barsEach[juce::jlimit (0, 4, barsChoice)]);
        if (pieces.empty()) { fail (u8 ("Je n'ai pas trouvé de boucle dans ce fichier.")); return; }
        const auto dir = newOutputFolder();
        std::vector<Lane> v;
        const juce::Colour cols[] = { juce::Colour (0xff3de8ff), juce::Colour (0xffc6ff3d), juce::Colour (0xffff4fd8), juce::Colour (0xffffb84d), juce::Colour (0xffa98bff), juce::Colour (0xffff5f4d) };
        auto clock = [] (int samples) { const int s = samples / kRate; return juce::String (s / 60) + ":" + juce::String (s % 60).paddedLeft ('0', 2); };
        int k = 0;
        for (auto& p : pieces)
        {
            if (k >= 16) break;
            Lane l;
            l.name = "BOUCLE " + juce::String (k + 1);
            l.sub = juce::String (p.bars) + (p.bars > 1 ? " mesures" : " mesure") + u8 (" · ") + clock (p.start) + u8 (" → ") + clock (p.end);
            l.colour = cols[k % 6];
            l.audio = l.original = source.slice (p.start, p.end);
            l.file = l.originalFile = dir.getChildFile (juce::String (k + 1).paddedLeft ('0', 2) + " boucle " + juce::String (k + 1) + " (" + juce::String (p.bars) + " mesures)" + fileTag() + ".wav");
            writeWav (l.file, l.audio);
            l.peaks = makePeaks (l.audio);
            v.push_back (std::move (l));
            ++k;
            progress = 0.2f + 0.8f * (float) k / (float) pieces.size();
        }
        setLanes (std::move (v), true);
        saveLanes();
        progress = 1.0f; state = Done; setMessage ({});
    }

    void saveLanes()
    {
        juce::StringArray rows;
        {
            const juce::ScopedLock sl (laneMsgLock);
            for (auto& l : lanes) rows.add (l.name + "|" + l.sub + "|" + l.colour.toString() + "|" + l.originalFile.getFullPathName() + "|" + (l.cleaned ? l.file.getFullPathName() : juce::String()));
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
            if (f.size() < 5) continue;
            Lane l;
            l.name = f[0]; l.sub = f[1]; l.colour = juce::Colour::fromString (f[2]);
            l.originalFile = l.file = juce::File (f[3]);
            if (! l.originalFile.existsAsFile()) return;   // the files were moved: start again
            l.original = l.audio = readWav (formats, l.originalFile);
            if (f[4].isNotEmpty() && juce::File (f[4]).existsAsFile()) { l.file = juce::File (f[4]); l.audio = readWav (formats, l.file); l.cleaned = true; }
            l.peaks = makePeaks (l.audio);
            v.push_back (std::move (l));
        }
        if (v.empty()) return;
        { const juce::ScopedLock sl (infoLock); outFolder = v.front().originalFile.getParentDirectory(); }
        setLanes (std::move (v), (bool) apvts.state.getProperty ("lanesLoops", false));
        state = Done;
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SplitProcessor)
};
} // namespace split
