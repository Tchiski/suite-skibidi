// Runs the real Demucs weights on a synthetic band and checks the stems (used by the build)
#include "synth.h"
#include <chrono>
#include <cstdio>
using namespace tsplit;
static double corr (const Stereo& a, const Stereo& b)
{
    double ab = 0, aa = 0, bb = 0;
    for (int i = 0; i < std::min (a.size(), b.size()); ++i) { ab += (double) a.l[(size_t) i] * b.l[(size_t) i]; aa += (double) a.l[(size_t) i] * a.l[(size_t) i]; bb += (double) b.l[(size_t) i] * b.l[(size_t) i]; }
    return ab / std::sqrt (aa * bb + 1e-18);
}
int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "models";
    int fails = 0;
    for (int six = 0; six < 2; ++six)
    {
        auto* m = new demucscpp::demucs_model();
        auto t0 = std::chrono::steady_clock::now();
        const bool ok = demucscpp::load_demucs_model (dir + (six ? "/demucs-6.bin" : "/demucs-4.bin"), m);
        const double tl = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("RESULT model %d instruments loaded=%d in %.1f s\n", six ? 6 : 4, (int) ok, tl);
        if (! ok) { ++fails; continue; }
        auto band = makeBand (95, 4, 0, 7, true);
        t0 = std::chrono::steady_clock::now();
        auto stems = separate (*m, band.mix, true, 1, [] (float) { return true; });
        const double ts = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("RESULT loop of %.1f s separated in %.1f s (%d stems)\n", band.mix.size() / (double) kRate, ts, (int) stems.size());
        const double cd = corr (stems[0], band.drums), cb = corr (stems[1], band.bass), cv = corr (stems[3], band.voice);
        std::printf ("RESULT correlation drums %.2f bass %.2f vocals %.2f other %.2f\n", cd, cb, cv, corr (stems[2], band.keys));
        if (cd < 0.5 || cb < 0.5) { std::printf ("FAIL separation quality\n"); ++fails; }
        // seamless: the jump from the end back to the start is like any other step
        for (auto& s : stems)
        {
            double typ = 0; for (int i = 1; i < s.size(); ++i) typ = std::max (typ, (double) std::abs (s.l[(size_t) i] - s.l[(size_t) (i - 1)]));
            const double jump = std::abs (s.l.front() - s.l.back());
            if (jump > typ * 1.01 + 1e-4) { std::printf ("FAIL loop click %.4f > %.4f\n", jump, typ); ++fails; }
        }
        double sumErr = 0, ref = 0;
        for (int i = 0; i < band.mix.size(); ++i) { double s = 0; for (auto& st : stems) s += st.l[(size_t) i]; sumErr += std::pow (s - band.mix.l[(size_t) i], 2); ref += std::pow (band.mix.l[(size_t) i], 2); }
        std::printf ("RESULT stems add up to the loop: error %.3f\n", sumErr / ref);
        if (! six)
        {
            // a long sample in 4 threads
            Stereo longS; for (int k = 0; k < 6; ++k) append (longS, makeBand (95, 4, k % 2, k).mix);
            t0 = std::chrono::steady_clock::now();
            auto st2 = separate (*m, longS, false, 4, [] (float) { return true; });
            std::printf ("RESULT sample of %.1f s separated in %.1f s with 4 threads\n", longS.size() / (double) kRate, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count());
            // cancel works
            int calls = 0; bool cancelled = false;
            try { separate (*m, band.mix, true, 1, [&] (float) { return ++calls < 3; }); } catch (const Cancelled&) { cancelled = true; }
            std::printf ("RESULT cancel %s\n", cancelled ? "ok" : "FAIL");
            if (! cancelled) ++fails;
            auto cl = clean (band.mix, stems, 1);
            std::printf ("RESULT clean bass correlation %.2f -> %.2f\n", cb, corr (cl, band.bass));
        }
        delete m;
    }
    std::printf (fails ? "FAILURES %d\n" : "ALL GOOD\n", fails);
    return fails;
}
