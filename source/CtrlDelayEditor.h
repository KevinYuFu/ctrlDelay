#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class CtrlDelayProcessor;

/**
    The plugin window.

    This class owns the layout and nothing else: it creates the panels, gives
    each one its rectangle, and stays out of the way. The drawing lives in the
    individual panel classes under source/ui.
*/
class CtrlDelayEditor final : public juce::AudioProcessorEditor
{
public:
    explicit CtrlDelayEditor (CtrlDelayProcessor&);
    ~CtrlDelayEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Named to avoid clashing with AudioProcessorEditor's own 'processor'
    // member, which is the untyped base-class reference.
    CtrlDelayProcessor& delayProcessor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CtrlDelayEditor)
};
