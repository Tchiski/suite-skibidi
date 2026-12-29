#pragma once

// Tchiskibidi Rolls: snare / hi-hat / percussion rolls for trap, drill, rap, locked on Ableton's tempo.
// An instrument with MIDI in and out (Ableton does not host "MIDI effect" plugins):
//  - a note played (or written) starts a roll; or the rolls come by themselves at the end of every 1, 2, 4 or 8 bars
//  - a small sampler plays them (example sounds included, or your own sound dropped in)
//  - the same hits go out as MIDI, to play your own Drum Rack
//  - the roll can be dragged into Ableton as a MIDI clip

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "RollEngine.h"

class RollsProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    RollsProcessor();
    ~RollsProcessor() override { stopTimer(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto& o = layouts.getMainOutputChannelSet();
        return o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono();
    }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Tchiskibidi Rolls"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    static const juce::StringArray& typeNames();
    static const juce::StringArray& lengthNames();
    static const juce::StringArray& divisionNames();
    static const juce::StringArray& soundNames();
    static const juce::StringArray& presetNames();
    static const juce::StringArray& noteNames();

    // VARIER: a new roll of the same kind
    void vary();
    void applyPreset (int index);
    // your own sound (message thread); false if the file can't be read
    bool loadSample (const juce::File& f);
    juce::String sampleName() const { return apvts.state.getProperty ("sampleName").toString(); }

    // the current roll (message thread), for the grid and the export
    std::vector<rolls::Hit> currentHits() const;
    double currentLengthBeats() const { return settings().lengthBeats; }
    rolls::Settings settings() const;
    // writes the roll as a .mid file (to drag into Ableton)
    juce::File exportMidi() const;

    // for the window: where the roll being played is (0..1, -1 = none)
    std::atomic<float> playingPos { -1.0f };
    std::atomic<float> outputPeakDb { -100.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void timerCallback() override;       // regenerates the roll when a setting changes
    void rebuild();
    void makeExampleSounds();

    // a roll being played
    struct Active { bool on = false; double startSample = 0.0, spb = 22050.0; int next = 0, note = 38; };
    struct Voice { bool on = false; double pos = 0.0, inc = 1.0; float gl = 0.0f, gr = 0.0f, fade = 1.0f, fadeStep = 0.0f; int sample = 0; };
    struct PendingOff { double at; int note; };

    void startHit (const rolls::Hit& h, int sampleOffset, int note, double spb, juce::MidiBuffer& out, double absAt);
    void flushNoteOffs (juce::MidiBuffer& out, double blockStart, int n, bool all);

    double sr = 44100.0;
    double absSample = 0.0;                 // samples since start
    std::vector<rolls::Hit> hitsAudio;      // the audio thread's copy
    std::vector<rolls::Hit> hitsMsg;        // the message thread's copy
    double lengthAudio = 1.0;
    int versionMsg = 0, versionAudio = -1;
    juce::SpinLock hitsLock;
    juce::String lastSig;

    std::array<Active, 8> active {};
    std::array<Voice, 48> voices {};
    std::vector<PendingOff> offs;
    bool wasPlaying = false;
    double lastAutoPpq = -1.0;

    // sounds: 6 examples + yours (index 6)
    std::array<juce::AudioBuffer<float>, 7> sounds;
    std::array<double, 7> soundRate {};
    juce::SpinLock soundLock;
    juce::AudioFormatManager formats;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RollsProcessor)
};
