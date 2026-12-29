#pragma once

// The roll generator (no JUCE): from the settings and a seed, the list of hits of one roll.
// Same settings + same seed = same roll, so the grid, the sound, the MIDI and the export always agree.

#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace rolls
{
enum Type { triplets = 0, burst, fall, rise, trap, randomType };

struct Settings
{
    int type = trap;
    double lengthBeats = 1.0;      // 0.5, 1, 2, 4
    int division = 2;              // 0 1/8, 1 1/8T, 2 1/16, 3 1/16T, 4 1/32, 5 1/32T, 6 1/64, 7 1/64T
    double accel = 0.0;            // -1 slows down .. +1 speeds up
    int velCurve = 1;              // 0 flat, 1 rises, 2 falls, 3 accents
    double velDepth = 0.7;         // how much the curve moves the velocity
    double pitch = 0.0;            // semitones reached at the end of the roll (-12..+12)
    int panMode = 0;               // 0 fixed, 1 alternate, 2 sweep
    double panWidth = 0.5;
    double humanTime = 0.0;        // 0..1 (up to +-10 ms)
    double humanVel = 0.0;         // 0..1
    uint32_t seed = 1;
};

struct Hit
{
    double beat;      // from the start of the roll, in beats (quarter notes)
    float vel;        // 0..1
    float pitch;      // semitones
    float pan;        // -1..1
    double timeMs;    // humanised offset, milliseconds
};

inline double divisionBeats (int d)
{
    static const double b[] = { 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 1.0 / 12.0, 0.0625, 1.0 / 24.0 };
    return b[std::clamp (d, 0, 7)];
}
inline bool isTriplet (int d) { return (d & 1) == 1; }

struct Rng
{
    uint32_t s;
    explicit Rng (uint32_t seed) : s (seed * 2654435761u + 0x9e3779b9u) { if (s == 0) s = 1; next(); next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    double uni() { return (next() >> 8) * (1.0 / 16777216.0); }            // 0..1
    double bi() { return uni() * 2.0 - 1.0; }                              // -1..1
    int pick (int n) { return (int) (uni() * n) % std::max (1, n); }
};

// time warp for the acceleration: hits evenly spread in x are placed at w(x) of the roll
inline double warp (double x, double accel)
{
    if (accel > 0.0) return 1.0 - std::pow (1.0 - x, 1.0 + 1.6 * accel);   // intervals get shorter: it speeds up
    if (accel < 0.0) return std::pow (x, 1.0 - 1.6 * accel);               // intervals get longer: it slows down
    return x;
}

inline std::vector<Hit> generate (const Settings& st)
{
    Rng rng (st.seed);
    const double L = std::max (0.125, st.lengthBeats);
    std::vector<Hit> hits;

    // 1. the times: segments with their own division (Trap / Random mix them)
    int div = st.division;
    if (st.type == triplets && ! isTriplet (div)) div += 1;                // the triplet version of the chosen division
    if (st.type == burst) div = std::max (div, 4);                        // 1/32 or faster
    std::vector<double> times;
    if (st.type == trap || st.type == randomType)
    {
        // half-beat segments (a beat for long rolls), each with its division; trap keeps it in 1/16 .. 1/32T
        const double seg = L >= 2.0 ? 1.0 : 0.5;
        static const int trapDivs[] = { 2, 3, 4, 5, 4, 2 };
        for (double t0 = 0.0; t0 < L - 1e-9; t0 += seg)
        {
            int d = st.type == trap ? trapDivs[rng.pick (6)] : std::clamp (div + rng.pick (5) - 2, 0, 7);
            if (st.type == trap && t0 + seg >= L - 1e-9 && rng.uni() < 0.6) d = std::min (7, d + 2);   // often tighter at the end
            const double step = divisionBeats (d);
            const bool gap = st.type == randomType && rng.uni() < 0.18;    // random: some silent segments
            if (gap && t0 > 0.0) continue;
            for (double t = t0; t < std::min (L, t0 + seg) - 1e-9; t += step) times.push_back (t);
        }
    }
    else
    {
        const double step = divisionBeats (div);
        const int n = std::max (1, (int) std::round (L / step));
        for (int k = 0; k < n; ++k) times.push_back (L * warp ((double) k / n, st.accel));
    }
    // acceleration for the mixed types too
    if ((st.type == trap || st.type == randomType) && std::abs (st.accel) > 1e-6)
        for (auto& t : times) t = L * warp (t / L, st.accel);

    std::sort (times.begin(), times.end());
    times.erase (std::unique (times.begin(), times.end(), [] (double a, double b) { return std::abs (a - b) < 1e-6; }), times.end());

    // 2. pitch target per type
    double pitchEnd = st.pitch;
    if (st.type == fall) pitchEnd = -std::max (5.0, std::abs (st.pitch));
    if (st.type == rise) pitchEnd = std::max (5.0, std::abs (st.pitch));

    const int n = (int) times.size();
    int accentEvery = isTriplet (div) ? 3 : 4;
    if (st.type == randomType) accentEvery = 2 + rng.pick (4);
    const int accentOffset = rng.pick (accentEvery);
    for (int k = 0; k < n; ++k)
    {
        const double u = n > 1 ? times[(size_t) k] / std::max (1e-9, times.back()) : 0.0;   // 0..1 from the first to the last hit
        Hit h {};
        h.beat = times[(size_t) k];
        // velocity
        double v = 0.85;
        const double d = std::clamp (st.velDepth, 0.0, 1.0);
        switch (st.velCurve)
        {
            case 1: v = 1.0 - d * 0.65 * (1.0 - u); break;                         // rises
            case 2: v = 1.0 - d * 0.6 * u; break;                                   // falls
            case 3: v = ((k + accentOffset) % accentEvery == 0) ? 1.0 : 1.0 - d * 0.5; break;   // accents
            default: break;
        }
        if (st.type == rise) v = std::min (v, 0.45 + 0.55 * u + 0.1);
        // variation: little accents here and there (except in a pure burst)
        if (st.type != burst && rng.uni() < 0.12) v = std::min (1.0, v + 0.15);
        v *= 1.0 + st.humanVel * 0.25 * rng.bi();
        h.vel = (float) std::clamp (v, 0.05, 1.0);
        // pitch: along the roll; random: steps
        double p = pitchEnd * u;
        if (st.type == randomType && rng.uni() < 0.25) p += (double) (rng.pick (5) - 2);
        h.pitch = (float) std::clamp (p, -24.0, 24.0);
        // pan
        const double w = std::clamp (st.panWidth, 0.0, 1.0);
        h.pan = (float) (st.panMode == 1 ? ((k & 1) ? w : -w) : st.panMode == 2 ? w * (2.0 * u - 1.0) : 0.0);
        // human timing (never before the start of the roll)
        h.timeMs = st.humanTime * 10.0 * rng.bi();
        if (k == 0) h.timeMs = std::max (0.0, h.timeMs);
        hits.push_back (h);
        // variation: a flam (a quick double hit) now and then
        if ((st.type == trap || st.type == randomType) && k + 1 < n && rng.uni() < 0.08)
        {
            Hit f = h; f.beat += std::min (divisionBeats (6), (times[(size_t) k + 1] - h.beat) * 0.5); f.vel *= 0.6f;
            hits.push_back (f);
        }
    }
    std::sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b) { return a.beat < b.beat; });
    return hits;
}
} // namespace rolls
