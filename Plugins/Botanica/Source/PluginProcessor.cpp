#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::AudioParameterFloatAttributes percent()
{
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; });
}
// same file as Tchiskibidi Supernova's "Lien" (Shared/TchiskibidiLink.h)
juce::File linkFile()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Tchiskibidi").getChildFile ("Lien-accords.txt");
}
}

BotanicaProcessor::BotanicaProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BotanicaState", createLayout())
{
    engine.chords = this;
    startTimerHz (4);
}

juce::AudioProcessorValueTreeState::ParameterLayout BotanicaProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "dose", 1 }, "Combien de nature",
                                                         juce::StringArray { "Une graine", "Une pousse", "Une foret" }, 1));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "drums", 1 }, "Batterie", true));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bass", 1 }, "Basse", true));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "kalimba", 1 }, "Kalimba", true));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "souffle", 1 }, "Souffle", true));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "glitchOn", 1 }, "Glitch", true));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "nature", 1 }, "Nature", true));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "mousse", 1 }, "Mousse", juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent()));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "glitch", 1 }, "Glitch (dose)", juce::NormalisableRange<float> (0.0f, 1.0f), 0.4f, percent()));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "wobble", 1 }, "Wobble", juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f, percent()));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volume", juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f, percent()));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "play", 1 }, "Faire pousser (sans Ableton)", false));
    return l;
}

bool BotanicaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BotanicaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = juce::jmax (64, samplesPerBlock);
    engine.prepare (sampleRate, maxBlock);
}

void BotanicaProcessor::chordAt (long step, int& mask, int& root)
{
    if (midiHoldSamples > 0 && liveMask != 0) { mask = liveMask; root = liveRoot; uiSource = 1; }
    else if (const int n = linkSteps.load(); n > 0)
    {
        const int i = (int) (((step % n) + n) % n);
        mask = linkMask[(size_t) i].load(); root = linkRoot[(size_t) i].load();
        uiSource = 2;
    }
    else if (liveMask != 0) { mask = liveMask; root = liveRoot; uiSource = 1; }
    else { mask = 0; root = 0; uiSource = 0; }
    if (mask != 0) { uiMask = mask; uiRoot = root; }
}

void BotanicaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    // the chords played on the track (MIDI From in Ableton)
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn()) held[m.getNoteNumber()] = true;
        else if (m.isNoteOff()) held[m.getNoteNumber()] = false;
        else if (m.isAllNotesOff() || m.isAllSoundOff()) std::fill (std::begin (held), std::end (held), false);
    }
    midi.clear();

    double bpm = 110.0, ppq = 0.0;
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto p = pos->getPpqPosition()) { ppq = *p; hostPlaying = pos->getIsPlaying(); }
        }

    int mask = 0, lowest = -1;
    for (int k = 0; k < 128; ++k) if (held[k]) { mask |= 1 << (k % 12); if (lowest < 0) lowest = k; }
    if (mask != 0)
    {
        liveMask = mask; liveRoot = lowest % 12;
        midiHoldSamples = (juce::int64) (sr * 60.0 / juce::jmax (40.0, bpm) * 8.0);   // the chord stays 2 bars after release
    }
    else midiHoldSamples = juce::jmax ((juce::int64) 0, midiHoldSamples - n);

    // "Faire pousser": plays on its own clock when Ableton is stopped
    const bool preview = apvts.getRawParameterValue ("play")->load() > 0.5f;
    if (preview && ! previewWasOn) previewPpq = 0.0;
    previewWasOn = preview;
    const bool playing = hostPlaying || preview;
    if (! hostPlaying) ppq = previewPpq;
    uiPlaying = playing; uiHostPlaying = hostPlaying;

    auto& s = engine.settings;
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    s.dose = juce::jlimit (0, 2, (int) get ("dose"));
    s.drums = get ("drums") > 0.5f; s.bass = get ("bass") > 0.5f; s.kalimba = get ("kalimba") > 0.5f;
    s.souffle = get ("souffle") > 0.5f; s.glitchOn = get ("glitchOn") > 0.5f; s.nature = get ("nature") > 0.5f;
    s.mousse = get ("mousse"); s.glitch = get ("glitch"); s.wobble = get ("wobble"); s.volume = get ("volume");

    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    std::array<float, 64> scratch {};

    const double ppqPerSample = bpm / 60.0 / sr;
    // blocks bigger than announced in prepareToPlay are split
    for (int off = 0; off < n; off += maxBlock)
    {
        const int len = juce::jmin (maxBlock, n - off);
        if (R != nullptr) engine.process (L + off, R + off, len, ppq + off * ppqPerSample, bpm, playing);
        else
        {
            // mono host: render in small pieces and sum
            for (int o2 = 0; o2 < len; o2 += 32)
            {
                const int l2 = juce::jmin (32, len - o2);
                engine.process (L + off + o2, scratch.data(), l2, ppq + (off + o2) * ppqPerSample, bpm, playing);
                for (int i = 0; i < l2; ++i) L[off + o2 + i] = 0.5f * (L[off + o2 + i] + scratch[(size_t) i]);
            }
        }
    }
    if (! hostPlaying && preview) previewPpq += n * ppqPerSample;
}

