#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "SynthVoice.h"

class FreeWaveProcessor : public juce::AudioProcessor
{
public:
    FreeWaveProcessor();
    ~FreeWaveProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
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

    juce::AudioProcessorValueTreeState apvts;
    const WavetableBank& getBank() const { return bank; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateParams();
    void handleMidi (const juce::MidiMessage& m);
    void renderVoices (juce::AudioBuffer<float>& buf, int start, int num);

    float raw (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    static constexpr int numVoices = 8;
    SynthVoice voices[numVoices];
    SynthParams params;
    WavetableBank bank;
    juce::Reverb reverb;
    uint64_t ageCounter = 0;
    bool sustainDown = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FreeWaveProcessor)
};
