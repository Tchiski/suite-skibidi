#pragma once

// Tchiskibidi reverb: a smooth, modulated feedback-delay-network reverb used by every plugin of the suite.
//
// Why not juce::Reverb (Freeverb)? Its 8 fixed comb filters ring ("metallic" tail) and build up mud in the lows.
// This one follows what good algorithmic reverbs do:
//  - pre-delay, then the input is band-limited (low cut, high cut) so the tail never muddies the mix
//  - 4 allpass diffusers per side make the attack dense right away
//  - 8 delay lines mixed by an orthogonal (Householder) matrix, each line slowly modulated:
//    the modulation spreads the resonances so nothing rings
//  - the decay is set as a real reverb time (RT60) per line; highs die faster (damping) and the deep lows too (no boom)
//  - the two outputs are taken with orthogonal signs: a wide, decorrelated stereo image
//
// Drop-in for juce::Reverb: setSampleRate / setParameters (juce::Reverb::Parameters) / processStereo / processMono / reset.
// Extras: setPreDelay (ms), setLowCut (Hz).

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>
#include <cmath>

namespace tchk
{
class Reverb
{
public:
    Reverb() { setSampleRate (44100.0); }

    void setSampleRate (double newRate)
    {
        sr = newRate > 1000.0 ? newRate : 44100.0;
        const auto ms = [this] (double m) { return (int) std::ceil (m * 0.001 * sr); };
        for (auto& b : preBuf) b.assign ((size_t) ms (210.0) + 4, 0.0f);
        for (int k = 0; k < kLines; ++k) lines[(size_t) k].assign ((size_t) ms (kLineMs[k] * 1.06 + 4.0) + 8, 0.0f);
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < kDiff; ++k)
                diff[(size_t) c][(size_t) k].assign ((size_t) ms (kDiffMs[c][k] * 1.05) + 4, 0.0f);
        update();
        reset();
    }

    void setParameters (const juce::Reverb::Parameters& p) { params = p; update(); }
    const juce::Reverb::Parameters& getParameters() const noexcept { return params; }
    void setPreDelay (float milliseconds) { preMs = juce::jlimit (0.0f, 200.0f, milliseconds); update(); }
    void setLowCut (float hz) { lowCutHz = juce::jlimit (20.0f, 1000.0f, hz); update(); }

    void reset()
    {
        for (auto& b : preBuf) std::fill (b.begin(), b.end(), 0.0f);
        for (auto& l : lines) std::fill (l.begin(), l.end(), 0.0f);
        for (auto& c : diff) for (auto& d : c) std::fill (d.begin(), d.end(), 0.0f);
        lp.fill (0.0f); hp.fill (0.0f); inLp = { 0.0f, 0.0f }; inHp = { 0.0f, 0.0f };
        diffPos = {}; linePos = 0; prePos = 0;
        for (int k = 0; k < kLines; ++k) modPh[(size_t) k] = 0.7f * (float) k;
    }

    void processStereo (float* left, float* right, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            float l = left[i], r = right[i], wl, wr;
            tick (l, r, wl, wr);
            left[i] = l * dryGain + wl;
            right[i] = r * dryGain + wr;
        }
    }

    void processMono (float* samples, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            float wl, wr;
            tick (samples[i], samples[i], wl, wr);
            samples[i] = samples[i] * dryGain + 0.5f * (wl + wr);
        }
    }