// Supernova writes its progression in a small file each time it changes (see TchiskibidiLink.h)
void BotanicaProcessor::timerCallback()
{
    const auto f = linkFile();
    if (! f.existsAsFile()) { linkSteps = 0; return; }
    const auto text = f.loadFileAsString();
    const auto h = text.hashCode64();
    if (h == lastLinkHash) return;
    lastLinkHash = h;
    const auto parts = juce::StringArray::fromTokens (text, "|", "");
    if (parts.size() < 4) { linkSteps = 0; return; }
    const int steps = juce::jlimit (16, 256, parts[0].getIntValue());
    std::array<int, 256> m {}, lo {};
    lo.fill (200);
    for (auto& tok : juce::StringArray::fromTokens (parts[3], ";", ""))
    {
        auto fl = juce::StringArray::fromTokens (tok, ":", "");
        if (fl.size() < 3) continue;
        const int pitch = juce::jlimit (0, 127, fl[0].getIntValue());
        const int start = fl[1].getIntValue(), len = juce::jmax (1, fl[2].getIntValue());
        for (int t = juce::jmax (0, start); t < juce::jmin (steps, start + len); ++t)
        {
            m[(size_t) t] |= 1 << (pitch % 12);
            lo[(size_t) t] = juce::jmin (lo[(size_t) t], pitch);
        }
    }
    // fill empty steps with the previous chord
    int lastM = 0, lastLo = 0;
    for (int t = 0; t < steps; ++t) if (m[(size_t) t] != 0) { lastM = m[(size_t) t]; lastLo = lo[(size_t) t]; }
    if (lastM == 0) { linkSteps = 0; return; }
    linkSteps = 0;
    for (int t = 0; t < steps; ++t)
    {
        if (m[(size_t) t] == 0) { m[(size_t) t] = lastM; lo[(size_t) t] = lastLo; }
        lastM = m[(size_t) t]; lastLo = lo[(size_t) t];
        linkMask[(size_t) t] = m[(size_t) t];
        linkRoot[(size_t) t] = lo[(size_t) t] % 12;
    }
    linkSteps = steps;
}

juce::String BotanicaProcessor::chordName (int mask, int root)
{
    static const char* names[] = { "Do", "Do#", "Re", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" };
    if (mask == 0) return "Do m7";
    auto has = [mask, root] (int iv) { return (mask & (1 << ((root + iv) % 12))) != 0; };
    juce::String q;
    if (has (3) && ! has (4)) q = "m";
    else if (! has (3) && ! has (4) && (has (5) || has (2))) q = "sus";
    if (has (10)) q += "7";
    else if (has (11)) q += (q == "m" ? "maj7" : "maj7");
    if (has (2) && q.isNotEmpty() && q != "sus") q += "(9)";
    return juce::String (juce::CharPointer_UTF8 (names[root % 12])) + (q.isEmpty() ? "" : " " + q);
}

void BotanicaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, destData);
}

void BotanicaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* BotanicaProcessor::createEditor() { return new BotanicaEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BotanicaProcessor(); }
