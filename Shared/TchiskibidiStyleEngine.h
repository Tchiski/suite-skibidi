#pragma once

// Tchiskibidi STYLE plugins: the band. Plays with the host tempo, follows the chords it is
// given, one rhythm/melody "brain" per style. Six instruments, each with its own sound choice,
// volume and density, three big style knobs (groove, ambiance, signature) and a variation seed.
// The same engine renders the stems offline (WAV) and records the notes (MIDI).

#include "TchiskibidiStyleDefs.h"
#include "TchiskibidiReverb.h"

namespace tstyle
{
struct ChordSource
{
    virtual ~ChordSource() = default;
    virtual void chordAt (long step, int& mask, int& root) = 0;   // 12-bit pitch classes, root 0..11
};

struct Settings
{
    std::array<bool, kLayers> on { { true, true, true, true, true, true } };
    std::array<int, kLayers> sound {};
    std::array<float, kLayers> vol { { 0.7f, 0.7f, 0.7f, 0.7f, 0.7f, 0.7f } };
    std::array<float, kLayers> dens { { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f } };
    int dose = 1;
    std::array<float, 3> macro { { 0.5f, 0.5f, 0.4f } };
    float volume = 0.8f;
    std::array<int, kLayers> seeds {};
    std::array<bool, kLayers> audible { { true, true, true, true, true, true } };   // stems: which instruments are heard
    bool notesOnly = false;   // MIDI export: only the notes are needed, no sound is computed
    int perf = 0;             // live pads held: 1 FILL, 2 DROP, 4 BREAK, 8 MONTEE (build-up), 16 STUTTER
    float djf = 0.0f;         // DJ filter: -1 muffled .. 0 untouched .. +1 thin
    float interf = 0.0f;      // Grains: rhythmic, tuned interferences
    bool sharedSpace = false; // the reverb send is returned in spaceOutL/R instead of being processed here
    float swingOverride = -1.0f; // TCHISKI BRRR: one groove for every cassette (0..1), -1 = the style's own
};
enum PerfPad { PadFill = 1, PadDrop = 2, PadBreak = 4, PadBuild = 8, PadStutter = 16 };

struct NoteRec { int layer; int pitch; float vel; double startQ, lenQ; };

class Engine
{
public:
    explicit Engine (StyleId s) : id (s), def (&styleDef (s)) {}

    const StyleId id;
    const StyleDef* def;
    Settings settings;
    ChordSource* chords = nullptr;
    std::vector<NoteRec>* recorder = nullptr;     // offline only (MIDI export)
    std::atomic<float> flash { 0.0f }, level { 0.0f };
    std::array<std::atomic<float>, kLayers> layerLevel {};
    std::array<std::atomic<uint32_t>, kLayers> layerBar {};   // which 16ths each instrument played in the last bar (for the step bars)
    std::atomic<int> uiStep { -1 };                            // current 16th of the bar
    std::atomic<float> kickHit { 0.0f }, snareHit { 0.0f };   // for the animations

    void prepare (double sampleRate, int maxBlock)
    {
        sr = (float) sampleRate; isr = 1.0f / sr;
        block = juce::jmax (16, maxBlock);
        for (auto* b : { &dryL, &dryR, &sendL, &sendR, &spaceOutL, &spaceOutR }) b->assign ((size_t) block, 0.0f);
        stLen = (int) (sr * 4.0f);
        stL.assign ((size_t) stLen, 0.0f); stR.assign ((size_t) stLen, 0.0f);
        chLen = 4096; chL.assign ((size_t) chLen, 0.0f); chR.assign ((size_t) chLen, 0.0f);
        wowLen = 2048; wowL.assign ((size_t) wowLen, 0.0f); wowR.assign ((size_t) wowLen, 0.0f);
        wpos = chPos = wowPos = 0; stutRemaining = 0;
        bass.prepare (sr); lead.prepare (sr); gran.prepare (sr);
        for (auto& k : keys) k.prepare (sr);
        for (auto& k : fxKeys) k.prepare (sr);
        for (auto& p : pad) p.prepare (sr);
        rainHp.set (1500.0f, 0.7f, sr); rainLp.set (7000.0f, 0.7f, sr); hissHp.set (4000.0f, 0.7f, sr);
        wahF.reset();
        reverb.setSampleRate (sampleRate); reverb.setPreDelay (18.0f); reverb.setLowCut (220.0f); reverb.reset();
        lastStep = -1000000; qn = 0; padEnv = 0; toneL = toneR = 0; volSm = settings.volume;
        padAttack = 1.0f - std::exp (-1.0f / (1.2f * sr));
        padRelease = 1.0f - std::exp (-1.0f / (0.8f * sr));
        for (auto& g : gainSm) g = 0.0f;
        for (auto& l : layerLevel) l = 0.0f;
        lastAmb = -1.0f; lastSig = -1.0f;
        dropOn = breakOn = buildOn = fillOn = perfStut = suppressDrums = false;
        dropSm = breakSm = buildSm = djSm = 0.0f; buildProgress = 0.0f; dipLeft = crushLeft = 0; dipG = 1.0f; inT = 1.0f;
        for (auto* f : { &hpL, &hpR, &lpL, &lpR }) f->reset();
        hpL.set (20.0f, 0.9f, sr); hpR.set (20.0f, 0.9f, sr); lpL.set (sr * 0.45f, 0.9f, sr); lpR.set (sr * 0.45f, 0.9f, sr);
        for (auto& m : barMask) m = 0;
        for (auto& m : layerBar) m = 0;
        updateReverb();
    }

