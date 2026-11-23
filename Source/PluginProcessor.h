#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "FrazzlerDSP.h"

class FrazzlerAudioProcessor : public juce::AudioProcessor
{
public:
    FrazzlerAudioProcessor();
    ~FrazzlerAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const juce::StringArray& ratioNames();
    static const juce::StringArray& gateNames();

    // Faceplate finish (look only, not automatable). Saved with the session, and the last
    // choice is remembered as the default for new instances.
    enum Finish { BurntOrange = 0, GunmetalBlue, Silver, Vintage, GlacierBlue, Pecan, EnamelCream, EnamelBlack, NumFinishes };
    static const juce::StringArray& finishNames();
    int getFinish() const;
    void setFinish (int);

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> gainReductionDb { 0.0f };
    std::atomic<float> gateDb { 0.0f };   // 0 = gate open, negative = quieting a gap

private:
    int defaultFinish();
    std::unique_ptr<juce::PropertiesFile> settings;

    frazzler::Core core;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;

    std::atomic<float>* pInput = nullptr;
    std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pAttack = nullptr;
    std::atomic<float>* pRelease = nullptr;
    std::atomic<float>* pRatio = nullptr;
    std::atomic<float>* pDetector = nullptr;
    std::atomic<float>* pCharacter = nullptr;
    std::atomic<float>* pLink = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pPower = nullptr;
    std::atomic<float>* pGate = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FrazzlerAudioProcessor)
};
