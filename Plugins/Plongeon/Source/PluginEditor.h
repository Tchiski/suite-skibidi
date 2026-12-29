#pragma once

#include "PluginProcessor.h"
#include "TchiskibidiWidgets.h"
#include "TchiskibidiInstrumentUI.h"
#include "TchiskibidiParams.h"

class PlongeonEditor : public tchk::ScaledEditor, private juce::Timer
{
public:
    explicit PlongeonEditor (PlongeonProcessor&);
    ~PlongeonEditor() override { stopTimer(); }

private:
    // the graph: the copy falling to the note (0-50 %), then the chop speeding up (50-100 %)
    struct Graph : public juce::Component
    {
        explicit Graph (PlongeonProcessor& p) : proc (p) {}
        void paint (juce::Graphics&) override;
        PlongeonProcessor& proc;
        float pos = 0.0f;
    };

    void timerCallback() override;
    void paintContent (juce::Graphics&);
    void layout();
    void refreshChips();
    void setAdvanced (bool on);

    PlongeonProcessor& audioProcessor;
    Graph graph;
    std::vector<std::unique_ptr<tchk::Chip>> trigs, bars;
    tchk::Chip advBtn { juce::String::fromUTF8 ("AVANCÉ ▸"), juce::Colour (0xff3df5ff) };
    tchk::Chip presetBtn { juce::String::fromUTF8 ("PRESETS ▾"), juce::Colour (0xffff4fd8) };
    tchk::Knob progress, mix, output, copy, chopfrom, chopto, depth, grain;
    tchk::Choice start, curve, shape, target;
    bool advanced = false;
    int shownTrig = -1, shownBars = -1;
    juce::String signature;
    juce::Component* moveInfo = nullptr; juce::Component* outInfo = nullptr;

    juce::Rectangle<int> graphArea, moveArea, bigArea, outArea, advArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlongeonEditor)
};
