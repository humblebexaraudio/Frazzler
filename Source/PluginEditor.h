#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// The whole panel is laid out on a fixed 1520 x 840 design grid (matching the Frazzler canvas
// design) and scaled to the window size, so it looks identical at every size.
namespace frazzlerui
{
constexpr int designW = 1520;
constexpr int designH = 840;

struct Fonts
{
    static juce::Font oswald (float size, bool bold = false, float kerning = 0.0f);
    static juce::Font mono (float size, float kerning = 0.0f);
};

// ---------------------------------------------------------------------------------------------
class KnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

// Amber readout under each knob.
class Lcd : public juce::Component
{
public:
    Lcd (juce::Slider& s, std::atomic<float>* power) : slider (s), powerParam (power) {}
    void paint (juce::Graphics&) override;
private:
    juce::Slider& slider;
    std::atomic<float>* powerParam;
};

// Black push button with an LED above it.
class PanelButton : public juce::Button
{
public:
    PanelButton (const juce::String& name, bool greenLed, std::atomic<float>* power, float fontSize);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
private:
    bool green;
    std::atomic<float>* powerParam;
    float fontSize;
};

// Bat-handle toggle switch.
class PowerSwitch : public juce::Button
{
public:
    PowerSwitch() : juce::Button ("Power") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

class GainReductionMeter : public juce::Component
{
public:
    explicit GainReductionMeter (std::atomic<float>* power) : powerParam (power) {}
    void setValue (float grDb);
    void paint (juce::Graphics&) override;
private:
    std::atomic<float>* powerParam;
    float shown = 0.0f;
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

    struct Knob
    {
        juce::String name;
        juce::Slider slider;
        std::unique_ptr<Lcd> lcd;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void addChoiceButtons (juce::OwnedArray<PanelButton>&, const juce::String& paramId,
                           const juce::StringArray& names, float fontSize);

    FrazzlerAudioProcessor& proc;
    std::atomic<float>* powerParam;
    KnobLookAndFeel knobLnf;

    std::array<Knob, 5> knobs;
    juce::OwnedArray<PanelButton> ratioButtons, detectorButtons, characterButtons;
    std::unique_ptr<PanelButton> linkButton;
    PowerSwitch powerSwitch;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> linkAttachment, powerAttachment;
    GainReductionMeter meter;
    bool lastPower = true;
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
