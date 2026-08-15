#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Theme.h"

namespace ctrl
{

/** The starting shapes offered by the Reset shape button. */
enum class ShapePreset
{
    straightFall,
    straightRise,
    flatFullLevel,
    straightenEveryBend
};

/**
    The two actions that change the whole pattern at once, on a card of their
    own so that the one button which can lose your work looks like a button
    rather than sitting among the dials.

    Clear steps is the only place red appears in the window, and only as a
    border on hover - never as a fill, which would make it look like it had
    already happened.
*/
class PatternActionTile final : public juce::Component
{
public:
    PatternActionTile();

    void setUiScale (float);

    std::function<void()>            onClearSteps;
    std::function<void (ShapePreset)> onShapeChosen;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    enum class Pill { none, clearSteps, resetShape };

    juce::Rectangle<float> getPillBounds (Pill) const;
    Pill getPillAt (juce::Point<float>) const;
    void setHoveredPill (Pill);
    void showShapeMenu();

    float uiScale    = 1.0f;
    Pill  hoveredPill = Pill::none;
    Pill  pressedPill = Pill::none;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PatternActionTile)
};

} // namespace ctrl
