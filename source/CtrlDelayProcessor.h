#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

/**
    The audio side of ctrlDelay.

    Stage 1 note: this currently passes audio straight through untouched. The
    delay engine arrives in Stage 2. Everything here is the plumbing the DAW
    talks to - it deliberately contains no delay logic of its own, so that when
    the engine lands it can be dropped in behind a single interface.
*/
class CtrlDelayProcessor final : public juce::AudioProcessor
{
public:
    CtrlDelayProcessor();
    ~CtrlDelayProcessor() override = default;

    // --- audio ------------------------------------------------------------
    void prepareToPlay (double sampleRate, int maximumBlockSize) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // --- editor -----------------------------------------------------------
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    // --- identity ---------------------------------------------------------
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // --- programs (unused; DAWs still require these) -----------------------
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    // --- saving and loading -----------------------------------------------
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CtrlDelayProcessor)
};
