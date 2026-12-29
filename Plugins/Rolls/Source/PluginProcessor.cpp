#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
    constexpr double kLengths[] = { 0.5, 1.0, 2.0, 4.0 };
    constexpr int kEvery[] = { 1, 2, 4, 8 };
    // a little hash, so the "probability" of an automatic roll is the same each time Ableton plays the same bar
    float chance (uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ (b + 0x9e3779b9u + (a << 6) + (a >> 2)); h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return (float) (h & 0xffffff) / 16777216.0f; }
}

const juce::StringArray& RollsProcessor::typeNames() { static const juce::StringArray n { "TRIOLETS", "RAFALE", "GRAVE", fr ("MONTÉE"), "TRAP", fr ("ALÉATOIRE") }; return n; }
const juce::StringArray& RollsProcessor::lengthNames() { static const juce::StringArray n { "1/2 TEMPS", "1 TEMPS", "2 TEMPS", "1 MESURE" }; return n; }
const juce::StringArray& RollsProcessor::divisionNames() { static const juce::StringArray n { "1/8", "1/8 T", "1/16", "1/16 T", "1/32", "1/32 T", "1/64", "1/64 T" }; return n; }
const juce::StringArray& RollsProcessor::soundNames() { static const juce::StringArray n { "Snare trap", "Clap", fr ("Charley fermé"), "Charley ouvert", "Rim", "Percu bois", "Mon son", "Aucun (MIDI seul)" }; return n; }
const juce::StringArray& RollsProcessor::presetNames()
{
    static const juce::StringArray n { "Trap classique", "Drill", "Triolets rebond", "Rafale avant refrain", "Chute grave", fr ("Montée hype"), "Charley 1/64", "Percu balayage", fr ("Lo-fi doux"), "Chaos" };
    return n;
}
const juce::StringArray& RollsProcessor::noteNames()
{
    static const juce::StringArray n { "C1 36 (kick)", "C#1 37", "D1 38 (snare)", "D#1 39 (clap)", "E1 40", "F1 41", fr ("F#1 42 (charley)"), "G1 43", "G#1 44", "A1 45", "A#1 46 (charley ouv.)", "B1 47", "C2 48", "C#2 49", "D2 50", "D#2 51" };
    return n;
}

RollsProcessor::RollsProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "RollsState", createLayout())
{
    formats.registerBasicFormats();
    apvts.state.setProperty ("seed", 7, nullptr);
    makeExampleSounds();
    offs.reserve (512);
    hitsAudio.reserve (1024);
    rebuild();
    startTimerHz (20);
}

juce::AudioProcessorValueTreeState::ParameterLayout RollsProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; });
    auto choice = [&l] (const char* id, const juce::String& name, const juce::StringArray& c, int def)
        { l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, c, def)); };
    auto num = [&l] (const char* id, const juce::String& name, float lo, float hi, float def, juce::AudioParameterFloatAttributes a)
        { l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (lo, hi), def, a)); };
    choice ("type", "Type", typeNames(), 4);
    choice ("length", "Longueur", lengthNames(), 1);
    choice ("division", "Division", divisionNames(), 4);
    num ("accel", fr ("Accélération"), -1.0f, 1.0f, 0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return std::abs (v) < 0.02f ? fr ("aucune") : v > 0 ? fr ("accélère ") + juce::String (juce::roundToInt (v * 100)) + " %" : fr ("ralentit ") + juce::String (juce::roundToInt (-v * 100)) + " %"; }));
    choice ("velcurve", fr ("Vélocité"), juce::StringArray { "Plate", "Monte", "Descend", "Accents" }, 1);
    num ("veldepth", fr ("Dosage vélocité"), 0.0f, 1.0f, 0.7f, pct);
    num ("pitch", "Hauteur", -12.0f, 12.0f, 0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { const int s = juce::roundToInt (v); return (s > 0 ? "+" : "") + juce::String (s) + " demi-tons"; }));
    choice ("panmode", "Panoramique", juce::StringArray { "Fixe", fr ("Alterné"), "Balaie" }, 0);
    num ("panwidth", "Largeur pano", 0.0f, 1.0f, 0.5f, pct);
    num ("humtime", "Humain temps", 0.0f, 1.0f, 0.2f, pct);
    num ("humvel", fr ("Humain vélocité"), 0.0f, 1.0f, 0.3f, pct);
    choice ("trigger", fr ("Déclenchement"), juce::StringArray { fr ("Note jouée"), "Auto" }, 0);
    choice ("every", "Toutes les", juce::StringArray { "1 mesure", "2 mesures", "4 mesures", "8 mesures" }, 1);
    num ("prob", fr ("Probabilité"), 0.0f, 1.0f, 1.0f, pct);
    choice ("sound", "Son", soundNames(), 0);
    num ("volume", "Volume", 0.0f, 1.0f, 0.75f, pct);
    choice ("outnote", "Note MIDI", noteNames(), 2);
    return l;
}

