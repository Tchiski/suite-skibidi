#pragma once

#include "PluginProcessor.h"
#include "TchiskibidiInstrumentUI.h"
#include "TchiskibidiPresets.h"
#include "TwistStickers.h"

class TwistEditor : public tchk::ScaledEditor, private juce::Timer, private juce::ScrollBar::Listener, private juce::KeyListener
{
public:
    explicit TwistEditor (TwistProcessor&);
    ~TwistEditor() override;

    // the song timeline with the effect zones
    struct Timeline : public juce::Component
    {
        TwistEditor& ed;
        explicit Timeline (TwistEditor& e) : ed (e) { setWantsKeyboardFocus (true); getProperties().set ("keepFocus", true); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        bool keyPressed (const juce::KeyPress&) override;
        double beatAt (float x) const;
        float xOf (double beat) const;
        juce::Rectangle<float> zoneRect (const twist::Zone& z) const;
        int dragMode = 0; double dragOff = 0, dragLen = 0;
    };

    // LIVE: the window of the cassette shows what is playing now
    struct LivePanel : public juce::Component
    {
        TwistEditor& ed;
        explicit LivePanel (TwistEditor& e) : ed (e) { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics&) override;
    };

private:
    void timerCallback() override;
    using juce::Component::keyPressed;
    using juce::Component::keyStateChanged;
    bool keyPressed (const juce::KeyPress&, juce::Component*) override;
    bool keyStateChanged (bool isKeyDown, juce::Component*) override;
    void setLiveMode (bool live);
    void livePress (int fx, bool down, int source);   // source 0 mouse, 1 keyboard
    void pushHeld();
    bool liveMode = true;
    int liveSel = 10;
    juce::uint32 mouseHeld = 0, keyHeld = 0, latched = 0, shownMask = 0;
    std::array<int, twist::NumFx> keyCodes {};
    LivePanel livePanel { *this };
    tchk::Chip liveTab { TK_FR ("● LIVE"), juce::Colour (0xffff5f4d) }, tlTab { "TIMELINE", juce::Colour (0xffff5f4d) };
    tchk::Chip quantNow { "Tout de suite", juce::Colour (0xffffb84d) }, quantBeat { "Sur le temps", juce::Colour (0xffffb84d) };
    tchk::Chip relStop { TK_FR ("ça s'arrête"), juce::Colour (0xffc6ff3d) }, relKeep { TK_FR ("ça reste"), juce::Colour (0xffc6ff3d) };
    juce::Slider liveAmount, liveCurve, liveMix, djSlider;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> liveAtt;
    void scrollBarMoved (juce::ScrollBar*, double) override;
    void paintContent (juce::Graphics& g);
    void overContent (juce::Graphics& g);
    void layout();
    void commit();          // zones -> processor (and into the undo list)
    void undoRedo (bool redo);   // Cmd+Z / Cmd+Shift+Z
    std::vector<juce::String> undoZ, redoZ;
    void select (int i);
    void refreshFromState();

    TwistProcessor& audioProcessor;
    const juce::Colour coral { 0xffff5f4d };
    std::vector<twist::Zone> zones;
    int selected = -1, chosenFx = 0;
    double viewStart = 0;   // first beat shown
    int viewBars = 16;
    Timeline timeline { *this };
    juce::ScrollBar scroll { false };
    juce::OwnedArray<twist::Sticker> fxChips;
    juce::OwnedArray<tchk::Chip> zoomChips, densChips;
    juce::Slider amount, curve, mix;
    tchk::Chip delB { "Effacer", coral }, sprinkleB { TK_FR ("☄ Saupoudrer"), coral }, followB { "Suivre la lecture", coral }, magnetB { "Aimant : sur les coups", coral };
    bool magnet = true;
    tchk::TransportBadge badge;
    juce::ComboBox presetBox;
    tchk::HeartButton heartButton;
    std::unique_ptr<tchk::PresetSystem> presets;
    int density = 1, lastVersion = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TwistEditor)
};
