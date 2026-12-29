#pragma once

// Tchiskibidi Plongeon: the vintage synth effect (old Korg style) on any held sound, in two parts.
//  1. CHUTE: a high copy of the sound (+12 / +19 / +24 semitones) slides down to the original note;
//     close to it, the two beat against each other: a phasing that turns.
//  2. HACHE: then the sound is chopped faster and faster (volume and/or a low-pass that beats),
//     from a few beats per second up to a buzz (20-30 Hz).
// PROGRESSION (0..100 %) drives it all: 0-50 % the fall, 50-100 % the chop speeding up.
// It can also run by itself on each new note, or in time with Ableton.

#include <juce_audio_processors/juce_audio_processors.h>
#include "TchiskibidiDSP.h"

class PlongeonProcessor : public juce::AudioProcessor
{
public:
    PlongeonProcessor();
    ~PlongeonProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto& o = layouts.getMainOutputChannelSet();
        return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && layouts.getMainInputChannelSet() == o;
    }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Tchiskibidi Plongeon"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static const juce::StringArray& presetNames();
    void applyPreset (int index);

    // for the window
    std::atomic<float> shownProgress { 0.0f }, outputPeakDb { -100.0f };
    // the shape of the effect along the progression (for the graph): semitones of the copy, chop speed (Hz)
    float semitonesAt (float p) const;
    float chopHzAt (float p) const;

    // for the tests
    double latencyMs() const { return 1000.0 * getLatencySamples() / sr; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    double sr = 44100.0;
    // pitch shifter: a read head moving through a delay line; when it runs out of room it jumps back,
    // cross-faded, to the point that looks most like where it was (so the copy stays clean, no warble)
    std::array<std::vector<float>, 2> line;
    std::vector<float> mono;
    int writePos = 0, lineSize = 0;
    float minDelay = 64.0f, maxDelay = 2000.0f, searchSpan = 600.0f;
    float headA = 1000.0f, headB = 0.0f;
    int fadeLen = 512, fadePos = -1, corrLen = 256;
    float findSplice (float fromDelay) const;
    // dry delayed by the same time as the copy (so they line up and beat together)
    tchk::DelayLine dryDelay;
    int alignDelay = 0;
    // chop
    double lfo = 0.0;
    float chopSm = 1.0f, kChopSm = 0.0f;
    struct Svf { float ic1 = 0.0f, ic2 = 0.0f; };
    std::array<Svf, 2> svf {};
    // saturation (anti-aliased: first-order ADAA)
    std::array<float, 2> satPrev {};
    // progression and smoothing
    float pSm = 0.0f, semisSm = 12.0f, copySm = 0.0f, depthSm = 0.0f, grainSm = 0.0f, mixSm = 1.0f, outSm = 1.0f;
    float kSlow = 0.0f, kMed = 0.0f, kFast = 0.0f;
    // automatic modes
    float env = 0.0f, kEnvAtt = 0.0f, kEnvRel = 0.0f;
    int silentFor = 0;
    double autoPos = 1.0;
    bool autoRunning = false;
    double freePpq = 0.0;
    tchk::LookaheadLimiter safety;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlongeonProcessor)
};