    // n <= maxBlock; ppq = host position of the first sample
    void process (float* outL, float* outR, int n, double ppq, double bpm, bool playing)
    {
        n = juce::jmin (n, block);
        bpm = juce::jlimit (40.0, 240.0, bpm);
        const double qPerSample = bpm / 60.0 / sr;
        stepSamples = sr / ((float) (bpm / 60.0 * 4.0));
        quarterHz = (float) (bpm / 60.0);
        updateReverb();

        if (! playing && wasPlaying) { bass.noteOff(); lead.noteOff(); for (auto& k : keys) k.release(); for (auto& k : fxKeys) k.release(); lastStep = -1000000; qn = 0; }
        wasPlaying = playing;

        const auto& s = settings;
        const float amb = s.macro[1], sig = s.macro[2];
        swing = id == StyleId::Trap ? 0.0f : (id == StyleId::Experimental || id == StyleId::Grains) ? def->swingMax * 0.5f : s.macro[0] * def->swingMax;
        if (s.swingOverride >= 0.0f) swing = 0.3f * s.swingOverride;
        const float padTarget = (playing && s.on[3]) ? (s.dose == 0 ? 0.55f : 1.0f) : 0.0f;
        const bool ambient5 = playing && s.on[5] && (id == StyleId::Botanica || id == StyleId::NeoSoul);
        const float ambLvl = 0.5f + 1.0f * amb;
        const float late = id == StyleId::NeoSoul ? sig * 0.04f * sr : 0.0f;
        lateSamples = (int) late;
        float layerPeak[kLayers] {};
        // live pads: muting is smoothed, DROP and BREAK come back on the next bar
        const float dropTarget = dropOn ? 1.0f : 0.0f, breakTarget = breakOn ? 1.0f : 0.0f;
        setupGranulator();
        if (s.notesOnly) granActive = false;
        // an instrument that nobody hears (stem export) is not computed, unless the grains need it
        bool need[kLayers];
        for (int l = 0; l < kLayers; ++l) need[l] = ! s.notesOnly && (s.on[(size_t) l] || gainSm[(size_t) l] > 1.0e-4f) && (s.audible[(size_t) l] || (granActive && l < 5));   // an instrument that is off costs nothing
        const bool needKick = need[0] || (! s.notesOnly && id == StyleId::Trap && (need[2] || need[3]));

        for (int i = 0; i < n; ++i)
        {
            nowQ = ppq + (double) i * qPerSample;
            if (playing)
            {
                const double pos = nowQ * 4.0;
                stepPos = pos;
                const long st = (long) std::floor (pos);
                const float frac = (float) (pos - (double) st);
                if (st < lastStep) lastStep = st - 1;
                if (st > lastStep && ((st & 1) == 0 || frac >= swing)) { lastStep = st; onStep (st); }
            }
            // scheduled events (flams, rolls, late notes, note offs)
            for (int e = 0; e < qn;)
            {
                if (--q[(size_t) e].delay <= 0) { fire (q[(size_t) e]); q[(size_t) e] = q[(size_t) --qn]; }
                else ++e;
            }

            float L[kLayers] {}, R[kLayers] {};
            dropSm += (dropTarget - dropSm) * 0.004f;
            breakSm += (breakTarget - breakSm) * 0.004f;
            // 0 drums
            if (needKick)
            {
                const float k = kick.tick (isr) * 0.95f;
                const float sn = (snare.tick (isr) * 0.55f + clap.tick (isr) * 0.45f) * (1.0f - dropSm);
                const float h = hat.tick (isr) * 0.3f * (1.0f - dropSm);
                L[0] = k + sn + h * (1.0f - hatPan); R[0] = k + sn + h * hatPan;
            }
            // 1 bass
            if (need[1])
            {
                const float b = bass.tick (isr, id == StyleId::Trap ? sig * 1.2f : 0.0f) * 0.62f;
                L[1] = b; R[1] = b;
            }
            // 2 keys
            if (need[2]) for (auto& kv : keys) { const float x = kv.tick (isr) * 0.26f; L[2] += x * (1.0f - kv.pan); R[2] += x * kv.pan; }
            // 3 pads
            padEnv += (padTarget - padEnv) * (padTarget > padEnv ? padAttack : padRelease);
            if (padEnv > 1.0e-4f && need[3])
            {
                const auto& pv = def->pads[(size_t) juce::jlimit (0, kSounds - 1, s.sound[3])];
                for (size_t v = 0; v < pad.size(); ++v)
                {
                    const float x = pad[v].tick (pv.model, pv.bright, sr, isr) * padEnv * 0.11f;
                    const float pn = (v & 1) ? 0.7f : 0.3f;
                    L[3] += x * (1.0f - pn); R[3] += x * pn;
                }
            }
            // 4 percussion
            if (need[4]) for (auto& pc : percs) { const float x = pc.tick (isr) * 0.32f; L[4] += x * (1.0f - pc.pan); R[4] += x * pc.pan; }
            // 5 lead / fx / nature
            if (need[5])
            {
                const float wahA = (id == StyleId::WestCoast || id == StyleId::Funk) ? sig : 0.0f;
                const float x = lead.tick (sr, isr, wahA) * 0.3f;
                L[5] += x * 0.55f; R[5] += x * 0.45f;
                for (auto& kv : fxKeys) { const float y = kv.tick (isr) * 0.22f * (1.0f + 0.25f * sine (5.0f * (float) nowQ)); L[5] += y * (1.0f - kv.pan); R[5] += y * kv.pan; }
                const float sw = sweep.tick (sr, isr) * 0.35f + sweep2.tick (sr, isr) * 0.3f;
                L[5] += sw; R[5] += sw;
                if (ambient5) ambience (L[5], R[5], ambLvl);
                const float bd = bird.tick (isr) * 0.07f * ambLvl;
                for (auto& dp : drops) { const float y = dp.tick (isr) * ambLvl; L[5] += y * 0.6f; R[5] += y * 0.4f; }
                L[5] += bd * (1.0f - birdPan); R[5] += bd * birdPan;
            }

            // signatures that live on the instruments
            if ((id == StyleId::WestCoast || id == StyleId::Funk) && sig > 0.01f)
            {
                const float w = 0.5f - 0.5f * std::cos (kTwoPi * (float) (stepPos * 0.5));
                if (--wahCount <= 0) { wahCount = 16; wahF.set (350.0f + 2600.0f * w, 3.5f, sr); wahF2.set (350.0f + 2600.0f * w, 3.5f, sr); }
                const float a = sig * 0.85f;
                L[2] = L[2] * (1.0f - a) + wahF.tick (L[2]).bp * a * 2.0f;
                R[2] = R[2] * (1.0f - a) + wahF2.tick (R[2]).bp * a * 2.0f;
            }
            if (id == StyleId::Trap && sig > 0.01f)
            {
                const float duck = 1.0f - juce::jmin (0.85f, sig * 0.7f * kick.env());
                L[3] *= duck; R[3] *= duck; L[2] *= duck; R[2] *= duck;
            }
            float dl = 0, dr = 0, sl = 0, srr = 0, chIn = 0, chInR = 0, granInL = 0, granInR = 0;
            static const float sendAmt[kLayers] = { 0.1f, 0.0f, 0.4f, 0.55f, 0.3f, 0.55f };
            for (int l = 0; l < kLayers; ++l)
            {
                if (l == 5 && granActive)
                {
                    // the band (layers 0..4) goes through the granulator; the result is part of layer 5
                    float gl = 0, gr = 0;
                    gran.tick (granInL, granInR, gl, gr, granP[0], granP[1], granP[2], granP[3]);
                    L[5] += gl * granGain; R[5] += gr * granGain;
                    masterGrainL = gl * granMaster; masterGrainR = gr * granMaster;
                }
                float target = (s.on[(size_t) l] && s.audible[(size_t) l]) ? s.vol[(size_t) l] * s.vol[(size_t) l] * 2.0f : 0.0f;
                if (l >= 2) target *= 1.0f - dropTarget;                        // DROP: only kick + bass
                if (l == 0 || l == 1 || l == 4) target *= 1.0f - breakTarget;   // BREAK: only the ambience
                gainSm[(size_t) l] += (target - gainSm[(size_t) l]) * 0.004f;
                const float g = gainSm[(size_t) l];
                const float xl = L[l] * g, xr = R[l] * g;
                if (l < 5 && s.on[(size_t) l]) { const float gv = s.vol[(size_t) l] * s.vol[(size_t) l] * 2.0f; granInL += L[l] * gv; granInR += R[l] * gv; }
                layerPeak[l] = juce::jmax (layerPeak[l], std::abs (xl), std::abs (xr));
                dl += xl; dr += xr;
                float send = sendAmt[l];
                if (id == StyleId::Rnb && (l == 2 || l == 3 || l == 5)) send += sig * 0.3f;
                sl += xl * send; srr += xr * send;
                if (l == 2 || l == 3 || l == 5) { chIn += xl; chInR += xr; }
            }
            // R&B: chorus on piano + pads + voices
            if (id == StyleId::Rnb && sig > 0.01f)
            {
                chL[(size_t) chPos] = chIn; chR[(size_t) chPos] = chInR;
                chorusPh = wrap01 (chorusPh + 0.45f * isr);
                const float dly = (0.012f + 0.004f * sine (chorusPh)) * sr, dry2 = (0.012f + 0.004f * sine (wrap01 (chorusPh + 0.25f))) * sr;
                const float a2 = sig * 0.55f;
                const float cl = readFrac (chL, chLen, chPos, dly) * a2, cr = readFrac (chR, chLen, chPos, dry2) * a2;
                chPos = (chPos + 1) % chLen;
                dl += cl; dr += cr; sl += cl * 0.5f; srr += cr * 0.5f;
            }
            if (id == StyleId::Grains && s.audible[5])
            {
                const float ib = interfBip.tick (isr) * 0.22f;
                float in = 0.0f;
                if (inT < inDur)
                {
                    const float x = inT / inDur;
                    const float chop = sine (0.5f * std::fmod (x * 3.0f, 1.0f));
                    in = interfBp.tick (noise.next()).bp * chop * 0.5f;
                    inT += isr;
                }
                dl += ib * (1.0f - interfPan) + in * interfPan; dr += ib * interfPan + in * (1.0f - interfPan);
                sl += (ib + in) * 0.3f; srr += (ib + in) * 0.3f;
            }
            if (! s.audible[5] && ! (s.audible[0] && s.audible[1] && s.audible[2] && s.audible[3] && s.audible[4])) masterGrainL = masterGrainR = 0.0f;
            dl += masterGrainL; dr += masterGrainR; sl += masterGrainL * 0.4f; srr += masterGrainR * 0.4f;
            masterGrainL = masterGrainR = 0.0f;
            dryL[(size_t) i] = dl; dryR[(size_t) i] = dr; sendL[(size_t) i] = sl; sendR[(size_t) i] = srr;
        }

        if (s.sharedSpace)   // TCHISKI BRRR: one reverb for all the cassettes, the send goes out instead
        {
            for (int i = 0; i < n; ++i) { spaceOutL[(size_t) i] = sendL[(size_t) i]; spaceOutR[(size_t) i] = sendR[(size_t) i]; sendL[(size_t) i] = sendR[(size_t) i] = 0.0f; }
        }
        else reverb.processStereo (sendL.data(), sendR.data(), n);

        const float cut = 18000.0f - 10500.0f * amb;
        const float a = 1.0f - std::exp (-kTwoPi * cut * isr);
        const int fadeN = juce::jmax (8, (int) (0.002f * sr));
        const float masterDrive = id == StyleId::Trap ? 1.0f + 2.0f * sig : id == StyleId::Soul ? 1.1f + 1.4f * sig : 1.1f;
        float peak = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float trim = id == StyleId::Trap ? 0.5f : 1.0f;
            float l = (dryL[(size_t) i] + sendL[(size_t) i]) * trim;
            float r = (dryR[(size_t) i] + sendR[(size_t) i]) * trim;
            toneL += (l - toneL) * a; toneR += (r - toneR) * a;
            l = toneL; r = toneR;
            // Neo Soul / Soul: old tape wobble
            if ((id == StyleId::NeoSoul || id == StyleId::Soul) && sig > 0.01f)
            {
                wowL[(size_t) wowPos] = l; wowR[(size_t) wowPos] = r;
                wowPh = wrap01 (wowPh + 0.6f * isr);
                const float d = (0.006f + sig * 0.0018f * sine (wowPh)) * sr;
                l = readFrac (wowL, wowLen, wowPos, d); r = readFrac (wowR, wowLen, wowPos, d);
                wowPos = (wowPos + 1) % wowLen;
            }
            // MONTEE: the high-pass rises during the build-up; DJ filter
            buildSm += ((buildOn ? buildProgress : 0.0f) - buildSm) * 0.0008f;
            djSm += (s.djf - djSm) * 0.0015f;
            if (--filtCount <= 0)
            {
                filtCount = 16;
                const float hpFromBuild = 20.0f + 1500.0f * buildSm * buildSm;
                const float hpFromDj = djSm > 0.0f ? 20.0f * std::pow (350.0f, djSm) : 20.0f;
                hpL.set (juce::jmax (hpFromBuild, hpFromDj), 0.9f, sr); hpR.set (juce::jmax (hpFromBuild, hpFromDj), 0.9f, sr);
                const float lpc = djSm < 0.0f ? 20000.0f * std::pow (0.0075f, -djSm) : 20000.0f;
                lpL.set (juce::jmin (lpc, sr * 0.45f), 0.9f, sr); lpR.set (juce::jmin (lpc, sr * 0.45f), 0.9f, sr);
            }
            if (buildSm > 0.002f || std::abs (djSm) > 0.003f)
            {
                l = lpL.tick (hpL.tick (l).hp).lp; r = lpR.tick (hpR.tick (r).hp).lp;
            }
            // Grains interferences: short dropouts and crushed blips, in rhythm
            if (dipLeft > 0) { --dipLeft; dipG += (0.15f - dipG) * 0.02f; } else dipG += (1.0f - dipG) * 0.01f;
            l *= dipG; r *= dipG;
            if (crushLeft > 0)
            {
                --crushLeft;
                if (--crushHold <= 0) { crushHold = 6; crushL = std::round (l * 10.0f) / 10.0f; crushR = std::round (r * 10.0f) / 10.0f; }
                l = crushL; r = crushR;
            }
            // STUTTER pad: loop the last 16th while held
            if (s.perf & PadStutter)
            {
                if (! perfStut) { perfStut = true; stutSeg = juce::jmax (64, (int) stepSamples); stutStart = (wpos - stutSeg + stLen) % stLen; stutK = 0; stutCrush = 0.0f; flash = 1.0f; }
                stutRemaining = juce::jmax (stutRemaining, 2 * fadeN + 2);
            }
            else if (perfStut) { perfStut = false; stutRemaining = juce::jmin (stutRemaining, fadeN); }
            // Botanica: glitch stutter
            stL[(size_t) wpos] = l; stR[(size_t) wpos] = r;
            if (stutRemaining > 0)
            {
                const int p = stutK % stutSeg;
                const int idx = (stutStart + p) % stLen;
                float fade = 1.0f;
                if (p < fadeN) fade = (float) p / (float) fadeN;
                else if (stutSeg - p < fadeN) fade = (float) (stutSeg - p) / (float) fadeN;
                float wl = stL[(size_t) idx] * fade, wr = stR[(size_t) idx] * fade;
                if (stutCrush > 0.01f) { const float qq = 4.0f + 28.0f * (1.0f - stutCrush); wl = std::round (wl * qq) / qq; wr = std::round (wr * qq) / qq; }
                const float edge = juce::jmin (1.0f, (float) juce::jmin (stutK, stutRemaining) / (float) fadeN);
                l = l * (1.0f - edge) + wl * edge; r = r * (1.0f - edge) + wr * edge;
                ++stutK; --stutRemaining;
            }
            wpos = (wpos + 1) % stLen;
            volSm += (settings.volume - volSm) * 0.0015f;
            l = std::tanh (l * volSm * masterDrive) / (id == StyleId::Trap ? std::tanh (masterDrive) * 1.1f : 1.0f);
            r = std::tanh (r * volSm * masterDrive) / (id == StyleId::Trap ? std::tanh (masterDrive) * 1.1f : 1.0f);
            if (! std::isfinite (l)) l = 0.0f;
            if (! std::isfinite (r)) r = 0.0f;
            outL[i] = l; outR[i] = r;
            peak = juce::jmax (peak, std::abs (l), std::abs (r));
        }
        level = peak;
        for (int l = 0; l < kLayers; ++l) layerLevel[(size_t) l] = juce::jmax (layerPeak[l], layerLevel[(size_t) l].load() * 0.8f);
    }

private:
    //==========================================================================
    enum Type : uint8_t { KICK, SNARE, CLAP, HAT, BASS_ON, BASS_OFF, KEY_ON, KEY_OFF, PERC, LEAD_ON, LEAD_OFF, FXKEY_ON, FXKEY_OFF, SWEEP, SWEEP2, BIRD, DROP };
    struct Ev { int delay; uint8_t type; float a, b, c; int len; int m; };

