#include "RhythmPattern.h"

#include <algorithm>

namespace ctrl
{

float getStepLengthInBeats (GridResolution resolution) noexcept
{
    switch (resolution)
    {
        case GridResolution::quarter:   return 1.0f;
        case GridResolution::eighth:    return 0.5f;
        case GridResolution::sixteenth: return 0.25f;
    }

    return 0.5f;
}

const char* getResolutionLabel (GridResolution resolution) noexcept
{
    switch (resolution)
    {
        case GridResolution::quarter:   return "1/4";
        case GridResolution::eighth:    return "1/8";
        case GridResolution::sixteenth: return "1/16";
    }

    return "1/8";
}

const char* getResolutionWords (GridResolution resolution) noexcept
{
    switch (resolution)
    {
        case GridResolution::quarter:   return "Quarter notes";
        case GridResolution::eighth:    return "Eighth notes";
        case GridResolution::sixteenth: return "Sixteenth notes";
    }

    return "Eighth notes";
}

RhythmPattern::RhythmPattern()
{
    resetToDefault();
}

void RhythmPattern::setStepCount (int newCount) noexcept
{
    stepCount = std::clamp (newCount, 2, maximumSteps);
}

bool RhythmPattern::isStepOn (int stepIndex) const noexcept
{
    if (stepIndex < 0 || stepIndex >= stepCount)
        return false;

    return stepIsOn[(size_t) stepIndex];
}

void RhythmPattern::setStepOn (int stepIndex, bool shouldBeOn) noexcept
{
    if (stepIndex < 0 || stepIndex >= stepCount)
        return;

    stepIsOn[(size_t) stepIndex] = shouldBeOn;
}

void RhythmPattern::toggleStep (int stepIndex) noexcept
{
    setStepOn (stepIndex, ! isStepOn (stepIndex));
}

int RhythmPattern::countStepsThatAreOn() const noexcept
{
    int total = 0;

    for (int index = 0; index < stepCount; ++index)
        if (stepIsOn[(size_t) index])
            ++total;

    return total;
}

float RhythmPattern::getStepPositionInBeats (int stepIndex) const noexcept
{
    return (float) stepIndex * getStepLengthInBeats (resolution);
}

void RhythmPattern::clear() noexcept
{
    stepIsOn.fill (false);
}

void RhythmPattern::resetToDefault() noexcept
{
    clear();

    // Every second step, starting one step after the dry signal. At the eighth
    // note default that is a quarter-note echo, which reads instantly as a
    // rhythm rather than as a wall of repeats.
    for (int index = 2; index < stepCount; index += 2)
        stepIsOn[(size_t) index] = true;
}

} // namespace ctrl