rolls::Settings RollsProcessor::settings() const
{
    rolls::Settings s;
    s.type = (int) param ("type");
    s.lengthBeats = kLengths[juce::jlimit (0, 3, (int) param ("length"))];
    s.division = (int) param ("division");
    s.accel = param ("accel");
    s.velCurve = (int) param ("velcurve");
    s.velDepth = param ("veldepth");
    s.pitch = std::round (param ("pitch"));
    s.panMode = (int) param ("panmode");
    s.panWidth = param ("panwidth");
    s.humanTime = param ("humtime");
    s.humanVel = param ("humvel");
    s.seed = (uint32_t) (int) apvts.state.getProperty ("seed", 7);
    return s;
}

void RollsProcessor::rebuild()
{
    const auto s = settings();
    auto h = rolls::generate (s);
    if (h.size() > 1000) h.resize (1000);
    const juce::SpinLock::ScopedLockType lk (hitsLock);
    hitsMsg = std::move (h);
    lengthAudio = s.lengthBeats;
    ++versionMsg;
}

void RollsProcessor::timerCallback()
{
    const auto s = settings();
    const juce::String sig = juce::String (s.type) + "|" + juce::String (s.lengthBeats) + "|" + juce::String (s.division) + "|" + juce::String (s.accel, 3) + "|"
        + juce::String (s.velCurve) + "|" + juce::String (s.velDepth, 3) + "|" + juce::String (s.pitch) + "|" + juce::String (s.panMode) + "|" + juce::String (s.panWidth, 3)
        + "|" + juce::String (s.humanTime, 3) + "|" + juce::String (s.humanVel, 3) + "|" + juce::String ((int) s.seed);
    if (sig != lastSig) { lastSig = sig; rebuild(); }
}

std::vector<rolls::Hit> RollsProcessor::currentHits() const
{
    const juce::SpinLock::ScopedLockType lk (hitsLock);
    return hitsMsg;
}

void RollsProcessor::vary()
{
    const int s = (int) apvts.state.getProperty ("seed", 7);
    apvts.state.setProperty ("seed", (s * 1103515245 + 12345) & 0x7fffffff, nullptr);
    timerCallback();
}

