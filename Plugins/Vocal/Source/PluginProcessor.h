#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "TchiskibidiDSP.h"
#include "TchiskibidiReverb.h"
#include "TchiskibidiParams.h"
#include "AutoTune.h"

// Tchiskibidi Vocal: complete vocal chain.
// Input -> Autotune -> Auto-level -> Low cut -> De-esser -> EQ (mud, presence, air) -> Compressor -> Warmth
//       -> Doubler -> Delay (send) -> Reverb (send) -> Output
class VocalProcessor : public juce::AudioProcessor
{
public:
    VocalProcessor();
    ~VocalProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& d) override { apvts.state.setProperty ("tune_range", tuneRange.load(), nullptr); tchk::saveState (apvts, d); }
    void setStateInformation (const void* data, int size) override { tchk::loadState (apvts, data, size); tuneRange = (int) apvts.state.getProperty ("tune_range", 1); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static juce::StringArray getPresetNames();
    static constexpr int numGenericPresets = 7; // the rest are artist-style presets
    static juce::StringArray getDivisionNames();
    void applyPreset (int index);
    static std::vector<tchk::BiquadCoeffs> makeEqCoeffs (const juce::AudioProcessorValueTreeState&, double sampleRate);

    juce::AudioProcessorValueTreeState apvts;
    tchk::AutoTune autotune;
    std::atomic<int> tuneRange { 1 }; // settings wheel: voice range of the autotune (saved in the project)
    std::atomic<float> levelerDb { 0.0f }, deesserGrDb { 0.0f }, compGrDb { 0.0f }, inputPeakDb { -100.0f }, outputPeakDb { -100.0f };

    // "Analyser ma voix" (written by the audio thread while analysing is on)
    std::atomic<bool> analysing { false };
    std::atomic<float> anLow { 0.0f }, anMid { 0.0f }, anHigh { 0.0f };
    std::atomic<int> anSamples { 0 };
    void startAnalysis() { anLow = 0; anMid = 0; anHigh = 0; anSamples = 0; analysing = true; }

private:
    std::array<tchk::StereoBiquad, 3> anBp;
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    double hostBpm() const;

    double sr = 44100.0;
    int maxBlockSize = 512;

    // auto-level
    float levelPow = 0.0f, levelGainDb = 0.0f, kLevelPow = 0.0f, kLevelGain = 0.0f;
    // de-esser
    tchk::LRSplit deessSplit;
    tchk::StereoBiquad sibDetect;
    float sibEnv = 0.0f, fullEnv = 0.0f, deessGr = 0.0f, kEnvAtt = 0.0f, kEnvRel = 0.0f, lastDeessFreq = -1.0f;
    // eq
    std::array<tchk::StereoBiquad, 5> eq; // lowcut x2, mud, presence, air
    std::array<float, 4> lastEq {};
    // comp
    tchk::Compressor comp;
    float compAvgPow = 1.0e-4f, kCompAvg = 0.0f;
    // warmth (2x oversampled: no harsh aliasing on the "s" sounds), then the low thumps it creates are filtered
    tchk::DCBlocker dc;
    std::unique_ptr<juce::dsp::Oversampling<float>> warmOs;
    tchk::StereoBiquad warmHp;
    // the echo and the room step back while the voice speaks (ducking)
    float duckEnv = 0.0f, duckAvg = 1.0e-4f, duckGainDb = 0.0f, kDuckAtt = 0.0f, kDuckRel = 0.0f, kDuckAvg = 0.0f, kDuckSmooth = 0.0f;
    // safety at the output: never above -1 dBFS (transparent look-ahead limiter)
    tchk::LookaheadLimiter safety;
    tchk::DelayLine bypassDelay;   // A/B: the raw voice delayed like the processed one (no jump in time)
    // doubler
    tchk::DelayLine doublerLine;
    float lfo1 = 0.0f, lfo2 = 0.0f;
    // delay
    tchk::DelayLine delayLine;
    tchk::StereoBiquad delayHp, delayLp;
    juce::SmoothedValue<float> delaySamples;
    // reverb
    tchk::Reverb reverb;
    tchk::StereoBiquad reverbHp;
    juce::AudioBuffer<float> fxBuffer, reverbBuffer;

    juce::SmoothedValue<float> inGain, outGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalProcessor)
};