    float sr = 44100.0f, isr = 1.0f / 44100.0f, stepSamples = 5000.0f, quarterHz = 2.0f, swing = 0.0f;
    int block = 512, lateSamples = 0;
    long lastStep = -1000000;
    bool wasPlaying = false;
    double nowQ = 0.0, stepPos = 0.0;

    std::array<Ev, 192> q {}; int qn = 0;

    KickV kick; SnareV snare, clap; HatV hat; float hatPan = 0.5f;
    BassV bass;
    std::array<KeyV, 8> keys; int nextKey = 0;
    std::array<KeyV, 6> fxKeys; int nextFxKey = 0;
    Granulator gran;
    std::array<PadV, 4> pad; float padEnv = 0, padAttack = 0, padRelease = 0;
    std::array<PercV, 3> percs; int nextPerc = 0;
    LeadV lead; int leadIdx = 2;
    SweepV sweep, sweep2;
    Bird bird; float birdPan = 0.5f;
    std::array<Ping, 3> drops; int nextDrop = 0;
    Noise noise { 1234u }; SVF rainHp, rainLp, hissHp; float rainPh = 0, rainZ = 0, crackleZ = 0;
    SVF wahF, wahF2; int wahCount = 0;
    std::vector<float> chL, chR; int chLen = 1, chPos = 0; float chorusPh = 0;
    std::vector<float> wowL, wowR; int wowLen = 1, wowPos = 0; float wowPh = 0;
    tchk::Reverb reverb; float lastAmb = -1, lastSig = -1;
    // live pads
    bool dropOn = false, breakOn = false, buildOn = false, fillOn = false, perfStut = false, suppressDrums = false;
    long buildStart = 0, fillStart = 0; float buildProgress = 0, dropSm = 0, breakSm = 0, buildSm = 0, djSm = 0;
    SVF hpL, hpR, lpL, lpR; int filtCount = 0;
    // interferences (Grains)
    Ping interfBip; SVF interfBp; float interfPan = 0.5f, inT = 1, inDur = 0.03f, dipG = 1, crushL = 0, crushR = 0; int dipLeft = 0, crushLeft = 0, crushHold = 0;
    // step bars
    std::array<uint32_t, kLayers> barMask {}; int curSt = 0;
    void mark (int layer) { barMask[(size_t) layer] |= 1u << (curSt & 15); }
    bool granActive = false; float granP[4] { 0.5f, 0.5f, 0.2f, 0.2f }, granGain = 0, granMaster = 0, masterGrainL = 0, masterGrainR = 0;

    void setupGranulator()
    {
        const auto& s = settings;
        const int kind = def->fx[(size_t) juce::jlimit (0, kSounds - 1, s.sound[5])].kind;
        const float sig = s.macro[2];
        granActive = false; granGain = 0; granMaster = 0;
        if (id == StyleId::Grains)
        {
            static const float P[8][4] = { { 0.9f, 0.25f, 0.2f, 0.2f }, { 0.5f, 1.0f, 0.0f, 0.0f }, { 0.6f, 0.4f, 0.9f, 0.1f }, { 0.6f, 0.5f, 0.2f, 0.9f },
                                           { 0.15f, 0.05f, 0.3f, 0.3f }, { 0.6f, 0.4f, 1.0f, 0.1f }, { 1.0f, 0.6f, 0.8f, 0.5f }, { 0.3f, 1.0f, 0.1f, 0.2f } };
            for (int k = 0; k < 4; ++k) granP[k] = P[kind][k];
            granP[0] *= 0.3f + 0.9f * sig;
            granActive = s.on[5];
            granGain = 0.5f + 1.2f * sig;
        }
        else if (id == StyleId::Experimental)
        {
            granP[0] = 0.25f + 0.6f * sig; granP[1] = 0.5f; granP[2] = 0.3f + 0.6f * sig; granP[3] = 0.3f;
            granActive = sig > 0.01f || (s.on[5] && kind == 0);
            granGain = (s.on[5] && kind == 0) ? 1.0f : 0.0f;
            granMaster = sig * 0.7f;
        }
    }
    std::vector<float> dryL, dryR, sendL, sendR;
public:
    std::vector<float> spaceOutL, spaceOutR;
private:
    std::array<float, kLayers> gainSm {};
    float toneL = 0, toneR = 0, volSm = 0.8f;
    std::vector<float> stL, stR;
    int stLen = 1, wpos = 0, stutStart = 0, stutSeg = 1, stutK = 0, stutRemaining = 0;
    float stutCrush = 0;

    static float readFrac (const std::vector<float>& b, int len, int pos, float delay)
    {
        float rp = (float) pos - delay;
        while (rp < 0.0f) rp += (float) len;
        const int i0 = (int) rp; const float t = rp - (float) i0;
        return b[(size_t) (i0 % len)] * (1.0f - t) + b[(size_t) ((i0 + 1) % len)] * t;
    }

    void updateReverb()
    {
        const float amb = settings.macro[1], sig = id == StyleId::Rnb ? settings.macro[2] : 0.0f;
        if (std::abs (amb - lastAmb) < 0.005f && std::abs (sig - lastSig) < 0.005f) return;
        lastAmb = amb; lastSig = sig;
        juce::Reverb::Parameters p;
        p.roomSize = juce::jmin (0.85f, 0.35f + 0.4f * amb + 0.1f * sig);
        p.damping = 0.6f;
        p.wetLevel = 0.3f + 0.45f * amb;
        p.dryLevel = 0.0f;
        p.width = 1.0f;
        reverb.setParameters (p);
    }

    // continuous textures of layer 5 (Botanica nature, Neo Soul vinyl / tape)
    void ambience (float& l, float& r, float lvl)
    {
        const int kind = def->fx[(size_t) juce::jlimit (0, kSounds - 1, settings.sound[5])].kind;
        if (id == StyleId::Botanica)
        {
            const float amount = kind == 0 ? 1.0f : kind == 1 ? 0.35f : kind == 2 ? 0.6f : kind == 4 ? 1.4f : kind == 5 ? 1.7f : kind == 7 ? 0.0f : 0.25f;
            rainPh = wrap01 (rainPh + 0.07f * isr);
            const float amp = (0.6f + 0.4f * sine (rainPh)) * 0.03f * lvl * amount;
            float x = rainLp.tick (rainHp.tick (noise.next()).hp).lp;
            if (kind == 2) x = rainLp.tick (noise.next() * 0.5f).lp * 2.0f;   // water: darker
            if (kind == 4) x = rainLp.tick (noise.next() * 0.3f).lp * (1.0f + 1.5f * sine (wrap01 (rainPh * 3.0f)));   // wind gusts
            const float y = rainZ; rainZ = x;
            l += x * amp; r += (0.8f * y + 0.2f * x) * amp;
            const float dropRate = kind == 0 ? 4.0f : kind == 2 ? 9.0f : kind == 5 ? 10.0f : kind == 7 ? 6.0f : 1.0f;
            if (noise.uni() < dropRate * isr * lvl)
            {
                auto& d = drops[(size_t) nextDrop]; nextDrop = (nextDrop + 1) % (int) drops.size();
                if (kind == 2) d.trig (350.0f + 900.0f * noise.uni(), 1.5f, 40.0f, 80.0f, 0.2f, 0.18f, sr, 3.0f);   // bubbles go up
                else d.trig (2400.0f + 2600.0f * noise.uni(), 1.47f, 140.0f, 320.0f, 0.3f, 0.12f, sr);
            }
        }
        else // Neo Soul
        {
            if (kind == 0 || kind == 3)
            {
                const float hiss = hissHp.tick (noise.next()).hp * (kind == 3 ? 0.03f : 0.012f) * lvl;
                float c = 0.0f;
                if (kind == 0 && noise.uni() < 7.0f * isr * lvl) crackleZ = (noise.uni() < 0.5f ? 1.0f : -1.0f) * (0.05f + 0.15f * noise.uni());
                c = crackleZ; crackleZ *= 0.55f;
                l += hiss + c; r += hiss * 0.9f + c * 0.8f;
            }
        }
    }

    void push (Type t, int delay, float a, float b = 0, float c = 0, int len = 0, int m = 0)
    {
        if (qn >= (int) q.size()) return;
        q[(size_t) qn++] = { juce::jmax (1, delay), t, a, b, c, len, m };
    }

    void record (int layer, int pitch, float vel, int lenSteps, int delaySamples)
    {
        if (recorder == nullptr) return;
        const double start = nowQ + (double) delaySamples / (double) sr * (double) quarterHz;
        recorder->push_back ({ layer, pitch, vel, start, juce::jmax (1, lenSteps) * 0.25 });
    }

    const DrumKit& kit() const { return def->kits[(size_t) juce::jlimit (0, kSounds - 1, settings.sound[0])]; }