void RollsProcessor::applyPreset (int i)
{
    struct P { float type, length, division, accel, velcurve, veldepth, pitch, panmode, panwidth, humtime, humvel, sound; };
    static const P p[] = {
        { 4, 1, 4,  0.0f, 1, 0.6f,   0, 0, 0.0f, 0.15f, 0.25f, 0 },   // trap classique
        { 5, 1, 3,  0.2f, 3, 0.6f,  -2, 1, 0.3f, 0.25f, 0.35f, 2 },   // drill: triolets cassés, charley
        { 0, 1, 3,  0.0f, 3, 0.7f,   0, 1, 0.4f, 0.20f, 0.30f, 0 },   // triolets rebond
        { 1, 3, 4,  0.6f, 1, 0.9f,   3, 0, 0.0f, 0.05f, 0.10f, 0 },   // rafale avant refrain (1 mesure qui monte)
        { 2, 2, 4,  0.0f, 2, 0.6f, -12, 0, 0.0f, 0.10f, 0.20f, 0 },   // chute grave
        { 3, 2, 4,  0.5f, 1, 0.9f,  12, 2, 0.6f, 0.05f, 0.15f, 1 },   // montée hype
        { 1, 1, 6,  0.0f, 3, 0.5f,   0, 1, 0.3f, 0.10f, 0.30f, 2 },   // charley 1/64
        { 4, 2, 3,  0.0f, 3, 0.5f,   0, 2, 1.0f, 0.20f, 0.30f, 5 },   // percu balayage
        { 0, 1, 1, -0.2f, 2, 0.4f,  -1, 1, 0.2f, 0.60f, 0.50f, 4 },   // lo-fi doux
        { 5, 3, 5,  0.4f, 3, 1.0f,   7, 1, 1.0f, 0.50f, 0.60f, 1 },   // chaos
    };
    if (i < 0 || i >= (int) std::size (p)) return;
    const auto& x = p[i];
    auto set = [this] (const char* id, float v) { if (auto* q = apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    set ("type", x.type); set ("length", x.length); set ("division", x.division); set ("accel", x.accel); set ("velcurve", x.velcurve);
    set ("veldepth", x.veldepth); set ("pitch", x.pitch); set ("panmode", x.panmode); set ("panwidth", x.panwidth);
    set ("humtime", x.humtime); set ("humvel", x.humvel);
    if ((int) param ("sound") != 6) set ("sound", x.sound);   // your own sound stays
    apvts.state.setProperty ("seed", 7 + i * 31, nullptr);
    timerCallback();
}

//==============================================================================
// example sounds, made here (no file needed)
void RollsProcessor::makeExampleSounds()
{
    const double rate = 44100.0;
    juce::Random r (1234);
    auto make = [&] (int idx, double secs, std::function<float (int, double)> fn)
    {
        const int n = (int) (secs * rate);
        sounds[(size_t) idx].setSize (2, n);
        for (int i = 0; i < n; ++i) { const float v = fn (i, i / rate); sounds[(size_t) idx].setSample (0, i, v); sounds[(size_t) idx].setSample (1, i, v); }
        sounds[(size_t) idx].applyGain (0.9f / juce::jmax (1.0e-6f, sounds[(size_t) idx].getMagnitude (0, 0, n)));
        // tiny fade at the end: no click
        for (int i = 0; i < std::min (n, 64); ++i) for (int c = 0; c < 2; ++c) sounds[(size_t) idx].setSample (c, n - 1 - i, sounds[(size_t) idx].getSample (c, n - 1 - i) * (float) i / 64.0f);
        soundRate[(size_t) idx] = rate;
    };
    // filtered noise helpers
    float lp = 0, hp = 0, bp1 = 0, bp2 = 0;
    make (0, 0.22, [&] (int, double t) {   // snare trap: noise band + body
        const float nz = r.nextFloat() * 2 - 1; bp1 += 0.45f * (nz - bp1); bp2 += 0.25f * (bp1 - bp2);
        const float noise = (bp1 - bp2) * std::exp ((float) -t * 18.0f);
        const float body = std::sin (2.0f * 3.14159f * (float) (190.0 * t + 40.0 * (1 - std::exp (-t * 40)))) * std::exp ((float) -t * 35.0f);
        return 0.9f * noise * 3.0f + 0.6f * body; });
    make (1, 0.3, [&] (int, double t) {    // clap: three bursts and a tail
        const float nz = r.nextFloat() * 2 - 1; bp1 += 0.35f * (nz - bp1); bp2 += 0.12f * (bp1 - bp2);
        const float b = (float) (bp1 - bp2);
        float env = 0; for (double s : { 0.0, 0.011, 0.022 }) if (t >= s) env = std::max (env, std::exp ((float) -(t - s) * 120.0f));
        env = std::max (env, t > 0.03 ? 0.5f * std::exp ((float) -(t - 0.03) * 16.0f) : 0.0f);
        return b * env; });
    make (2, 0.06, [&] (int, double t) {   // closed hi-hat
        const float nz = r.nextFloat() * 2 - 1; lp += 0.85f * (nz - lp); hp = nz - lp;
        return hp * std::exp ((float) -t * 70.0f); });
    make (3, 0.35, [&] (int, double t) {   // open hi-hat
        const float nz = r.nextFloat() * 2 - 1; lp += 0.85f * (nz - lp); hp = nz - lp;
        return hp * std::exp ((float) -t * 9.0f); });
    make (4, 0.05, [&] (int, double t) {   // rim
        return (std::sin (2.0f * 3.14159f * 1750.0f * (float) t) + 0.5f * std::sin (2.0f * 3.14159f * 520.0f * (float) t)) * std::exp ((float) -t * 90.0f); });
    make (5, 0.16, [&] (int, double t) {   // wood percussion
        const float f = 420.0f + 380.0f * std::exp ((float) -t * 60.0f);
        return std::sin (2.0f * 3.14159f * f * (float) t) * std::exp ((float) -t * 30.0f) + 0.2f * (r.nextFloat() * 2 - 1) * std::exp ((float) -t * 300.0f); });
    sounds[6].setSize (2, 0);
}

bool RollsProcessor::loadSample (const juce::File& f)
{
    std::unique_ptr<juce::AudioFormatReader> rd (formats.createReaderFor (f));
    if (rd == nullptr || rd->lengthInSamples <= 0) return false;
    const int n = (int) std::min<juce::int64> (rd->lengthInSamples, (juce::int64) (rd->sampleRate * 4.0));   // 4 s at most: it is a hit
    juce::AudioBuffer<float> b (2, n);
    rd->read (&b, 0, n, 0, true, true);
    if (rd->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, n);
    // fade the end so a cut never clicks
    for (int i = 0; i < std::min (n, 128); ++i) for (int c = 0; c < 2; ++c) b.setSample (c, n - 1 - i, b.getSample (c, n - 1 - i) * (float) i / 128.0f);
    {
        const juce::SpinLock::ScopedLockType lk (soundLock);
        std::swap (sounds[6], b);
        soundRate[6] = rd->sampleRate;
    }
    apvts.state.setProperty ("samplePath", f.getFullPathName(), nullptr);
    apvts.state.setProperty ("sampleName", f.getFileNameWithoutExtension(), nullptr);
    if (auto* q = apvts.getParameter ("sound")) q->setValueNotifyingHost (q->convertTo0to1 (6.0f));
    return true;
}

//==============================================================================
void RollsProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    for (auto& v : voices) v.on = false;
    for (auto& a : active) a.on = false;
    offs.clear();
    wasPlaying = false;
}

void RollsProcessor::startHit (const rolls::Hit& h, int off, int note, double spb, juce::MidiBuffer& out, double absAt)
{
    // MIDI out, for your Drum Rack (the same pad: the pitch curve only plays in the sampler)
    const int vel = juce::jlimit (1, 127, (int) std::round (h.vel * 127.0f));
    out.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) vel), off);
    // short notes: always over before the next hit of the fastest roll (1/64 T)
    const double len = juce::jlimit (0.004 * sr, 0.03 * sr, spb / 48.0);
    if (offs.size() < offs.capacity()) offs.push_back ({ absAt + len, note });

    // the little sampler
    const int snd = (int) param ("sound");
    if (snd >= 7) return;
    const juce::SpinLock::ScopedTryLockType lk (soundLock);
    if (! lk.isLocked() || sounds[(size_t) snd].getNumSamples() < 2) return;
    // a free voice, or the oldest one (faded quickly)
    Voice* v = nullptr;
    for (auto& x : voices) if (! x.on) { v = &x; break; }
    if (v == nullptr) { v = &voices[0]; for (auto& x : voices) if (x.pos > v->pos) v = &x; }
    const float vol = param ("volume");
    const float g = vol * vol * std::pow (h.vel, 1.4f) * 1.2f;
    const float pan = juce::jlimit (-1.0f, 1.0f, h.pan);
    const float a = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
    v->on = true; v->pos = -(double) off; v->sample = snd;
    v->inc = soundRate[(size_t) snd] / sr * std::pow (2.0, h.pitch / 12.0);
    v->gl = g * std::cos (a) * 1.4142f; v->gr = g * std::sin (a) * 1.4142f;
    v->fade = 1.0f; v->fadeStep = 0.0f;
}

