#pragma once

// TCHISKI WAH: a wah for basses and guitars.
// The heart of a wah pedal is one resonant filter that sweeps between a low "ou" and a high "ah".
// Here the sweep can be moved three ways:
//   AUTO   : follows how hard you play (envelope): each note goes "ouah"
//   TEMPO  : swings in time with the prod (1 bar .. 1/16), locked on Ableton's bars
//   PEDALE : the position knob is the pedal (automate it in Ableton, or map it to a MIDI controller)
// For basses, the deep lows are kept clean under the wah, so the bass keeps its weight.

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "TchiskibidiDSP.h"
#include "TchiskibidiParams.h"

class WahProcessor : public juce::AudioProcessor
{
public:
    WahProcessor();
    ~WahProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Tchiskibidi Wah"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override { tchk::saveState (apvts, dest); }
    void setStateInformation (const void* data, int size) override { tchk::loadState (apvts, data, size); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

    // ready-made settings ("recettes")
    void applyRecipe (int index);
    static const juce::StringArray& recipeNames();

    // for the window
    std::atomic<float> currentFreq { 600.0f }, currentQ { 4.0f }, outputPeakDb { -100.0f }, envelopeShown { 0.0f };
    float lowHz() const, highHz() const;

    // the filter curve, also used by the window to draw it
    static float responseDb (float f, float centre, float q, float sampleRate);

private:
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    double sr = 44100.0;
    // zero-delay-feedback state-variable filter (the classic smooth, musical resonant filter)
    struct Svf { float ic1 = 0.0f, ic2 = 0.0f; };
    std::array<Svf, 2> svf {};
    std::array<float, 2> lowKeep {};       // the clean lows kept under the wah (bass)
    float env = 0.0f, posSm = 0.0f, lfoPhase = 0.0f;
    float kEnvAtt = 0.0f, kEnvRel = 0.0f, kPos = 0.0f, kLow = 0.0f;
    juce::SmoothedValue<float> mixSm, outSm, driveSm;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;   // the drive at 2x: no harsh aliasing
    tchk::DCBlocker dc;
    tchk::DelayLine dryDelay;
    float matchIn = 1.0e-6f, matchOut = 1.0e-6f, matchDb = 0.0f, matchGain = 1.0f, kMatch = 0.0f, kMatchSm = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WahProcessor)
};