    void fire (const Ev& e)
    {
        const auto& s = settings;
        switch (e.type)
        {
            case KICK: kick.trig (kit().kick, e.a, sr); kickHit = 1.0f; break;
            case SNARE:
            {
                snareHit = 1.0f;
                const float crush = id == StyleId::Botanica ? 0.1f + 0.6f * s.macro[2] : 0.0f;
                snare.trig (kit().snare, e.a, crush, sr);
                if (kit().clapLayer >= 0) clap.trig ({ 1, 0, 1300, 13, 1.0f }, e.a * 0.8f, 0.0f, sr);
                break;
            }
            case CLAP: clap.trig ({ 1, 0, 1300, 13, 1.0f }, e.a, 0.0f, sr); break;
            case HAT: hat.trig (kit().hat, e.a, e.b > 0.5f ? 0.25f : 1.0f, sr); hatPan = e.c; break;
            case BASS_ON:
            {
                const auto& bv = def->bass[(size_t) juce::jlimit (0, kSounds - 1, s.sound[1])];
                bass.noteOn (bv.p, e.b, e.c, sr);
                break;
            }
            case BASS_OFF: bass.noteOff(); break;
            case KEY_ON:
            {
                const auto& kv = def->keys[(size_t) juce::jlimit (0, kSounds - 1, s.sound[2])];
                auto& v = keys[(size_t) nextKey]; nextKey = (nextKey + 1) % (int) keys.size();
                v.trig (kv.p, e.b, e.a, e.c, sr);
                if (e.len > 0) push (KEY_OFF, e.len, 0, e.b);
                break;
            }
            case KEY_OFF: for (auto& k : keys) if (std::abs (k.f - mtof (e.b)) < 0.5f) k.release(); break;
            case PERC:
            {
                const auto& pv = def->percs[(size_t) juce::jlimit (0, kSounds - 1, s.sound[4])];
                auto& v = percs[(size_t) nextPerc]; nextPerc = (nextPerc + 1) % (int) percs.size();
                v.trig (pv.model, e.a, pv.tone * (e.b > 0.0f ? e.b : 1.0f), e.c, sr);
                break;
            }
            case LEAD_ON: lead.noteOn ((int) e.c, e.b, e.a, e.c >= 5.0f ? 0.02f : 0.07f, sr, e.len < 0); break;
            case LEAD_OFF: lead.noteOff(); break;
            case FXKEY_ON:
            {
                auto& v = fxKeys[(size_t) nextFxKey]; nextFxKey = (nextFxKey + 1) % (int) fxKeys.size();
                const int model = e.m > 0 ? e.m : 3;
                v.trig ({ model, model == 11 ? 0.4f : 1.0f, model == 11 ? 0.6f : 0.3f }, e.b, e.a, e.c, sr);
                if (e.len > 0) push (FXKEY_OFF, e.len, 0, e.b);
                break;
            }
            case FXKEY_OFF: for (auto& k : fxKeys) if (std::abs (k.f - mtof (e.b)) < 0.5f) k.release(); break;
            case SWEEP: sweep.trig ((int) e.b, e.c, e.a); barMask[5] |= 1u << (curSt & 15); break;
            case SWEEP2: sweep2.trig ((int) e.b, e.c, e.a); break;
            case BIRD: bird.trig (e.b, e.c, juce::jmax (1, e.len), e.a); birdPan = 0.2f + 0.6f * noise.uni(); break;
            default: break;
        }
    }

    // ---------- helpers used by the style brains ----------
    struct Chord { int pcs[12]; int count = 0; int root = 0; int mask = 0; };
    Chord chordAt (long step)
    {
        Chord c;
        int mask = 0, root = 0;
        if (chords != nullptr) chords->chordAt (step, mask, root);
        if (mask == 0) { mask = def->defaultMask; root = def->defaultRoot; }
        c.mask = mask; c.root = root;
        for (int i = 0; i < 12; ++i) if (mask & (1 << ((root + i) % 12))) c.pcs[c.count++] = (root + i) % 12;
        if (c.count == 0) { c.pcs[0] = root; c.count = 1; }
        return c;
    }
    static int near (int pc, int base) { return base + ((pc - base % 12 + 24) % 12); }   // pitch of class pc at or above base
    // chord tone k (k can go above count: next octaves), starting from the root at/above base
    static int tone (const Chord& c, int k, int base)
    {
        const int r = near (c.root, base);
        const int oct = k / c.count, idx = k % c.count;
        return r + ((c.pcs[idx] - c.root + 12) % 12) + 12 * oct;
    }
    int curSeed = 0;
    void seedFor (int layer) { curSeed = settings.seeds[(size_t) juce::jlimit (0, kLayers - 1, layer)]; }
    float rr (long bar, int st, int k) const { return rnd (bar * 31 + (long) curSeed * 7919, st * 17 + k); }
    int variant() const { return (int) (hash32 ((uint32_t) curSeed * 2654435761u + 7u) % 3u); }
    int variantOf (int layer) const { return (int) (hash32 ((uint32_t) settings.seeds[(size_t) layer] * 2654435761u + 7u) % 3u); }
    float doseMul() const { return settings.dose == 0 ? 0.55f : settings.dose == 1 ? 1.0f : 1.45f; }
    float dens (int layer) const { return juce::jlimit (0.0f, 1.6f, settings.dens[(size_t) layer] * 2.0f * doseMul()); }

    void kickAt (float v, int d = 0)  { if (suppressDrums) return; push (KICK, d, v); record (0, 36, v, 1, d); mark (0); }
    void snareAt (float v, int d = 0) { if (suppressDrums) return; push (SNARE, d + (id == StyleId::NeoSoul ? lateSamples : 0), v); record (0, 38, v, 1, d); mark (0); }
    void clapAt (float v, int d = 0)  { if (suppressDrums) return; push (CLAP, d, v); record (0, 39, v, 1, d); mark (0); }
    void hatAt (float v, bool open = false, int d = 0) { if (suppressDrums) return; mark (0); push (HAT, d, v, open ? 1.0f : 0.0f, 0.35f + 0.3f * noise.uni()); record (0, open ? 46 : 42, v, 1, d); }
    void hatRoll (int count, float v)
    {
        const int gap = (int) (stepSamples / (float) count);
        for (int k = 0; k < count; ++k) hatAt (v * (0.7f + 0.3f * (float) k / (float) count), false, 1 + k * gap);
    }
    void bassAt (int pitch, int lenSteps, float rateQ = 2.0f, int d = 0)
    {
        if (id == StyleId::NeoSoul) d += (int) ((float) lateSamples * 0.6f);
        mark (1);
        push (BASS_ON, d, 0.9f, (float) pitch, quarterHz * rateQ);
        push (BASS_OFF, d + (int) (stepSamples * (float) lenSteps) - 32, 0);
        record (1, pitch, 0.9f, lenSteps, d);
    }
    void keyAt (int pitch, float vel, int lenSteps, float pan, int d = 0)
    {
        if (id == StyleId::NeoSoul) d += (int) ((float) lateSamples * 0.8f);
        mark (2);
        push (KEY_ON, d, vel, (float) pitch, pan, (int) (stepSamples * (float) lenSteps));
        record (2, pitch, vel, lenSteps, d);
    }
    void percAt (float vel, int gm, float toneMul = 1.0f, int d = 0) { mark (4); push (PERC, d, vel, toneMul, 0.2f + 0.6f * noise.uni()); record (4, gm, vel, 1, d); }
    void leadAt (int model, int pitch, float vel, int lenSteps, int d = 0, bool reverseSwell = false)
    {
        mark (5);
        push (LEAD_ON, d, vel, (float) pitch, (float) model, reverseSwell ? -1 : 0);
        push (LEAD_OFF, d + (int) (stepSamples * (float) lenSteps) - 64, 0);
        record (5, pitch, vel, lenSteps, d);
    }

    void fxKeyAt (int model, int pitch, float vel, int lenSteps, float pan, int d = 0)
    {
        mark (5);
        push (FXKEY_ON, d, vel, (float) pitch, pan, (int) (stepSamples * (float) lenSteps), model);
        record (5, pitch, vel, lenSteps, d);
    }
    void fxChord (int model, const Chord& c, int base, float vel, int lenSteps, int d = 0)
    {
        for (int k = 0; k < juce::jmin (3, c.count); ++k) fxKeyAt (model, tone (c, k + 1, base), vel, lenSteps, 0.3f + 0.2f * (float) k, d + k * 40);
    }

    void padFollow (const Chord& c, long bar, int st)
    {
        for (int v = 0; v < 4; ++v)
            pad[(size_t) v].tf = mtof ((float) (v < c.count ? near (c.pcs[v], 55) : near (c.root, 55) + 12 * ((v - c.count) % 2 + 1)));
        if (st == 0 && settings.on[3])
            for (int v = 0; v < juce::jmin (4, c.count); ++v) record (3, near (c.pcs[v], 55), 0.6f, 16, 0);
        juce::ignoreUnused (bar);
    }

    //==========================================================================
    void onStep (long s)
    {
        const long bar = (long) std::floor ((double) s / 16.0);
        const int st = (int) (s - bar * 16);
        const Chord c = chordAt (s);
        curSt = st;
        if (st == 0)
        {
            for (int l = 0; l < kLayers; ++l) { layerBar[(size_t) l] = barMask[(size_t) l]; barMask[(size_t) l] = 0; }
        }
        uiStep = st;
        if (settings.on[3] && st == 0) mark (3);
        padFollow (c, bar, st);
        // ---- live pads
        const int held = settings.perf;
        if (held & PadDrop) dropOn = true; else if (dropOn && st == 0) dropOn = false;
        if (held & PadBreak) breakOn = true; else if (breakOn && st == 0) breakOn = false;
        if (held & PadBuild) { if (! buildOn) { buildOn = true; buildStart = s; } }
        else if (buildOn && st == 0) { buildOn = false; buildProgress = 0; push (SWEEP2, 1, 0.9f, 2.0f, 1.5f); }   // the impact when it drops
        if (buildOn) buildProgress = juce::jmin (1.0f, (float) (s - buildStart) / 64.0f);
        if ((held & PadFill) && ! fillOn) fillStart = s;
        fillOn = (held & PadFill) != 0;
        suppressDrums = (fillOn || buildOn) && settings.on[0];
        switch (id)
        {
            case StyleId::Botanica:  stepBotanica (bar, st, c); break;
            case StyleId::WestCoast: stepWestCoast (bar, st, c); break;
            case StyleId::Rnb:       stepRnb (bar, st, c); break;
            case StyleId::NeoSoul:   stepNeoSoul (bar, st, c); break;
            case StyleId::Trap:      stepTrap (bar, st, c); break;
            case StyleId::Funk:      stepFunk (bar, st, c); break;
            case StyleId::Soul:      stepSoul (bar, st, c); break;
            case StyleId::Experimental: stepExperimental (s, bar, st, c); break;
            case StyleId::Grains:    stepGrains (bar, st, c); break;
        }
        suppressDrums = false;
        if (settings.on[0] && (fillOn || buildOn))
        {
            curSt = st;
            if (fillOn)   // a roll on the snare that grows, kick on the downbeat
            {
                const int k = (int) ((s - fillStart) % 16);
                if (st == 0) kickAt (1.0f);
                snareAt (0.35f + 0.65f * (float) k / 15.0f);
                if (k >= 8) snareAt (0.3f + 0.5f * (float) k / 15.0f, (int) (stepSamples * 0.5f));
                if ((st & 1) == 0) hatAt (0.3f);
            }
            else          // build-up: four on the floor, then the snare roll speeds up
            {
                const float p = buildProgress;
                if ((st & 3) == 0 && p < 0.85f) kickAt (0.9f);
                const int every = p < 0.25f ? 4 : p < 0.5f ? 2 : 1;
                if ((st % every) == 0) snareAt (0.3f + 0.6f * p);
                if (p >= 0.75f) snareAt (0.3f + 0.6f * p, (int) (stepSamples * 0.5f));
                if (st == 0 && (int) ((s - buildStart) % 16) == 0) push (SWEEP, 1, 0.5f + 0.4f * p, 0.0f, 16.0f * stepSamples / sr);
            }
        }
        // ---- Grains: interferences, tuned and in rhythm, between kick and snare
        if (id == StyleId::Grains && settings.interf > 0.01f && settings.on[5])
        {
            seedFor (5);
            if (st != 0 && st != 4 && st != 8 && st != 12 && rr (bar & 1, st, 600) < settings.interf * 0.55f)
            {
                const int kind = (int) (rr (bar & 1, st, 601) * 4.0f) & 3;
                interfPan = 0.15f + 0.7f * rr (bar & 1, st, 602);
                barMask[5] |= 1u << (st & 15);
                switch (kind)
                {
                    case 0: interfBip.trig (mtof ((float) tone (c, (int) (rr (bar & 1, st, 603) * (float) c.count * 2.0f), 84)), 2.0f, 30.0f, 80.0f, 0.3f, 0.6f + 0.4f * settings.interf, sr, rr (bar & 1, st, 604) < 0.5f ? 6.0f : -4.0f); break;
                    case 1: interfBp.set (2000.0f + 3000.0f * rr (bar & 1, st, 605), 3.0f, sr); inT = 0.0f; inDur = stepSamples / sr * 0.8f; break;
                    case 2: dipLeft = (int) (stepSamples * 0.35f); break;
                    default: crushLeft = (int) (stepSamples * 0.5f); break;
                }
            }
        }
    }