void RollsProcessor::flushNoteOffs (juce::MidiBuffer& out, double blockStart, int n, bool all)
{
    for (size_t i = 0; i < offs.size();)
    {
        if (all || offs[i].at < blockStart + n)
        {
            const int at = all ? 0 : juce::jlimit (0, n - 1, (int) (offs[i].at - blockStart));
            out.addEvent (juce::MidiMessage::noteOff (1, offs[i].note), at);
            offs[i] = offs.back(); offs.pop_back();
        }
        else ++i;
    }
}

void RollsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();

    // the roll (copied when it changed)
    {
        const juce::SpinLock::ScopedTryLockType lk (hitsLock);
        if (lk.isLocked() && versionAudio != versionMsg)
        {
            hitsAudio.assign (hitsMsg.begin(), hitsMsg.end());
            versionAudio = versionMsg;
        }
    }
    double bpm = 120.0, ppq = 0.0; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 400.0, *b);
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    const double spb = sr * 60.0 / bpm;
    const double L = lengthAudio;

    juce::MidiBuffer out;
    // the transport stopped: no roll keeps going, no note stays stuck
    if (wasPlaying && ! playing)
    {
        for (auto& a : active) a.on = false;
        flushNoteOffs (out, absSample, n, true);
    }
    wasPlaying = playing;

    // 1. notes played: each one starts a roll
    const int outNote = 36 + (int) param ("outnote");
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            Active* a = nullptr;
            for (auto& x : active) if (! x.on) { a = &x; break; }
            if (a == nullptr) a = &active[0];
            a->on = true; a->startSample = absSample + meta.samplePosition; a->spb = spb; a->next = 0; a->note = m.getNoteNumber();
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            for (auto& a : active) a.on = false;
            flushNoteOffs (out, absSample, n, true);
        }
    }
    // hits due in this block
    const double blockEnd = absSample + n;
    float shownPos = -1.0f;
    for (auto& a : active)
    {
        if (! a.on) continue;
        while (a.next < (int) hitsAudio.size())
        {
            const auto& h = hitsAudio[(size_t) a.next];
            const double at = a.startSample + h.beat * a.spb + h.timeMs * 0.001 * sr;
            if (at >= blockEnd) break;
            const int off = juce::jlimit (0, n - 1, (int) std::floor (at - absSample));
            startHit (h, off, a.note, a.spb, out, absSample + off);
            ++a.next;
        }
        const double endAt = a.startSample + L * a.spb;
        shownPos = (float) juce::jlimit (0.0, 1.0, (blockEnd - a.startSample) / juce::jmax (1.0, L * a.spb));
        if (a.next >= (int) hitsAudio.size() && blockEnd >= endAt) a.on = false;   // finished: it never runs on
    }

    // 2. automatic rolls: at the end of every 1, 2, 4 or 8 bars, while Ableton plays
    if (playing && (int) param ("trigger") == 1)
    {
        const double group = 4.0 * kEvery[juce::jlimit (0, 3, (int) param ("every"))];
        const double p0 = ppq, p1 = ppq + n / spb;
        const float prob = param ("prob");
        const uint32_t seed = (uint32_t) (int) apvts.state.getProperty ("seed", 7);
        for (double g = std::floor (p0 / group) - 1; g <= std::floor (p1 / group); g += 1.0)
        {
            const double rollStart = g * group + group - L;
            if (rollStart + L + 1.0 < p0 || rollStart > p1) continue;
            if (chance ((uint32_t) (int64_t) g, seed) >= prob) continue;
            for (const auto& h : hitsAudio)
            {
                const double hp = rollStart + h.beat + h.timeMs * 0.001 * bpm / 60.0;
                if (hp < p0 || hp >= p1) continue;
                const int off = juce::jlimit (0, n - 1, (int) std::floor ((hp - p0) * spb));
                startHit (h, off, outNote, spb, out, absSample + off);
            }
            if (p0 >= rollStart && p0 < rollStart + L) shownPos = (float) ((p0 - rollStart) / L);
        }
    }
    playingPos = shownPos;

    // note-offs due in this block (after the note-ons above at the same sample? MidiBuffer keeps the order added)
    flushNoteOffs (out, absSample, n, false);

    // 3. the sampler
    {
        const juce::SpinLock::ScopedTryLockType lk (soundLock);
        if (lk.isLocked())
        {
            auto* L0 = buffer.getWritePointer (0);
            auto* R0 = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
            for (auto& v : voices)
            {
                if (! v.on) continue;
                const auto& s = sounds[(size_t) v.sample];
                const int len = s.getNumSamples();
                if (len < 2) { v.on = false; continue; }
                const float* sl = s.getReadPointer (0); const float* srt = s.getReadPointer (1);
                for (int i = 0; i < n; ++i)
                {
                    if (v.pos < 0.0) { v.pos += 1.0; continue; }   // waits for its exact sample
                    const int i0 = (int) v.pos;
                    if (i0 >= len - 1) { v.on = false; break; }
                    const float fr2 = (float) (v.pos - i0);
                    const float l = sl[i0] + fr2 * (sl[i0 + 1] - sl[i0]);
                    const float r = srt[i0] + fr2 * (srt[i0 + 1] - srt[i0]);
                    L0[i] += l * v.gl;
                    if (R0 != nullptr) R0[i] += r * v.gr; else L0[i] += r * v.gr;
                    v.pos += v.inc;
                }
            }
        }
    }
    // a soft ceiling: many hits at once never clip
    float pk = 0.0f;
    for (int c = 0; c < buffer.getNumChannels(); ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < n; ++i)
        {
            const float x = d[i], ax = std::abs (x);
            d[i] = ax > 0.8f ? std::copysign (0.8f + 0.17f * std::tanh ((ax - 0.8f) / 0.17f), x) : x;
            pk = juce::jmax (pk, std::abs (d[i]));
        }
    }
    outputPeakDb = pk > 1.0e-5f ? juce::Decibels::gainToDecibels (pk) : -100.0f;

    midi.swapWith (out);
    absSample += n;
}

