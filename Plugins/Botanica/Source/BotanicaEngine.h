#pragma once

// Tchiskibidi STYLE Botanica: the sound engine.
// A small band that plays with the host tempo and follows the chords it is given:
// wood drums (kick, broken snare, wood clicks), a wobble bass, a kalimba, breath pads,
// nature (rain, drops, birds) and a glitch stutter on the whole output.
// Everything is synthesised (no samples) and allocation-free on the audio thread.

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <cstdint>
#include <vector>
#include <array>
#include <atomic>

namespace bot
{
static constexpr float kTwoPi = 6.283185307179586f;
static constexpr float kPi = 3.14159265358979f;

inline uint32_t hash32 (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
// stable "random" value in [0, 1) for a (bar, step) pair: the same bar always plays the same way
inline float rnd (long a, int b)
{
    return (float) (hash32 ((uint32_t) a * 2654435761u + (uint32_t) b * 40503u + 12345u) & 0xffffffu) / 16777216.0f;
}
inline float mtof (float m) { return 440.0f * std::exp2 ((m - 69.0f) / 12.0f); }
inline float wrap01 (float p) { return p >= 1.0f ? p - std::floor (p) : p; }

struct Noise
{
    uint32_t s = 22222u;
    float next() { s = s * 1664525u + 1013904223u; return (float) (s >> 8) / 8388608.0f - 1.0f; }
    float uni() { return 0.5f * (next() + 1.0f); }
};

// TPT state variable filter
struct SVF
{
    float ic1 = 0, ic2 = 0, k = 1, a1 = 1, a2 = 0, a3 = 0;
    struct Out { float lp, bp, hp; };
    void set (float fc, float q, float sr)
    {
        fc = juce::jlimit (10.0f, sr * 0.45f, fc);
        const float g = std::tan (kPi * fc / sr);
        k = 1.0f / juce::jmax (0.05f, q);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    Out tick (float x)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        return { v2, v1, x - k * v1 - v2 };
    }
    void reset() { ic1 = ic2 = 0; }
};

inline float decayCoef (float perSecond, float sr) { return std::exp (-perSecond / sr); }

// two damped sines: wood clicks, rain drops
struct Ping
{
    float f1 = 1000, f2 = 2000, p1 = 0, p2 = 0, e1 = 0, e2 = 0, c1 = 0, c2 = 0, m2 = 0.4f, v = 0;
    void trig (float f, float ratio, float d1, float d2, float mix2, float vel, float sr)
    {
        f1 = f; f2 = f * ratio; p1 = p2 = 0; e1 = e2 = 1;
        c1 = decayCoef (d1, sr); c2 = decayCoef (d2, sr); m2 = mix2; v = vel;
    }
    float tick (float isr)
    {
        if (e1 < 1.0e-4f) return 0.0f;
        p1 = wrap01 (p1 + f1 * isr); p2 = wrap01 (p2 + f2 * isr);
        const float s = (std::sin (kTwoPi * p1) * e1 + m2 * std::sin (kTwoPi * p2) * e2) * v;
        e1 *= c1; e2 *= c2;
        return s;
    }
};

struct Kick
{
    float ph = 0, e = 0, ce = 0, pe = 0, cpe = 0, ck = 0, cck = 0, v = 0;
    void trig (float vel, float sr)
    {
        v = vel; e = 1; pe = 1; ck = 1; ph = 0;
        ce = decayCoef (7.5f, sr); cpe = decayCoef (36.0f, sr); cck = decayCoef (420.0f, sr);
    }
    float tick (float isr)
    {
        if (e < 1.0e-4f) return 0.0f;
        const float f = 44.0f + 125.0f * pe;
        ph = wrap01 (ph + f * isr);
        float s = std::sin (kTwoPi * ph) * e;
        s += ck * 0.3f * std::sin (kTwoPi * wrap01 (ph * 7.0f));
        e *= ce; pe *= cpe; ck *= cck;
        return s * v;
    }
};

// wood body + noise, "broken" by a sample-and-hold when glitch is up
struct Snare
{
    Noise n; SVF bp;
    float ph = 0, eb = 0, cb = 0, en = 0, cn = 0, v = 0, crush = 0, hold = 0;
    int holdCnt = 0;
    void prepare (float sr) { bp.set (2100.0f, 0.9f, sr); bp.reset(); }
    void trig (float vel, float crushAmt, float sr)
    {
        v = vel; eb = 1; en = 1; ph = 0; crush = crushAmt;
        cb = decayCoef (24.0f, sr); cn = decayCoef (15.0f, sr);
    }
    float tick (float isr)
    {
        if (en < 1.0e-4f) return 0.0f;
        ph = wrap01 (ph + 195.0f * isr);
        float s = (std::sin (kTwoPi * ph) * eb * 0.7f + bp.tick (n.next()).bp * en * 1.5f) * v;
        eb *= cb; en *= cn;
        if (crush > 0.01f)
        {
            if (--holdCnt <= 0) { hold = std::round (s * 6.0f) / 6.0f; holdCnt = 1 + (int) (crush * 12.0f); }
            s = s * (1.0f - crush * 0.75f) + hold * crush * 0.75f;
        }
        return s;
    }
};

struct Bass
{
    SVF lp;
    float ph = 0, f = 55, tf = 55, env = 0, gate = 0, ca = 0, cr = 0, glide = 0, lfo = 0, lfoHz = 2;
    int filterCount = 0;
    void prepare (float sr)
    {
        ca = 1.0f - std::exp (-1.0f / (0.004f * sr));
        cr = 1.0f - std::exp (-1.0f / (0.06f * sr));
        glide = 1.0f - std::exp (-1.0f / (0.03f * sr));
        lp.reset(); lp.set (300.0f, 1.0f, sr);
        env = gate = 0;
    }
    void noteOn (float pitch, float rateHz)
    {
        tf = mtof (pitch);
        if (env < 0.02f) f = tf;
        gate = 1; lfoHz = rateHz; lfo = 0;
    }
    void noteOff() { gate = 0; }
    float tick (float sr, float isr, float depth)
    {
        if (gate == 0 && env < 1.0e-4f) return 0.0f;
        env += (gate - env) * (gate > env ? ca : cr);
        f += (tf - f) * glide;
        ph = wrap01 (ph + f * isr);
        lfo = wrap01 (lfo + lfoHz * isr);
        const float saw = 2.0f * ph - 1.0f;
        const float sq = ph < 0.5f ? 1.0f : -1.0f;
        if (--filterCount <= 0)
        {
            filterCount = 4;
            const float w = 0.5f - 0.5f * std::cos (kTwoPi * lfo);
            const float cut = 110.0f + 180.0f * (1.0f - depth) + (300.0f + 2700.0f * depth) * w * w;
            lp.set (cut, 1.6f + 3.0f * depth, sr);
        }
        float y = lp.tick (0.6f * saw + 0.3f * sq).lp;
        y += 0.75f * std::sin (kTwoPi * ph);
        return std::tanh (1.5f * y) * env * 0.75f;
    }
};

struct Tine
{
    Noise n;
    float p1 = 0, p2 = 0, f = 440, e1 = 0, e2 = 0, e3 = 0, c1 = 0, c2 = 0, c3 = 0, v = 0, pan = 0.5f;
    void trig (float pitch, float vel, float panIn, float sr)
    {
        f = mtof (pitch); p1 = p2 = 0; e1 = e2 = e3 = 1; v = vel; pan = panIn;
        c1 = decayCoef (2.3f, sr); c2 = decayCoef (12.0f, sr); c3 = decayCoef (110.0f, sr);
    }
    float tick (float isr)
    {
        if (e1 < 1.0e-4f) return 0.0f;
        p1 = wrap01 (p1 + f * isr); p2 = wrap01 (p2 + f * 5.42f * isr);
        const float s = std::sin (kTwoPi * p1) * e1 + 0.28f * std::sin (kTwoPi * p2) * e2 + 0.12f * n.next() * e3;
        e1 *= c1; e2 *= c2; e3 *= c3;
        return s * v;
    }
};

struct PadVoice
{
    Noise n; SVF br;
    float pa = 0, pb = 0, f = 220, tf = 220, glide = 0;
    int filterCount = 0;
    void prepare (float sr) { glide = 1.0f - std::exp (-1.0f / (0.35f * sr)); br.reset(); br.set (f * 2.0f, 5.0f, sr); }
    float tick (float sr, float isr)
    {
        f += (tf - f) * glide;
        pa = wrap01 (pa + f * isr); pb = wrap01 (pb + f * 1.0045f * isr);
        if (--filterCount <= 0) { filterCount = 64; br.set (f * 2.0f, 5.0f, sr); }
        const float tone = std::sin (kTwoPi * pa) + 0.6f * std::sin (kTwoPi * pb) + 0.15f * std::sin (kTwoPi * wrap01 (pa * 2.0f));
        return tone * 0.3f + br.tick (n.next()).bp * 0.9f;
    }
};

struct Bird
{
    float t = 10, ph = 0, f0 = 3000, f1 = 4500, v = 0;
    int chirps = 0;
    void trig (float a, float b, int count, float vel) { f0 = a; f1 = b; chirps = count; t = 0; ph = 0; v = vel; }
    float tick (float isr)
    {
        if (chirps <= 0) return 0.0f;
        const float dur = 0.075f, gap = 0.05f;
        float s = 0.0f;
        if (t < dur)
        {
            const float x = t / dur;
            const float fr = f0 + (f1 - f0) * x;
            ph = wrap01 (ph + fr * isr);
            const float am = 0.6f + 0.4f * std::sin (kTwoPi * 32.0f * t);
            s = std::sin (kTwoPi * ph) * std::sin (kPi * x) * am * v;
        }
        t += isr;
        if (t >= dur + gap) { t = 0; --chirps; }
        return s;
    }
};

// what the processor gives the engine about the chords
struct ChordSource
{
    virtual ~ChordSource() = default;
    // mask: 12 bits of pitch classes, root: 0..11
    virtual void chordAt (long step, int& mask, int& root) = 0;
};

struct Settings
{
    int dose = 1;                       // 0 une graine, 1 une pousse, 2 une forêt
    bool drums = true, bass = true, kalimba = true, souffle = true, glitchOn = true, nature = true;
    float mousse = 0.5f, glitch = 0.4f, wobble = 0.5f, volume = 0.8f;
};

class Engine
{
public:
    Settings settings;
    ChordSource* chords = nullptr;
    std::atomic<float> stutterFlash { 0.0f };   // read by the UI (1 when a stutter starts)
    std::atomic<float> level { 0.0f };          // output peak, for the UI

    void prepare (double sampleRate, int maxBlock)
    {
        sr = (float) sampleRate; isr = 1.0f / sr;
        block = juce::jmax (16, maxBlock);
        for (auto* b : { &dryL, &dryR, &sendL, &sendR }) b->assign ((size_t) block, 0.0f);
        stLen = (int) (sr * 4.0f);
        stL.assign ((size_t) stLen, 0.0f); stR.assign ((size_t) stLen, 0.0f);
        wpos = 0; stutRemaining = 0;
        snare.prepare (sr); bass.prepare (sr);
        for (auto& p : pad) p.prepare (sr);
        rainHp.reset(); rainLp.reset(); rainHp.set (1500.0f, 0.7f, sr); rainLp.set (7000.0f, 0.7f, sr);
        reverb.setSampleRate (sampleRate); reverb.reset();
        lastStep = -1000000; padEnv = 0; toneL = toneR = 0; volSm = settings.volume;
        padAttack = 1.0f - std::exp (-1.0f / (1.4f * sr));
        padRelease = 1.0f - std::exp (-1.0f / (0.8f * sr));
        updateReverb (true);
    }

    // n <= maxBlock. ppq = host position at the first sample (only used while playing)
    void process (float* outL, float* outR, int n, double ppq, double bpm, bool playing)
    {
        n = juce::jmin (n, block);
        bpm = juce::jlimit (40.0, 240.0, bpm);
        const float stepsPerSample = (float) (bpm / 60.0 * 4.0) * isr;
        stepSamples = sr / ((float) (bpm / 60.0 * 4.0));
        quarterHz = (float) (bpm / 60.0);
        updateReverb (false);

        if (! playing && wasPlaying) { bass.noteOff(); lastStep = -1000000; }
        wasPlaying = playing;
        const float padTarget = (playing && settings.souffle) ? padLevelForDose() : 0.0f;

        const float m = settings.mousse;
        const float natureLvl = (settings.nature && playing) ? (0.35f + 0.9f * m) : 0.0f;
        const double startPos = ppq * 4.0;

        for (int i = 0; i < n; ++i)
        {
            if (playing)
            {
                const double pos = startPos + (double) i * (double) stepsPerSample;
                const long s = (long) std::floor (pos);
                const float frac = (float) (pos - (double) s);
                if (s < lastStep) lastStep = s - 1;   // loop / jump back
                if (s > lastStep && ((s & 1) == 0 || frac >= swing)) { lastStep = s; onStep (s); }
                if (bassOff >= 0 && s >= bassOff && ((s & 1) == 0 || frac >= swing)) { bass.noteOff(); bassOff = -1; }
            }

            float dl = 0, dr = 0, sl = 0, sr2 = 0;
            // drums
            const float k = kick.tick (isr) * 0.95f;
            const float sn = snare.tick (isr) * 0.5f;
            const float ck = click.tick (isr) * 0.32f;
            dl += k + sn * 0.9f + ck * (1.0f - clickPan); dr += k + sn * 0.9f + ck * clickPan;
            sl += sn * 0.15f + ck * 0.25f; sr2 += sn * 0.15f + ck * 0.25f;
            // bass
            const float b = bass.tick (sr, isr, settings.wobble) * 0.62f;
            dl += b; dr += b;
            // kalimba
            for (auto& t : tines)
            {
                const float x = t.tick (isr) * 0.3f;
                dl += x * (1.0f - t.pan); dr += x * t.pan;
                sl += x * 0.5f * (1.0f - t.pan); sr2 += x * 0.5f * t.pan;
            }
            // breath pads
            padEnv += (padTarget - padEnv) * (padTarget > padEnv ? padAttack : padRelease);
            if (padEnv > 1.0e-4f)
            {
                for (size_t v = 0; v < pad.size(); ++v)
                {
                    const float x = pad[v].tick (sr, isr) * padEnv * 0.11f;
                    const float pn = (v & 1) ? 0.7f : 0.3f;
                    dl += x * (1.0f - pn); dr += x * pn;
                    sl += x * 0.6f * (1.0f - pn); sr2 += x * 0.6f * pn;
                }
            }
            // nature
            if (natureLvl > 0.0f)
            {
                rainPhase = wrap01 (rainPhase + 0.07f * isr);
                const float rainAmp = (0.6f + 0.4f * std::sin (kTwoPi * rainPhase)) * 0.03f * natureLvl;
                const float rn = rainLp.tick (rainHp.tick (noise.next()).hp).lp;
                const float rl = rn * rainAmp, rr = rainLp2Sample (rn) * rainAmp;
                if (noise.uni() < 4.0f * isr * natureLvl) { drop.trig (2400.0f + 2600.0f * noise.uni(), 1.47f, 140.0f, 320.0f, 0.3f, 0.12f, sr); dropPan = noise.uni(); }
                const float dp = drop.tick (isr) * natureLvl;
                const float bd = bird.tick (isr) * 0.07f * natureLvl;
                dl += rl + dp * (1.0f - dropPan) + bd * (1.0f - birdPan);
                dr += rr + dp * dropPan + bd * birdPan;
                sl += (rl + bd) * 0.7f; sr2 += (rr + bd) * 0.7f;
            }
            dryL[(size_t) i] = dl; dryR[(size_t) i] = dr; sendL[(size_t) i] = sl; sendR[(size_t) i] = sr2;
        }

        reverb.processStereo (sendL.data(), sendR.data(), n);

        // master: tone (mousse), stutter (glitch), volume, soft clip
        const float cut = 16000.0f - 9500.0f * m;
        const float a = 1.0f - std::exp (-kTwoPi * cut * isr);
        const float volTarget = settings.volume;
        const int fadeN = juce::jmax (8, (int) (0.002f * sr));
        float peak = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            float l = dryL[(size_t) i] + sendL[(size_t) i];
            float r = dryR[(size_t) i] + sendR[(size_t) i];
            toneL += (l - toneL) * a; toneR += (r - toneR) * a;
            l = toneL; r = toneR;
            stL[(size_t) wpos] = l; stR[(size_t) wpos] = r;
            if (stutRemaining > 0)
            {
                const int p = stutK % stutSeg;
                const int idx = (stutStart + p) % stLen;
                float fade = 1.0f;
                if (p < fadeN) fade = (float) p / (float) fadeN;
                else if (stutSeg - p < fadeN) fade = (float) (stutSeg - p) / (float) fadeN;
                float wl = stL[(size_t) idx] * fade, wr = stR[(size_t) idx] * fade;
                if (stutCrush > 0.01f)
                {
                    const float q = 4.0f + 28.0f * (1.0f - stutCrush);
                    wl = std::round (wl * q) / q; wr = std::round (wr * q) / q;
                }
                // short fade in/out of the whole stutter so it never clicks
                const float edge = juce::jmin (1.0f, (float) juce::jmin (stutK, stutRemaining) / (float) fadeN);
                l = l * (1.0f - edge) + wl * edge; r = r * (1.0f - edge) + wr * edge;
                ++stutK; --stutRemaining;
            }
            wpos = (wpos + 1) % stLen;
            volSm += (volTarget - volSm) * 0.0015f;
            l = std::tanh (l * volSm * 1.1f); r = std::tanh (r * volSm * 1.1f);
            outL[i] = l; outR[i] = r;
            peak = juce::jmax (peak, std::abs (l), std::abs (r));
        }
        level = peak;
    }

    long currentStep() const { return lastStep; }

private:
    float sr = 44100.0f, isr = 1.0f / 44100.0f, stepSamples = 5000.0f, quarterHz = 2.0f;
    int block = 512;
    const float swing = 0.16f;
    long lastStep = -1000000, bassOff = -1;
    bool wasPlaying = false;

    Kick kick; Snare snare; Ping click; float clickPan = 0.5f;
    Bass bass;
    std::array<Tine, 8> tines; int nextTine = 0;
    std::array<PadVoice, 4> pad; float padEnv = 0, padAttack = 0, padRelease = 0;
    Noise noise; SVF rainHp, rainLp; float rainPhase = 0, rainDelay = 0; Ping drop; float dropPan = 0.5f;
    Bird bird; float birdPan = 0.5f;
    juce::Reverb reverb; float lastMousse = -1.0f;
    std::vector<float> dryL, dryR, sendL, sendR;
    float toneL = 0, toneR = 0, volSm = 0.8f;
    // stutter
    std::vector<float> stL, stR;
    int stLen = 1, wpos = 0, stutStart = 0, stutSeg = 1, stutK = 0, stutRemaining = 0;
    float stutCrush = 0;

    // a slightly different signal on the right for a wide rain (one-pole delayed copy)
    float rainLp2Sample (float x) { const float y = rainDelay; rainDelay = x; return 0.8f * y + 0.2f * x; }

    float padLevelForDose() const { return settings.dose == 0 ? 0.5f : settings.dose == 1 ? 0.8f : 1.0f; }

    void updateReverb (bool force)
    {
        if (! force && std::abs (settings.mousse - lastMousse) < 0.005f) return;
        lastMousse = settings.mousse;
        juce::Reverb::Parameters p;
        p.roomSize = 0.4f + 0.35f * settings.mousse;
        p.damping = 0.6f;
        p.wetLevel = 0.35f + 0.45f * settings.mousse;
        p.dryLevel = 0.0f;
        p.width = 1.0f;
        reverb.setParameters (p);
    }

    static int bassPitchFor (int root) { return 33 + ((root - 9 + 12) % 12); }   // A1 .. G#2

    void onStep (long s)
    {
        const long bar = (long) std::floor ((double) s / 16.0);
        const int st = (int) (s - bar * 16);
        const int dose = settings.dose;

        int mask = 0, root = 0;
        if (chords != nullptr) chords->chordAt (s, mask, root);
        if (mask == 0) { mask = (1 << 0) | (1 << 3) | (1 << 7) | (1 << 10); root = 0; }   // Do m7
        int pcs[12]; int count = 0;
        for (int i = 0; i < 12; ++i) if (mask & (1 << ((root + i) % 12))) pcs[count++] = (root + i) % 12;

        // ---------------- drums ----------------
        if (settings.drums)
        {
            if (dose >= 1)
            {
                if (st == 0) kick.trig (0.95f, sr);
                if (st == 10) kick.trig (0.8f, sr);
                if (st == 7 && (dose == 2 || (bar & 1)) && rnd (bar, 7) < 0.6f) kick.trig (0.7f, sr);
                const float crush = settings.glitchOn ? 0.15f + 0.6f * settings.glitch : 0.0f;
                if (st == 4 || st == 12) snare.trig (0.9f, crush, sr);
                else if (dose == 2 && (st == 7 || st == 15) && rnd (bar, st + 30) < 0.45f) snare.trig (0.28f, crush, sr);
                else if ((bar & 3) == 3 && st >= 13) snare.trig (0.35f + 0.15f * (float) (st - 13), crush, sr);
            }
            bool hit = false; float vel = 0.0f;
            if ((st & 1) == 0)
            {
                const float p = dose == 0 ? 0.45f : 1.0f;
                if (rnd (bar, st + 50) < p) { hit = true; vel = (st % 4 == 2) ? 0.6f : 0.38f; }
            }
            else if (dose == 2 && rnd (bar, st + 60) < 0.35f) { hit = true; vel = 0.22f; }
            if (hit)
            {
                click.trig (1700.0f + 900.0f * rnd (bar, st + 70), 2.32f, 55.0f, 120.0f, 0.35f, vel, sr);
                clickPan = 0.3f + 0.4f * rnd (bar, st + 80);
            }
        }

        // ---------------- wobble bass ----------------
        if (settings.bass && dose >= 1)
        {
            struct N { int start, len, rate, up; };
            static const N calm[] = { { 0, 6, 2, 0 }, { 8, 4, 3, 0 }, { 12, 3, 4, 0 } };
            static const N busy[] = { { 0, 3, 2, 0 }, { 3, 3, 4, 0 }, { 6, 2, 3, 1 }, { 8, 4, 2, 0 }, { 12, 2, 4, 0 }, { 14, 2, 6, 1 } };
            const N* pat = dose == 2 ? busy : calm;
            const int count2 = dose == 2 ? 6 : 3;
            for (int i = 0; i < count2; ++i)
                if (pat[i].start == st)
                {
                    int rate = pat[i].rate;
                    if ((bar & 1) && i == count2 - 1) rate = 4;
                    bass.noteOn ((float) (bassPitchFor (root) + 12 * pat[i].up), quarterHz * (float) rate);
                    bassOff = s + pat[i].len;
                }
        }

        // ---------------- kalimba ----------------
        if (settings.kalimba)
        {
            float p = dose == 0 ? 0.28f : dose == 1 ? 0.45f : 0.7f;
            if (st & 1) p = dose == 2 ? p * 0.45f : 0.0f;
            if (rnd (bar * 7 + 3, st) < p)
            {
                const int pc = pcs[(int) (rnd (bar, st + 200) * (float) count) % count];
                int pitch = 72 + pc; if (pitch >= 84) pitch -= 12;
                if (rnd (bar, st + 300) < 0.2f) pitch += 12;
                tines[(size_t) nextTine].trig ((float) pitch, 0.35f + 0.4f * rnd (bar, st + 310), 0.2f + 0.6f * rnd (bar, st + 320), sr);
                nextTine = (nextTine + 1) % (int) tines.size();
            }
        }

        // ---------------- breath pads: follow the chord ----------------
        for (int v = 0; v < 4; ++v)
        {
            int pitch;
            if (v < count) { pitch = 60 + pcs[v]; if (pitch >= 72) pitch -= 12; }
            else pitch = 60 + root + 12 * ((v - count) % 2);
            pad[(size_t) v].tf = mtof ((float) pitch);
        }

        // ---------------- birds ----------------
        if (settings.nature && (st == 2 || st == 9) && rnd (bar, st + 400) < 0.2f + 0.35f * settings.mousse)
        {
            const float f0 = 2600.0f + 1800.0f * rnd (bar, st + 410);
            bird.trig (f0, f0 * (rnd (bar, st + 420) < 0.5f ? 1.5f : 0.7f), 2 + (int) (rnd (bar, st + 430) * 3.0f), 1.0f);
            birdPan = 0.15f + 0.7f * rnd (bar, st + 440);
        }

        // ---------------- glitch stutter ----------------
        if (settings.glitchOn && settings.glitch > 0.01f && stutRemaining <= 0)
        {
            const float doseScale = dose == 0 ? 0.4f : dose == 1 ? 0.8f : 1.2f;
            const float p = settings.glitch * doseScale * (st >= 12 ? 0.4f : 0.07f);
            if (rnd (bar, st + 500) < p)
            {
                stutSeg = juce::jmax (64, (int) (stepSamples * (rnd (bar, st + 510) < 0.5f ? 0.5f : 0.25f)));
                stutRemaining = (int) (stepSamples * (rnd (bar, st + 520) < 0.6f ? 1.0f : 2.0f));
                stutStart = (wpos - stutSeg + stLen) % stLen;
                stutK = 0;
                stutCrush = settings.glitch * 0.8f;
                stutterFlash = 1.0f;
            }
        }
    }
};
} // namespace bot