    // shared bits ---------------------------------------------------------------
    void glitchMaybe (long bar, int st, float g)
    {
        if (g < 0.01f || stutRemaining > 0) return;
        const float p = g * doseMul() * 0.8f * (st >= 12 ? 0.4f : 0.07f);
        if (rr (bar, st, 500) < p)
        {
            stutSeg = juce::jmax (64, (int) (stepSamples * (rr (bar, st, 510) < 0.5f ? 0.5f : 0.25f)));
            stutRemaining = (int) (stepSamples * (rr (bar, st, 520) < 0.6f ? 1.0f : 2.0f));
            stutStart = (wpos - stutSeg + stLen) % stLen;
            stutK = 0; stutCrush = g * 0.8f;
            flash = 1.0f;
        }
    }
    // melodic line that walks on the chord tones
    int walk (const Chord& c, long bar, int st, int base, int span)
    {
        const float r = rr (bar, st, 700);
        const int step = r < 0.3f ? -1 : r < 0.55f ? 1 : r < 0.75f ? 0 : r < 0.9f ? 2 : -2;
        leadIdx = juce::jlimit (0, span - 1, leadIdx + step);
        return tone (c, leadIdx, base);
    }

    //================================================================= BOTANICA
    void stepBotanica (long bar, int st, const Chord& c)
    {
        const auto& s = settings; const int dose = s.dose;
        seedFor (0);
        if (s.on[0])
        {
            const float d = dens (0);
            if (dose >= 1)
            {
                if (st == 0) kickAt (0.95f);
                if (st == 10) kickAt (0.8f);
                if (st == 7 && rr (bar, 7, 1) < 0.35f * d + (bar & 1) * 0.2f) kickAt (0.7f);
                if (st == 4 || st == 12) snareAt (0.9f);
                else if ((st == 7 || st == 15) && rr (bar, st, 30) < 0.3f * d) snareAt (0.28f);
                else if ((bar & 3) == 3 && st >= 13) snareAt (0.35f + 0.15f * (float) (st - 13));
            }
            if ((st & 1) == 0) { if (rr (bar, st, 50) < (dose == 0 ? 0.45f : 0.6f + 0.4f * d)) hatAt ((st % 4 == 2) ? 0.6f : 0.38f); }
            else if (rr (bar, st, 60) < 0.25f * d) hatAt (0.22f);
        }
        seedFor (1);
        if (s.on[1] && dose >= 1)
        {
            struct N { int start, len; float rate; int up; };
            static const N calm[] = { { 0, 6, 2, 0 }, { 8, 4, 3, 0 }, { 12, 3, 4, 0 } };
            static const N busy[] = { { 0, 3, 2, 0 }, { 3, 3, 4, 0 }, { 6, 2, 3, 1 }, { 8, 4, 2, 0 }, { 12, 2, 4, 0 }, { 14, 2, 6, 1 } };
            const bool many = dens (1) > 1.1f || (variant() == 1 && dens (1) > 0.7f);
            const N* pat = many ? busy : calm; const int cnt = many ? 6 : 3;
            for (int i = 0; i < cnt; ++i)
                if (pat[i].start == st)
                    bassAt (near (c.root, 33) + 12 * pat[i].up, pat[i].len, ((bar & 1) && i == cnt - 1) ? 4.0f : pat[i].rate);
        }
        seedFor (2);
        if (s.on[2])
        {
            float p = (dose == 0 ? 0.28f : 0.45f) * dens (2);
            if (st & 1) p *= dens (2) > 1.0f ? 0.45f : 0.0f;
            if (rr (bar * 7 + 3, st, 0) < p)
            {
                int pitch = tone (c, (int) (rr (bar, st, 200) * (float) c.count * 1.5f), 72);
                if (pitch > 88) pitch -= 12;
                keyAt (pitch, 0.35f + 0.4f * rr (bar, st, 310), 3, 0.2f + 0.6f * rr (bar, st, 320));
            }
        }
        seedFor (4);
        if (s.on[4])
        {
            const auto& pv = def->percs[(size_t) juce::jlimit (0, kSounds - 1, s.sound[4])];
            const float d = dens (4);
            if (pv.model == 10) { if (st == 0 && (bar & 1) == 0) percAt (0.6f, 70); }
            else if (pv.model == 3) { if ((st == 3 || st == 6 || st == 11 || st == 14) && rr (bar, st, 80) < 0.5f + 0.3f * d) percAt (0.5f, 60, st == 6 ? 1.3f : 1.0f); }
            else if (pv.model == 5) { if ((st == 3 || st == 10) && rr (bar, st, 81) < 0.6f * d + 0.2f) percAt (0.5f, 75); }
            else if (rr (bar, st, 82) < 0.35f * d) percAt (0.25f + 0.25f * rr (bar, st, 83), 70);
        }
        seedFor (5);
        if (s.on[5])
        {
            const int kind = def->fx[(size_t) juce::jlimit (0, kSounds - 1, s.sound[5])].kind;
            const float birdP = (kind == 1 ? 0.6f : 0.15f) * (0.5f + s.macro[1]) * dens (5);
            if ((st == 2 || st == 9) && rr (bar, st, 400) < birdP)
            {
                const float f0 = 2600.0f + 1800.0f * rr (bar, st, 410);
                push (BIRD, 1, 1.0f, f0, f0 * (rr (bar, st, 420) < 0.5f ? 1.5f : 0.7f), 2 + (int) (rr (bar, st, 430) * 3.0f));
            }
            if (kind == 5 && st == 0 && (bar & 3) == 0 && rr (bar, st, 450) < 0.6f) push (SWEEP2, 1 + (int) (rr (bar, st, 451) * stepSamples * 4.0f), 0.7f, 2.0f, 2.0f);   // thunder
            if (kind == 6 && (st & 3) == 0) push (SWEEP, 1, 0.5f, 4.0f, 0.4f);   // cicadas
            if (kind == 3)
            {
                if (st == 0 && (bar & 1) == 0) push (SWEEP, 1, 0.7f, 4.0f, 2.5f);
                if (st == 6 && rr (bar, st, 440) < 0.5f * dens (5)) push (SWEEP2, 1, 0.6f, 5.0f, 0.5f);
            }
        }
        seedFor (0); glitchMaybe (bar, st, settings.macro[2]);
    }

    //================================================================= WEST COAST
    void stepWestCoast (long bar, int st, const Chord& c)
    {
        const auto& s = settings; const int dose = s.dose;
        seedFor (0);
        if (s.on[0])
        {
            const float d = dens (0);
            if (dose >= 1)
            {
                if (st == 0) kickAt (1.0f);
                if (st == 10) kickAt (0.85f);
                if ((variant() == 0 && st == 7) || (variant() == 1 && st == 3) || (variant() == 2 && st == 11)) if (rr (bar, st, 1) < 0.6f + 0.3f * d) kickAt (0.75f);
                if (st == 4 || st == 12) snareAt (0.95f);
                if (st == 15 && (bar & 1) && rr (bar, st, 2) < 0.5f * d) snareAt (0.3f);
            }
            if ((st & 1) == 0) hatAt (st % 4 == 0 ? 0.5f : 0.4f, st == 14 && rr (bar, st, 3) < 0.6f);
            else if (rr (bar, st, 4) < 0.45f * d) hatAt (0.22f);
        }
        seedFor (1);
        if (s.on[1] && dose >= 1)
        {
            // G-funk line: root, octave pop, fifth, seventh, slide back
            struct N { int st, len, k; };
            static const N A[] = { { 0, 3, 0 }, { 3, 2, 3 }, { 6, 2, 2 }, { 8, 3, 0 }, { 11, 2, 1 }, { 14, 2, 3 } };
            static const N B[] = { { 0, 6, 0 }, { 7, 1, 0 }, { 8, 3, 2 }, { 12, 2, 1 }, { 14, 2, 0 } };
            const bool busy = dens (1) > 0.8f;
            const N* pat = busy ? A : B; const int cnt = busy ? 6 : 5;
            for (int i = 0; i < cnt; ++i)
                if (pat[i].st == st) bassAt (tone (c, pat[i].k, 33), pat[i].len, 2.0f);
        }
        seedFor (2);
        if (s.on[2])
        {
            const auto& kv = def->keys[(size_t) juce::jlimit (0, kSounds - 1, s.sound[2])];
            const float d = dens (2);
            const bool stab = kv.p.model == 6;   // clavi: short 16th stabs
            const bool hit = stab ? ((st == 2 || st == 6 || st == 10 || st == 13) && rr (bar, st, 90) < 0.6f + 0.3f * d)
                                  : (st == 0 || (st == 8 && d > 0.6f) || (st == 14 && rr (bar, st, 91) < 0.3f * d));
            if (hit && (dose >= 1 || st == 0))
                for (int k = 0; k < juce::jmin (4, c.count); ++k)
                    keyAt (tone (c, k, 57), 0.45f, stab ? 1 : (st == 0 ? 7 : 5), 0.3f + 0.13f * (float) k);
        }
        seedFor (4);
        if (s.on[4])
        {
            const auto& pv = def->percs[(size_t) juce::jlimit (0, kSounds - 1, s.sound[4])];
            const float d = dens (4);
            if (pv.model == 0) { if (rr (bar, st, 100) < 0.5f + 0.4f * d) percAt ((st & 1) ? 0.25f : 0.45f, 70); }
            else if (pv.model == 1) { if (st == 4 || st == 12 || ((st & 3) == 2 && d > 0.9f)) percAt (0.55f, 54); }
            else if (pv.model == 9) { if ((st == 4 || st == 12) || (st == 11 && rr (bar, st, 101) < 0.5f * d)) percAt (0.6f, 39); }
            else if ((st == 2 || st == 3 || st == 7 || st == 10 || st == 14) && rr (bar, st, 102) < 0.45f + 0.3f * d) percAt (0.5f, 63, st == 3 || st == 10 ? 1.25f : 1.0f);
        }
        seedFor (5);
        if (s.on[5])
        {
            const int model = def->fx[(size_t) juce::jlimit (0, kSounds - 1, s.sound[5])].kind;   // 0..3 = lead models
            const float d = dens (5);
            const int phrase = (int) (bar & 1);
            struct N { int st, len; };
            static const N A0[] = { { 0, 6 }, { 8, 4 }, { 12, 4 } }, A1[] = { { 2, 10 }, { 12, 4 } };
            static const N B0[] = { { 0, 12 }, { 14, 2 } },          B1[] = { { 0, 6 }, { 8, 8 } };
            const N* pat = variant() == 1 ? (phrase ? B1 : B0) : (phrase ? A1 : A0);
            const int cnt = variant() == 1 ? 2 : (phrase ? 2 : 3);
            const bool playThisBar = dose == 2 || (bar & 3) >= 2 || d > 0.8f;
            if (playThisBar)
                for (int i = 0; i < cnt; ++i)
                    if (pat[i].st == st && rr (bar, st, 110) < 0.55f + 0.4f * d)
                        leadAt (model, walk (c, bar, st, model == 0 ? 84 : 72, juce::jmax (3, c.count * 2)), 0.7f, pat[i].len);
        }
    }

