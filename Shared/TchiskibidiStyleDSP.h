#pragma once

// Tchiskibidi STYLE plugins (Botanica, West Coast, R&B, Neo Soul, Trap): the sound building blocks.
// Everything is synthesised (no samples), allocation-free once prepared.

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <cstdint>
#include <vector>
#include <array>
#include <atomic>

namespace tstyle
{
static constexpr float kTwoPi = 6.283185307179586f;
static constexpr float kPi = 3.14159265358979f;

inline uint32_t hash32 (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
// stable "random" value in [0, 1) for (a, b): a given bar always plays the same way
inline float rnd (long a, int b)
{
    return (float) (hash32 ((uint32_t) a * 2654435761u + (uint32_t) b * 40503u + 12345u) & 0xffffffu) / 16777216.0f;
}
inline float mtof (float m) { return 440.0f * std::exp2 ((m - 69.0f) / 12.0f); }
inline float fastFloor (float x) { const float f = (float) (int) x; return f > x ? f - 1.0f : f; }
inline float wrap01 (float p) { return p >= 1.0f ? p - fastFloor (p) : p; }
inline float decayCoef (float perSecond, float sr) { return perSecond <= 0.0f ? 1.0f : std::exp (-perSecond / sr); }
// fast sin (2 pi ph) for any ph (polynomial, error < 2e-5): about 5x cheaper than std::sin
inline float sine (float ph)
{
    ph -= fastFloor (ph);
    float x = ph - 0.5f;
    if (x > 0.25f) x = 0.5f - x; else if (x < -0.25f) x = -0.5f - x;
    const float y = kTwoPi * x, y2 = y * y;
    return -y * (1.0f + y2 * (-1.0f / 6.0f + y2 * (1.0f / 120.0f + y2 * (-1.0f / 5040.0f + y2 * (1.0f / 362880.0f)))));
}

struct Noise
{
    uint32_t s = 22222u;
    explicit Noise (uint32_t seed = 22222u) : s (seed) {}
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
        if (! std::isfinite (ic1) || ! std::isfinite (ic2)) { ic1 = ic2 = 0; return { 0, 0, 0 }; }
        return { v2, v1, x - k * v1 - v2 };
    }
    void reset() { ic1 = ic2 = 0; }
};

// vowel formants (F1, F2, F3)
inline void vowel (float v, float& f1, float& f2, float& f3)
{
    // 0 a, 1 o, 2 u, 3 e, 4 i (continuous)
    static const float F[5][3] = { { 800, 1150, 2900 }, { 450, 800, 2830 }, { 325, 700, 2530 }, { 400, 1600, 2700 }, { 270, 2140, 2950 } };
    v = juce::jlimit (0.0f, 3.999f, v);
    const int i = (int) v; const float t = v - (float) i;
    f1 = F[i][0] + (F[i + 1][0] - F[i][0]) * t;
    f2 = F[i][1] + (F[i + 1][1] - F[i][1]) * t;
    f3 = F[i][2] + (F[i + 1][2] - F[i][2]) * t;
}

struct Formant
{
    SVF a, b, c; int count = 0;
    float tick (float x, float vow, float sr)
    {
        if (--count <= 0)
        {
            count = 32;
            float f1, f2, f3; vowel (vow, f1, f2, f3);
            a.set (f1, 9.0f, sr); b.set (f2, 11.0f, sr); c.set (f3, 12.0f, sr);
        }
        return a.tick (x).bp * 1.0f + b.tick (x).bp * 0.7f + c.tick (x).bp * 0.35f;
    }
    void reset() { a.reset(); b.reset(); c.reset(); count = 0; }
};

// two damped sines (clicks, drops, claves, triangles)
struct Ping
{
    float f1 = 1000, f2 = 2000, p1 = 0, p2 = 0, e1 = 0, e2 = 0, c1 = 0, c2 = 0, m2 = 0.4f, v = 0, glide = 1.0f;
    void trig (float f, float ratio, float d1, float d2, float mix2, float vel, float sr, float glidePerSec = 0.0f)
    {
        f1 = f; f2 = f * ratio; p1 = p2 = 0; e1 = e2 = 1;
        c1 = decayCoef (d1, sr); c2 = decayCoef (d2, sr); m2 = mix2; v = vel;
        glide = glidePerSec == 0.0f ? 1.0f : std::exp (glidePerSec / sr);
    }
    float tick (float isr)
    {
        if (e1 < 1.0e-4f && e2 < 1.0e-4f) return 0.0f;
        f1 = juce::jmin (f1 * glide, 18000.0f); f2 = juce::jmin (f2 * glide, 18000.0f);
        p1 = wrap01 (p1 + f1 * isr); p2 = wrap01 (p2 + f2 * isr);
        const float s = (sine (p1) * e1 + m2 * sine (p2) * e2) * v;
        e1 *= c1; e2 *= c2;
        return s;
    }
};

//==============================================================================
// Drums
struct KickP  { float f0, f1, pitchDecay, decay, click, drive; };
struct SnareP { int type; float body, tone, decay, noise; };   // type 0 snare, 1 clap, 2 rim, 3 wood
struct HatP   { int type; float tone, decay; };                // type 0 noise, 1 wood click, 2 shaker, 3 metal (808)

struct KickV
{
    KickP p { 160, 45, 36, 7.5f, 0.3f, 0 };
    float ph = 0, e = 0, ce = 0, pe = 0, cpe = 0, ck = 0, cck = 0, v = 0;
    void trig (const KickP& pp, float vel, float sr)
    {
        p = pp; v = vel; e = 1; pe = 1; ck = 1; ph = 0;
        ce = decayCoef (p.decay, sr); cpe = decayCoef (p.pitchDecay, sr); cck = decayCoef (420.0f, sr);
    }
    float env() const { return e; }
    float tick (float isr)
    {
        if (e < 1.0e-4f) return 0.0f;
        const float f = p.f1 + (p.f0 - p.f1) * pe;
        ph = wrap01 (ph + f * isr);
        float s = sine (ph) * e + ck * p.click * sine (wrap01 (ph * 7.0f));
        if (p.drive > 0.01f) { const float g = 1.0f + p.drive * 5.0f; s = std::tanh (s * g) / std::tanh (g); }
        e *= ce; pe *= cpe; ck *= cck;
        return s * v;
    }
};

struct SnareV
{
    SnareP p { 0, 190, 2100, 15, 1 };
    Noise n { 777u }; SVF bp, hp; Ping rim;
    float ph = 0, eb = 0, cb = 0, en = 0, cn = 0, v = 0, t = 0, crush = 0, hold = 0;
    int holdCnt = 0;
    void trig (const SnareP& pp, float vel, float crushAmt, float sr)
    {
        p = pp; v = vel; eb = 1; en = 1; ph = 0; t = 0; crush = crushAmt;
        cb = decayCoef (24.0f, sr); cn = decayCoef (p.decay, sr);
        bp.set (p.tone, p.type == 1 ? 1.4f : 0.9f, sr);
        hp.set (p.type == 1 ? 700.0f : 300.0f, 0.7f, sr);
        if (p.type == 2) rim.trig (p.tone, 1.73f, 60.0f, 110.0f, 0.5f, 1.0f, sr);
    }
    float tick (float isr)
    {
        if (en < 1.0e-4f && eb < 1.0e-4f) return 0.0f;
        float s = 0.0f;
        const float nz = n.next();
        switch (p.type)
        {
            case 1: // clap: three quick bursts, then a tail
            {
                const float tt = t * 1000.0f;
                float burst = 0.0f;
                for (int k = 0; k < 3; ++k) { const float d = tt - (float) k * 9.0f; if (d >= 0.0f && d < 9.0f) burst = juce::jmax (burst, std::exp (-d * 0.45f)); }
                s = hp.tick (bp.tick (nz).bp).hp * (burst * 1.6f + en * 0.9f);
                en *= cn; eb = 0;
                break;
            }
            case 2: // rim
                s = rim.tick (isr) + bp.tick (nz).bp * en * 0.4f;
                en *= cn; eb *= cb;
                if (rim.e1 < 1.0e-4f) eb = 0;
                break;
            default: // snare, wood
                ph = wrap01 (ph + p.body * isr);
                s = sine (ph) * eb * (p.type == 3 ? 0.8f : 0.6f) + bp.tick (nz).bp * en * 1.5f * p.noise;
                eb *= cb; en *= cn;
                break;
        }
        t += isr;
        s *= v;
        if (crush > 0.01f)
        {
            if (--holdCnt <= 0) { hold = std::round (s * 6.0f) / 6.0f; holdCnt = 1 + (int) (crush * 12.0f); }
            s = s * (1.0f - crush * 0.75f) + hold * crush * 0.75f;
        }
        return s;
    }
};

struct HatV
{
    HatP p { 0, 7000, 60 };
    Noise n { 991u }; SVF hp, bp; Ping wood;
    float e = 0, c = 0, v = 0, att = 0;
    std::array<float, 6> mph {};
    void trig (const HatP& pp, float vel, float decayMul, float sr)
    {
        p = pp; v = vel; e = 1; att = p.type == 2 ? 0.0f : 1.0f;
        c = decayCoef (p.decay / juce::jmax (0.05f, decayMul), sr);
        hp.set (p.tone, 0.7f, sr); bp.set (p.tone, 0.8f, sr);
        if (p.type == 1) wood.trig (p.tone, 2.32f, 55.0f, 120.0f, 0.35f, 1.0f, sr);
    }
    float tick (float isr)
    {
        if (e < 1.0e-4f) return 0.0f;
        float s = 0.0f;
        switch (p.type)
        {
            case 1: s = wood.tick (isr); if (wood.e1 < 1.0e-4f) e = 0; return s * v;
            case 2: att = juce::jmin (1.0f, att + 200.0f * isr); s = bp.tick (n.next()).bp * 1.6f * att; break;
            case 3:
            {
                static const float r[6] = { 1.0f, 1.342f, 1.2312f, 1.6532f, 1.9523f, 2.1523f };
                float sq = 0.0f;
                for (int k = 0; k < 6; ++k) { mph[(size_t) k] = wrap01 (mph[(size_t) k] + 330.0f * r[k] * isr); sq += mph[(size_t) k] < 0.5f ? 1.0f : -1.0f; }
                s = hp.tick (sq * 0.2f + n.next() * 0.25f).hp * 1.4f;
                break;
            }
            default: s = hp.tick (n.next()).hp; break;
        }
        s *= e * v; e *= c;
        return s;
    }
};

//==============================================================================
// Bass: 0 wobble, 1 moog glide, 2 round finger/pluck, 3 808, 4 reese (detuned saws), 5 slap, 6 FM drone
struct BassP { int mode; float cutoff, reso, envAmt, wobble, glide, drive, decay; };

struct BassV
{
    BassP p { 0, 300, 2, 0, 1, 0.03f, 0, 0 };
    SVF lp;
    float ph = 0, ph2 = 0, f = 55, tf = 55, env = 0, gate = 0, ca = 0, cr = 0, glideC = 0, lfo = 0, lfoHz = 2, fenv = 0, cfe = 0, dec = 1, cdec = 1, pitchEnv = 0, cpe = 0;
    int filterCount = 0;
    float sr = 44100;
    void prepare (float sampleRate) { sr = sampleRate; lp.reset(); env = gate = 0; }
    void noteOn (const BassP& pp, float pitch, float rateHz, float sampleRate)
    {
        p = pp; sr = sampleRate;
        tf = mtof (pitch);
        const bool legato = env > 0.05f && gate > 0.0f;
        if (! legato || p.glide <= 0.0f) f = tf;
        gate = 1; lfoHz = rateHz; lfo = 0; fenv = 1; dec = 1;
        ca = 1.0f - std::exp (-1.0f / ((p.mode == 2 ? 0.002f : 0.005f) * sr));
        cr = 1.0f - std::exp (-1.0f / ((p.mode == 3 ? 0.12f : 0.06f) * sr));
        glideC = 1.0f - std::exp (-1.0f / (juce::jmax (0.002f, p.glide) * sr));
        cfe = decayCoef (p.mode == 1 ? 6.0f : 10.0f, sr);
        cdec = decayCoef (p.decay, sr);
        if (p.mode == 3 && ! legato) { pitchEnv = 1; cpe = decayCoef (30.0f, sr); }
        if (! legato) ph = 0;
    }
    void noteOff() { gate = 0; }
    bool active() const { return env > 1.0e-4f || gate > 0.0f; }
    float tick (float isr, float extraDrive)
    {
        if (gate == 0 && env < 1.0e-4f) return 0.0f;
        env += (gate - env) * (gate > env ? ca : cr);
        f += (tf - f) * glideC;
        dec *= cdec; fenv *= cfe; pitchEnv *= cpe;
        const float fr = f * (1.0f + 0.9f * pitchEnv);
        ph = wrap01 (ph + fr * isr);
        float y = 0.0f;
        const float drive = p.drive + extraDrive;
        switch (p.mode)
        {
            case 3: // 808
                y = sine (ph);
                if (drive > 0.01f) { const float g = 1.0f + drive * 6.0f; y = std::tanh (y * g) / std::tanh (g) ; }
                return y * env * dec * 0.95f;
            case 2: // round finger bass
            {
                const float tri = 1.0f - 4.0f * std::abs (ph - 0.5f);
                if (--filterCount <= 0) { filterCount = 8; lp.set (p.cutoff * (1.0f + 3.0f * fenv), 0.8f, sr); }
                y = lp.tick (0.7f * tri + 0.3f * (2.0f * ph - 1.0f)).lp + 0.6f * sine (ph);
                return std::tanh (1.3f * y * (1.0f + drive)) * env * dec * 0.8f;
            }
            case 5: // slap: bright attack and a "pop"
            {
                const float tri = 1.0f - 4.0f * std::abs (ph - 0.5f);
                if (--filterCount <= 0) { filterCount = 8; lp.set (p.cutoff * (1.0f + 7.0f * fenv), 1.2f, sr); }
                y = lp.tick (0.6f * tri + 0.4f * (2.0f * ph - 1.0f)).lp + 0.55f * sine (ph) + 0.5f * sine (wrap01 (ph * 2.0f)) * fenv * fenv;
                return std::tanh (1.4f * y * (1.0f + drive)) * env * dec * 0.8f;
            }
            case 6: // FM drone
            {
                ph2 = wrap01 (ph2 + fr * 1.5f * isr);
                lfo = wrap01 (lfo + 0.3f * isr);
                const float idx = 1.2f + p.envAmt * (0.5f + 0.5f * sine (lfo));
                y = sine (ph + idx * sine (ph2) * (1.0f / kTwoPi));
                return std::tanh (1.2f * y * (1.0f + drive)) * env * dec * 0.7f;
            }
            case 4: // reese
            {
                ph2 = wrap01 (ph2 + fr * 1.012f * isr);
                if (--filterCount <= 0) { filterCount = 8; lp.set (p.cutoff * (1.0f + p.envAmt * fenv), p.reso, sr); }
                y = lp.tick ((2.0f * ph - 1.0f) + (2.0f * ph2 - 1.0f)).lp * 0.5f + 0.5f * sine (ph);
                return std::tanh (1.6f * y * (1.0f + drive)) * env * dec * 0.75f;
            }
            default: // 0 wobble, 1 moog
            {
                lfo = wrap01 (lfo + lfoHz * isr);
                if (--filterCount <= 0)
                {
                    filterCount = 4;
                    float cut;
                    if (p.mode == 0)
                    {
                        const float w = 0.5f - 0.5f * std::cos (kTwoPi * lfo);
                        cut = p.cutoff * (1.0f - 0.5f * p.wobble) + (300.0f + 2700.0f * p.wobble) * w * w;
                    }
                    else cut = p.cutoff * (1.0f + p.envAmt * fenv);
                    lp.set (cut, p.reso + (p.mode == 0 ? 3.0f * p.wobble : 0.0f), sr);
                }
                const float saw = 2.0f * ph - 1.0f, sq = ph < 0.5f ? 1.0f : -1.0f;
                y = lp.tick (0.6f * saw + 0.3f * sq).lp + 0.7f * sine (ph);
                return std::tanh (1.5f * y * (1.0f + drive)) * env * dec * 0.75f;
            }
        }
    }
};

//==============================================================================
// Keys (poly): 0 kalimba, 1 rhodes, 2 pluck (Karplus), 3 bell, 4 organ, 5 piano, 6 clavi, 7 marimba, 8 wurli,
//              9 steel pan, 10 music box, 11 brass section, 12 funk guitar, 13 vibraphone
struct KeysP { int model; float decay, bright; };

struct KeyV
{
    KeysP p { 0, 2.3f, 0.5f };
    Noise n { 4242u };
    SVF f1;
    std::vector<float> ks; int ksLen = 1, ksPos = 0, fc = 0; float ksLast = 0, srate = 44100.0f;
    float ph = 0, pm = 0, ph2 = 0, ph3 = 0, f = 440, e1 = 0, e2 = 0, e3 = 0, c1 = 0, c2 = 0, c3 = 0, v = 0, pan = 0.5f, gate = 0, rel = 0, relC = 0, t = 0;
    void prepare (float sr) { ks.assign ((size_t) (sr / 30.0f) + 4, 0.0f); }
    bool active() const { return e1 > 1.0e-4f; }
    void trig (const KeysP& pp, float pitch, float vel, float panIn, float sr)
    {
        srate = sr;
        p = pp; f = mtof (pitch); v = vel; pan = panIn; gate = 1; rel = 1; t = 0;
        ph = pm = ph2 = ph3 = 0; e1 = e2 = e3 = 1;
        relC = decayCoef (p.model == 4 || p.model == 11 ? 14.0f : p.model == 12 ? 40.0f : 6.0f, sr);
        c1 = decayCoef (p.decay, sr);
        c2 = decayCoef (p.model == 1 || p.model == 8 ? 5.0f : p.model == 3 || p.model == 13 ? 3.0f : p.model == 11 ? 7.0f : 12.0f, sr);
        c3 = decayCoef (110.0f, sr);
        if ((p.model == 2 || p.model == 12) && ! ks.empty())
        {
            ksLen = juce::jlimit (2, (int) ks.size() - 1, (int) std::round (sr / f));
            for (int i = 0; i < ksLen; ++i) ks[(size_t) i] = n.next() * (0.5f + 0.5f * p.bright);
            ksPos = 0; ksLast = 0;
        }
        if (p.model == 6) f1.set (f * (2.0f + 6.0f * p.bright), 4.0f, sr);
        if (p.model == 12) f1.set (900.0f + 1600.0f * p.bright, 2.5f, sr);
        if (p.model == 11) { f1.reset(); fc = 0; }
    }
    void release() { gate = 0; }
    float tick (float isr)
    {
        if (e1 < 1.0e-4f) return 0.0f;
        if (gate == 0) rel *= relC;
        float s = 0.0f;
        switch (p.model)
        {
            case 1: case 8: // rhodes / wurli: FM, the index falls with time
            {
                pm = wrap01 (pm + f * isr);
                const float idx = (p.model == 8 ? 2.2f : 1.4f) * (0.3f + 0.7f * p.bright) * e2;
                ph = wrap01 (ph + f * isr);
                s = sine (ph + idx * sine (pm) * (1.0f / kTwoPi)) + (p.model == 1 ? 0.12f * sine (wrap01 (ph * 14.0f)) * e3 * 3.0f : 0.0f);
                break;
            }
            case 2: // Karplus-Strong pluck
            {
                const float x = ks[(size_t) ksPos];
                const int nx = (ksPos + 1) % ksLen;
                const float damp = 0.45f + 0.04f * p.bright;
                ks[(size_t) ksPos] = (x * damp + ks[(size_t) nx] * (1.0f - damp)) * 0.998f;
                ksPos = nx;
                s = x * 3.0f;
                break;
            }
            case 3: // bell
                pm = wrap01 (pm + f * 3.5f * isr);
                ph = wrap01 (ph + f * isr);
                s = sine (ph + 2.5f * e2 * sine (pm) * (1.0f / kTwoPi));
                break;
            case 4: // organ
                ph = wrap01 (ph + f * isr);
                s = sine (ph) + 0.5f * sine (wrap01 (ph * 2.0f)) + 0.3f * sine (wrap01 (ph * 3.0f)) * p.bright + 0.15f * sine (wrap01 (ph * 4.0f));
                s *= 0.55f * (0.85f + 0.15f * sine (6.0f * t)) * juce::jmin (1.0f, t * 200.0f);
                e1 = juce::jmax (e1, 0.9f);   // sustains while held
                break;
            case 5: // piano-ish
                ph = wrap01 (ph + f * isr);
                s = sine (ph) + 0.45f * sine (wrap01 (ph * 2.001f)) * e2 + 0.25f * sine (wrap01 (ph * 3.003f)) * e2 * p.bright + 0.12f * sine (wrap01 (ph * 4.006f)) * e3 * 4.0f;
                break;
            case 6: // clavi: bright pulse through a resonant filter
            {
                ph = wrap01 (ph + f * isr);
                const float pulse = ph < 0.25f ? 1.0f : -0.33f;
                s = f1.tick (pulse).bp * 1.4f + pulse * 0.15f;
                break;
            }
            case 9: // steel pan
                ph = wrap01 (ph + f * isr);
                s = sine (ph) + 0.5f * sine (wrap01 (ph * 2.0f)) * e2 + 0.3f * sine (wrap01 (ph * 3.02f)) * e2 + 0.08f * n.next() * e3;
                break;
            case 10: // music box
                ph = wrap01 (ph + f * isr);
                s = 0.8f * sine (wrap01 (ph * 2.0f)) + 0.3f * sine (wrap01 (ph * 5.0f)) * e2 + 0.15f * sine (wrap01 (ph * 8.1f)) * e3;
                break;
            case 11: // brass section: detuned saws, the filter opens on the attack
            {
                ph = wrap01 (ph + f * isr); ph2 = wrap01 (ph2 + f * 1.006f * isr); ph3 = wrap01 (ph3 + f * 0.995f * isr);
                if (--fc <= 0) { fc = 16; f1.set (f * (1.8f + 7.0f * p.bright * (0.35f + 0.65f * e2)), 0.9f, srate); }
                const float saw = (2.0f * ph - 1.0f) + (2.0f * ph2 - 1.0f) + (2.0f * ph3 - 1.0f);
                s = f1.tick (saw * 0.45f).lp * juce::jmin (1.0f, t * 40.0f);
                e1 = juce::jmax (e1, 0.9f);
                break;
            }
            case 12: // funk guitar: muted pluck through a wah-like band-pass
            {
                const float x = ks[(size_t) ksPos];
                const int nx = (ksPos + 1) % ksLen;
                ks[(size_t) ksPos] = (x * 0.5f + ks[(size_t) nx] * 0.5f) * 0.997f;
                ksPos = nx;
                s = f1.tick (x * 4.0f).bp * 1.2f + x * 0.8f;
                break;
            }
            case 13: // vibraphone
                pm = wrap01 (pm + f * 4.0f * isr);
                ph = wrap01 (ph + f * isr);
                s = sine (ph + 0.5f * e2 * sine (pm) * (1.0f / kTwoPi)) * (0.8f + 0.2f * sine (5.5f * t));
                break;
            case 7: // marimba
                ph = wrap01 (ph + f * isr); ph2 = wrap01 (ph2 + f * 4.0f * isr);
                s = sine (ph) + 0.35f * sine (ph2) * e2 + 0.1f * n.next() * e3;
                break;
            default: // kalimba
                ph = wrap01 (ph + f * isr); ph2 = wrap01 (ph2 + f * 5.42f * isr);
                s = sine (ph) + 0.28f * sine (ph2) * e2 + 0.12f * n.next() * e3;
                break;
        }
        t += isr;
        e1 *= c1; e2 *= c2; e3 *= c3;
        return s * e1 * rel * v;
    }
};

//==============================================================================
// Pads (4 voices follow the chord): 0 breath, 1 strings, 2 choir, 3 organ, 4 dark square, 5 warm synth, 6 glass, 7 drone
struct PadV
{
    Noise n { 5150u }; SVF br, lp; Formant fo;
    float pa = 0, pb = 0, pc = 0, f = 220, tf = 220, glide = 0, tt = 0;
    int filterCount = 0;
    void prepare (float sr) { glide = 1.0f - std::exp (-1.0f / (0.35f * sr)); br.reset(); lp.reset(); fo.reset(); }
    float tick (int model, float bright, float sr, float isr)
    {
        f += (tf - f) * glide;
        pa = wrap01 (pa + f * isr); pb = wrap01 (pb + f * 1.0045f * isr); pc = wrap01 (pc + f * 0.9962f * isr);
        if (--filterCount <= 0)
        {
            filterCount = 64;
            br.set (f * 2.0f, 5.0f, sr);
            lp.set (model == 4 ? 600.0f + 1400.0f * bright : 900.0f + 5000.0f * bright, 0.8f, sr);
        }
        switch (model)
        {
            case 1: { const float saw = (2.0f * pa - 1.0f) + (2.0f * pb - 1.0f) + (2.0f * pc - 1.0f); return lp.tick (saw * 0.35f).lp; }
            case 2: { const float saw = (2.0f * pa - 1.0f) + (2.0f * pb - 1.0f); return fo.tick (saw * 0.5f, 0.3f, sr) * 1.3f; }
            case 3: return (sine (pa) + 0.5f * sine (wrap01 (pa * 2.0f)) + 0.25f * sine (wrap01 (pb * 3.0f))) * 0.4f;
            case 4: { const float sq = (pa < 0.5f ? 1.0f : -1.0f) + (pb < 0.5f ? 1.0f : -1.0f); return lp.tick (sq * 0.3f).lp; }
            case 5: { const float x = (2.0f * pa - 1.0f) + (1.0f - 4.0f * std::abs (pb - 0.5f)); return lp.tick (x * 0.4f).lp; }
            case 6: return (sine (pa) + 0.6f * sine (wrap01 (pb * 2.0f)) + 0.3f * sine (wrap01 (pc * 5.0f))) * 0.3f;
            case 7:
            {
                tt += isr;
                if (filterCount == 64) lp.set (250.0f + 900.0f * bright * (0.5f + 0.5f * std::sin (0.4f * tt)), 2.0f, sr);
                return (sine (pa) + sine (pb) + 0.6f * sine (wrap01 (pc * 0.5f))) * 0.22f + lp.tick (n.next()).lp * 0.6f;
            }
            default:
            {
                const float tone = sine (pa) + 0.6f * sine (pb) + 0.15f * sine (wrap01 (pa * 2.0f));
                return tone * 0.3f + br.tick (n.next()).bp * 0.9f;
            }
        }
    }
};

//==============================================================================
// Percussion: 0 shaker, 1 tambourine, 2 conga, 3 bongo, 4 finger snap, 5 clave/rim, 6 metal/cowbell, 7 seeds, 8 triangle, 9 claps, 10 rainstick,
//             11 strange objects (inharmonic), 12 808 cowbell
struct PercV
{
    Noise n { 31337u }; SVF bp, hp; Ping ping, ping2;
    int model = 0;
    float e = 0, c = 0, v = 0, ph = 0, ph2 = 0, f = 200, pe = 0, cpe = 0, att = 0, t = 0, pan = 0.5f;
    void trig (int m, float vel, float tone, float panIn, float sr)
    {
        model = m; v = vel; e = 1; t = 0; att = 0; pan = panIn;
        switch (m)
        {
            case 0: c = decayCoef (32.0f, sr); bp.set (6500.0f * tone, 0.8f, sr); break;
            case 1: c = decayCoef (14.0f, sr); hp.set (6000.0f, 0.7f, sr);
                    ping.trig (5200.0f * tone, 1.41f, 40.0f, 50.0f, 0.6f, 0.35f, sr); ping2.trig (7300.0f * tone, 1.2f, 45.0f, 60.0f, 0.5f, 0.3f, sr); break;
            case 2: case 3: f = (m == 2 ? 210.0f : 390.0f) * tone; ph = 0; pe = 1; cpe = decayCoef (40.0f, sr); c = decayCoef (m == 2 ? 11.0f : 16.0f, sr); bp.set (2500.0f, 1.0f, sr); break;
            case 4: c = decayCoef (60.0f, sr); bp.set (2400.0f * tone, 1.6f, sr); break;
            case 5: ping.trig (2500.0f * tone, 1.71f, 70.0f, 120.0f, 0.4f, 1.0f, sr); c = decayCoef (60.0f, sr); break;
            case 6: ping.trig (560.0f * tone, 1.48f, 14.0f, 22.0f, 0.8f, 1.0f, sr); c = decayCoef (14.0f, sr); break;
            case 7: c = decayCoef (22.0f, sr); bp.set (4200.0f * tone, 1.2f, sr); break;
            case 8: ping.trig (3800.0f * tone, 2.76f, 4.0f, 9.0f, 0.4f, 1.0f, sr); c = decayCoef (4.0f, sr); break;
            case 9: c = decayCoef (18.0f, sr); bp.set (1300.0f * tone, 1.3f, sr); break;
            case 10: c = decayCoef (2.5f, sr); bp.set (5200.0f * tone, 1.0f, sr); break;
            case 11: ping.trig ((300.0f + 1700.0f * n.uni()) * tone, 1.3f + 2.4f * n.uni(), 20.0f + 40.0f * n.uni(), 30.0f + 60.0f * n.uni(), 0.7f, 1.0f, sr); c = decayCoef (20.0f, sr); break;
            case 12: ph = ph2 = 0; c = decayCoef (11.0f, sr); bp.set (2600.0f * tone, 1.2f, sr); break;
            default: c = decayCoef (30.0f, sr); break;
        }
    }
    float tick (float isr)
    {
        if (e < 1.0e-4f) return 0.0f;
        float s = 0.0f;
        switch (model)
        {
            case 0: att = juce::jmin (1.0f, att + 250.0f * isr); s = bp.tick (n.next()).bp * 1.6f * att; break;
            case 1: s = hp.tick (n.next()).hp * 0.6f + ping.tick (isr) + ping2.tick (isr); break;
            case 2: case 3:
            {
                ph = wrap01 (ph + f * (1.0f + 0.3f * pe) * isr);
                s = sine (ph) + bp.tick (n.next()).bp * pe * 0.8f;
                pe *= cpe;
                break;
            }
            case 4: s = bp.tick (n.next()).bp * 2.2f * (t < 0.002f ? 1.5f : 1.0f); break;
            case 5: case 6: case 8: case 11: s = ping.tick (isr); if (ping.e1 < 1.0e-4f) e = 0; return s * v;
            case 12: ph = wrap01 (ph + 540.0f * isr); ph2 = wrap01 (ph2 + 800.0f * isr); s = bp.tick ((ph < 0.5f ? 1.0f : -1.0f) + (ph2 < 0.5f ? 1.0f : -1.0f)).bp * 1.2f; break;
            case 7: { const float g = n.uni() < 0.25f ? n.next() : 0.0f; s = bp.tick (g * 3.0f).bp * 1.8f; break; }
            case 9:
            {
                const float tt = t * 1000.0f; float burst = 0.0f;
                for (int k = 0; k < 3; ++k) { const float d = tt - (float) k * 8.0f; if (d >= 0.0f && d < 8.0f) burst = juce::jmax (burst, std::exp (-d * 0.5f)); }
                s = bp.tick (n.next()).bp * (burst * 1.8f + e * 0.6f);
                break;
            }
            case 10: { const float g = n.uni() < 0.08f ? n.next() : 0.0f; att = juce::jmin (1.0f, att + 3.0f * isr); s = bp.tick (g * 3.0f).bp * 1.4f * att; break; }
            default: break;
        }
        t += isr;
        s *= e * v; e *= c;
        return s;
    }
};

//==============================================================================
// Lead / melodic voice (mono): 0 whistle, 1 talkbox, 2 square lead, 3 moog lead, 4 flute, 5 vocal "ooh", 6 vocal "aah", 7 brass lead, 8 bent sine
struct LeadV
{
    Noise n { 8080u }; SVF lp; Formant fo;
    int model = 0;
    float ph = 0, f = 440, tf = 440, glideC = 0, env = 0, gate = 0, ca = 0, cr = 0, t = 0, vow = 0, v = 0.8f, swell = 0, drift = 0;
    int filterCount = 0;
    bool reverse = false;
    void prepare (float) { lp.reset(); fo.reset(); env = gate = 0; }
    void noteOn (int m, float pitch, float vel, float glideSec, float sr, bool reverseSwell = false)
    {
        model = m; tf = mtof (pitch); v = vel; reverse = reverseSwell;
        if (env < 0.02f) f = tf;
        gate = 1; t = 0;
        glideC = 1.0f - std::exp (-1.0f / (juce::jmax (0.003f, glideSec) * sr));
        const float a = reverse ? 0.35f : (m == 4 ? 0.04f : m >= 5 ? 0.015f : 0.01f);
        ca = 1.0f - std::exp (-1.0f / (a * sr));
        cr = 1.0f - std::exp (-1.0f / ((reverse ? 0.01f : m == 0 ? 0.08f : 0.12f) * sr));
        vow = m == 6 ? 0.0f : 1.6f;
    }
    void noteOff() { gate = 0; }
    float tick (float sr, float isr, float wahAmt)
    {
        if (gate == 0 && env < 1.0e-4f) return 0.0f;
        env += (gate - env) * (gate > env ? ca : cr);
        f += (tf - f) * glideC;
        const float vib = 1.0f + (t > 0.25f ? 0.006f * sine (5.5f * t) : 0.0f);
        ph = wrap01 (ph + f * vib * isr);
        t += isr;
        float s = 0.0f;
        switch (model)
        {
            case 0: s = sine (ph) * 0.8f + 0.05f * n.next() * env; break;                                      // whistle
            case 1: { const float saw = 2.0f * ph - 1.0f; const float vv = 0.5f + 1.8f * (0.5f + 0.5f * sine (2.0f * t)) * (0.4f + wahAmt);
                      s = fo.tick (saw, vv, sr) * 1.2f; break; }                                                // talkbox
            case 2: { const float sq = ph < 0.5f ? 1.0f : -1.0f;
                      if (--filterCount <= 0) { filterCount = 16; lp.set (2500.0f + 2000.0f * wahAmt, 1.0f, sr); }
                      s = lp.tick (sq * 0.5f).lp; break; }
            case 3: { const float saw = 2.0f * ph - 1.0f;
                      if (--filterCount <= 0) { filterCount = 16; lp.set (900.0f + 2500.0f * env + 1500.0f * wahAmt, 3.0f, sr); }
                      s = lp.tick (saw * 0.6f).lp; break; }
            case 4: s = sine (ph) * 0.7f + 0.12f * sine (wrap01 (ph * 2.0f)) + 0.1f * n.next(); break;           // flute
            case 7: { const float saw = 2.0f * ph - 1.0f; s = fo.tick (saw * 0.6f, 0.15f, sr) * 1.1f + saw * 0.12f; break; }   // brass
            case 8: { drift = juce::jlimit (-0.06f, 0.06f, drift + n.next() * 0.0004f); ph = wrap01 (ph + f * drift * isr); s = sine (ph) * 0.8f; break; }
            default: { const float saw = 2.0f * ph - 1.0f + 0.3f * (ph < 0.5f ? 1.0f : -1.0f);
                       s = fo.tick (saw * 0.6f, vow, sr) * 1.4f; break; }                                      // voices
        }
        return s * env * v;
    }
};

//==============================================================================
// Ambiences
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
            ph = wrap01 (ph + (f0 + (f1 - f0) * x) * isr);
            s = sine (ph) * sine (0.5f * x) * (0.6f + 0.4f * sine (32.0f * t)) * v;
        }
        t += isr;
        if (t >= dur + gap) { t = 0; --chirps; }
        return s;
    }
};

