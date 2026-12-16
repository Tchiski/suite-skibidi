#pragma once

#include "PluginProcessor.h"
#include "TchiskibidiWidgets.h"
#include "TchiskibidiInstrumentUI.h"

class WahEditor : public tchk::ScaledEditor, private juce::Timer
{
public:
    explicit WahEditor (WahProcessor&);
    ~WahEditor() override { stopTimer(); }

private:
    // the filter, drawn live: you see the "ou-ah" move
    struct CurveView : public juce::Component
    {
        explicit CurveView (WahProcessor& p) : proc (p) {}
        void paint (juce::Graphics&) override;
        WahProcessor& proc;
        float shownF = 600.0f, shownQ = 4.0f;
    };

    void timerCallback() override;
    void paintContent (juce::Graphics&);
    void layout();
    void refreshModes();

    WahProcessor& audioProcessor;
    CurveView curve;

    std::vector<std::unique_ptr<tchk::Chip>> recipes, modes, instruments;
    tchk::Knob position, amount, sens, speed, reso, keeplow, drive, mix, output;
    tchk::Choice rate;
    int shownMode = -1, shownInst = -1;

    juce::Rectangle<int> curveArea, recipeArea, moveArea, soundArea, outArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WahEditor)
};
