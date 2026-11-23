#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::NormalisableRange<float> skewedRange (float lo, float hi, float centre)
{
    juce::NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}
}

const juce::StringArray& FrazzlerAudioProcessor::ratioNames()
{
    static const juce::StringArray names { "1:1", "2:1", "3:1", "4:1", "6:1", "10:1", "20:1", "NUKE" };
    return names;
}

const juce::StringArray& FrazzlerAudioProcessor::gateNames()
{
    static const juce::StringArray names { "OFF", "LOW", "MED", "HIGH" };
    return names;
}

const juce::StringArray& FrazzlerAudioProcessor::finishNames()
{
    static const juce::StringArray names { "Burnt Orange", "Gunmetal Blue", "Silver", "Vintage", "Glacier Blue", "Pecan", "Polished Enamel Cream", "Polished Enamel Black" };
    return names;
}

int FrazzlerAudioProcessor::defaultFinish()
{
    return settings != nullptr ? juce::jlimit (0, NumFinishes - 1, settings->getIntValue ("faceplate", Silver)) : Silver;
}

int FrazzlerAudioProcessor::getFinish() const
{
    return juce::jlimit (0, NumFinishes - 1, (int) apvts.state.getProperty ("faceplate", Silver));
}

void FrazzlerAudioProcessor::setFinish (int f)
{
    f = juce::jlimit (0, NumFinishes - 1, f);
    apvts.state.setProperty ("faceplate", f, nullptr);
    if (settings != nullptr)
    {
        settings->setValue ("faceplate", f);
        settings->saveIfNeeded();
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout FrazzlerAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto db = [] (float v, int) { return String (v, 1) + " dB"; };
    auto ms = [] (float v, int) { return v < 1.0f ? String (v * 1000.0f, 0) + " us"
                                                  : (v < 1000.0f ? String (v, 1) + " ms"
                                                                 : String (v / 1000.0f, 2) + " s"); };

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "input", 1 }, "Input",
        NormalisableRange<float> (0.0f, 30.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (db)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
        NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (db)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 }, "Attack",
        skewedRange (0.05f, 30.0f, 3.0f), 5.0f, AudioParameterFloatAttributes().withStringFromValueFunction (ms)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release",
        skewedRange (50.0f, 3500.0f, 400.0f), 300.0f, AudioParameterFloatAttributes().withStringFromValueFunction (ms)));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "ratio", 1 }, "Ratio", ratioNames(), frazzler::R4));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "detector", 1 }, "Detector",
        StringArray { "Normal", "HP", "Band", "HP + Band" }, frazzler::DetNormal));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "character", 1 }, "Character",
        StringArray { "Clean", "Dist 2", "Dist 3" }, frazzler::Clean));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "link", 1 }, "Stereo Link", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "power", 1 }, "Power", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "gate", 1 }, "Noise Gate",
        StringArray { "Off", "Low", "Med", "High" }, frazzler::GateOff));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String ((int) v) + " %"; })));
    return layout;
}

FrazzlerAudioProcessor::FrazzlerAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "FrazzlerState", createLayout())
{
    pInput     = apvts.getRawParameterValue ("input");
    pOutput    = apvts.getRawParameterValue ("output");
    pAttack    = apvts.getRawParameterValue ("attack");
    pRelease   = apvts.getRawParameterValue ("release");
    pRatio     = apvts.getRawParameterValue ("ratio");
    pDetector  = apvts.getRawParameterValue ("detector");
    pCharacter = apvts.getRawParameterValue ("character");
    pLink      = apvts.getRawParameterValue ("link");
    pMix       = apvts.getRawParameterValue ("mix");
    pPower     = apvts.getRawParameterValue ("power");
    pGate      = apvts.getRawParameterValue ("gate");

    juce::PropertiesFile::Options o;
    o.applicationName     = "Frazzler";
    o.folderName          = "Humble Bexar Audio";
    o.filenameSuffix      = "settings";
    o.osxLibrarySubFolder = "Application Support";
    settings = std::make_unique<juce::PropertiesFile> (o);
    apvts.state.setProperty ("faceplate", defaultFinish(), nullptr);
}

bool FrazzlerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void FrazzlerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int numCh = juce::jmax (1, getTotalNumOutputChannels());

    // 2x oversampling, polyphase IIR half-band filters: low latency, good alias rejection.
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) numCh, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampler->initProcessing ((size_t) samplesPerBlock);
    setLatencySamples ((int) std::round (oversampler->getLatencyInSamples()));

    core.prepare (sampleRate * 2.0, numCh);
}

void FrazzlerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    for (int c = numIn; c < numOut; ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    frazzler::Params p;
    p.inputDb   = pInput->load();
    p.outputDb  = pOutput->load();
    p.attackMs  = pAttack->load();
    p.releaseMs = pRelease->load();
    p.ratio     = (int) pRatio->load();
    p.detector  = (int) pDetector->load();
    p.character = (int) pCharacter->load();
    p.link      = pLink->load() > 0.5f;
    p.gate      = (int) pGate->load();
    // Power off = smooth, latency-aligned bypass: the wet path fades out, the dry path stays.
    const bool powered = pPower->load() > 0.5f;
    p.mix       = powered ? pMix->load() * 0.01f : 0.0f;
    core.setParams (p);

    const int numCh = juce::jmin (numOut, buffer.getNumChannels());
    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) numCh, (size_t) buffer.getNumSamples());

    auto up = oversampler->processSamplesUp (block);

    float* ptrs[2] = { nullptr, nullptr };
    const int upCh = juce::jmin ((int) up.getNumChannels(), 2);
    for (int c = 0; c < upCh; ++c)
        ptrs[c] = up.getChannelPointer ((size_t) c);

    core.process (ptrs, upCh, (int) up.getNumSamples());

    oversampler->processSamplesDown (block);

    gainReductionDb.store (powered ? core.getGainReductionDb() : 0.0f);
    gateDb.store (powered ? core.getGateDb() : 0.0f);
}

juce::AudioProcessorEditor* FrazzlerAudioProcessor::createEditor()
{
    return new FrazzlerAudioProcessorEditor (*this);
}

void FrazzlerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void FrazzlerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            if (! apvts.state.hasProperty ("faceplate"))   // sessions saved before finishes existed
                apvts.state.setProperty ("faceplate", defaultFinish(), nullptr);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FrazzlerAudioProcessor();
}
