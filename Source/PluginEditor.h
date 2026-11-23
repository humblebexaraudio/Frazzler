#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// The panel is the copper faceplate artwork (Resources/panel.png, 1688 x 932). Its lettering,
// screws and pointers are part of the image; every control that moves or lights up is drawn
// live on top, at the position it has in the artwork. The whole panel scales with the window.
namespace frazzlerui
{
constexpr int designW = 1688;
constexpr int designH = 932;

struct Fonts
{
    static juce::Font numerals (float size);   // knob skirt numbers
    static juce::Font label (float size);      // buttons and readouts (bold sans)
};

// ---------------------------------------------------------------------------------------------
class KnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    // Metal of the knurled ring and cap, matched to the faceplate finish.
    struct Metal
    {
        juce::Colour capHi, capMid, capLo, ridgeLit, ridgeDark, ringIn, ringOut, rimLight;
    };
    static Metal metalFor (int finish);
    Metal metal = metalFor (0);

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

class Lcd : public juce::Component
{
public:
    Lcd (juce::Slider& s, std::atomic<float>* power) : slider (s), powerParam (power)
    {
        setInterceptsMouseClicks (false, false);
    }
    void paint (juce::Graphics&) override;
private:
    juce::Slider& slider;
    std::atomic<float>* powerParam;
};

class PanelButton : public juce::Button
{
public:
    PanelButton (const juce::String& name, bool green, std::atomic<float>* power);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
private:
    bool green;
    std::atomic<float>* powerParam;
};

// Small push button for the bottom row (noise gate): dark face, LED dot, small lettering.
class MiniButton : public juce::Button
{
public:
    MiniButton (const juce::String& name, std::atomic<float>* power) : juce::Button (name), powerParam (power) {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
private:
    std::atomic<float>* powerParam;
};

// An LED in its bezel. Lights when its button is on and the unit is powered.
class Led : public juce::Component
{
public:
    enum class Kind { amber, green, red };
    Led (Kind k, std::function<bool()> lit) : kind (k), isLit (std::move (lit))
    {
        setInterceptsMouseClicks (false, false);
    }
    void refresh() { const bool v = isLit(); if (v != last) { last = v; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    Kind kind;
    std::function<bool()> isLit;
    bool last = false;
};

class PowerSwitch : public juce::Button
{
public:
    PowerSwitch() : juce::Button ("Power") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

// Bottom-left faceplate selector: FINISH label and four metal swatches (laid out as on SoftSpoken).
class FinishSelector : public juce::Component
{
public:
    std::function<void (int)> onSelect;
    void setSelected (int f) { if (f != selected) { selected = f; repaint(); } }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::Rectangle<float> pillBounds (int slot) const;
private:
    int selected = 0;
};

class GainReductionMeter : public juce::Component
{
public:
    explicit GainReductionMeter (std::atomic<float>* power) : powerParam (power)
    {
        setInterceptsMouseClicks (false, false);
    }
    void setValue (float grDb);
    void paint (juce::Graphics&) override;
private:
    std::atomic<float>* powerParam;
    float shown = 0.0f;
    bool lastPower = true;
};

// ---------------------------------------------------------------------------------------------
class Faceplate : public juce::Component, private juce::Timer
{
public:
    explicit Faceplate (FrazzlerAudioProcessor&);
    ~Faceplate() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void mouseDown (const juce::MouseEvent&) override;
    void setFinish (int);
    void showFinishMenu();
    void addChoiceButtons (juce::OwnedArray<PanelButton>&, const juce::String& paramId, const juce::StringArray& names);
    void addLed (Led::Kind, juce::Button&);

    struct Knob
    {
        juce::Slider slider;
        std::unique_ptr<Lcd> lcd;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    FrazzlerAudioProcessor& proc;
    std::atomic<float>* powerParam;
    juce::Image background;
    KnobLookAndFeel knobLnf;

    std::array<Knob, 5> knobs;
    juce::OwnedArray<PanelButton> ratioButtons, detectorButtons, characterButtons;
    std::unique_ptr<PanelButton> linkButton;
    juce::OwnedArray<Led> leds;
    std::unique_ptr<Led> pilotLamp;
    PowerSwitch powerSwitch;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> linkAttachment, powerAttachment;
    GainReductionMeter meter;
    FinishSelector finishSelector;
    juce::OwnedArray<MiniButton> gateButtons;
    std::unique_ptr<Led> gateLed;
    bool lastPower = true;
    int finish = -1;
};
} // namespace frazzlerui

class FrazzlerAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit FrazzlerAudioProcessorEditor (FrazzlerAudioProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    frazzlerui::Faceplate faceplate;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FrazzlerAudioProcessorEditor)
};
