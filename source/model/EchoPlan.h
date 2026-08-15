#pragma once

#include "RhythmPattern.h"
#include "ShapeCurve.h"

namespace ctrl
{

/**
    Everything the user draws, in one object: the rhythm and the shape curve.

    This is the seam of the whole plugin. The interface writes to it, the
    engine reads from it, and saving a project means writing this out. Neither
    side knows the other exists.

    The rhythm and the curve are kept the same length, because every step has
    exactly one curve point. Change the length through this class, never
    through the two pieces directly, and they cannot drift apart.
*/
class EchoPlan
{
public:
    EchoPlan()
    {
        setStepCount (rhythm.getStepCount());
    }

    RhythmPattern&       getRhythm()       noexcept { return rhythm; }
    const RhythmPattern& getRhythm() const noexcept { return rhythm; }

    ShapeCurve&       getShape()       noexcept { return shape; }
    const ShapeCurve& getShape() const noexcept { return shape; }

    /** Changes how many steps the pattern has, keeping the curve in step. */
    void setStepCount (int newCount)
    {
        rhythm.setStepCount (newCount);
        shape.setPointCount (rhythm.getStepCount());
    }

    int getStepCount() const noexcept { return rhythm.getStepCount(); }

    /** How loud the echo at this step should be, from 0 to 1.

        A step that is switched off returns 0. A step that is on returns its
        height on the shape curve. This is the one place that combines the two
        halves, so the interface and the engine can never disagree about it.
    */
    float getEchoLevel (int stepIndex) const noexcept
    {
        if (! rhythm.isStepOn (stepIndex))
            return 0.0f;

        return shape.getHeight (stepIndex);
    }

private:
    RhythmPattern rhythm;
    ShapeCurve    shape;
};

} // namespace ctrl
