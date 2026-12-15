#pragma once
#include "SplitCore.h"
#include <random>
// a little synthetic band: drums, bass, chords, each returned separately too
struct Band { tsplit::Stereo mix, drums, bass, keys, voice; };
inline Band makeBand (double bpm, int bars, int chordSet, int seed, bool withVoice = false)
{
    using namespace tsplit;
    const double beat = 60.0 / bpm * kRate;
    const int n = (int) std::round (bars * 4 * beat);
    Band b; for (auto* s : { &b.mix, &b.drums, &b.bass, &b.keys, &b.voice }) s->resize (n);
    std::mt19937 rng (seed); std::uniform_real_distribution<float> U (-1, 1);
    const int roots[2][4] = { { 57, 53, 48, 55 }, { 50, 55, 52, 57 } };
    const int third[2][4] = { { 3, 4, 4, 4 }, { 3, 4, 3, 3 } };
    for (int i = 0; i < n; ++i)
    {
        const double t = i / (double) kRate;
        const double pb = i / beat; const int beatI = (int) pb; const double inBeat = pb - beatI;
        const double eighth = std::fmod (pb * 2.0, 1.0);
        // drums: kick on 1 and 3, snare on 2 and 4, hats on eighths
        float d = 0;
        const double tb = inBeat * beat / kRate;
        if (beatI % 2 == 0) d += 0.9f * std::sin (2 * kPiF * (50 + 80 * std::exp (-tb * 30)) * tb) * std::exp (-tb * 9);
        else d += 0.5f * U (rng) * std::exp (-tb * 18) + 0.3f * std::sin (2 * kPiF * 190 * tb) * std::exp (-tb * 20);
        const double te = eighth * beat / 2 / kRate;
        d += 0.12f * U (rng) * std::exp (-te * 60) * (float) (std::fmod (U (rng) * 1000, 1.0) > -2);
        const int bar = beatI / 4, ch = bar % 4;
        const int root = roots[chordSet][ch];
        // bass: root on the beat, saw low-passed
        const double fb = 440 * std::pow (2.0, (root - 24 - 69) / 12.0);
        float bs = 0; for (int h = 1; h <= 6; ++h) bs += (float) (std::sin (2 * kPiF * fb * h * t) / h);
        bs *= 0.35f * (float) std::exp (-inBeat * 2.0);
        // keys: triad, soft square-ish
        float k = 0;
        for (int iv : { 0, third[chordSet][ch], 7 }) { const double f = 440 * std::pow (2.0, (root + iv - 69) / 12.0); k += (float) (0.12 * std::sin (2 * kPiF * f * t) + 0.04 * std::sin (2 * kPiF * 3 * f * t)); }
        k *= (float) (0.6 + 0.4 * std::exp (-std::fmod (pb, 4.0)));
        float v = 0;
        if (withVoice) { const double f = 440 * std::pow (2.0, (root + 12 - 69) / 12.0) * (1 + 0.01 * std::sin (2 * kPiF * 5 * t)); for (int h = 1; h < 12; ++h) v += (float) (0.08 * std::sin (2 * kPiF * f * h * t) / h * (h == 3 || h == 4 ? 3 : 1)); }
        b.drums.l[(size_t) i] = b.drums.r[(size_t) i] = d * 0.6f;
        b.bass.l[(size_t) i] = b.bass.r[(size_t) i] = bs;
        b.keys.l[(size_t) i] = k * 0.8f; b.keys.r[(size_t) i] = k * 1.0f;
        b.voice.l[(size_t) i] = b.voice.r[(size_t) i] = v;
        b.mix.l[(size_t) i] = b.drums.l[(size_t) i] + b.bass.l[(size_t) i] + b.keys.l[(size_t) i] + v;
        b.mix.r[(size_t) i] = b.drums.r[(size_t) i] + b.bass.r[(size_t) i] + b.keys.r[(size_t) i] + v;
    }
    return b;
}
inline void append (tsplit::Stereo& a, const tsplit::Stereo& b) { a.l.insert (a.l.end(), b.l.begin(), b.l.end()); a.r.insert (a.r.end(), b.r.begin(), b.r.end()); }
