#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "BotanicaEngine.h"

// Tchiskibidi STYLE Botanica: a "style" instrument. Put it on a MIDI track: it plays a whole
// organic glitch-hop band with the Ableton tempo and follows your chords, either from a MIDI
// track (MIDI From) or automatically from Tchiskibidi Supernova (Lien).
class BotanicaProcessor : public juce::AudioProcessor, public bot::ChordSource, private juce::Timer
{
public:
    BotanicaProcessor();
    ~BotanicaProcessor() override { stopTimer(); }

    const juce::String getName() const override { return "Tchiskibidi Botanica"; }
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Botanica"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ChordSource (audio thread)
    void chordAt (long step, int& mask, int& root) override;

    juce::AudioProcessorValueTreeState apvts;
    bot::Engine engine;

    // for the editor
    std::atomic<int> uiMask { 0 }, uiRoot { 0 }, uiSource { 0 };   // source: 0 default, 1 MIDI, 2 Supernova
    std::atomic<bool> uiPlaying { false }, uiHostPlaying { false };
    static juce::String chordName (int mask, int root);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;   // reads Supernova's progression (message thread)

    double sr = 44100.0;
    int maxBlock = 512;
    bool held[128] {};
    int liveMask = 0, liveRoot = 0;
    juce::int64 midiHoldSamples = 0;
    double previewPpq = 0.0;
    bool previewWasOn = false;

    // Supernova progression, one entry per 16th step
    std::array<std::atomic<int>, 256> linkMask {}, linkRoot {};
    std::atomic<int> linkSteps { 0 };
    juce::int64 lastLinkHash = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BotanicaProcessor)
};