    //================================================================= R&B
    void stepRnb (long bar, int st, const Chord& c)
    {
        const auto& s = settings; const int dose = s.dose;
        seedFor (0);
        if (s.on[0])
        {
            const float d = dens (0);
            const bool trapB = juce::jlimit (0, kSounds - 1, s.sound[0]) == 2;
            if (dose >= 1)
            {
                if (st == 0) kickAt (0.9f);
                if ((st == 6 && variant() != 2) || (st == 9 && variant() == 2)) if (rr (bar, st, 1) < 0.5f + 0.3f * d) kickAt (0.7f);
                if (st == 10 && rr (bar, st, 2) < 0.7f) kickAt (0.8f);
                if (st == 4 || st == 12) snareAt (0.85f);
            }
            if (trapB) { if ((st & 1) == 0) { if (st == 14 && d > 0.6f) hatRoll (3, 0.35f); else hatAt (0.4f); } }
            else if (rr (bar, st, 3) < 0.55f + 0.4f * d) hatAt ((st & 1) ? 0.18f + 0.1f * rr (bar, st, 4) : 0.35f);
        }
        seedFor (1);
        if (s.on[1] && dose >= 1)
        {
            if (st == 0) bassAt (near (c.root, 33), 7);
            if (st == 8 && dens (1) > 0.4f) bassAt (near (c.root, 33), 3);
            if (st == 11 && dens (1) > 0.8f) bassAt (tone (c, 2, 33), 2);
            if (st == 14 && dens (1) > 1.0f) bassAt (tone (c, 1, 33), 2);
        }
        seedFor (2);
        if (s.on[2])
        {
            const float d = dens (2);
            if (st == 0 || (st == 8 && (d > 0.7f || dose == 2)))
            {
                const int n = juce::jmin (4, c.count);
                for (int k = 0; k < n; ++k) keyAt (tone (c, k, 57), 0.4f, st == 0 ? 8 : 6, 0.3f + 0.13f * (float) k, k * 90);   // a little roll
                if (c.count < 5) keyAt (near (c.root, 57) + 14, 0.3f, 6, 0.7f, 400);                                           // add the 9th
            }
            if ((st == 6 || st == 14) && rr (bar, st, 120) < 0.3f * d) keyAt (tone (c, 1 + (int) (rr (bar, st, 121) * 3.0f), 69), 0.3f, 2, 0.6f);
        }
        seedFor (4);
        if (s.on[4])
        {
            const auto& pv = def->percs[(size_t) juce::jlimit (0, kSounds - 1, s.sound[4])];
            const float d = dens (4);
            if (pv.model == 4 || pv.model == 9) { if (st == 4 || st == 12 || (st == 15 && rr (bar, st, 130) < 0.3f * d)) percAt (0.8f, 39); }
            else if (pv.model == 8) { if ((st == 2 || st == 10) && rr (bar, st, 131) < 0.5f + 0.4f * d) percAt (0.4f, 81); }
            else if (rr (bar, st, 132) < 0.4f * d) percAt ((st & 1) ? 0.2f : 0.35f, 70);
        }
        seedFor (5);
        if (s.on[5])
        {
            const int kind = def->fx[(size_t) juce::jlimit (0, kSounds - 1, s.sound[5])].kind;
            const float d = dens (5);
            // 0 ooh, 1 aah, 2 chopped, 3 reverse, 4 low ooh, 5 chopped aah, 6 flute, 7 talkbox
            static const int models[kSounds] = { 5, 6, 5, 5, 5, 6, 4, 1 };
            const int model = models[juce::jlimit (0, kSounds - 1, kind)];
            const int base = kind == 4 ? 60 : 72;
            if (kind == 3) { if (st == 8 && ((bar & 1) || d > 0.8f)) leadAt (model, tone (c, (int) (bar & 3) % c.count, base), 0.8f, 8, 0, true); }
            else if (kind == 2 || kind == 5) { if (st >= 8 && (st & 1) == 0 && ((bar & 1) || d > 1.0f) && rr (bar, st, 140) < 0.5f + 0.3f * d) leadAt (model, tone (c, (st / 2) % c.count, base), 0.6f, 1); }
            else if ((st == 2 || st == 7 || st == 10 || st == 13) && rr (bar, st, 141) < 0.3f + 0.3f * d) leadAt (model, walk (c, bar, st, base, c.count * 2), 0.6f, st == 2 ? 3 : 2);
        }
    }

    //================================================================= NEO SOUL
    void stepNeoSoul (long bar, int st, const Chord& c)
    {
        const auto& s = settings; const int dose = s.dose;
        seedFor (0);
        if (s.on[0])
        {
            const float d = dens (0);
            if (dose >= 1)
            {
                if (st == 0) kickAt (0.9f);
                if (st == 7 && rr (bar, st, 1) < 0.7f) kickAt (0.65f);
                if (st == 10 && (variant() != 1 || (bar & 1))) kickAt (0.75f);
                if (st == 13 && rr (bar, st, 2) < 0.35f * d) kickAt (0.5f);
                if (st == 4 || st == 12) snareAt (0.85f);
                else if ((st == 3 || st == 9 || st == 15) && rr (bar, st, 3) < 0.35f * d) snareAt (0.18f);
            }
            if ((st & 1) == 0) hatAt (st % 4 == 0 ? 0.45f : 0.32f);
            else if (rr (bar, st, 4) < 0.3f * d) hatAt (0.15f);
        }
        seedFor (1);
        if (s.on[1] && dose >= 1)
        {
            struct N { int st, len, k; };
            static const N A[] = { { 0, 5, 0 }, { 6, 2, 2 }, { 8, 3, 0 }, { 11, 2, 1 }, { 13, 3, 2 } };
            for (const auto& n : A)
                if (n.st == st && (n.st == 0 || n.st == 8 || rr (bar, st, 150) < 0.5f + 0.35f * dens (1)))
                    bassAt (tone (c, n.k, 33), n.len);
        }
        seedFor (2);
        if (s.on[2])
        {
            const float d = dens (2);
            // rich voicing: chord tones + the 9th, comped on syncopated beats
            static const int comp[2][4] = { { 0, 6, 10, -1 }, { 2, 8, 14, -1 } };
            const auto* cp = comp[(bar + variant()) & 1];
            for (int i = 0; i < 4 && cp[i] >= 0; ++i)
                if (cp[i] == st && (i == 0 || rr (bar, st, 160) < 0.45f + 0.35f * d) && (dose >= 1 || i == 0))
                {
                    for (int k = 1; k < juce::jmin (5, c.count + 1); ++k) keyAt (tone (c, k, 55), 0.38f, 5, 0.25f + 0.12f * (float) k, k * 60);
                    keyAt (near (c.root, 55) + 14, 0.32f, 5, 0.75f, 300);
                }
        }
        seedFor (4);
        if (s.on[4])
        {
            const auto& pv = def->percs[(size_t) juce::jlimit (0, kSounds - 1, s.sound[4])];
            const float d = dens (4);
            if (pv.model == 2 || pv.model == 3) { if ((st == 3 || st == 6 || st == 10 || st == 11 || st == 14) && rr (bar, st, 170) < 0.4f + 0.35f * d) percAt (0.5f, 63, (st == 6 || st == 14) ? 1.3f : 1.0f); }
            else if (pv.model == 1) { if (st == 4 || st == 12) percAt (0.45f, 54); }
            else if (rr (bar, st, 171) < 0.4f + 0.3f * d) percAt ((st & 1) ? 0.2f : 0.35f, 70);
        }
        seedFor (5);
        if (s.on[5])
        {
            const int kind = def->fx[(size_t) juce::jlimit (0, kSounds - 1, s.sound[5])].kind;
            const float d = dens (5);
            if (kind == 1)   // flute phrases
            {
                if ((st == 0 || st == 3 || st == 6 || st == 10) && (st == 0 || rr (bar, st, 180) < 0.45f + 0.3f * d))
                    leadAt (4, walk (c, bar, st, 72, c.count * 2), 0.6f, st == 6 ? 4 : 3);
            }
            if ((kind == 2 || kind == 6 || kind == 7) && (st & 1) == 0 && rr (bar, st, 181) < 0.3f + 0.3f * d)
                fxKeyAt (kind == 2 ? 13 : kind == 6 ? 9 : 8, tone (c, (int) (rr (bar, st, 182) * (float) c.count * 2.0f), 67), 0.45f, 2, 0.3f + 0.4f * rr (bar, st, 183));
            if ((kind == 4 || kind == 5) && (st == 0 || st == 3 || st == 6 || st == 10) && (st == 0 || rr (bar, st, 184) < 0.45f + 0.3f * d))
                leadAt (kind == 4 ? 7 : 6, walk (c, bar, st, kind == 4 ? 67 : 72, c.count * 2), 0.6f, st == 6 ? 4 : 3);
        }
    }

