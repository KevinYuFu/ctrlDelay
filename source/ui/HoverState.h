#pragma once

#include <juce_graphics/juce_graphics.h>

namespace ctrl
{

/** What kind of thing the pointer is currently over. */
enum class HoverKind
{
    nothing,   // the pointer is not over anything in the Echo Well
    bar,       // a step's level bar, up in the plot
    gap,       // the space between two bars, where a bend handle lives
    gate       // a step's on/off cell, in the row below the plot
};

/**
    What the pointer is over, in one small value.

    Only the editor writes this. It is handed down to the layer that draws the
    hover highlight and to the banner that describes it in words, so both
    always agree about what is being pointed at.
*/
struct HoverState
{
    HoverKind kind = HoverKind::nothing;

    /** The step for a bar or a gate. For a gap, the segment's left-hand step. */
    int index = -1;

    bool operator== (const HoverState& other) const noexcept
    {
        return kind == other.kind && index == other.index;
    }

    bool operator!= (const HoverState& other) const noexcept { return ! (*this == other); }
};

/**
    The small floating label that follows the pointer during a drag, showing
    the exact value being set. Not shown at any other time.
*/
struct DragChip
{
    bool               isVisible = false;
    juce::Point<float> pointer;
    juce::String       text;
};

} // namespace ctrl
