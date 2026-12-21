#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "PitchDetector.h"
#include "VoiceDSP.h"

class VoxFXProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    VoxFXProcessor();
    ~VoxFXProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VoxFX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::StringArray keyNames();

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> levelIn { 0.0f }, levelOut { 0.0f };
    std::atomic<float> detectedMidi { -1.0f }, targetMidi { -1.0f }, gainReductionDb { 0.0f };

private:
    void handleAsyncUpdate() override;
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    float nearestScaleNote (float midi, int keyIndex) const;

    double sr = 44100.0;

    voxdsp::PsolaShifter psola[2];
    voxdsp::PitchShifter shifters[2];
    voxdsp::DeEsser deEssers[2];
    voxdsp::PitchShifter dblShift[2];
    voxdsp::SimpleDelay dblDelay[2];
    voxdsp::SimpleDelay delays[2];
    voxdsp::IntDelay dryAlign[2];
    PitchDetector detector;

    float robotPhase = 0.0f;
    float tuneCorrection = 0.0f, tuneTarget = 0.0f;
    bool lastHighQuality = true;
    std::atomic<int> pendingLatency { 0 };

    using IIRDup = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    IIRDup radioHP, radioLP, lowCut;
    float lowCutFreq = -1.0f;
    juce::dsp::NoiseGate<float> gate;
    juce::dsp::Compressor<float> comp;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;

    juce::AudioBuffer<float> dry;

    juce::SmoothedValue<float> inS, outS, semiS, formantS, pitchMixS, robotS, robotFreqS, driveS,
                               delayTimeS, delayFbS, delayMixS, mixS, makeupS, doublerS;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxFXProcessor)
};