// long noise sweeps: risers, reverse cymbals, impacts, sirens, cricket chirps
struct SweepV
{
    Noise n { 6060u }; SVF bp;
    int kind = 0;   // 0 riser, 1 reverse, 2 impact, 3 siren, 4 crickets, 5 frog
    float t = 0, dur = 1, v = 0, ph = 0;
    bool on = false;
    int filterCount = 0;
    void trig (int k, float durationSec, float vel) { kind = k; dur = juce::jmax (0.05f, durationSec); v = vel; t = 0; on = true; ph = 0; bp.reset(); }
    float tick (float sr, float isr)
    {
        if (! on) return 0.0f;
        const float x = t / dur;
        if (x >= 1.0f) { on = false; return 0.0f; }
        float s = 0.0f;
        switch (kind)
        {
            case 0: if (--filterCount <= 0) { filterCount = 32; bp.set (300.0f + 7000.0f * x * x, 3.0f, sr); } s = bp.tick (n.next()).bp * x * x * 2.0f; break;
            case 1: if (--filterCount <= 0) { filterCount = 32; bp.set (9000.0f, 0.6f, sr); } s = bp.tick (n.next()).bp * std::pow (x, 3.0f) * 2.5f; break;
            case 2: ph = wrap01 (ph + (40.0f + 60.0f * std::exp (-t * 12.0f)) * isr); s = sine (ph) * std::exp (-t * 2.2f) * 1.2f + n.next() * std::exp (-t * 30.0f) * 0.5f; break;
            case 3: ph = wrap01 (ph + (700.0f + 500.0f * sine (1.2f * t)) * isr); s = sine (ph) * sine (0.5f * x) * 0.5f; break;
            case 4: ph = wrap01 (ph + 4600.0f * isr); s = sine (ph) * (sine (30.0f * t) > 0.3f ? 1.0f : 0.0f) * sine (0.5f * x) * 0.35f; break;
            case 5: ph = wrap01 (ph + (140.0f + 60.0f * sine (18.0f * t)) * isr); s = (ph < 0.3f ? 1.0f : -0.4f) * sine (0.5f * x) * 0.3f; break;
            default: break;
        }
        t += isr;
        return s * v;
    }
};
} // namespace tstyle

