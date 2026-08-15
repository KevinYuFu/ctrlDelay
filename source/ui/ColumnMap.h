#pragma once

#include <cmath>

#include <juce_graphics/juce_graphics.h>

#include "Theme.h"

namespace ctrl
{

/** How strongly a step's vertical line is drawn, based on where it lands in
    musical time rather than on its index. Working it out from beats is what
    keeps the grid correct when Stage 4 adds sixteenths and triplets. */
enum class StepEmphasis
{
    offBeat,   // lands between beats
    onBeat,    // lands on a whole beat
    onBar      // lands on a bar line
};

/**
    The one place that answers "where on screen does step number N sit".

    Every piece of drawing and every mouse hit test in the plugin asks this
    class, so the ruler, the bars, the curve and the step row cannot drift out
    of alignment with each other. If a column is in the wrong place, there is
    exactly one place to look.
*/
class ColumnMap
{
public:
    ColumnMap() = default;

    void update (float newContentLeft,
                 float newContentWidth,
                 int   newStepCount,
                 float newStepLengthInBeats,
                 float newUiScale)
    {
        contentLeft        = newContentLeft;
        contentWidth       = juce::jmax (1.0f, newContentWidth);
        stepCount          = juce::jmax (1, newStepCount);
        stepLengthInBeats  = newStepLengthInBeats;
        uiScale            = newUiScale;
    }

    int getStepCount() const noexcept { return stepCount; }

    /** The width of one column, including the empty space either side of the bar. */
    float getPitch() const noexcept { return contentWidth / (float) stepCount; }

    /** The horizontal centre of a step's column. */
    float getCentreForStep (int stepIndex) const noexcept
    {
        return contentLeft + ((float) stepIndex + 0.5f) * getPitch();
    }

    /** The whole column belonging to a step, edge to edge. */
    juce::Rectangle<float> getCellForStep (int stepIndex) const noexcept
    {
        return { contentLeft + (float) stepIndex * getPitch(), 0.0f, getPitch(), 0.0f };
    }

    /** Which step the pointer is over. Always a real step, never out of range. */
    int getStepForX (float x) const noexcept
    {
        const int raw = (int) std::floor ((x - contentLeft) / getPitch());
        return juce::jlimit (0, stepCount - 1, raw);
    }

    /** How wide to draw a bar. Bars take a fraction of the column so that the
        gaps between them stay wide enough to aim a bend handle at. */
    float getBarWidth() const noexcept
    {
        return juce::jlimit (metrics::barWidthFloor,
                             metrics::barWidthCeiling * uiScale,
                             getPitch() * metrics::barWidthFraction);
    }

    /** Where a step sits in musical time, counted from the input. */
    float getBeatsForStep (int stepIndex) const noexcept
    {
        return (float) stepIndex * stepLengthInBeats;
    }

    StepEmphasis getEmphasisForStep (int stepIndex) const noexcept
    {
        const float beats = getBeatsForStep (stepIndex);

        if (landsOn (beats, 4.0f))  return StepEmphasis::onBar;
        if (landsOn (beats, 1.0f))  return StepEmphasis::onBeat;

        return StepEmphasis::offBeat;
    }

    float getContentLeft() const noexcept  { return contentLeft; }
    float getContentWidth() const noexcept { return contentWidth; }
    float getUiScale() const noexcept      { return uiScale; }

    /** The span the shape curve is drawn across: the centre of the first step
        to the centre of the last. The curve starts at the input, not at the
        edge of the window. */
    float getCurveLeft() const noexcept  { return getCentreForStep (0); }
    float getCurveRight() const noexcept { return getCentreForStep (stepCount - 1); }

private:
    static bool landsOn (float beats, float interval) noexcept
    {
        const float remainder = std::fmod (beats, interval);
        return remainder < 0.001f || (interval - remainder) < 0.001f;
    }

    float contentLeft       = 0.0f;
    float contentWidth      = 1.0f;
    int   stepCount         = 16;
    float stepLengthInBeats = 0.5f;
    float uiScale           = 1.0f;
};

} // namespace ctrl
