#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace tchk;

namespace
{
    juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
    constexpr float kStartSemis[] = { 12.0f, 19.0f, 24.0f };
    constexpr int kBars[] = { 1, 2, 4, 8 };
    // log(cosh(x)), the integral of tanh, for the anti-aliased saturation
    inline float logCosh (float x) { const float a = std::abs (x); return a + std::log1p (std::exp (-2.0f * a)) - 0.69314718f; }
}

PlongeonProcessor::PlongeonProcessor()
    : juce::AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                             .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PlongeonState", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout PlongeonProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; });
    auto hz = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, v < 10.0f ? 1 : 0) + " Hz"; });
    auto choice = [&l] (const char* id, const juce::String& name, const juce::StringArray& c, int def)
        { l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, c, def)); };
    auto num = [&l] (const char* id, const juce::String& name, juce::NormalisableRange<float> r, float def, juce::AudioParameterFloatAttributes a)
        { l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def, a)); };
    num ("progress", "Progression", { 0.0f, 1.0f }, 0.0f, pct);
    choice ("trigger", fr ("Déclenchement"), juce::StringArray { "Manuel", fr ("À chaque note"), "Tempo" }, 0);
    choice ("bars", fr ("Durée"), juce::StringArray { "1 mesure", "2 mesures", "4 mesures", "8 mesures" }, 1);
    choice ("start", fr ("Départ chute"), juce::StringArray { "+12 demi-tons", "+19 demi-tons", "+24 demi-tons" }, 0);
    choice ("curve", "Forme chute", juce::StringArray { fr ("Linéaire"), "Rapide puis lente" }, 1);
    num ("copy", fr ("Niveau copie aiguë"), { 0.0f, 1.0f }, 0.7f, pct);
    num ("chopfrom", fr ("Hache départ"), { 0.5f, 12.0f, 0.0f, 0.5f }, 3.0f, hz);
    num ("chopto", fr ("Hache arrivée"), { 8.0f, 40.0f, 0.0f, 0.7f }, 26.0f, hz);
    num ("depth", "Profondeur hache", { 0.0f, 1.0f }, 0.9f, pct);
    choice ("shape", "Forme hache", juce::StringArray { "Dent de scie", fr ("Carré"), "Sinus" }, 0);
    choice ("target", "Cible hache", juce::StringArray { "Volume", "Filtre", "Les deux" }, 0);
    num ("grain", "Grain", { 0.0f, 1.0f }, 0.3f, pct);
    num ("mix", "Mix", { 0.0f, 1.0f }, 1.0f, pct);
    num ("output", "Output", { -12.0f, 12.0f }, 0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; }));
    return l;
}

const juce::StringArray& PlongeonProcessor::presetNames()
{
    static const juce::StringArray n { "Korg vintage", "Laser", fr ("Montée avant refrain"), "Chute lente", "Hachoir", "Voix robot", "Nappe qui tombe", "Chaos" };
    return n;
}

