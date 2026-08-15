#pragma once

#include <array>

namespace ctrl
{

/**
    The curve that controls how loud each echo is.

    The curve is a row of points, one per step of the rhythm grid, joined by
    segments. Two things are editable:

      - the height of each point   (drag a bar up or down)
      - the bend of each segment   (drag the space between two bars)

    Heights run from 0 (silent) to 1 (full level). Because a segment simply
    joins its two points, the curve falls when you draw it falling and rises
    when you draw it rising - there is nothing in here that assumes a decay.

    This class holds data and does arithmetic. It knows nothing about drawing
    and nothing about audio.
*/
class ShapeCurve
{
public:
    /** The most points we will ever hold. Fixed so that nothing here ever
        allocates memory, which matters once the audio thread reads it. */
    static constexpr int maximumPoints = 64;

    ShapeCurve();

    // --- size -------------------------------------------------------------

    /** Sets how many points the curve has. New points start at full height. */
    void setPointCount (int newCount);
    int  getPointCount() const noexcept { return pointCount; }

    // --- point heights ----------------------------------------------------

    /** Height of one point, from 0 (silent) to 1 (full level). */
    float getHeight (int pointIndex) const noexcept;
    void  setHeight (int pointIndex, float newHeight) noexcept;

    // --- segment bends ----------------------------------------------------

    /** How much the segment leaving a point curves away from a straight line.

        0 is a straight line. Positive bulges the segment upward, negative
        sags it downward. The range is -1 to 1.

        The value is defined by where the middle of the segment sits: a bend of
        0.5 means the halfway point of the segment sits three quarters of the
        way up between its two ends. That is exactly the gesture of dragging
        the middle of the segment, so what you drag is what gets stored.
    */
    float getBend (int segmentIndex) const noexcept;
    void  setBend (int segmentIndex, float newBend) noexcept;

    // --- reading the curve ------------------------------------------------

    /** The height anywhere along the curve.

        @param position  0 at the first point, 1 at the last point.
        @returns         the height at that position, from 0 to 1.

        Used for drawing the smooth line, and later by the engine.
    */
    float getHeightAtPosition (float position) const noexcept;

    // --- starting shapes --------------------------------------------------

    /** The shape the plugin opens with: it falls away, sags to its quietest
        around the middle, then swells back up before easing off.

        This is deliberate rather than decorative. A plain downward line would
        look like every other delay ever made, and the one thing that makes
        this plugin different - that the curve can rise as well as fall - would
        be invisible until somebody thought to try it. */
    void resetToOpeningShape();

    /** A straight fall from full level down to silence. The classic delay. */
    void resetToFall();

    /** A straight rise from silence up to full level. The swell. */
    void resetToRise();

    /** Every point at full level, no bends. */
    void resetToFlat();

private:
    int pointCount = 16;

    std::array<float, maximumPoints>     heights {};
    std::array<float, maximumPoints - 1> bends   {};
};

} // namespace ctrl
