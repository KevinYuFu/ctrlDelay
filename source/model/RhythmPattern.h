#pragma once

#include <array>

namespace ctrl
{

/** How much musical time one step of the grid covers.

    Stage 1 only ever uses Eighth. The rest are here so that adding them in
    Stage 4 is a change to this one list plus the control that selects from it,
    rather than a change spread across the whole plugin.
*/
enum class GridResolution
{
    quarter,
    eighth,
    sixteenth
};

/** How long one step lasts, measured in beats. One beat is a quarter note. */
float getStepLengthInBeats (GridResolution) noexcept;

/** A short label, such as "1/8". Used where space is tight. */
const char* getResolutionLabel (GridResolution) noexcept;

/** The same thing in whole words, such as "Eighth notes". Used everywhere the
    space allows, because whole words are quicker to read than symbols. */
const char* getResolutionWords (GridResolution) noexcept;

/**
    The rhythm you draw on the grid: which steps play an echo, and how many
    steps there are before the pattern ends.

    This class holds data only. It knows nothing about drawing and nothing
    about audio.
*/
class RhythmPattern
{
public:
    /** The most steps we will ever hold. Fixed so that nothing here ever
        allocates memory, which matters once the audio thread reads it. */
    static constexpr int maximumSteps = 64;

    RhythmPattern();

    // --- size -------------------------------------------------------------

    void setStepCount (int newCount) noexcept;
    int  getStepCount() const noexcept { return stepCount; }

    // --- which steps play -------------------------------------------------

    bool isStepOn (int stepIndex) const noexcept;
    void setStepOn (int stepIndex, bool shouldBeOn) noexcept;
    void toggleStep (int stepIndex) noexcept;

    /** How many steps are currently switched on. */
    int countStepsThatAreOn() const noexcept;

    // --- grid resolution --------------------------------------------------

    GridResolution getResolution() const noexcept { return resolution; }
    void setResolution (GridResolution newResolution) noexcept { resolution = newResolution; }

    /** Where a step sits in musical time, measured in beats from the dry
        signal. Step 0 sits at 0 beats, which is the dry signal itself. */
    float getStepPositionInBeats (int stepIndex) const noexcept;

    // --- starting patterns ------------------------------------------------

    /** Everything off. */
    void clear() noexcept;

    /** The pattern the plugin opens with: a few evenly spread echoes, so the
        grid is never blank and the shape of the idea is visible immediately. */
    void resetToDefault() noexcept;

private:
    int            stepCount  = 16;
    GridResolution resolution = GridResolution::eighth;

    std::array<bool, maximumSteps> stepIsOn {};
};

} // namespace ctrl