namespace tstyle
{
//==============================================================================
// Granulator: cuts the recent sound into little grains and scatters them
// (positions in the past, pitch jumps, reverse), Hann-windowed.
struct Granulator
{
    struct Grain { float pos = 0, inc = 1, len = 1, age = 0, pan = 0.5f, amp = 1; bool on = false; };
    std::vector<float> bl, br; int len = 1, w = 0;
    std::array<Grain, 32> grains {};
    Noise n { 9090u };
    float sr = 44100.0f, spawnAcc = 0.0f;
    void prepare (float sampleRate) { sr = sampleRate; len = (int) (sr * 3.0f); bl.assign ((size_t) len, 0.0f); br.assign ((size_t) len, 0.0f); w = 0; spawnAcc = 0; for (auto& g : grains) g.on = false; }
    // density 0..1, size 0..1, pitchSpread 0..1, reverse 0..1
    void tick (float inL, float inR, float& outL, float& outR, float density, float size, float pitchSpread, float reverse)
    {
        bl[(size_t) w] = inL; br[(size_t) w] = inR;
        spawnAcc += (4.0f + 70.0f * density) / sr;
        while (spawnAcc >= 1.0f)
        {
            spawnAcc -= 1.0f;
            for (auto& g : grains)
                if (! g.on)
                {
                    g.on = true; g.age = 0;
                    g.len = sr * (0.02f + 0.22f * size * (0.5f + n.uni()));
                    static const float stp[] = { 0.0f, 0.0f, 12.0f, -12.0f, 7.0f, 5.0f, 19.0f, -5.0f };
                    const float semis = n.uni() < pitchSpread ? stp[(int) (n.uni() * 7.99f)] : 0.0f;
                    g.inc = std::exp2 (semis / 12.0f) * (n.uni() < reverse ? -1.0f : 1.0f);
                    const float back = sr * (0.05f + 1.6f * n.uni());
                    g.pos = (float) w - back - (g.inc > 0 ? g.len * g.inc : 0.0f);
                    g.pan = n.uni(); g.amp = 0.6f + 0.4f * n.uni();
                    break;
                }
        }
        float l = 0, r = 0;
        for (auto& g : grains)
        {
            if (! g.on) continue;
            const float x = g.age / g.len;
            if (x >= 1.0f) { g.on = false; continue; }
            const float win = 0.5f - 0.5f * std::cos (kTwoPi * x);
            float rp = g.pos;
            while (rp < 0) rp += (float) len;
            while (rp >= (float) len) rp -= (float) len;
            const int i0 = (int) rp; const float t = rp - (float) i0; const int i1 = (i0 + 1) % len;
            const float a = bl[(size_t) i0] * (1 - t) + bl[(size_t) i1] * t, b = br[(size_t) i0] * (1 - t) + br[(size_t) i1] * t;
            const float m = (a + b) * 0.5f * win * g.amp;
            l += m * (1.0f - g.pan); r += m * g.pan;
            g.pos += g.inc; g.age += 1.0f;
        }
        w = (w + 1) % len;
        outL = l * 0.7f; outR = r * 0.7f;
    }
};
} // namespace tstyle
