#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "ColumnMap.h"
#include "HoverState.h"
#include "WellBands.h"
#include "model/EchoPlan.h"

namespace ctrl
{

/**
    Everything that changes as the pointer moves, and nothing else.

    Because this is the only layer repainted on mouse movement, moving the
    pointer never dirties a single pixel of the grid, the bars or the curve
    underneath. It sits on top of all of them and lets every click fall
    straight through - it only ever listens.

    It draws three things: the column under the pointer, a preview of the bar
    that clicking an off step would create, and the value label that follows
    the pointer during a drag.
*/
class HoverGlassLayer final : public juce::Component
{
public:
    HoverGlassLayer (const EchoPlan&, const ColumnMap&, const WellBands&);

    void setHoverState (HoverState);
    void setDragChip (const DragChip&);

    void paint (juce::Graphics&) override;

private:
    void paintColumnTracker (juce::Graphics&) const;
    void paintGhostPreview (juce::Graphics&) const;
    void paintDragChip (juce::Graphics&) const;

    juce::Rectangle<float> getTrackedColumn() const;

    const EchoPlan&  plan;
    const ColumnMap& columns;
    const WellBands& bands;

    HoverState hover;
    DragChip   chip;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HoverGlassLayer)
};

} // namespace ctrl
