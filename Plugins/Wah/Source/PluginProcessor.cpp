#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace tchk;

namespace
{
    const juce::StringArray& modeNames() { static const juce::StringArray n { "AUTO", "TEMPO", juce::String::fromUTF8 ("PÉDALE") }; return n; }
    const juce::StringArray& rateNames() { static const juce::StringArray n { "1 mesure", "1/2", "1/4", "1/8", "1/8 T", "1/16" }; return n; }
    constexpr float kBeatsPerCycle[] = { 4.0f, 2.0f, 1.0f, 0.5f, 1.0f / 3.0f, 0.25f };
}

WahProcessor::WahProcessor()
    : juce::AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                             .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "WahState", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout WahProcessor::createParameterLayout()
{
    ParamList p;
    p.addChoice ("mode", "Mouvement", modeNames(), 0);
    p.addChoice ("instrument", "Instrument", juce::StringArray { "Guitare", "Basse" }, 0);
    p.add ("position", "Position", 0.0f, 1.0f, 0.1f, Unit::percent);
    p.add ("amount", "Amplitude", 0.0f, 1.0f, 0.85f, Unit::percent);
    p.add ("sens", juce::String::fromUTF8 ("Sensibilité").toRawUTF8(), 0.0f, 1.0f, 0.6f, Unit::percent);
    p.add ("speed", "Vitesse", 0.0f, 1.0f, 0.45f, Unit::percent);
    p.addChoice ("rate", "Rythme", rateNames(), 2);
    p.add ("reso", "Couinement", 0.0f, 1.0f, 0.55f, Unit::percent);
    p.add ("keeplow", "Garder le grave", 0.0f, 1.0f, 0.2f, Unit::percent);
    p.add ("drive", juce::String::fromUTF8 ("Saleté").toRawUTF8(), 0.0f, 1.0f, 0.0f, Unit::percent);
    p.add ("mix", "Mix", 0.0f, 1.0f, 1.0f, Unit::percent);
    p.add ("output", "Output", -12.0f, 12.0f, 0.0f, Unit::dB);
    return p.build();
}

const juce::StringArray& WahProcessor::recipeNames()
{
    static const juce::StringArray n { "FUNK GUITARE", "BASSE FUNKY", "WAH EN RYTHME", juce::String::fromUTF8 ("PÉDALE À LA MAIN"), "FUZZ WAH", juce::String::fromUTF8 ("BASSE DOUCE") };
    return n;
}

void WahProcessor::applyRecipe (int i)
{
    struct R { float mode, inst, pos, amount, sens, speed, rate, reso, keep, drive, mix; };
    static const R r[] = {
        { 0, 0, 0.10f, 0.85f, 0.60f, 0.55f, 2, 0.60f, 0.10f, 0.00f, 1.00f },   // funk guitar: each strum "ouah"
        { 0, 1, 0.05f, 0.80f, 0.55f, 0.45f, 2, 0.55f, 0.85f, 0.10f, 1.00f },   // funky bass: the lows stay, the attack quacks
        { 1, 0, 0.10f, 0.80f, 0.60f, 0.45f, 3, 0.60f, 0.20f, 0.00f, 1.00f },   // in time with the prod, eighth notes
        { 2, 0, 0.50f, 0.85f, 0.60f, 0.45f, 2, 0.65f, 0.10f, 0.00f, 1.00f },   // the knob is the pedal: automate it
        { 0, 0, 0.15f, 0.85f, 0.65f, 0.40f, 2, 0.70f, 0.00f, 0.65f, 1.00f },   // Hendrix: wah into fuzz
        { 0, 1, 0.00f, 0.45f, 0.45f, 0.30f, 2, 0.30f, 0.90f, 0.00f, 0.70f },   // soft bass: just a little movement
    };
    if (i < 0 || i >= (int) std::size (r)) return;
    const auto& x = r[i];
    setParam (apvts, "mode", x.mode); setParam (apvts, "instrument", x.inst); setParam (apvts, "position", x.pos);
    setParam (apvts, "amount", x.amount); setParam (apvts, "sens", x.sens); setParam (apvts, "speed", x.speed);
    setParam (apvts, "rate", x.rate); setParam (apvts, "reso", x.reso); setParam (apvts, "keeplow", x.keep);
    setParam (apvts, "drive", x.drive); setParam (apvts, "mix", x.mix);
}

float WahProcessor::lowHz() const { return param ("instrument") > 0.5f ? 170.0f : 350.0f; }
float WahProcessor::highHz() const { return param ("instrument") > 0.5f ? 1400.0f : 2300.0f; }

