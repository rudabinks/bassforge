#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "Params.h"
#include "Voice.h"
#include "FX.h"
#include "Presets.h"

class BassForgeProcessor : public juce::AudioProcessor
{
public:
    BassForgeProcessor();
    ~BassForgeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "BassForge"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return (int) bf::factoryPresets().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Variation tools (call from the message thread)
    void randomize();
    void mutate (float amount = 0.12f);

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState; // on-screen / computer keyboard (standalone)
    std::atomic<float> outputLevel { 0.f };

private:
    static constexpr int maxVoices = 16;
    std::array<bf::Voice, maxVoices> voices;
    bf::SynthParams sp;
    std::vector<int> monoStack;
    std::vector<float> monoVel;
    float lastNote = -1.f;
    double freeLfoPhase[2] {};
    float modWheel = 0.f, pitchBend = 0.f;
    int currentProgram = 0;

    bf::OTT ott;
    juce::Reverb reverb;
    bf::DCBlocker dc[2];

    float pv (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    int pi (const juce::String& id) const { return (int) std::round (pv (id)); }
    void setParam (const juce::String& id, float realValue);
    void updateParams (int numSamples);
    void handleMidi (const juce::MidiMessage&);
    void noteOn (int note, float vel);
    void noteOff (int note);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BassForgeProcessor)
};