private:
    static constexpr int kLines = 8, kDiff = 4;
    // delay lengths at full size (ms): spread, mutually far from simple ratios
    static constexpr double kLineMs[kLines] = { 43.7, 51.9, 58.3, 66.1, 73.9, 82.7, 91.1, 103.3 };
    static constexpr double kDiffMs[2][kDiff] = { { 4.77, 3.59, 12.73, 9.31 }, { 5.03, 3.71, 12.29, 9.67 } };
    static constexpr float kModHz[kLines] = { 0.31f, 0.43f, 0.53f, 0.67f, 0.71f, 0.83f, 0.97f, 1.13f };
    // output taps: two orthogonal sign patterns (rows of a Hadamard matrix)
    // (not the all-ones row: it is an eigenvector of the Householder matrix and would ring like a comb)
    static constexpr float kOutL[kLines] = { 1, 1, -1, -1, 1, 1, -1, -1 };
    static constexpr float kOutR[kLines] = { 1, -1, -1, 1, -1, 1, 1, -1 };
    static constexpr float kInL[kLines] = { 0.5f, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f };
    static constexpr float kInR[kLines] = { 0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f };

    static constexpr float kWetCal = 1.1f;
    double sr = 44100.0;
    juce::Reverb::Parameters params;
    float preMs = 0.0f, lowCutHz = 180.0f;

    std::array<std::vector<float>, 2> preBuf; int prePos = 0, preLen = 0;
    std::array<std::vector<float>, kLines> lines; int linePos = 0;
    std::array<std::array<std::vector<float>, kDiff>, 2> diff;
    std::array<std::array<int, kDiff>, 2> diffPos {}, diffLen {};
    std::array<float, kLines> lineLen {}, modPh {}, lp {}, hp {}, absB {}, absA {};
    std::array<float, 2> inLp {}, inHp {};
    float modDepth = 0.0f, modInc[kLines] {}, hpCoef = 0.0f, inLpCoef = 0.0f, inHpCoef = 0.0f;
    float wetGain = 0.0f, dryGain = 0.0f, width1 = 1.0f, width2 = 0.0f, inGain = 1.0f;
    bool frozen = false;

    void update()
    {
        const float size = juce::jlimit (0.0f, 1.0f, params.roomSize);
        frozen = params.freezeMode >= 0.5f;
        // reverb time (mids): 0.3 s (small room) .. ~8 s (huge hall)
        const float rt60 = 0.3f + 8.0f * std::pow (size, 2.4f);
        const float scale = 0.55f + 0.45f * size;   // smaller rooms: shorter lines, denser echoes
        // damping = how much faster the highs die than the mids (like soft walls)
        const float damp = juce::jlimit (0.0f, 1.0f, params.damping);
        const float rtHigh = rt60 * (0.85f - 0.68f * damp);
        for (int k = 0; k < kLines; ++k)
        {
            lineLen[(size_t) k] = (float) (kLineMs[k] * scale * 0.001 * sr);
            // absorption filter per line (Jot): gain g0 for the lows/mids, gPi for the very top, so every frequency
            // decays at its own reverb time whatever the line length
            const float g0 = frozen ? 1.0f : std::pow (10.0f, -3.0f * lineLen[(size_t) k] / (rt60 * (float) sr));
            const float gPi = frozen ? 1.0f : std::pow (10.0f, -3.0f * lineLen[(size_t) k] / (rtHigh * (float) sr));
            absA[(size_t) k] = (g0 - gPi) / (g0 + gPi);
            absB[(size_t) k] = g0 * (1.0f - absA[(size_t) k]);
            modInc[k] = juce::MathConstants<float>::twoPi * kModHz[k] / (float) sr;
        }
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < kDiff; ++k)
                diffLen[(size_t) c][(size_t) k] = juce::jlimit (1, (int) diff[(size_t) c][(size_t) k].size() - 1, (int) (kDiffMs[c][k] * (0.6 + 0.4 * size) * 0.001 * sr));
        modDepth = (float) (0.00045 * sr);   // +-0.45 ms: enough to smear the modes, too little to hear a chorus
        // the deep lows (sub rumble) fade faster: no boom
        hpCoef = frozen ? 1.0f : std::exp (-juce::MathConstants<float>::twoPi * 25.0f / (float) sr);
        // the input's top end follows the damping too
        const float topHz = 16000.0f * std::pow (3500.0f / 16000.0f, damp);
        // what goes in: band-limited
        inHpCoef = std::exp (-juce::MathConstants<float>::twoPi * lowCutHz / (float) sr);
        inLpCoef = std::exp (-juce::MathConstants<float>::twoPi * juce::jmin (topHz, (float) sr * 0.45f) / (float) sr);
        preLen = juce::jlimit (0, (int) preBuf[0].size() - 2, (int) (preMs * 0.001f * (float) sr));
        // levels: calibrated so the tail sits like juce::Reverb's at the same settings
        wetGain = params.wetLevel * kWetCal * std::pow (0.6f + rt60, -0.25f);
        dryGain = params.dryLevel * 2.0f;
        const float w = juce::jlimit (0.0f, 1.0f, params.width);
        width1 = 0.5f * (1.0f + w); width2 = 0.5f * (1.0f - w);
        inGain = frozen ? 0.0f : 1.0f;
    }

    inline float allpass (int c, int k, float x) noexcept
    {
        auto& buf = diff[(size_t) c][(size_t) k];
        auto& pos = diffPos[(size_t) c][(size_t) k];
        const int len = diffLen[(size_t) c][(size_t) k];
        int rp = pos - len; if (rp < 0) rp += (int) buf.size();
        const float d = buf[(size_t) rp];
        constexpr float g = 0.62f;
        const float v = x + g * d;
        buf[(size_t) pos] = v;
        if (++pos >= (int) buf.size()) pos = 0;
        return d - g * v;
    }

    inline void tick (float l, float r, float& outL, float& outR) noexcept
    {
        // pre-delay: the voice stays clear before the room answers
        float a = l, b = r;
        if (preLen > 0)
        {
            const int psz = (int) preBuf[0].size();
            int rp = prePos - preLen; if (rp < 0) rp += psz;
            a = preBuf[0][(size_t) rp]; b = preBuf[1][(size_t) rp];
            preBuf[0][(size_t) prePos] = l; preBuf[1][(size_t) prePos] = r;
            if (++prePos >= psz) prePos = 0;
        }
        // band-limit what enters the tail
        float in[2] = { a * inGain, b * inGain };
        for (int c = 0; c < 2; ++c)
        {
            inLp[(size_t) c] = in[c] + inLpCoef * (inLp[(size_t) c] - in[c]);
            inHp[(size_t) c] = inLp[(size_t) c] + inHpCoef * (inHp[(size_t) c] - inLp[(size_t) c]);
            float x = inLp[(size_t) c] - inHp[(size_t) c];
            for (int k = 0; k < kDiff; ++k) x = allpass (c, k, x);
            in[c] = x;
        }

        // read the 8 modulated lines
        std::array<float, kLines> v {};
        const int sz = (int) lines[0].size();
        for (int k = 0; k < kLines; ++k)
        {
            auto& ph = modPh[(size_t) k];
            ph += modInc[k]; if (ph > juce::MathConstants<float>::twoPi) ph -= juce::MathConstants<float>::twoPi;
            const float d = lineLen[(size_t) k] - modDepth * (1.0f + std::sin (ph)) * 0.5f;
            float rp = (float) linePos - d;
            while (rp < 0.0f) rp += (float) sz;
            const int i0 = (int) rp; const float fr = rp - (float) i0;
            const int i1 = i0 + 1 >= sz ? 0 : i0 + 1;
            const auto& buf = lines[(size_t) k];
            float y = buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
            // frequency-dependent decay (absorption filter), then the sub rumble out
            lp[(size_t) k] = absB[(size_t) k] * y + absA[(size_t) k] * lp[(size_t) k];
            y = lp[(size_t) k];
            hp[(size_t) k] = y + hpCoef * (hp[(size_t) k] - y);
            v[(size_t) k] = frozen ? y : y - hp[(size_t) k];
        }

        // outputs
        float wl = 0.0f, wr = 0.0f;
        for (int k = 0; k < kLines; ++k) { wl += kOutL[k] * v[(size_t) k]; wr += kOutR[k] * v[(size_t) k]; }

        // Householder mix, then write back with the new input
        float sum = 0.0f;
        for (int k = 0; k < kLines; ++k) sum += v[(size_t) k];
        sum *= 2.0f / (float) kLines;
        for (int k = 0; k < kLines; ++k)
            lines[(size_t) k][(size_t) linePos] = v[(size_t) k] - sum + kInL[k] * in[0] + kInR[k] * in[1];
        if (++linePos >= sz) linePos = 0;

        wl *= wetGain; wr *= wetGain;
        outL = width1 * wl + width2 * wr;
        outR = width1 * wr + width2 * wl;
    }
};
} // namespace tchk
