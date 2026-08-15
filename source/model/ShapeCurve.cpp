#include "ShapeCurve.h"

#include <algorithm>
#include <cmath>

namespace ctrl
{

namespace
{
    float clampToUnitRange (float value) noexcept
    {
        return std::clamp (value, 0.0f, 1.0f);
    }

    /** Applies a bend to a straight run from 0 to 1.

        With no bend this returns the input unchanged, so the segment is a
        straight line. With bend applied, the halfway point of the segment moves
        up or down, and the rest of the segment follows smoothly.

        The maths: we want the curve to pass through a chosen height at the
        halfway mark. Raising the input to a power does exactly that, and the
        power we need is fixed by where the halfway point should sit.
    */
    float applyBend (float positionInSegment, float bend) noexcept
    {
        constexpr float straightEnough = 0.001f;

        if (std::abs (bend) < straightEnough)
            return positionInSegment;

        // Where the middle of the segment should sit. Kept clear of 0 and 1,
        // because a segment that reaches its end instantly has no shape left.
        const float heightAtMiddle = 0.5f + 0.49f * std::clamp (bend, -1.0f, 1.0f);

        const float power = std::log (heightAtMiddle) / std::log (0.5f);

        return std::pow (positionInSegment, power);
    }

    /** The opening shape, as a height for any position across the curve.

        Three parts: a quick fall that flattens out, a swell back up, and a
        gentle ease off at the end. */
    float openingShapeAt (float position) noexcept
    {
        constexpr float fallEndsAt  = 0.45f;   // where the fall bottoms out
        constexpr float swellPeaksAt = 0.85f;  // where the rise tops out

        constexpr float quietest = 0.30f;
        constexpr float loudest  = 0.78f;
        constexpr float ending   = 0.55f;

        if (position <= fallEndsAt)
        {
            const float alongFall = position / fallEndsAt;
            return 1.0f - (1.0f - quietest) * std::pow (alongFall, 0.55f);
        }

        if (position <= swellPeaksAt)
        {
            const float alongSwell = (position - fallEndsAt) / (swellPeaksAt - fallEndsAt);
            return quietest + (loudest - quietest) * std::pow (alongSwell, 1.6f);
        }

        const float alongEnding = (position - swellPeaksAt) / (1.0f - swellPeaksAt);
        return loudest + (ending - loudest) * alongEnding;
    }
} // namespace

ShapeCurve::ShapeCurve()
{
    resetToOpeningShape();
}

void ShapeCurve::resetToOpeningShape()
{
    bends.fill (0.0f);

    for (int index = 0; index < pointCount; ++index)
    {
        const float position = (float) index / (float) (pointCount - 1);
        heights[(size_t) index] = clampToUnitRange (openingShapeAt (position));
    }
}

void ShapeCurve::setPointCount (int newCount)
{
    const int wanted = std::clamp (newCount, 2, maximumPoints);

    // A longer pattern carries on at the height the curve had already reached,
    // rather than jumping back to full. Straight segments, so growing the
    // curve never introduces a shape you did not draw.
    for (int index = pointCount; index < wanted; ++index)
    {
        heights[(size_t) index] = index > 0 ? heights[(size_t) (index - 1)] : 1.0f;

        if (index > 0)
            bends[(size_t) (index - 1)] = 0.0f;
    }

    pointCount = wanted;
}

float ShapeCurve::getHeight (int pointIndex) const noexcept
{
    if (pointIndex < 0 || pointIndex >= pointCount)
        return 0.0f;

    return heights[(size_t) pointIndex];
}

void ShapeCurve::setHeight (int pointIndex, float newHeight) noexcept
{
    if (pointIndex < 0 || pointIndex >= pointCount)
        return;

    heights[(size_t) pointIndex] = clampToUnitRange (newHeight);
}

float ShapeCurve::getBend (int segmentIndex) const noexcept
{
    if (segmentIndex < 0 || segmentIndex >= pointCount - 1)
        return 0.0f;

    return bends[(size_t) segmentIndex];
}

void ShapeCurve::setBend (int segmentIndex, float newBend) noexcept
{
    if (segmentIndex < 0 || segmentIndex >= pointCount - 1)
        return;

    bends[(size_t) segmentIndex] = std::clamp (newBend, -1.0f, 1.0f);
}

float ShapeCurve::getHeightAtPosition (float position) const noexcept
{
    if (pointCount < 2)
        return getHeight (0);

    // Which segment we are in, and how far along it we are.
    const int   lastSegment  = pointCount - 2;
    const float scaled       = clampToUnitRange (position) * (float) (pointCount - 1);
    const int   segmentIndex = std::min ((int) scaled, lastSegment);
    const float alongSegment = scaled - (float) segmentIndex;

    const float startHeight = heights[(size_t) segmentIndex];
    const float endHeight   = heights[(size_t) segmentIndex + 1];
    const float bent        = applyBend (alongSegment, bends[(size_t) segmentIndex]);

    return startHeight + (endHeight - startHeight) * bent;
}

void ShapeCurve::resetToFall()
{
    for (int index = 0; index < pointCount; ++index)
        heights[(size_t) index] = 1.0f - (float) index / (float) (pointCount - 1);

    bends.fill (0.0f);
}

void ShapeCurve::resetToRise()
{
    for (int index = 0; index < pointCount; ++index)
        heights[(size_t) index] = (float) index / (float) (pointCount - 1);

    bends.fill (0.0f);
}

void ShapeCurve::resetToFlat()
{
    heights.fill (1.0f);
    bends.fill (0.0f);
}

} // namespace ctrl