float WahProcessor::responseDb (float f, float centre, float q, float sampleRate)
{
    // magnitude of the wah filter (band-pass + a little low-pass body, like a real pedal), for the window
    const double w = 2.0 * juce::MathConstants<double>::pi * f / sampleRate;
    const double g = std::tan (juce::MathConstants<double>::pi * centre / sampleRate), k = 1.0 / q;
    const std::complex<double> z = std::exp (std::complex<double> (0.0, w)), s = (z - 1.0) / (z + 1.0) / g;   // bilinear
    const auto den = s * s + k * s + 1.0;
    const auto band = k * s / den, low = 1.0 / den;
    const double makeup = 0.55 + 0.6 * std::sqrt (q);
    return (float) (20.0 * std::log10 (std::abs (band * makeup + 0.22 * low) + 1.0e-9));
}

void WahProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    svf = {}; lowKeep = {}; env = 0.0f; posSm = param ("position"); lfoPhase = 0.0f;
    kEnvAtt = onePoleCoef (sr, 4.0);
    kPos = onePoleCoef (sr, 6.0);
    kLow = std::exp (-juce::MathConstants<float>::twoPi * 140.0f / (float) sr);
    for (auto* s : { &mixSm, &outSm, &driveSm }) s->reset (sr, 0.03);
    mixSm.setCurrentAndTargetValue (param ("mix"));
    outSm.setCurrentAndTargetValue (dbToGain (param ("output")));
    driveSm.setCurrentAndTargetValue (param ("drive"));
    os = std::make_unique<juce::dsp::Oversampling<float>> (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    os->initProcessing ((size_t) juce::jmax (1, samplesPerBlock));
    dc.prepare (sr * 2.0);
    setLatencySamples ((int) std::round (os->getLatencyInSamples()));
    dryDelay.prepare (getLatencySamples() + 8);
    matchIn = matchOut = 1.0e-6f; matchDb = 0.0f; matchGain = 1.0f;
    kMatch = onePoleCoef (sr, 900.0); kMatchSm = onePoleCoef (sr, 300.0);
}

bool WahProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        && layouts.getMainInputChannelSet() == out;
}

void WahProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int total = buffer.getNumSamples();
    for (int ch = numCh; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, total);

    double bpm = 120.0, ppq = 0.0; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) { ppq = *q; playing = pos->getIsPlaying(); }
        }

    const int mode = (int) param ("mode");
    const float lo = lowHz(), hi = highHz();
    const float position = param ("position"), amount = param ("amount");
    const float sensGain = 6.4f * std::pow (10.0f, (param ("sens") - 0.6f) * 2.0f);
    const float kRel = onePoleCoef (sr, 600.0 - 560.0 * param ("speed"));   // fast = the wah closes quickly after each note
    const float beats = kBeatsPerCycle[juce::jlimit (0, 5, (int) param ("rate"))];
    const float q = 1.5f + 10.5f * std::pow (param ("reso"), 1.5f);
    const float k = 1.0f / q, makeup = 0.55f + 0.6f * std::sqrt (q);
    const float keep = param ("keeplow");
    mixSm.setTargetValue (param ("mix"));
    outSm.setTargetValue (dbToGain (param ("output")));
    driveSm.setTargetValue (param ("drive"));

    // dry copy for the mix
    juce::AudioBuffer<float> dry;
    dry.makeCopyOf (buffer, true);

    float lastF = currentFreq.load();
    const double ppqPerSample = bpm / 60.0 / sr;
    for (int i = 0; i < total; ++i)
    {
        // where the wah is (0 = heel down "ou", 1 = toe down "ah")
        float target = position;
        if (mode == 0)
        {
            float level = 0.0f;
            for (int ch = 0; ch < numCh; ++ch) level = juce::jmax (level, std::abs (buffer.getSample (ch, i)));
            env = level + (level > env ? kEnvAtt : kRel) * (env - level);
            target = position + amount * (1.0f - position) * (1.0f - std::exp (-env * sensGain));
        }
        else if (mode == 1)
        {
            const double ph = playing ? std::fmod ((ppq + i * ppqPerSample) / beats, 1.0) : (double) lfoPhase;
            if (! playing) { lfoPhase += (float) (ppqPerSample / beats); if (lfoPhase >= 1.0f) lfoPhase -= 1.0f; }
            const float m = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) ph);
            target = position + amount * (1.0f - position) * m;
        }
        posSm = target + kPos * (posSm - target);
        const float f = lo * std::pow (hi / lo, juce::jlimit (0.0f, 1.0f, posSm));
        lastF = f;

        // the resonant filter (Simper's zero-delay-feedback state-variable filter)
        const float g = std::tan (juce::MathConstants<float>::pi * juce::jmin (f, (float) sr * 0.45f) / (float) sr);
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        for (int ch = 0; ch < numCh; ++ch)
        {
            const float x = buffer.getSample (ch, i);
            // the clean lows (the weight of a bass) go around the wah
            lowKeep[(size_t) ch] = x + kLow * (lowKeep[(size_t) ch] - x);
            const float lows = keep * lowKeep[(size_t) ch];
            const float v0 = x - lows;
            auto& s = svf[(size_t) ch];
            const float v3 = v0 - s.ic2;
            const float v1 = a1 * s.ic1 + a2 * v3;
            const float v2 = s.ic2 + a2 * s.ic1 + a3 * v3;
            s.ic1 = 2.0f * v1 - s.ic1;
            s.ic2 = 2.0f * v2 - s.ic2;
            buffer.setSample (ch, i, (k * v1) * makeup + 0.22f * v2 + lows);
        }
    }
    currentFreq = lastF; currentQ = q; envelopeShown = posSm;

    // dirt after the wah (wah into fuzz), at twice the rate
    if (driveSm.getTargetValue() > 0.001f || driveSm.isSmoothing())
    {
        juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), (size_t) numCh, (size_t) total);
        auto up = os->processSamplesUp (blk);
        for (size_t n = 0; n < up.getNumSamples(); ++n)
        {
            const float d = (n % 2 == 0) ? driveSm.getNextValue() : driveSm.getCurrentValue();
            const float gain = 1.0f + 24.0f * d * d;
            const float norm = 0.3f / std::tanh (gain * 0.3f);
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto* p = up.getChannelPointer ((size_t) ch);
                const float sat = dc.process (ch, std::tanh (gain * p[n] + 0.08f * d) * norm);   // a little asymmetry: warmer
                p[n] += juce::jmin (1.0f, d * 3.0f) * (sat - p[n]);
            }
        }
        os->processSamplesDown (blk);
    }
    else
    {
        // keep the same delay as when the drive is on (no jump when it is switched)
        juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), (size_t) numCh, (size_t) total);
        os->processSamplesUp (blk);
        os->processSamplesDown (blk);
    }

    // mix with the dry sound (the dry is delayed like the wet), output
    const float lat = (float) getLatencySamples();
    float pk = 0.0f;
    for (int i = 0; i < total; ++i)
    {
        const float m = mixSm.getNextValue(), og = outSm.getNextValue();
        // level match: a wah takes energy away (a narrow filter); it is given back slowly,
        // so switching the wah on changes the colour, not the volume
        {
            float pin = 0.0f, pout = 0.0f;
            for (int ch = 0; ch < numCh; ++ch) { const float a = dry.getSample (ch, i), w = buffer.getSample (ch, i); pin += a * a; pout += w * w; }
            matchIn = pin + kMatch * (matchIn - pin);
            matchOut = pout + kMatch * (matchOut - pout);
            if (matchIn > 1.0e-8f)
            {
                const float target = juce::jlimit (-6.0f, 12.0f, 10.0f * std::log10 (matchIn / juce::jmax (1.0e-10f, matchOut)));
                matchDb = target + kMatchSm * (matchDb - target);
            }
            matchGain = dbToGain (matchDb);
        }
        for (int ch = 0; ch < numCh; ++ch)
        {
            dryDelay.write (ch, dry.getSample (ch, i));
            const float d = lat > 0.5f ? dryDelay.read (ch, lat) : dry.getSample (ch, i);
            float y = (buffer.getSample (ch, i) * matchGain * m + d * (1.0f - m)) * og;
            // the resonance can spike: anything above -1 dB is rounded off softly (never a hard clip)
            const float ay = std::abs (y);
            if (ay > 0.8f) y = std::copysign (0.8f + 0.09f * std::tanh ((ay - 0.8f) / 0.09f), y);
            buffer.setSample (ch, i, y);
            pk = juce::jmax (pk, std::abs (y));
        }
        dryDelay.advance();
    }
    outputPeakDb = gainToDb (pk, -100.0f);
}

juce::AudioProcessorEditor* WahProcessor::createEditor() { return new WahEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WahProcessor(); }