    //================================================================= TRAP
    void stepTrap (long bar, int st, const Chord& c)
    {
        const auto& s = settings; const int dose = s.dose;
        const int kitIdx = juce::jlimit (0, kSounds - 1, s.sound[0]);
        const bool drill = kitIdx == 2;
        const float rolls = s.macro[0];
        seedFor (0);
        if (s.on[0])
        {
            const float d = dens (0);
            static const int kA[] = { 0, 7, 10 }, kB[] = { 0, 3, 11 }, kC[] = { 0, 6, 9, 14 };
            const int* kp = variant() == 0 ? kA : variant() == 1 ? kB : kC; const int kc = variant() == 2 ? 4 : 3;
            if (dose >= 1)
            {
                for (int i = 0; i < kc; ++i) if (kp[i] == st && (i == 0 || rr (bar, st, 1) < 0.65f + 0.3f * d)) kickAt (i == 0 ? 1.0f : 0.85f);
                if (drill) { if (st == 8 || (st == 3 && (bar & 1)) || (st == 13 && rr (bar, st, 2) < 0.5f)) snareAt (0.9f); }
                else if (st == 8) snareAt (1.0f);
                if (! drill && st == 15 && (bar & 3) == 3 && rr (bar, st, 3) < 0.6f * d) snareAt (0.4f);
            }
            if ((st & 1) == 0 || drill)
            {
                const float rp = rolls * (0.15f + 0.45f * d) * (st >= 12 ? 1.6f : 1.0f);
                if (rr (bar, st, 4) < rp) hatRoll (rr (bar, st, 5) < 0.5f ? 3 : (rolls > 0.6f ? 4 : 2), 0.4f);
                else if ((st & 1) == 0) hatAt (st % 4 == 0 ? 0.5f : 0.38f);
            }
        }
        seedFor (1);
        if (s.on[1] && dose >= 1)
        {
            // the 808 follows the kick, glides to the octave sometimes
            static const int bA[] = { 0, 7, 10 }, bB[] = { 0, 3, 11 }, bC[] = { 0, 6, 9, 14 };
            const int vk = variantOf (0); const int* bp = vk == 0 ? bA : vk == 1 ? bB : bC; const int bc = vk == 2 ? 4 : 3;
            for (int i = 0; i < bc; ++i)
                if (bp[i] == st)
                {
                    const int next = i + 1 < bc ? bp[i + 1] : 16;
                    int pitch = near (c.root, 31);
                    if (i > 0 && rr (bar, st, 200) < 0.3f * dens (1)) pitch += 12;
                    if (i == bc - 1 && (bar & 1) && rr (bar, st, 201) < 0.5f) pitch = tone (c, 2, 31);
                    bassAt (pitch, next - st);
                }
        }
        seedFor (2);
        if (s.on[2])
        {
            const float d = dens (2);
            // dark arpeggio, 2-bar loop
            static const int arps[3][16] = { { 0, -1, -1, 2, -1, -1, 1, -1, 3, -1, -1, 2, -1, 1, -1, -1 },
                                             { 0, -1, 2, -1, 1, -1, -1, 3, -1, 2, -1, -1, 1, -1, 0, -1 },
                                             { 3, -1, -1, 1, -1, 2, -1, -1, 0, -1, 1, -1, -1, 2, -1, 4 } };
            int a = arps[variant()][st];
            if (a >= 0 && rr (bar & 1, st, 212) < 0.35f) a += 1;
            if (a >= 0 && (rr (bar & 1, st, 210) < 0.75f + 0.25f * d) && (dose >= 1 || st == 0))
                keyAt (tone (c, a + (int) ((bar & 1) * (st > 7 ? 1 : 0)), 68), 0.5f, 3, 0.35f + 0.3f * rr (bar & 1, st, 211));
        }
        seedFor (4);
        if (s.on[4])
        {
            const auto& pv = def->percs[(size_t) juce::jlimit (0, kSounds - 1, s.sound[4])];
            const float d = dens (4);
            if (pv.model == 4 || pv.model == 9) { if (st == 8 || (st == 6 && rr (bar, st, 220) < 0.4f * d)) percAt (0.7f, 39); }
            else if (pv.model == 0) { if ((st & 1) == 0 && rr (bar, st, 221) < 0.5f + 0.3f * d) percAt (0.3f, 70); }
            else if ((st == 5 || st == 11 || st == 14) && rr (bar, st, 222) < 0.4f + 0.3f * d) percAt (0.5f, pv.model == 5 ? 75 : 56, st == 11 ? 1.3f : 1.0f);
        }
        seedFor (5);
        if (s.on[5])
        {
            const int kind = def->fx[(size_t) juce::jlimit (0, kSounds - 1, s.sound[5])].kind;
            const float sb = stepSamples / sr;   // seconds per step
            if (kind == 0 && (bar & 1) == 1 && st == 0) push (SWEEP, 1, 0.8f, 0.0f, 16.0f * sb);
            if (kind == 1 && (bar & 1) == 1 && st == 8) push (SWEEP, 1, 0.8f, 1.0f, 8.0f * sb);
            if (kind == 2 && (bar & 3) == 0 && st == 0) push (SWEEP, 1, 0.9f, 2.0f, 1.5f);
            if (kind == 3 && (bar & 1) == 0 && st == 0) push (SWEEP, 1, 0.6f, 3.0f, 8.0f * sb);
            if (kind == 4 && st == 0 && (bar & 1) == 0) leadAt (5, tone (c, 2, 72), 0.75f, 2);
            if (kind == 5 && (st & 1) == 0 && rr (bar & 1, st, 230) < 0.35f + 0.3f * dens (5)) leadAt (4, tone (c, (int) (rr (bar & 1, st, 233) * (float) c.count * 1.5f), 72), 0.65f, 2);
            if (kind == 6 && (st & 1) == 0 && rr (bar & 1, st, 231) < 0.35f + 0.3f * dens (5)) fxKeyAt (3, tone (c, (int) (rr (bar & 1, st, 232) * (float) c.count * 2.0f), 72), 0.5f, 2, 0.5f);
            if (kind == 7) { if ((bar & 1) == 1 && st == 0) push (SWEEP, 1, 0.7f, 0.0f, 16.0f * sb); if ((bar & 1) == 0 && st == 0) push (SWEEP2, 1, 0.8f, 2.0f, 1.2f); }
            if (dose == 2 && kind != 2 && kind != 7 && (bar & 7) == 0 && st == 0) push (SWEEP2, 1, 0.7f, 2.0f, 1.2f);
        }
    }

    // the "lead / fx" layer of Funk and Soul: 8 kinds
    void hornsAndVoices (long bar, int st, const Chord& c, const int* map)
    {
        const auto& s = settings;
        const int kind = def->fx[(size_t) juce::jlimit (0, kSounds - 1, s.sound[5])].kind;
        const int what = map[kind];   // 0 section stabs, 1 lead (model in map[8+kind]), 2 fx-key arps (model in map[8+kind]), 3 long section chords
        const int model = map[8 + kind];
        const float d = dens (5);
        switch (what)
        {
            case 0:
                if ((st == 6 && (bar & 1)) || (st == 14 && rr (bar, st, 240) < 0.4f + 0.3f * d) || (st == 0 && (bar & 3) == 0)) fxChord (11, c, 60, 0.6f, st == 0 ? 3 : 1);
                if (kind == 5 && (st == 3 || st == 11) && rr (bar, st, 241) < 0.5f * d) fxChord (11, c, 60, 0.5f, 1);
                break;
            case 1:
                if ((bar & 1) == 1 || d > 1.0f)
                    if ((st == 0 || st == 3 || st == 6 || st == 8 || st == 12) && rr (bar, st, 242) < 0.4f + 0.35f * d)
                        leadAt (model, walk (c, bar, st, model == 0 ? 84 : 72, juce::jmax (3, c.count * 2)), 0.65f, st == 8 ? 4 : 2);
                break;
            case 2:
                if ((st & 1) == 0 && rr (bar, st, 243) < 0.3f + 0.3f * d) fxKeyAt (model, tone (c, (int) (rr (bar, st, 244) * (float) c.count * 2.0f), 67), 0.45f, 2, 0.3f + 0.4f * rr (bar, st, 245));
                break;
            default:
                if (st == 0) fxChord (11, c, 60, 0.45f, 15);
                break;
        }
    }

    //================================================================= FUNK
    void stepFunk (long bar, int st, const Chord& c)
    {
        const auto& s = settings; const int dose = s.dose;
        seedFor (0);
        if (s.on[0])
        {
            const float d = dens (0);
            if (dose >= 1)
            {
                if (st == 0) kickAt (1.0f);
                if (st == 10) kickAt (0.85f);
                if ((variant() == 0 && st == 3) || (variant() == 1 && st == 7) || (variant() == 2 && st == 13)) if (rr (bar, st, 1) < 0.6f + 0.3f * d) kickAt (0.75f);
                if (st == 4 || st == 12) snareAt (0.95f);
                else if ((st == 7 || st == 9 || st == 15) && rr (bar, st, 2) < 0.3f + 0.3f * d) snareAt (0.18f);
            }
            const bool open = st == 14 || (variant() == 1 && st == 6);
            if (rr (bar, st, 3) < (dose == 0 ? 0.5f : 0.8f + 0.2f * d)) hatAt ((st & 1) ? 0.25f : ((st & 3) == 0 ? 0.5f : 0.4f), open);
        }
        seedFor (1);
        if (s.on[1] && dose >= 1)
        {
            struct N { int st, len, k; float p; };
            static const N A[] = { { 0, 2, 0, 1.0f }, { 3, 1, 4, 0.7f }, { 4, 1, 0, 0.5f }, { 6, 2, 3, 0.8f }, { 8, 1, 0, 0.9f }, { 10, 1, 2, 0.6f }, { 11, 1, 4, 0.6f }, { 13, 1, 0, 0.5f }, { 14, 2, 1, 0.7f } };
            for (const auto& n : A)
                if (n.st == st && (n.p >= 1.0f || rr (bar, st, 150) < n.p * (0.5f + 0.5f * dens (1))))
                    bassAt (tone (c, n.k, 33), n.len);
        }
        seedFor (2);
        if (s.on[2])
        {
            const auto& kv = def->keys[(size_t) juce::jlimit (0, kSounds - 1, s.sound[2])];
            const float d = dens (2);
            if (kv.p.model == 4)   // organ: long chords
            {
                if (st == 0 || (st == 8 && d > 0.6f)) for (int k = 0; k < juce::jmin (4, c.count); ++k) keyAt (tone (c, k, 55), 0.4f, 7, 0.3f + 0.13f * (float) k);
            }
            else if ((st & 1) == 1 || st == 2 || st == 10)   // chops on the off-beats
            {
                if (rr (bar, st, 160) < 0.35f + 0.35f * d && (dose >= 1 || (st & 3) == 2))
                    for (int k = 1; k < juce::jmin (4, c.count + 1); ++k) keyAt (tone (c, k, 60), 0.45f, 1, 0.35f + 0.1f * (float) k);
            }
        }
        seedFor (4);
        if (s.on[4])
        {
            const auto& pv = def->percs[(size_t) juce::jlimit (0, kSounds - 1, s.sound[4])];
            const float d = dens (4);
            switch (pv.model)
            {
                case 2: case 3: if ((st == 2 || st == 3 || st == 7 || st == 10 || st == 11 || st == 14) && rr (bar, st, 170) < 0.45f + 0.35f * d) percAt (0.5f, 63, (st == 3 || st == 11) ? 1.3f : 1.0f); break;
                case 6: case 12: if ((st & 1) == 0 && rr (bar, st, 171) < 0.5f + 0.3f * d) percAt ((st & 3) == 0 ? 0.55f : 0.35f, 56); break;
                case 1: if (st == 4 || st == 12 || (st == 15 && d > 0.9f)) percAt (0.5f, 54); break;
                case 9: if (st == 4 || st == 12) percAt (0.6f, 39); break;
                default: if (rr (bar, st, 172) < 0.45f + 0.35f * d) percAt ((st & 1) ? 0.22f : 0.38f, 70); break;
            }
        }
        seedFor (5);
        if (s.on[5])
        {
            static const int map[16] = { 0, 1, 1, 1, 1, 0, 1, 1,   0, 7, 3, 1, 4, 11, 0, 6 };
            hornsAndVoices (bar, st, c, map);
        }
    }

