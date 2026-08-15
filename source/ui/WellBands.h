#pragma once

#include <juce_graphics/juce_graphics.h>

namespace ctrl
{

/**
    The horizontal bands stacked inside the Echo Well, from top to bottom.

    Every layer of the well is given the same bounds - the whole well - and
    then restricts itself to one of these bands. Sharing one set of bounds
    means every layer also shares one coordinate system, so a column's x
    position means the same thing to all of them without any conversion.

    ColumnMap answers "where across", this answers "where down".
*/
struct WellBands
{
    /** The time ruler: bar and beat words, and the ticks under them. */
    juce::Rectangle<float> ruler;

    /** The plot: the bars, the shape curve, and the level rulings. */
    juce::Rectangle<float> plot;

    /** The row of on/off cells, directly under the plot. */
    juce::Rectangle<float> gate;

    /** Reserved for the per-step nudge in Stage 4. Empty when the window is
        too short to show it. */
    juce::Rectangle<float> nudge;

    /** The narrow strip down the left holding the level numbers. */
    juce::Rectangle<float> levelGutter;

    bool hasNudgeLane() const noexcept { return ! nudge.isEmpty(); }
};

} // namespace ctrl
