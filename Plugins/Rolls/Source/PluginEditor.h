#pragma once

#include "PluginProcessor.h"
#include "TchiskibidiWidgets.h"
#include "TchiskibidiInstrumentUI.h"
#include "TchiskibidiParams.h"

class RollsEditor : public tchk::ScaledEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit RollsEditor (RollsProcessor&);
    ~RollsEditor() override { stopTimer(); }

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    // the grid: each hit of the roll, its height = its pitch, its brightness = its velocity
    struct Grid : public juce::Component
    {
        explicit Grid (RollsProcessor& p) : proc (p) {}
        void paint (juce::Graphics&) override;
        RollsProcessor& proc;
        std::vector<rolls::Hit> hits;
        double length = 1.0;
        float pos = -1.0f;
    };
    // drag the roll into Ableton as a MIDI clip
    struct MidiDrag : public juce::Component, public juce::SettableTooltipClient
    {
        explicit MidiDrag (RollsProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
        void paint (juce::Graphics&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override { dragging = false; }
        RollsProcessor& proc;
        bool dragging = false;
    };

    void timerCallback() override;
    void paintContent (juce::Graphics&);
    void layout();
    void refreshChips();
    void setAdvanced (bool on);

    RollsProcessor& audioProcessor;
    Grid grid;
    MidiDrag drag;
    std::vector<std::unique_ptr<tchk::Chip>> types, lengths, triggers;
    tchk::Chip varyBtn { juce::String::fromUTF8 ("🎲 VARIER"), juce::Colour (0xffc6ff3d) };
    tchk::Chip advBtn { juce::String::fromUTF8 ("AVANCÉ ▸"), juce::Colour (0xff3df5ff) };
    tchk::Chip presetBtn { juce::String::fromUTF8 ("PRESETS ▾"), juce::Colour (0xffff4fd8) };
    tchk::Choice sound, division, velcurve, panmode, every, outnote;
    tchk::Knob volume, accel, veldepth, pitch, panwidth, humtime, humvel, prob;
    bool advanced = false;
    juce::Component* soundInfo = nullptr; juce::Component* outInfo = nullptr;
    int shownType = -1, shownLength = -1, shownTrig = -1;
    juce::String shownSample;

    juce::Rectangle<int> gridArea, typeArea, lengthArea, soundArea, outArea, advArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RollsEditor)
};
