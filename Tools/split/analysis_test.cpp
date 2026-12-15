#include "synth.h"
#include <cstdio>
using namespace tsplit;
int fails = 0;
#define CHECK(c, ...) do { std::printf ((c) ? "ok: " : "FAIL: "); std::printf (__VA_ARGS__); std::printf ("\n"); if (! (c)) ++fails; } while (0)
int main()
{
  for (double bpm : { 85.0, 95.0, 128.0, 140.0 })
  {
    auto b = makeBand (bpm, 4, 0, 1);
    auto an = analyze (b.mix, true);
    CHECK (std::abs (an.bpm - bpm) < 1.0, "loop %.0f BPM -> %.1f BPM, %.1f bars, key %s %s", bpm, an.bpm, an.bars, noteName (an.key), an.minor ? "mineur" : "majeur");
  }
  // three loops one after another, with a bit of silence at the start
  Stereo s; s.resize (kRate / 5);
  append (s, makeBand (95, 4, 0, 1).mix); { auto bb = makeBand (95, 4, 1, 2, true); append (s, bb.mix); } 
  auto c = makeBand (95, 2, 0, 3); for (auto& v : c.mix.l) v *= 0.3f; for (auto& v : c.mix.r) v *= 0.3f; for (int i = 0; i < c.mix.size(); ++i) { c.mix.l[(size_t) i] = c.keys.l[(size_t) i]; c.mix.r[(size_t) i] = c.keys.r[(size_t) i]; }
  append (s, c.mix);
  auto an = analyze (s, false);
  CHECK (std::abs (an.bpm - 95) < 1.5, "sample: %.1f BPM, first beat %.3f s", an.bpm, an.firstBeat / (double) kRate);
  for (int mode : { 0, 4, 2 })
  {
    auto p = findLoops (s, an, mode);
    std::printf ("  mode %d:", mode); for (auto& q : p) std::printf (" [%.2f-%.2f s, %d bars]", q.start / (double) kRate, q.end / (double) kRate, q.bars); std::printf ("\n");
    if (mode == 0) CHECK (p.size() == 3, "auto finds 3 loops (%d)", (int) p.size());
    if (mode == 4) CHECK (p.size() == 3, "every 4 bars: 3 pieces");
    if (mode == 2) CHECK (p.size() == 5, "every 2 bars: 5 pieces");
  }
  // clean: with perfect stems, cleaning gives back the stem
  auto b = makeBand (100, 2, 0, 4);
  std::vector<Stereo> st { b.drums, b.bass, b.keys };
  auto cl = clean (b.mix, st, 1);
  double err = 0, ref = 0; for (int i = 4096; i < b.mix.size() - 4096; ++i) { err += std::pow (cl.l[(size_t) i] - b.bass.l[(size_t) i], 2); ref += std::pow (b.bass.l[(size_t) i], 2); }
  CHECK (err / ref < 0.15, "clean keeps the bass (error %.3f)", err / ref);
  std::printf (fails ? "FAILURES %d\n" : "ALL GOOD\n", fails);
}
