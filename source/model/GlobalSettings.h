#pragma once

#include <juce_core/juce_core.h>

namespace ctrl
{

/**
    The settings that apply to the whole plugin rather than to one step.

    Stage 1 keeps these as plain values so the interface has something real to
    hold on to. Stage 6 turns the three amounts into proper host-automatable
    parameters; the interface will not need to change when it does, because it
    already reads and writes them through this one object.
*/
struct GlobalSettings
{
    /** How many times the whole pattern plays before it stops.
        The top of the range means it never stops. */
    int repeats = 3;

    /** Balance between the original sound and the echoes, as a percentage.
        0 is the original only, 100 is the echoes only. */
    float mixPercent = 40.0f;

    /** Final level in decibels. */
    float outputDecibels = 0.0f;

    /** Whether the rhythm follows the tempo of the host, or a fixed step time. */
    bool followHostTempo = true;

    /** How long one step lasts when we are not following the host. */
    float millisecondsPerStep = 500.0f;

    juce::String presetName { "Init pattern" };

    static constexpr int   minimumRepeats = 1;
    static constexpr int   maximumRepeats = 12;   // the top of the range means endless
    static constexpr float minimumOutputDecibels = -24.0f;
    static constexpr float maximumOutputDecibels =  12.0f;

    bool repeatsAreEndless() const noexcept { return repeats >= maximumRepeats; }
};

} // namespace ctrl
