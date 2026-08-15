#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "ColumnMap.h"
#include "WellBands.h"

namespace ctrl
{

/**
    Everything inside the Echo Well that does not move while you are editing:
    the well card, the level lines, the step lines, the ruler words, the level
    numbers, and the empty backgrounds of the step row and the nudge lane.

    This is the only layer in the plugin that is cached into an image, because
    it is the only one that stays still. It is repainted when the window is
    resized or when the number or size of steps changes, and at no other time.
    It takes no mouse input at all.
*/
class GridCanvas final : public juce::Component
{
public:
    GridCanvas (const ColumnMap& sharedColumns, const WellBands& sharedBands);

    void paint (juce::Graphics&) override;

    /** Call after the columns or the bands have changed. */
    void refresh();

private:
    void paintWellCard (juce::Graphics&) const;
    void paintLevelRulings (juce::Graphics&) const;
    void paintStepRulings (juce::Graphics&) const;
    void paintTimeRuler (juce::Graphics&) const;
    void paintLevelGutter (juce::Graphics&) const;
    void paintStepRowBackground (juce::Graphics&) const;
    void paintNudgeLane (juce::Graphics&) const;

    const ColumnMap& columns;
    const WellBands& bands;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GridCanvas)
};

} // namespace ctrl
