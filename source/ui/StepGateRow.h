#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "ColumnMap.h"
#include "HoverState.h"
#include "WellBands.h"
#include "model/EchoPlan.h"

namespace ctrl
{

/**
    The row of cells under the plot, and the only place in the plugin where a
    step is switched on or off.

    Keeping this in its own component is what makes the two gestures impossible
    to confuse: everything in here can only ever mean "on or off", and
    everything in EchoBarField can only ever mean "how loud". There is no mode
    to switch, and no place where a click could plausibly mean either one.

    The first cell is the input rather than an echo, so it is drawn as a label
    and does not respond to the mouse.
*/
class StepGateRow final : public juce::Component
{
public:
    StepGateRow (EchoPlan&, const ColumnMap&, const WellBands&);

    void setHoverState (HoverState);
    void refresh();

    std::function<void (HoverState)> onHoverChanged;
    std::function<void()>            onPlanEdited;

    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> getCellBounds (int stepIndex) const;
    bool shouldDrawNumberFor (int stepIndex) const;
    void applyPaintToStepAt (juce::Point<float>);
    void repaintCell (int stepIndex);

    EchoPlan&        plan;
    const ColumnMap& columns;
    const WellBands& bands;

    HoverState hover;

    /** While dragging across cells we set every cell to the same value as the
        first one, so a drag paints a run rather than flickering each cell. */
    bool isPainting      = false;
    bool paintingValue   = false;
    int  lastPaintedStep = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StepGateRow)
};

} // namespace ctrl
