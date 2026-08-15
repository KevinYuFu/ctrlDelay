#include "CtrlDelayEditor.h"

#include "CtrlDelayProcessor.h"

CtrlDelayEditor::CtrlDelayEditor (CtrlDelayProcessor& owner)
    : AudioProcessorEditor (&owner), delayProcessor (owner)
{
    setSize (900, 560);
}

void CtrlDelayEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff121317));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (24.0f));
    g.drawText ("ctrlDelay", getLocalBounds(), juce::Justification::centred);
}

void CtrlDelayEditor::resized()
{
}