void PlongeonProcessor::applyPreset (int i)
{
    struct P { float trig, bars, start, curve, copy, from, to, depth, shape, target, grain, mix, progress; };
    static const P p[] = {
        { 1, 1, 0, 1, 0.70f,  3.0f, 24.0f, 0.90f, 0, 0, 0.30f, 1.0f, 0.0f },   // Korg vintage
        { 1, 0, 2, 1, 0.90f,  6.0f, 30.0f, 0.80f, 1, 1, 0.50f, 1.0f, 0.0f },   // Laser
        { 2, 2, 1, 0, 0.60f,  2.0f, 20.0f, 0.90f, 1, 2, 0.40f, 1.0f, 0.0f },   // Montée avant refrain
        { 1, 3, 0, 1, 0.70f,  1.0f,  8.0f, 0.60f, 2, 1, 0.10f, 1.0f, 0.0f },   // Chute lente
        { 0, 1, 0, 0, 0.30f,  4.0f, 28.0f, 1.00f, 1, 0, 0.20f, 1.0f, 0.75f },  // Hachoir (manuel, au milieu du hachage)
        { 1, 1, 1, 0, 0.80f, 10.0f, 30.0f, 0.70f, 2, 2, 0.50f, 1.0f, 0.0f },   // Voix robot
        { 2, 2, 2, 1, 0.80f,  2.0f, 12.0f, 0.50f, 2, 1, 0.10f, 0.8f, 0.0f },   // Nappe qui tombe
        { 2, 0, 2, 0, 1.00f,  8.0f, 40.0f, 1.00f, 0, 2, 0.90f, 1.0f, 0.0f },   // Chaos
    };
    if (i < 0 || i >= (int) std::size (p)) return;
    const auto& x = p[i];
    auto set = [this] (const char* id, float v) { if (auto* q = apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    set ("trigger", x.trig); set ("bars", x.bars); set ("start", x.start); set ("curve", x.curve); set ("copy", x.copy);
    set ("chopfrom", x.from); set ("chopto", x.to); set ("depth", x.depth); set ("shape", x.shape); set ("target", x.target);
    set ("grain", x.grain); set ("mix", x.mix); set ("progress", x.progress);
}

float PlongeonProcessor::semitonesAt (float p) const
{
    const float q = juce::jlimit (0.0f, 1.0f, p / 0.5f);
    const float c = (int) param ("curve") == 0 ? q : 1.0f - std::pow (1.0f - q, 3.0f);
    return kStartSemis[juce::jlimit (0, 2, (int) param ("start"))] * (1.0f - c);
}

float PlongeonProcessor::chopHzAt (float p) const
{
    const float q = juce::jlimit (0.0f, 1.0f, (p - 0.5f) / 0.5f);
    const float a = param ("chopfrom"), b = juce::jmax (a, param ("chopto"));
    return a * std::pow (b / a, q);
}

void PlongeonProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    minDelay = (float) (0.0015 * sr);
    maxDelay = (float) (0.045 * sr);
    searchSpan = (float) (0.016 * sr);         // looks over 16 ms (one period down to about 60 Hz)
    fadeLen = juce::jmax (16, (int) (0.010 * sr));
    corrLen = juce::jmax (16, (int) (0.006 * sr));
    lineSize = juce::nextPowerOfTwo ((int) (maxDelay + corrLen) + 64);
    for (auto& b : line) b.assign ((size_t) lineSize, 0.0f);
    mono.assign ((size_t) lineSize, 0.0f);
    writePos = 0; fadePos = -1;
    alignDelay = (int) std::round (0.5f * (maxDelay - searchSpan * 0.5f + minDelay));   // the copy's average delay
    headA = (float) alignDelay;
    dryDelay.prepare (alignDelay + 8);
    lfo = 0.0; chopSm = 1.0f; svf = {}; satPrev = {};
    kSlow = onePoleCoef (sr, 60.0); kMed = onePoleCoef (sr, 20.0); kFast = onePoleCoef (sr, 1.2);
    kChopSm = onePoleCoef (sr, 1.0);      // the chop's edges are rounded (no click), it still sounds sharp
    kEnvAtt = onePoleCoef (sr, 2.0); kEnvRel = onePoleCoef (sr, 60.0);
    pSm = param ("progress"); semisSm = semitonesAt (pSm); copySm = 0.0f; depthSm = param ("depth"); grainSm = param ("grain");
    mixSm = param ("mix"); outSm = dbToGain (param ("output"));
    env = 0.0f; silentFor = 1 << 20; autoPos = 1.0; autoRunning = false; freePpq = 0.0;
    safety.prepare (sr, juce::jmax (8, (int) std::round (0.0015 * sr)));
    safety.setCeiling (dbToGain (-1.0f));
    safety.setRelease (80.0f);
    setLatencySamples (alignDelay + safety.getLatency());
}

// Where to jump back to: the delay (far back in the line) whose sound matches best the sound
// at the current read position, so the cross-fade adds two copies that are in step.
float PlongeonProcessor::findSplice (float fromDelay) const
{
    // compares the sound around the read point (mostly what it is about to play) with the same
    // stretch at each candidate delay further back
    const int mask = lineSize - 1;
    const int from = (int) std::round (fromDelay);
    const int ahead = juce::jlimit (0, corrLen / 2, from - 1);
    const int hi = (int) maxDelay, lo = (int) (maxDelay - searchSpan);
    auto at = [&] (int delay, int k) { return mono[(size_t) ((writePos - delay + k) & mask)]; };   // k > 0 = newer
    auto score = [&] (int d, int step)
    {
        float xy = 0.0f, xx = 0.0f, yy = 0.0f;
        for (int k = -(corrLen - ahead); k < ahead; k += step)
        { const float a = at (from, k), b = at (d, k); xy += a * b; xx += a * a; yy += b * b; }
        return xx < 1.0e-9f ? 0.0f : xy / std::sqrt (xx * yy + 1.0e-12f);
    };
    float best = -2.0f; int bestD = (hi + lo) / 2;
    for (int d = lo; d <= hi; d += 2) { const float sc = score (d, 2); if (sc > best) { best = sc; bestD = d; } }
    // refine to the exact sample
    int fine = bestD; float fineBest = -2.0f;
    for (int d = juce::jmax (lo, bestD - 1); d <= juce::jmin (hi, bestD + 1); ++d) { const float sc = score (d, 1); if (sc > fineBest) { fineBest = sc; fine = d; } }
    return (float) fine + (fromDelay - (float) from);
}

void PlongeonProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int n = buffer.getNumSamples();
    for (int c = numCh; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);

    double bpm = 120.0, ppq = 0.0; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 400.0, *b);
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    const int trig = (int) param ("trigger");
    const double beats = 4.0 * kBars[juce::jlimit (0, 3, (int) param ("bars"))];
    const double durSamples = beats * 60.0 / bpm * sr;
    const float knob = param ("progress");
    const float startSemis = kStartSemis[juce::jlimit (0, 2, (int) param ("start"))];
    const bool fastSlow = (int) param ("curve") == 1;
    const float copyT = param ("copy"), depthT = param ("depth"), grainT = param ("grain"), mixT = param ("mix"), outT = dbToGain (param ("output"));
    const float hzA = param ("chopfrom"), hzB = juce::jmax (hzA, param ("chopto"));
    const int shape = (int) param ("shape"), target = (int) param ("target");
    const double ppqPerSample = bpm / 60.0 / sr;
    const float threshold = dbToGain (-42.0f);
    const int silenceNeeded = (int) (0.08 * sr);

    for (int i = 0; i < n; ++i)
    {
        // --- where we are in the effect
        float level = 0.0f;
        for (int c = 0; c < numCh; ++c) level = juce::jmax (level, std::abs (buffer.getSample (c, i)));
        env = level + (level > env ? kEnvAtt : kEnvRel) * (env - level);
        float target01 = knob;
        if (trig == 1)
        {
            // each new note (the sound comes back after a silence) starts the effect again
            if (env < threshold) ++silentFor;
            else { if (silentFor >= silenceNeeded) { autoPos = 0.0; autoRunning = true; } silentFor = 0; }
            if (autoRunning) { autoPos += 1.0 / juce::jmax (1.0, durSamples); if (autoPos >= 1.0) { autoPos = 1.0; autoRunning = false; } }
            target01 = (float) autoPos;
        }
        else if (trig == 2)
        {
            double q = playing ? ppq + i * ppqPerSample : (freePpq += ppqPerSample);
            target01 = (float) (std::fmod (std::fmod (q, beats) + beats, beats) / beats);
        }
        // the progression jumps back to 0 when a new run starts: that jump is instant (it's a new note), otherwise smoothed
        if (target01 < pSm - 0.5f) pSm = target01;
        else pSm = target01 + kMed * (pSm - target01);
        const float p = pSm;

        // --- part 1: the fall
        const float q1 = juce::jlimit (0.0f, 1.0f, p / 0.5f);
        const float c1 = fastSlow ? 1.0f - (1.0f - q1) * (1.0f - q1) * (1.0f - q1) : q1;
        const float semisT = startSemis * (1.0f - c1);
        semisSm = semisT + kFast * (semisSm - semisT);
        // near the note, a few cents above: the two beat slowly and the phasing turns
        const float detune = 0.09f * (1.0f - juce::jmin (1.0f, semisSm));
        const float ratio = std::pow (2.0f, (semisSm + detune) / 12.0f);
        // the copy appears in the first percents, so 0 % is the untouched sound
        const float copyGainT = copyT * juce::jlimit (0.0f, 1.0f, p / 0.03f);
        copySm = copyGainT + kMed * (copySm - copyGainT);
        depthSm = depthT + kSlow * (depthSm - depthT);
        grainSm = grainT + kSlow * (grainSm - grainT);
        mixSm = mixT + kSlow * (mixSm - mixT);
        outSm = outT + kSlow * (outSm - outT);

        // the read head moves a bit faster than the sound (that's what makes it higher)
        float mixIn = 0.0f;
        for (int c = 0; c < numCh; ++c) mixIn += buffer.getSample (c, i);
        mono[(size_t) writePos] = mixIn;
        const float speed = juce::jmax (0.0f, ratio - 1.0f);
        headA -= speed;
        if (fadePos >= 0) headB -= speed;
        else if (headA - speed * (float) fadeLen < minDelay)
        {
            headB = findSplice (headA);   // jump back to where the sound looks the same
            fadePos = 0;
        }
        headA = juce::jlimit (0.0f, maxDelay + 2.0f, headA);
        float w2 = 0.0f;
        if (fadePos >= 0) { const float t = (float) fadePos / (float) fadeLen; w2 = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * t); }
        const float w1 = 1.0f - w2;
        const float d1 = juce::jmax (1.0f, headA), d2 = juce::jmax (1.0f, headB);

        // --- part 2: the chop
        const float q2 = juce::jlimit (0.0f, 1.0f, (p - 0.5f) / 0.5f);
        const float amount = depthSm * juce::jlimit (0.0f, 1.0f, q2 / 0.12f);   // fades in after 50 %
        const double rate = hzA * std::pow ((double) hzB / hzA, (double) q2);
        lfo += rate / sr; lfo -= std::floor (lfo);
        float v = shape == 0 ? 1.0f - (float) lfo : shape == 1 ? (lfo < 0.5 ? 1.0f : 0.0f) : 0.5f + 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) lfo);
        chopSm = v + kChopSm * (chopSm - v);
        const float vol = (target == 1) ? 1.0f : (1.0f - amount * (1.0f - chopSm)) / (1.0f - 0.42f * amount);   // no drop in loudness
        const float cutNorm = (target == 0) ? 1.0f : 1.0f - amount * (1.0f - chopSm);
        const float fc = 220.0f * std::pow (18000.0f / 220.0f, cutNorm);
        const float g = std::tan (juce::MathConstants<float>::pi * juce::jmin (fc, (float) sr * 0.45f) / (float) sr);
        const float k = 1.0f / 1.1f;
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float drive = 1.0f + 7.0f * grainSm * (0.25f + 0.75f * q2);   // the grain rises with the chop

        for (int c = 0; c < numCh; ++c)
        {
            const float x = buffer.getSample (c, i);
            auto& L = line[(size_t) c];
            L[(size_t) writePos] = x;
            auto read = [&] (float d)
            {
                float rp = (float) writePos - d; if (rp < 0.0f) rp += (float) lineSize;
                const int i0 = (int) rp; const float fr2 = rp - (float) i0;
                const int i1 = (i0 + 1) & (lineSize - 1);
                return L[(size_t) i0] + fr2 * (L[(size_t) i1] - L[(size_t) i0]);
            };
            const float copy = w1 * read (d1) + (w2 > 0.0f ? w2 * read (d2) : 0.0f);
            dryDelay.write (c, x);
            const float dry = dryDelay.read (c, (float) alignDelay);
            // the copy joins the sound, the total stays at the same level
            float y = (dry + copySm * copy) / std::sqrt (1.0f + copySm * copySm);
            // filter (only moves when the chop targets it)
            if (target != 0 && amount > 1.0e-4f)
            {
                auto& s = svf[(size_t) c];
                const float v3 = y - s.ic2, v1 = a1 * s.ic1 + a2 * v3, v2 = s.ic2 + a2 * s.ic1 + a3 * v3;
                s.ic1 = 2.0f * v1 - s.ic1; s.ic2 = 2.0f * v2 - s.ic2;
                y = v2;
            }
            else svf[(size_t) c] = { 0.0f, 0.0f };
            y *= vol;
            // grain: tanh with anti-aliasing (ADAA)
            if (grainSm > 1.0e-4f)
            {
                const float xd = y * drive, xp = satPrev[(size_t) c];
                const float diff = xd - xp;
                const float sat = std::abs (diff) > 1.0e-5f ? (logCosh (xd) - logCosh (xp)) / diff : std::tanh (0.5f * (xd + xp));
                satPrev[(size_t) c] = xd;
                // same level as without grain (calibrated on a normal level), blended in so switching it on never jumps
                const float wetSat = sat * (0.3f / std::tanh (drive * 0.3f));
                y += juce::jmin (1.0f, grainSm * 10.0f) * (wetSat - y);
            }
            else satPrev[(size_t) c] = y;
            buffer.setSample (c, i, (dry * (1.0f - mixSm) + y * mixSm) * outSm);
        }
        dryDelay.advance();
        if (fadePos >= 0 && ++fadePos >= fadeLen) { headA = headB; fadePos = -1; }
        writePos = (writePos + 1) & (lineSize - 1);
    }
    shownProgress = pSm;

    safety.process (buffer.getArrayOfWritePointers(), numCh, n);
    float pk = 0.0f;
    for (int c = 0; c < numCh; ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < n; ++i) { if (! std::isfinite (d[i])) d[i] = 0.0f; pk = juce::jmax (pk, std::abs (d[i])); }
    }
    outputPeakDb = gainToDb (pk, -100.0f);
}

void PlongeonProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, dest);
}
void PlongeonProcessor::setStateInformation (const void* data, int size)
{
    if (auto x = getXmlFromBinary (data, size))
        if (x->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*x));
}

juce::AudioProcessorEditor* PlongeonProcessor::createEditor() { return new PlongeonEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PlongeonProcessor(); }
