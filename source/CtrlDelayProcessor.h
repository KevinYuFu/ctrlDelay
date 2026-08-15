#pragma once

#include <atomic>

#include <juce_audio_processors/juce_audio_processors.h>

#include "model/EchoPlan.h"
#include "model/GlobalSettings.h"

/**
    The audio side of ctrlDelay.

    It owns the two pieces of state that outlive the window: the echo plan -
    the rhythm and the shape curve the user drew - and the global settings.
    Keeping them here rather than in the editor is what makes closing and
    reopening the plugin window lossless.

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

    // --- what the user drew ------------------------------------------------
    ctrl::EchoPlan&       getEchoPlan()       noexcept { return echoPlan; }
    const ctrl::EchoPlan& getEchoPlan() const noexcept { return echoPlan; }

    ctrl::GlobalSettings&       getSettings()       noexcept { return settings; }
    const ctrl::GlobalSettings& getSettings() const noexcept { return settings; }

    /** The host's tempo, as of the last block. Written by the audio thread and
        read by the window, which is why it is an atomic rather than a double. */
    double getHostTempo() const noexcept { return hostTempo.load (std::memory_order_relaxed); }

private:
    ctrl::EchoPlan       echoPlan;
    ctrl::GlobalSettings settings;

    std::atomic<double> hostTempo { 120.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CtrlDelayProcessor)
};