//==============================================================================
juce::File RollsProcessor::exportMidi() const
{
    const auto hits = currentHits();
    const auto s = settings();
    juce::MidiMessageSequence seq;
    const int tpq = 960;
    const int note = 36 + (int) param ("outnote");
    for (auto& h : hits)
    {
        const double t = h.beat * tpq;   // the human timing is in ms: written at 120 BPM (a few ticks)
        const double tt = juce::jmax (0.0, t + h.timeMs * 0.001 * 2.0 * tpq);
        const int vel = juce::jlimit (1, 127, (int) std::round (h.vel * 127.0f));
        seq.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) vel), tt);
        seq.addEvent (juce::MidiMessage::noteOff (1, note), tt + juce::jmax (20.0, rolls::divisionBeats (7) * tpq * 0.8));
    }
    seq.updateMatchedPairs();
    juce::MidiMessageSequence tempo;
    tempo.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0);
    juce::MidiFile mf; mf.setTicksPerQuarterNote (tpq); mf.addTrack (tempo); mf.addTrack (seq);
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Tchiskibidi").getChildFile ("Rolls");
    dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName ("Roll " + typeNames()[s.type].toLowerCase() + " " + lengthNames()[(int) param ("length")].toLowerCase()
                                                               + " " + juce::String ((int) s.seed % 1000) + ".mid"));
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (os.openedOk()) mf.writeTo (os);
    return f;
}

void RollsProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, dest);
}

void RollsProcessor::setStateInformation (const void* data, int size)
{
    if (auto x = getXmlFromBinary (data, size))
        if (x->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*x));
            const juce::File f (apvts.state.getProperty ("samplePath").toString());
            const int snd = (int) param ("sound");
            if (f.existsAsFile()) loadSample (f);
            if (auto* q = apvts.getParameter ("sound")) q->setValueNotifyingHost (q->convertTo0to1 ((float) snd));
            timerCallback();
        }
}

juce::AudioProcessorEditor* RollsProcessor::createEditor() { return new RollsEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RollsProcessor(); }
