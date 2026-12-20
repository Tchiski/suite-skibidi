#pragma once

// TCHISKI SPLIT: the heart, without JUCE (so it can also be tested on its own).
//  - separate(): splits a loop or a sample into instruments with Demucs v4 (demucs.cpp, MIT),
//    loops stay seamless (the loop is tiled before the separation, then the middle copy is kept)
//  - analyze(): tempo, key, number of bars
//  - findLoops(): cuts a sample made of several loops one after another, on the bars
//  - clean(): removes what leaked from the other instruments (a soft "Wiener" mask)
// Everything works at 44.1 kHz stereo (the rate of the model).

#include "model.hpp"
#include "signalsmith-stretch/signalsmith-stretch.h"
#include <unsupported/Eigen/FFT>
#include <algorithm>
#include <array>
#include <chrono>
#include <complex>
#include <atomic>
#include <cmath>
#include <functional>
#include <numeric>
#include <string>
#include <thread>
#include <vector>

namespace tsplit
{
constexpr int kRate = 44100;
constexpr float kPiF = 3.14159265358979f;

struct Stereo
{
    std::vector<float> l, r;
    int size() const { return (int) l.size(); }
    void resize (int n) { l.assign ((size_t) n, 0.0f); r.assign ((size_t) n, 0.0f); }
    Stereo slice (int a, int b) const
    {
        Stereo s; a = std::max (0, a); b = std::min (size(), b);
        if (b > a) { s.l.assign (l.begin() + a, l.begin() + b); s.r.assign (r.begin() + a, r.begin() + b); }
        return s;
    }
    float peak() const { float p = 0.0f; for (int i = 0; i < size(); ++i) p = std::max ({ p, std::abs (l[(size_t) i]), std::abs (r[(size_t) i]) }); return p; }
    double rms() const { double s = 0.0; for (int i = 0; i < size(); ++i) s += 0.5 * ((double) l[(size_t) i] * l[(size_t) i] + (double) r[(size_t) i] * r[(size_t) i]); return size() > 0 ? std::sqrt (s / size()) : 0.0; }
};

struct Cancelled {};
using Progress = std::function<bool (float)>;   // 0..1; return false to stop

inline const char* stemName (int i)    { static const char* n[] = { "BATTERIE", "BASSE", "LE RESTE", "VOIX", "GUITARE", "PIANO" }; return n[std::clamp (i, 0, 5)]; }
inline const char* stemFile (int i)    { static const char* n[] = { "batterie", "basse", "le reste", "voix", "guitare", "piano" }; return n[std::clamp (i, 0, 5)]; }

//==============================================================================
// short-time Fourier helpers (Hann window, 50 % or 75 % overlap)
struct Stft
{
    int n = 2048, hop = 512;
    std::vector<float> win;
    Eigen::FFT<float> fft;
    explicit Stft (int size = 2048, int hopSize = 512) : n (size), hop (hopSize)
    {
        win.resize ((size_t) n);
        for (int i = 0; i < n; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * kPiF * (float) i / (float) n);
    }
    int frames (int len) const { return len <= n ? 1 : 1 + (len - n + hop - 1) / hop; }
    void analyse (const std::vector<float>& x, int f, std::vector<std::complex<float>>& out)
    {
        std::vector<float> buf ((size_t) n, 0.0f);
        const int s = f * hop;
        for (int i = 0; i < n; ++i) { const int k = s + i; buf[(size_t) i] = k < (int) x.size() ? x[(size_t) k] * win[(size_t) i] : 0.0f; }
        fft.fwd (out, buf);
    }
};

// mono magnitude spectrogram, frames x (n/2+1)
inline std::vector<std::vector<float>> magnitudes (const Stereo& a, int n, int hop)
{
    Stft st (n, hop);
    std::vector<float> m ((size_t) a.size());
    for (int i = 0; i < a.size(); ++i) m[(size_t) i] = 0.5f * (a.l[(size_t) i] + a.r[(size_t) i]);
    const int nf = st.frames (a.size());
    std::vector<std::vector<float>> out ((size_t) nf);
    std::vector<std::complex<float>> spec;
    for (int f = 0; f < nf; ++f)
    {
        st.analyse (m, f, spec);
        out[(size_t) f].resize ((size_t) (n / 2 + 1));
        for (int k = 0; k <= n / 2; ++k) out[(size_t) f][(size_t) k] = std::abs (spec[(size_t) k]);
    }
    return out;
}

//==============================================================================
// Tempo, key, bars
struct Analysis
{
    double bpm = 0.0;
    int key = -1; bool minor = false;     // key: 0 = Do ... 11 = Si
    int firstBeat = 0;                    // samples
    double bars = 0.0;                    // length in bars of 4 beats
    std::vector<float> onset;             // onset strength, 100 frames per second
    double keyFit[24] {};                 // how well each key fits the notes heard (0..11 major, 12..23 minor)
};

inline const char* noteName (int k) { static const char* n[] = { "Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" }; return n[((k % 12) + 12) % 12]; }

// how much each note (pitch class) sounds between loHz and hiHz, with a long analysis window
// (fine enough for low notes: at 50 Hz, two notes are only 3 Hz apart)
inline std::array<double, 12> noteChroma (const Stereo& a, double loHz, double hiHz, int dec)
{
    std::array<double, 12> c {};
    const double rate = (double) kRate / dec;
    std::vector<float> m;
    m.reserve ((size_t) (a.size() / dec + 1));
    float lp1 = 0.0f, lp2 = 0.0f;
    const float k = std::exp (-2.0f * 3.14159265f * (float) std::min (hiHz * 1.6, rate * 0.4) / (float) kRate);
    for (int i = 0; i < a.size(); ++i)
    {
        const float x = 0.5f * (a.l[(size_t) i] + a.r[(size_t) i]);
        lp1 = x + k * (lp1 - x); lp2 = lp1 + k * (lp2 - lp1);
        if (i % dec == 0) m.push_back (dec > 1 ? lp2 : x);
    }
    constexpr int n = 8192;
    if ((int) m.size() < n) return c;
    Eigen::FFT<float> fft;
    std::vector<float> win ((size_t) n), buf ((size_t) n), mag ((size_t) n / 2);
    for (int i = 0; i < n; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * 3.14159265f * (float) i / (float) n);
    std::vector<std::complex<float>> spec;
    for (int start = 0; start + n <= (int) m.size(); start += n / 4)
    {
        for (int i = 0; i < n; ++i) buf[(size_t) i] = m[(size_t) (start + i)] * win[(size_t) i];
        fft.fwd (spec, buf);
        float mx = 0.0f;
        for (int b = 0; b < n / 2; ++b) { mag[(size_t) b] = std::abs (spec[(size_t) b]); if ((double) b * rate / n >= loHz && (double) b * rate / n <= hiHz) mx = std::max (mx, mag[(size_t) b]); }
        for (int b = 2; b < n / 2 - 1; ++b)
        {
            const double hz = (double) b * rate / n;
            if (hz < loHz || hz > hiHz) continue;
            const float v = mag[(size_t) b];
            if (v < 0.1f * mx || v < mag[(size_t) (b - 1)] || v < mag[(size_t) (b + 1)]) continue;   // only the peaks: the notes
            // where exactly is the peak (parabolic), so a note between two bins goes to the right name
            const float y0 = mag[(size_t) (b - 1)], y2 = mag[(size_t) (b + 1)];
            const double den = (double) (y0 - 2.0f * v + y2);   // < 0 at a peak
            const double d = den < -1.0e-12 ? std::clamp (0.5 * (y0 - y2) / den, -0.5, 0.5) : 0.0;
            const double f = ((double) b + d) * rate / n;
            const int pc = (int) (std::lround (12.0 * std::log2 (f / 261.6256)) % 12);
            c[(size_t) ((pc + 12) % 12)] += std::sqrt (v);
        }
    }
    return c;
}
inline std::array<double, 12> bassChroma (const Stereo& a) { return noteChroma (a, 35.0, 260.0, 8); }

inline Analysis analyze (const Stereo& a, bool isLoop, double preferBpm = 0.0)
{
    Analysis an;
    if (a.size() < kRate / 4) return an;
    const int n = 2048, hop = 441;   // 100 frames / s
    const auto mags = magnitudes (a, n, hop);
    const int nf = (int) mags.size();
    // spectral flux on log magnitudes
    an.onset.assign ((size_t) nf, 0.0f);
    for (int f = 1; f < nf; ++f)
    {
        float s = 0.0f;
        for (int k = 1; k < n / 2; ++k)
        {
            const float d = std::log1p (100.0f * mags[(size_t) f][(size_t) k]) - std::log1p (100.0f * mags[(size_t) (f - 1)][(size_t) k]);
            if (d > 0.0f) s += d;
        }
        an.onset[(size_t) f] = s;
    }
    {
        const float mean = std::accumulate (an.onset.begin(), an.onset.end(), 0.0f) / (float) std::max (1, nf);
        for (auto& v : an.onset) v = std::max (0.0f, v - mean);
    }
    // how well a tempo explains the onsets: autocorrelation at 1, 2, 3 and 4 beats (fractional lags)
    auto ac = [&] (double lagFrames)
    {
        const int L0 = (int) lagFrames; const double fr = lagFrames - L0;
        if (L0 + 1 >= nf - 1) return 0.0;
        double acc = 0.0;
        for (int f = 0; f + L0 + 1 < nf; ++f)
            acc += (double) an.onset[(size_t) f] * ((1.0 - fr) * an.onset[(size_t) (f + L0)] + fr * an.onset[(size_t) (f + L0 + 1)]);
        return acc / (double) (nf - L0);
    };
    auto combScore = [&] (double bpm)
    {
        const double lag = 6000.0 / bpm;
        double s = 0.0;
        for (int m = 1; m <= 4; ++m) s += ac (lag * m) / (double) m;
        // the half beat (eighths) also helps to tell 86 from 129
        s += 0.35 * ac (lag * 0.5);
        return s;
    };
    // onsets falling on the beats of a grid that starts at the start of the file (a loop starts on the one)
    auto gridScore = [&] (double bpm)
    {
        const double lag = 6000.0 / bpm;
        double on = 0.0; int cnt = 0;
        for (double t = 0.0; t < nf - 1; t += lag * 0.5, ++cnt)
        {
            const int c = (int) std::round (t);
            float best = 0.0f;
            for (int d = -2; d <= 2; ++d) { const int k = std::clamp (c + d, 0, nf - 1); best = std::max (best, an.onset[(size_t) k]); }
            on += best * ((cnt % 2 == 0) ? 1.0 : 0.5);
        }
        double mean = 0.0; for (auto v : an.onset) mean += v;
        mean = mean / std::max (1, nf) + 1e-9;
        return on / std::max (1, cnt) / mean;
    };
    // between 86 and 172, the one nearer the tempo of the project (or 105 BPM) wins
    const double centre = preferBpm > 40.0 ? preferBpm : 105.0;
    auto prior = [centre] (double bpm) { return std::exp (-0.5 * std::pow (std::log2 (bpm / centre) / 0.6, 2.0)); };
    double bestBpm = 100.0, best = -1.0;
    for (double bpm = 60.0; bpm <= 200.0; bpm += 0.25)
    {
        const double sc = combScore (bpm) * prior (bpm);
        if (sc > best) { best = sc; bestBpm = bpm; }
    }
    // fine tuning around the peak
    for (double bpm = bestBpm - 0.5; bpm <= bestBpm + 0.5; bpm += 0.02)
    {
        const double sc = combScore (bpm) * prior (bpm);
        if (sc > best) { best = sc; bestBpm = bpm; }
    }
    const double secs = (double) a.size() / kRate;
    if (isLoop)
    {
        // a loop holds a whole number of bars: among the tempos that give 1, 2, 3, 4, 6, 8... bars,
        // keep the one the beats agree with most (and prefer 2, 4, 8 bars and tempos between 70 and 150)
        double pick = 0.0, bestScore = -1.0, bestComb = 1e-12;
        for (double bpm = 60.0; bpm <= 200.0; bpm += 0.5) bestComb = std::max (bestComb, combScore (bpm));
        for (int b : { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32 })
        {
            const double bpm = b * 4.0 * 60.0 / secs;
            if (bpm < 55.0 || bpm > 210.0) continue;
            const double pow2 = (b & (b - 1)) == 0 ? 1.0 : 0.75;
            const double score = (combScore (bpm) / bestComb) * (0.6 + 0.4 * std::min (2.0, gridScore (bpm)) / 2.0) * prior (bpm) * pow2;
            if (score > bestScore) { bestScore = score; pick = bpm; }
        }
        // only if this tempo is really heard in the music (otherwise the file is not a clean loop)
        if (pick > 0.0 && combScore (pick) > 0.55 * combScore (bestBpm)) bestBpm = pick;
    }
    an.bpm = bestBpm;
    // beat phase
    const double lag = 6000.0 / an.bpm;
    double bestPh = 0.0, bestSum = -1.0;
    for (double ph = 0.0; ph < lag; ph += 1.0)
    {
        double s = 0.0;
        for (double t = ph; t < nf; t += lag) s += an.onset[(size_t) std::min (nf - 1, (int) std::round (t))];
        if (s > bestSum) { bestSum = s; bestPh = ph; }
    }
    an.firstBeat = isLoop ? 0 : (int) std::round (bestPh * hop);
    an.bars = secs * an.bpm / 60.0 / 4.0;
    // key: chroma + Krumhansl profiles
    const auto notes = noteChroma (a, 70.0, 1100.0, 4);
    double chroma[12] {};
    for (int i = 0; i < 12; ++i) chroma[i] = notes[(size_t) i];
    static const double major[] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
    static const double minorP[] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
    double bestK = -1e9, corr[2][12] {};
    for (int mode = 0; mode < 2; ++mode)
        for (int root = 0; root < 12; ++root)
        {
            const double* p = mode == 0 ? major : minorP;
            double mx = 0, mp = 0;
            for (int i = 0; i < 12; ++i) { mx += chroma[i]; mp += p[i]; }
            mx /= 12; mp /= 12;
            double num = 0, dx = 0, dp = 0;
            for (int i = 0; i < 12; ++i) { const double x = chroma[(i + root) % 12] - mx, y = p[i] - mp; num += x * y; dx += x * x; dp += y * y; }
            const double r = num / std::sqrt (dx * dp + 1e-12);
            corr[mode][root] = r;
            an.keyFit[mode * 12 + root] = r;
            if (r > bestK) { bestK = r; an.key = root; an.minor = mode == 1; }
        }
    // keys that fit the notes almost as well (Fa majeur / Ré mineur use the same notes, one chord fits several keys):
    // the bass decides, it sits on the home note most of the time
    if (an.key >= 0)
    {
        const auto bass = bassChroma (a);
        double bassTotal = 0.0; for (double v : bass) bassTotal += v;
        if (bassTotal > 0.0)
        {
            double bestScore = -1.0;
            for (int mode = 0; mode < 2; ++mode)
                for (int root = 0; root < 12; ++root)
                {
                    if (corr[mode][root] < bestK - 0.10) continue;
                    const double score = bass[(size_t) root] / bassTotal + 0.5 * (corr[mode][root] - bestK);
                    if (score > bestScore + 1.0e-9) { bestScore = score; an.key = root; an.minor = mode == 1; }
                }
        }
    }
    return an;
}

// the tempo was corrected by hand (or taken from the session): find the beat again with this tempo
inline void setTempo (Analysis& an, double bpm, int length, bool isLoop)
{
    an.bpm = std::clamp (bpm, 40.0, 250.0);
    an.bars = (double) length / kRate * an.bpm / 60.0 / 4.0;
    if (isLoop || an.onset.empty()) { an.firstBeat = 0; return; }
    const int nf = (int) an.onset.size();
    const double lag = 6000.0 / an.bpm;
    double bestPh = 0.0, bestSum = -1.0;
    for (double ph = 0.0; ph < lag; ph += 1.0)
    {
        double s = 0.0;
        for (double t = ph; t < nf; t += lag) s += an.onset[(size_t) std::min (nf - 1, (int) std::round (t))];
        if (s > bestSum) { bestSum = s; bestPh = ph; }
    }
    an.firstBeat = (int) std::round (bestPh * 441.0);
}

//==============================================================================
// A sample made of several loops one after another: where does each loop start and end?
struct Piece { int start = 0, end = 0, bars = 0; };

inline std::vector<Piece> findLoops (const Stereo& a, const Analysis& an, int barsEach /* 0 = auto */)
{
    std::vector<Piece> out;
    if (an.bpm <= 0.0 || a.size() == 0) return out;
    const double barLen = 4.0 * 60.0 / an.bpm * kRate;
    // start on the first sound
    int first = 0;
    {
        const float thr = std::max (1.0e-4f, a.peak() * 0.03f);
        while (first < a.size() && std::abs (a.l[(size_t) first]) < thr && std::abs (a.r[(size_t) first]) < thr) ++first;
        // the first beat at or just before the first sound
        const double beat = barLen / 4.0;
        const double ph = std::fmod ((double) an.firstBeat, beat);
        double s = ph;
        while (s + beat <= first + beat * 0.25) s += beat;
        first = std::max (0, (int) std::round (s - (s > first + 0.25 * beat ? beat : 0.0)));
        if (first > a.size() / 2) first = 0;
    }
    const int nBars = (int) std::floor ((a.size() - first) / barLen + 0.25);
    if (nBars <= 0) { out.push_back ({ 0, a.size(), 1 }); return out; }
    auto barRange = [&] (int b) { return std::pair<int, int> { first + (int) std::round (b * barLen), std::min (a.size(), first + (int) std::round ((b + 1) * barLen)) }; };

    if (barsEach > 0)
    {
        for (int b = 0; b < nBars; b += barsEach)
        {
            const int e = std::min (nBars, b + barsEach);
            Piece p { barRange (b).first, barRange (e - 1).second, e - b };
            if (a.slice (p.start, p.end).rms() > 1.0e-4) out.push_back (p);
        }
        return out;
    }
    // auto: a bar that does not look like the current loop starts a new one
    std::vector<std::array<double, 24>> feat ((size_t) nBars);
    std::vector<double> level ((size_t) nBars);
    for (int b = 0; b < nBars; ++b)
    {
        auto [s, e] = barRange (b);
        const auto seg = a.slice (s, e);
        level[(size_t) b] = seg.rms();
        const auto mags = magnitudes (seg, 2048, 1024);
        std::array<double, 24> f {};
        for (auto& fr : mags)
            for (int k = 2; k < 1024; ++k)
            {
                const double hz = (double) k * kRate / 2048.0;
                const int band = std::clamp ((int) (std::log2 (hz / 40.0) * 2.4), 0, 11);
                f[(size_t) band] += fr[(size_t) k];
                if (hz > 65 && hz < 2000) f[(size_t) (12 + ((int) std::lround (12.0 * std::log2 (hz / 261.6256)) % 12 + 12) % 12)] += fr[(size_t) k];
            }
        double norm = 0; for (auto v : f) norm += v * v;
        norm = std::sqrt (norm) + 1e-12;
        for (auto& v : f) v /= norm;
        feat[(size_t) b] = f;
    }
    const double silent = 1.0e-3;
    // novelty: how different the 4 bars after are from the 4 bars before
    std::vector<double> nov ((size_t) nBars, 0.0);
    for (int b = 1; b < nBars; ++b)
    {
        std::array<double, 24> L {}, R {};
        int nl = 0, nr = 0;
        for (int k = std::max (0, b - 4); k < b; ++k) if (level[(size_t) k] >= silent) { for (size_t q = 0; q < 24; ++q) L[q] += feat[(size_t) k][q]; ++nl; }
        for (int k = b; k < std::min (nBars, b + 4); ++k) if (level[(size_t) k] >= silent) { for (size_t q = 0; q < 24; ++q) R[q] += feat[(size_t) k][q]; ++nr; }
        if (nl == 0 || nr == 0) continue;
        double dot = 0, a2 = 0, b2 = 0;
        for (size_t q = 0; q < 24; ++q) { const double w = q < 12 ? 1.0 : 0.6; dot += w * L[q] * R[q]; a2 += w * L[q] * L[q]; b2 += w * R[q] * R[q]; }
        const double lv = std::abs (std::log2 ((level[(size_t) b] + 1e-9) / (level[(size_t) (b - 1)] + 1e-9)));
        nov[(size_t) b] = (1.0 - dot / std::sqrt (a2 * b2 + 1e-18)) + 0.05 * std::min (lv, 3.0);
    }
    std::vector<double> sorted (nov.begin() + 1, nov.end());
    std::sort (sorted.begin(), sorted.end());
    const double low = sorted.empty() ? 0.0 : sorted[sorted.size() / 4];   // what "the same loop going on" looks like
    const double thr = std::max (0.03, 2.0 * low);
#ifdef TSPLIT_DEBUG
    for (int b = 0; b < nBars; ++b) std::printf ("  nov %d %.4f lvl %.4f\n", b, nov[(size_t) b], level[(size_t) b]);
    std::printf ("  thr %.4f\n", thr);
#endif
    int start = -1;
    for (int b = 0; b < nBars; ++b)
    {
        if (level[(size_t) b] < silent)
        {
            if (start >= 0) out.push_back ({ barRange (start).first, barRange (b - 1).second, b - start });
            start = -1; continue;
        }
        const bool peak = b > 0 && nov[(size_t) b] > thr && nov[(size_t) b] >= nov[(size_t) (b - 1)] && (b + 1 >= nBars || nov[(size_t) b] >= nov[(size_t) (b + 1)]);
        if (start >= 0 && peak && b - start >= 2)
        {
            out.push_back ({ barRange (start).first, barRange (b - 1).second, b - start });
            start = -1;
        }
        if (start < 0) start = b;
    }
    if (start >= 0) out.push_back ({ barRange (start).first, barRange (nBars - 1).second, nBars - start });
    return out;
}

//==============================================================================
// Demucs
inline Eigen::MatrixXf toMatrix (const Stereo& a)
{
    Eigen::MatrixXf m (2, a.size());
    for (int i = 0; i < a.size(); ++i) { m (0, i) = a.l[(size_t) i]; m (1, i) = a.r[(size_t) i]; }
    return m;
}

// runs the model on a long piece in a few threads at once (each with an overlap), progress 0..1
inline std::vector<Stereo> runModel (const demucscpp::demucs_model& model, const Stereo& in, int threads, const Progress& progress)
{
    const int nSrc = model.is_4sources ? 4 : 6;
    const int total = in.size();
    const int overlap = (int) (0.75 * kRate);
    threads = std::max (1, std::min (threads, total / (7 * kRate)));    // a thread only pays off when it has a good piece to chew on
    const int segLen = (total + threads - 1) / threads;
    std::vector<Stereo> outs ((size_t) nSrc);
    for (auto& o : outs) o.resize (total);
    std::vector<std::atomic<float>> prog ((size_t) threads);
    for (auto& p : prog) p = 0.0f;
    std::atomic<bool> stop { false };
    std::atomic<int> done { 0 };
    std::vector<Eigen::Tensor3dXf> res ((size_t) threads);
    std::vector<int> starts ((size_t) threads), padL ((size_t) threads);
    auto work = [&] (int t)
    {
        const int s = t * segLen, e = std::min (total, s + segLen);
        const int a = std::max (0, s - overlap), b = std::min (total, e + overlap);
        starts[(size_t) t] = a; padL[(size_t) t] = s - a;
        const auto piece = in.slice (a, b);
        try
        {
            res[(size_t) t] = demucscpp::demucs_inference (model, toMatrix (piece), [&, t] (float p, const std::string&)
            {
                prog[(size_t) t] = p;
                if (stop.load()) throw Cancelled();
            });
        }
        catch (const Cancelled&) { stop = true; }
        ++done;
    };
    std::vector<std::thread> pool;
    for (int t = 1; t < threads; ++t) pool.emplace_back (work, t);
    // the first piece runs here, and reports the progress of everybody
    std::thread main0 (work, 0);
    while (done.load() < threads)
    {
        float sum = 0.0f;
        for (auto& p : prog) sum += p.load();
        if (progress && ! progress (std::min (0.99f, sum / (float) threads))) stop = true;
        std::this_thread::sleep_for (std::chrono::milliseconds (100));
    }
    main0.join();
    for (auto& th : pool) th.join();
    if (stop.load()) throw Cancelled();
    // stitch the pieces back together with a crossfade in the overlaps
    std::vector<float> wsum ((size_t) total, 0.0f);
    for (int t = 0; t < threads; ++t)
    {
        const auto& r = res[(size_t) t];
        const int a = starts[(size_t) t], len = (int) r.dimension (2);
        for (int i = 0; i < len && a + i < total; ++i)
        {
            float w = 1.0f;
            if (t > 0 && i < 2 * overlap) w = (float) i / (float) (2 * overlap);
            if (t < threads - 1 && i > len - 2 * overlap) w = std::min (w, (float) (len - i) / (float) (2 * overlap));
            w = std::max (w, 1.0e-4f);
            for (int src = 0; src < nSrc; ++src)
            {
                outs[(size_t) src].l[(size_t) (a + i)] += w * r (src, 0, i);
                outs[(size_t) src].r[(size_t) (a + i)] += w * r (src, 1, i);
            }
            wsum[(size_t) (a + i)] += w;
        }
    }
    for (int i = 0; i < total; ++i)
    {
        const float g = wsum[(size_t) i] > 0.0f ? 1.0f / wsum[(size_t) i] : 0.0f;
        for (auto& o : outs) { o.l[(size_t) i] *= g; o.r[(size_t) i] *= g; }
    }
    return outs;
}

// Splits into instruments. For a loop, the end is put before it and the start after it (it is "wrapped"),
// so the model hears the loop as it turns; then a short crossfade makes the stems loop without a click.
inline std::vector<Stereo> separate (const demucscpp::demucs_model& model, const Stereo& mix, bool seamlessLoop, int threads, const Progress& progress)
{
    if (mix.size() == 0) return {};
    if (! seamlessLoop || mix.size() > 30 * kRate)
        return runModel (model, mix, threads, progress);
    const int L = mix.size();
    const int C = 2 * kRate;                       // 2 seconds of context on each side
    const int total = std::max (L + 2 * C, (int) (8.0 * kRate));
    Stereo wrapped; wrapped.resize (total);
    for (int j = 0; j < total; ++j)
    {
        const int k = (((j - C) % L) + L) % L;
        wrapped.l[(size_t) j] = mix.l[(size_t) k]; wrapped.r[(size_t) j] = mix.r[(size_t) k];
    }
    auto outs = runModel (model, wrapped, threads, progress);
    const int X = std::min (L / 4, (int) (0.03 * kRate));   // 30 ms crossfade at the loop point
    std::vector<Stereo> stems;
    for (auto& o : outs)
    {
        Stereo s = o.slice (C, C + L);
        for (int i = 0; i < X; ++i)
        {
            // the start fades in from what follows the end of the loop: end -> start is continuous
            const float w = (float) i / (float) X;
            s.l[(size_t) i] = o.l[(size_t) (C + i)] * w + o.l[(size_t) (C + L + i)] * (1.0f - w);
            s.r[(size_t) i] = o.r[(size_t) (C + i)] * w + o.r[(size_t) (C + L + i)] * (1.0f - w);
        }
        stems.push_back (std::move (s));
    }
    return stems;
}

//==============================================================================
// Time-stretch (Signalsmith Stretch, MIT): changes the tempo without changing the pitch.
// outLen = the exact length wanted. A loop is wrapped first so that it still loops without a click.
inline Stereo stretch (const Stereo& in, int outLen, bool seamlessLoop, int semitones = 0)
{
    const int L = in.size();
    if (L < 64 || outLen < 64) return in;
    if (semitones == 0 && std::abs (outLen - L) <= 1) { Stereo s = in; s.l.resize ((size_t) outLen, 0.0f); s.r.resize ((size_t) outLen, 0.0f); return s; }
    const double ratio = (double) outLen / (double) L;
    const int C = seamlessLoop ? std::min (L, (int) (1.5 * kRate)) : 0;   // context taken from the other end of the loop
    const int inLen = L + 2 * C;
    std::vector<float> il ((size_t) inLen), ir ((size_t) inLen);
    for (int j = 0; j < inLen; ++j)
    {
        int k = j - C;
        if (seamlessLoop) k = ((k % L) + L) % L; else k = std::clamp (k, 0, L - 1);
        il[(size_t) j] = in.l[(size_t) k]; ir[(size_t) j] = in.r[(size_t) k];
    }
    const int Cout = (int) std::round (C * ratio);
    const int total = outLen + 2 * Cout;
    std::vector<float> ol ((size_t) total), orr ((size_t) total);
    signalsmith::stretch::SignalsmithStretch<float> st (42);
    st.presetDefault (2, (float) kRate);
    // to the key of the prod; above ~8 kHz the timbre is kept (voices don't sound like chipmunks)
    if (semitones != 0) st.setTransposeSemitones ((float) semitones, 8000.0f / (float) kRate);
    float* ins[2] = { il.data(), ir.data() };
    float* outs[2] = { ol.data(), orr.data() };
    if (! st.exact (ins, inLen, outs, total))
    {
        // too short for the stretcher: plain resampling
        for (int i = 0; i < total; ++i)
        {
            const double x = (double) i / ratio; const int x0 = std::min (inLen - 1, (int) x); const int x1 = std::min (inLen - 1, x0 + 1); const float fr = (float) (x - x0);
            ol[(size_t) i] = il[(size_t) x0] + (il[(size_t) x1] - il[(size_t) x0]) * fr;
            orr[(size_t) i] = ir[(size_t) x0] + (ir[(size_t) x1] - ir[(size_t) x0]) * fr;
        }
    }
    Stereo out; out.resize (outLen);
    for (int i = 0; i < outLen; ++i) { out.l[(size_t) i] = ol[(size_t) (Cout + i)]; out.r[(size_t) i] = orr[(size_t) (Cout + i)]; }
    if (seamlessLoop)
    {
        const int X = std::min (outLen / 4, (int) (0.02 * kRate));
        for (int i = 0; i < X && Cout + outLen + i < total; ++i)
        {
            const float w = (float) i / (float) X;
            out.l[(size_t) i] = ol[(size_t) (Cout + i)] * w + ol[(size_t) (Cout + outLen + i)] * (1.0f - w);
            out.r[(size_t) i] = orr[(size_t) (Cout + i)] * w + orr[(size_t) (Cout + outLen + i)] * (1.0f - w);
        }
    }
    return out;
}

// how long N bars last at a tempo, in samples
inline int barsLength (double bars, double bpm) { return (int) std::round (bars * 4.0 * 60.0 / bpm * kRate); }

//==============================================================================
// What sample packs write in their file names: "DBM_SSPIV_BEVERLY_HILLS_SAMPLE_86BPM_D-MINOR", "RKU_ARSA_94_piano_loop_Dmin",
// "BD_80_songstarter_Em", "PSoul_MusicLoop_90_Em_Soul_Organ_01"...
struct NameTags { double bpm = 0.0; int key = -1; bool minor = false; };

inline NameTags readName (const std::string& name)
{
    NameTags t;
    std::string low (name);
    for (auto& ch : low) ch = (char) std::tolower ((unsigned char) ch);
    const auto isSep = [] (char c) { return ! std::isalnum ((unsigned char) c) && c != '#'; };
    // tempo: a number written next to "bpm" wins; else a lone number between 55 and 200
    double withBpm = 0.0, lone = 0.0;
    for (size_t i = 0; i < low.size(); ++i)
    {
        if (! std::isdigit ((unsigned char) low[i]) || (i > 0 && std::isdigit ((unsigned char) low[i - 1]))) continue;
        size_t j = i; while (j < low.size() && (std::isdigit ((unsigned char) low[j]) || low[j] == '.')) ++j;
        const double v = std::atof (low.substr (i, j - i).c_str());
        if (v < 55.0 || v > 200.0) continue;
        const bool before = i >= 3 && low.compare (i - 3, 3, "bpm") == 0;
        size_t k = j; while (k < low.size() && (low[k] == ' ' || low[k] == '_' || low[k] == '-')) ++k;
        const bool after = low.compare (k, 3, "bpm") == 0;
        if (before || after) { if (withBpm == 0.0) withBpm = v; continue; }
        const bool alone = (i == 0 || isSep (low[i - 1])) && (j >= low.size() || isSep (low[j]));
        if (alone && lone == 0.0) lone = v;
    }
    t.bpm = withBpm > 0.0 ? withBpm : lone;
    // key: a capital note letter, maybe # or b, then (maybe after - or _) min / minor / m / maj / major
    static const int base[] = { 9, 11, 0, 2, 4, 5, 7 };   // A B C D E F G
    for (size_t i = 0; i < name.size(); ++i)
    {
        const char c = name[i];
        if (c < 'A' || c > 'G') continue;
        if (i > 0 && std::isalpha ((unsigned char) name[i - 1])) continue;
        int root = base[c - 'A'];
        size_t j = i + 1;
        if (j < name.size() && (name[j] == '#' || name[j] == 's')) { if (name[j] == '#' || (j + 1 < name.size() && ! std::isalpha ((unsigned char) name[j + 1]))) { ++root; ++j; } }
        else if (j < name.size() && name[j] == 'b' && ! (j + 1 < name.size() && std::islower ((unsigned char) name[j + 1]) && name[j + 1] != 'm')) { --root; ++j; }
        size_t k = j; if (k < name.size() && (name[k] == '-' || name[k] == '_' || name[k] == ' ')) ++k;
        std::string rest;
        for (size_t q = k; q < name.size() && std::isalpha ((unsigned char) name[q]); ++q) rest += (char) std::tolower ((unsigned char) name[q]);
        bool minor = false, ok = false;
        if (rest == "m" || rest == "min" || rest == "minor" || rest == "mineur" || rest == "moll") { minor = true; ok = true; }
        else if (rest == "maj" || rest == "major" || rest == "majeur" || rest == "dur") ok = true;
        else if (j < name.size() && j == k && std::islower ((unsigned char) name[j]) == 0 && ! std::isalpha ((unsigned char) name[j]) && t.bpm > 0.0) ok = true;   // "_C_" next to a tempo
        else if (j >= name.size() && t.bpm > 0.0) ok = true;
        if (! ok) continue;
        t.key = (root + 12) % 12; t.minor = minor;
        break;
    }
    return t;
}

// A loop from a pack is often N bars of music plus the tail of the last notes (16 bars + 1 bar of reverb...).
// Returns the bars of music (1, 2, 4, 8, 16, 32, or 3, 6, 12, 24 when exact), 0 if it does not look like a loop.
inline double loopBars (double fileBars)
{
    double best = 0.0;
    for (double c : { 1.0, 2.0, 3.0, 4.0, 6.0, 8.0, 12.0, 16.0, 24.0, 32.0 })
    {
        const bool pow2 = c == 1.0 || c == 2.0 || c == 4.0 || c == 8.0 || c == 16.0 || c == 32.0;
        const double tail = fileBars - c;
        if (tail < -0.08) continue;
        if (! pow2 && std::abs (tail) > 0.08) continue;
        if (tail > (c <= 4.0 ? 1.05 : 2.05)) continue;   // at most 1 bar of tail (2 for long loops)
        best = c;
    }
    return best;
}

// The tail (what rings after the loop) is laid back over the start, exactly as when the loop repeats:
// the result is the loop, seamless, of exactly len samples.
inline Stereo fold (const Stereo& in, int len)
{
    Stereo out; out.resize (len);
    for (int i = 0; i < std::min (len, in.size()); ++i) { out.l[(size_t) i] = in.l[(size_t) i]; out.r[(size_t) i] = in.r[(size_t) i]; }
    for (int i = len; i < in.size(); ++i) { out.l[(size_t) (i % len)] += in.l[(size_t) i]; out.r[(size_t) (i % len)] += in.r[(size_t) i]; }
    return out;
}

//==============================================================================
// Cleaning: keep in this stem only what the other stems do not claim (soft mask, squared)
inline Stereo clean (const Stereo& mix, const std::vector<Stereo>& stems, int idx, float strength = 1.0f)
{
    const int n = 4096, hop = 1024;
    Stft st (n, hop);
    const int len = mix.size();
    Stereo out; out.resize (len);
    std::vector<float> norm ((size_t) len, 0.0f);
    const int nf = st.frames (len);
    std::vector<std::complex<float>> X, S;
    std::vector<std::vector<std::complex<float>>> others (stems.size());
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto& x = ch == 0 ? mix.l : mix.r;
        auto& y = ch == 0 ? out.l : out.r;
        for (int f = 0; f < nf; ++f)
        {
            st.analyse (x, f, X);
            std::vector<float> num ((size_t) (n / 2 + 1), 0.0f), den ((size_t) (n / 2 + 1), 1.0e-9f);
            for (size_t j = 0; j < stems.size(); ++j)
            {
                st.analyse (ch == 0 ? stems[j].l : stems[j].r, f, S);
                for (int k = 0; k <= n / 2; ++k)
                {
                    const float p = std::norm (S[(size_t) k]);
                    den[(size_t) k] += p;
                    if ((int) j == idx) num[(size_t) k] = p;
                }
            }
            std::vector<std::complex<float>> Y ((size_t) n);
            for (int k = 0; k <= n / 2; ++k)
            {
                const float m = std::pow (num[(size_t) k] / den[(size_t) k], 0.5f + 0.5f * strength);
                Y[(size_t) k] = X[(size_t) k] * m;
                if (k > 0 && k < n / 2) Y[(size_t) (n - k)] = std::conj (Y[(size_t) k]);
            }
            std::vector<float> frame;
            st.fft.inv (frame, Y);
            const int s = f * hop;
            for (int i = 0; i < n && s + i < len; ++i)
            {
                y[(size_t) (s + i)] += frame[(size_t) i] * st.win[(size_t) i];
                if (ch == 0) norm[(size_t) (s + i)] += st.win[(size_t) i] * st.win[(size_t) i];
            }
        }
    }
    for (int i = 0; i < len; ++i)
    {
        const float g = norm[(size_t) i] > 1.0e-3f ? 1.0f / norm[(size_t) i] : 0.0f;
        out.l[(size_t) i] *= g; out.r[(size_t) i] *= g;
    }
    return out;
}
} // namespace tsplit
