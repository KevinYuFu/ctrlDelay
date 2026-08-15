#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Theme.h"

namespace ctrl
{

/**
    A card holding one global amount: a dial on the left, the name and the
    current value stacked to its right.

    Written once and used three times - Repeats, Mix, Output - so those three
    are guaranteed to look and behave identically. The dial itself is a stock
    juce::Slider drawn by CtrlDelayLookAndFeel, which keeps the styling in one
    place and gives us the host's usual drag behaviour for free.
*/
class ControlTile final : public juce::Component
{
public:
    ControlTile (juce::String tileName,
                 juce::Range<double> range,
                 double stepSize,
                 double initialValue,
                 std::function<juce::String (double)> valueFormatter);

    ~ControlTile() override;

    void setUiScale (float);

    double getValue() const { return dial.getValue(); }
    void setValue (double newValue) { dial.setValue (newValue, juce::sendNotificationSync); }

    /** Fired whenever the dial moves. */
    std::function<void (double)> onValueChanged;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    void setHovered (bool);

    juce::String name;
    std::function<juce::String (double)> formatValue;

    juce::Slider dial { juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox };

    float uiScale   = 1.0f;
    bool  isHovered = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ControlTile)
};

} // namespace ctrl
