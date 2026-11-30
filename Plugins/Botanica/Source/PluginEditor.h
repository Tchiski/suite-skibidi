#pragma once

#include "PluginProcessor.h"

// The Botanica skin: night forest, glitch (RGB split, scanlines, pixels), herbarium card.
// Everything is laid out at 1000 x 640 inside "view", which is scaled to the window size.
namespace botui
{
struct PaintButton : public juce::Button
{
    explicit PaintButton (const juce::String& name) : juce::Button (name) {}
    std::function<void (juce::Graphics&, juce::Rectangle<float>, bool on, bool over, bool down)> painter;
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        if (painter) painter (g, getLocalBounds().toFloat(), getToggleState(), over, down);
    }
};

struct KnobLook : public juce::LookAndFeel_V4
{
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider&) override;
};

struct Layer : public juce::Component
{
    std::function<void (juce::Graphics&)> fn;
    void paint (juce::Graphics& g) override { if (fn) fn (g); }
};
} // namespace botui

class BotanicaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BotanicaEditor (BotanicaProcessor&);
    ~BotanicaEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff08110a)); }

private:
    void timerCallback() override;
    void paintBackground (juce::Graphics&);
    void paintScanlines (juce::Graphics&);
    void paintOverlay (juce::Graphics&);
    void setDose (int d);

    BotanicaProcessor& audioProcessor;
    botui::KnobLook knobLook;   // declared before the components that use it

    juce::Component view;
    botui::Layer background, overlay, scan;

    std::array<std::unique_ptr<botui::PaintButton>, 3> doseButtons;
    std::array<std::unique_ptr<botui::PaintButton>, 6> species;
    std::array<std::unique_ptr<juce::Slider>, 4> knobs;
    botui::PaintButton playButton { "Faire pousser" };

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;

    float flash = 0.0f, phase = 0.0f;
    int lastDose = -1;
    juce::String chordText, lastChordText;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BotanicaEditor)
};