    //================================================================= SOUL
    void stepSoul (long bar, int st, const Chord& c)
    {
        const auto& s = settings; const int dose = s.dose;
        seedFor (0);
        if (s.on[0])
        {
            const float d = dens (0);
            const int kitIdx = juce::jlimit (0, kSounds - 1, s.sound[0]);
            const bool fourFloor = kitIdx == 2 || kitIdx == 6;
            if (dose >= 1)
            {
                if (fourFloor ? (st & 3) == 0 : (st == 0 || st == 8)) kickAt (0.9f);
                if (! fourFloor && st == 10 && rr (bar, st, 1) < 0.4f + 0.3f * d) kickAt (0.7f);
                if (st == 4 || st == 12) snareAt (0.9f);
                if (st == 15 && (bar & 3) == 3 && rr (bar, st, 2) < 0.5f * d) snareAt (0.35f);
            }
            if ((st & 1) == 0) hatAt ((st & 3) == 0 ? 0.45f : 0.35f, fourFloor && (st & 3) == 2);
            else if (rr (bar, st, 3) < 0.15f * d) hatAt (0.18f);
        }
        seedFor (1);
        if (s.on[1] && dose >= 1)
        {
            // walking line on the quarter notes, with pickups
            static const int walkA[4] = { 0, 2, 1, 3 }, walkB[4] = { 0, 1, 2, 4 };
            const int* w = variant() == 1 ? walkB : walkA;
            if ((st & 3) == 0) bassAt (tone (c, w[st / 4], 33), 3);
            else if ((st == 6 || st == 14) && rr (bar, st, 150) < 0.3f + 0.35f * dens (1)) bassAt (tone (c, 2, 33), 1);
        }
        seedFor (2);
        if (s.on[2])
        {
            const auto& kv = def->keys[(size_t) juce::jlimit (0, kSounds - 1, s.sound[2])];
            const float d = dens (2);
            if (kv.p.model == 4) { if (st == 0 || (st == 8 && d > 0.6f)) for (int k = 0; k < juce::jmin (4, c.count); ++k) keyAt (tone (c, k, 55), 0.4f, 7, 0.3f + 0.13f * (float) k); }
            else if (st == 4 || st == 12 || ((st == 10 || st == 14) && rr (bar, st, 160) < 0.35f * d) || (st == 0 && dose == 0))
                for (int k = 0; k < juce::jmin (4, c.count); ++k) keyAt (tone (c, k, 57), 0.42f, 2, 0.3f + 0.13f * (float) k, k * 30);
        }
        seedFor (4);
        if (s.on[4])
        {
            const auto& pv = def->percs[(size_t) juce::jlimit (0, kSounds - 1, s.sound[4])];
            const float d = dens (4);
            if (pv.model == 1 || pv.model == 9 || pv.model == 4) { if (st == 4 || st == 12 || (pv.model == 1 && (st & 1) == 0 && d > 1.0f)) percAt (st == 4 || st == 12 ? 0.6f : 0.25f, pv.model == 1 ? 54 : 39); }
            else if (pv.model == 2 || pv.model == 3) { if ((st == 3 || st == 6 || st == 10 || st == 14) && rr (bar, st, 170) < 0.4f + 0.35f * d) percAt (0.45f, 63, st == 6 ? 1.3f : 1.0f); }
            else if (rr (bar, st, 171) < 0.4f + 0.3f * d) percAt ((st & 1) ? 0.2f : 0.35f, 70);
        }
        seedFor (5);
        if (s.on[5])
        {
            static const int map[16] = { 0, 1, 2, 1, 1, 1, 2, 3,   0, 5, 13, 7, 6, 4, 3, 0 };
            hornsAndVoices (bar, st, c, map);
        }
    }

    //================================================================= EXPERIMENTAL
    void stepExperimental (long s0, long bar, int st, const Chord& c)
    {
        const auto& s = settings; const int dose = s.dose;
        const float chaos = s.macro[0];
        seedFor (0);
        if (s.on[0])
        {
            const float d = dens (0);
            // polyrhythms on the absolute step: 5 against 7 against 3
            const int a = 5 + variant(), b = 7 - variant(), h = 3 + (variant() == 2 ? 1 : 0);
            if (dose >= 1 && (s0 % a) == 0) kickAt (0.9f);
            if (dose >= 1 && ((s0 + 3) % b) == 0) snareAt (0.8f);
            if ((s0 % h) == 0 && rr (bar, st, 3) < 0.5f + 0.4f * d) hatAt (0.3f + 0.2f * rr (bar, st, 4));
            if (rr (bar, st, 5) < chaos * 0.25f * d) { if (rr (bar, st, 6) < 0.5f) hatRoll (2 + (int) (rr (bar, st, 7) * 4.0f), 0.35f); else kickAt (0.5f); }
        }
        seedFor (1);
        if (s.on[1] && dose >= 1 && st == 0 && (bar & 1) == 0)
            bassAt (rr (bar, st, 150) < 0.3f + chaos * 0.4f ? tone (c, 2, 33) : near (c.root, 33), 30);
        seedFor (2);
        if (s.on[2])
        {
            const float d = dens (2);
            if ((s0 % 3) == 0 && rr (bar, st, 160) < 0.35f + 0.3f * d)
            {
                int pitch = tone (c, (int) (rr (bar, st, 161) * (float) c.count * 3.0f), 60);
                if (rr (bar, st, 162) < chaos * 0.4f) pitch += rr (bar, st, 163) < 0.5f ? 12 : -12;
                keyAt (juce::jlimit (36, 100, pitch), 0.3f + 0.4f * rr (bar, st, 164), 2 + (int) (rr (bar, st, 165) * 4.0f), rr (bar, st, 166));
            }
        }
        seedFor (4);
        if (s.on[4] && rr (bar, st, 170) < 0.15f + 0.2f * dens (4) + chaos * 0.2f) percAt (0.3f + 0.4f * rr (bar, st, 171), 76, 0.6f + 1.2f * rr (bar, st, 172));
        seedFor (5);
        if (s.on[5])
        {
            const int kind = def->fx[(size_t) juce::jlimit (0, kSounds - 1, s.sound[5])].kind;
            const float d = dens (5);
            const float sb = stepSamples / sr;
            switch (kind)
            {
                case 1: if ((st == 0 || st == 8) && rr (bar, st, 180) < 0.5f + 0.3f * d) leadAt (8, tone (c, (int) (rr (bar, st, 181) * (float) c.count * 2.0f), 72), 0.6f, 6); break;
                case 2: if (rr (bar, st, 182) < 0.08f + 0.1f * d) push (SWEEP, 1, 0.4f, rr (bar, st, 183) < 0.5f ? 0.0f : 1.0f, (1.0f + 3.0f * rr (bar, st, 184)) * sb); break;
                case 3: if ((st & 3) == 0 && rr (bar, st, 185) < 0.5f + 0.3f * d) push (SWEEP, 1, 0.5f, 4.0f, 0.4f + 0.6f * rr (bar, st, 186)); break;
                case 4: if (rr (bar, st, 187) < 0.15f + 0.2f * d) fxKeyAt (3, tone (c, (int) (rr (bar, st, 188) * (float) c.count * 3.0f), 60), 0.45f, 3, rr (bar, st, 189)); break;
                case 5: if ((st == 2 || st == 9) && rr (bar, st, 190) < 0.4f + 0.3f * d) leadAt (1, tone (c, (int) (rr (bar, st, 191) * (float) c.count), 60), 0.6f, 3); break;
                case 6: if (st == 0 && (bar & 1) == 1) push (SWEEP, 1, 0.6f, 0.0f, 16.0f * sb); break;
                case 7: if (st == 0) push (SWEEP2, 1, 1.0f, 2.0f, 1.8f); else if (st == 8 && rr (bar, st, 192) < 0.4f * d) push (SWEEP, 1, 0.8f, 2.0f, 1.0f); break;
                default: break;   // 0: grain cloud (the granulator does the work)
            }
        }
    }

    //================================================================= GRAINS
    void stepGrains (long bar, int st, const Chord& c)
    {
        const auto& s = settings; const int dose = s.dose;
        seedFor (0);
        if (s.on[0])
        {
            const float d = dens (0);
            if (dose >= 1)
            {
                if (st == 0) kickAt (0.95f);
                if (st == (variant() == 1 ? 7 : 6) && rr (bar, st, 1) < 0.7f) kickAt (0.8f);
                if (st == 10 && rr (bar, st, 2) < 0.8f) kickAt (0.85f);
                if (st == 4 || st == 12) snareAt (0.9f);
                if (st >= 13 && (bar & 1) && rr (bar, st, 3) < 0.35f * d) snareAt (0.3f + 0.1f * (float) (st - 13));
            }
            if (rr (bar, st, 4) < 0.25f * d) hatRoll (rr (bar, st, 5) < 0.5f ? 3 : 4, 0.35f);
            else if (rr (bar, st, 6) < 0.55f + 0.35f * d) hatAt ((st & 1) ? 0.22f : 0.4f);
        }
        seedFor (1);
        if (s.on[1] && dose >= 1)
        {
            static const int bs[] = { 0, 3, 6, 10, 11, 14 };
            for (int k = 0; k < 6; ++k)
                if (bs[k] == st && (k == 0 || rr (bar, st, 150) < 0.4f + 0.35f * dens (1)))
                    bassAt (near (c.root, 33) + (rr (bar, st, 151) < 0.2f ? 12 : 0), k == 0 ? 3 : 2, (float) (2 + (int) (rr (bar, st, 152) * 3.0f)));
        }
        seedFor (2);
        if (s.on[2] && rr (bar & 1, st, 160) < 0.35f + 0.35f * dens (2) && (dose >= 1 || (st & 3) == 0))
            keyAt (tone (c, (int) (rr (bar & 1, st, 161) * (float) c.count * 2.0f), 67), 0.35f + 0.3f * rr (bar & 1, st, 162), 2, rr (bar & 1, st, 163));
        seedFor (4);
        if (s.on[4] && rr (bar, st, 170) < 0.2f + 0.3f * dens (4)) percAt (0.3f + 0.3f * rr (bar, st, 171), 76, 0.7f + 0.8f * rr (bar, st, 172));
        seedFor (0);
        glitchMaybe (bar, st, s.macro[0]);
    }
};
} // namespace tstyle
