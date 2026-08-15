#include "CtrlDelayProcessor.h"

#include "CtrlDelayEditor.h"

CtrlDelayProcessor::CtrlDelayProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void CtrlDelayProcessor::prepareToPlay (double, int)
{
    // Stage 2 will size the delay buffers here.
}

void CtrlDelayProcessor::releaseResources()
{
}

bool CtrlDelayProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOutput = layouts.getMainOutputChannelSet();
    const auto& mainInput  = layouts.getMainInputChannelSet();

    // Mono or stereo only, and the input has to match the output.
    if (mainOutput != juce::AudioChannelSet::mono()
        && mainOutput != juce::AudioChannelSet::stereo())
        return false;

    return mainInput == mainOutput;
}

void CtrlDelayProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // The window shows the host's tempo, so pick it up while we are here. This
    // is the only thing the audio thread does in Stage 1.
    if (auto* playHead = getPlayHead())
        if (const auto position = playHead->getPosition())
            if (const auto beatsPerMinute = position->getBpm())
                hostTempo.store (*beatsPerMinute, std::memory_order_relaxed);

    // Stage 1 is a user interface only, so audio passes through untouched.
    // Any output channels the host gave us beyond our inputs must still be
    // cleared, or they will contain whatever noise was in memory.
    for (auto channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* CtrlDelayProcessor::createEditor()
{
    return new CtrlDelayEditor (*this);
}

void CtrlDelayProcessor::getStateInformation (juce::MemoryBlock&)
{
    // Stage 1 has nothing worth saving yet. Stage 2 stores the rhythm pattern,
    // the shape curve, and the parameter values here.
}

void CtrlDelayProcessor::setStateInformation (const void*, int)
{
}

// Called by the host to create an instance of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CtrlDelayProcessor();
}
