#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "ColumnMap.h"
#include "HoverState.h"
#include "WellBands.h"
#include "model/EchoPlan.h"

namespace ctrl
{

/**
    The level bars and the shape curve, drawn as one picture.

    They are one picture because they are one object: every step owns exactly
    one curve point, so the top of a bar *is* a point on the curve, and the
    curve is simply the line drawn through all of them. There is no second copy
    of the levels to keep in sync, and no mode to switch between.

    That gives two gestures, on two areas that can never overlap:

      - drag a bar          -> move that step's curve point
      - drag between bars   -> bend the segment joining two points

    Bars take a fixed fraction of each column and the gaps take the rest, so a
    bar target and a bend target are always separated by real pixels. This
    class never switches a step on or off - that is StepGateRow's only job.
*/
class EchoBarField final : public juce::Component
{
public:
    EchoBarField (EchoPlan&, const ColumnMap&, const WellBands&);

    /** Told by the editor what the pointer is over, so the highlight matches
        whether the pointer is up here or down on the step row. */
    void setHoverState (HoverState);

    /** Call after the model, the columns or the bands have changed. */
    void refresh();

    /** Fired when the pointer moves onto or off something in this layer. */
    std::function<void (HoverState)> onHoverChanged;

    /** Fired while dragging, with the label that should follow the pointer. */
    std::function<void (const DragChip&)> onDragChipChanged;

    /** Fired after any edit, so the rest of the window can update. */
    std::function<void()> onPlanEdited;

    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    enum class Gesture { none, shapeStep, bendSegment };

    // --- geometry ---------------------------------------------------------
    float levelToY (float level) const noexcept;
    float yToLevel (float y) const noexcept;
    juce::Rectangle<float> getBarBounds (int stepIndex) const;
    juce::Point<float> getBendHandleCentre (int segmentIndex) const;
    bool bendHandlesAreVisible() const noexcept;

    /** Works out what is under a point: a bar, a gap, or nothing. */
    HoverState findTargetAt (juce::Point<float>) const;

    // --- painting ---------------------------------------------------------
    void paintColumnWash (juce::Graphics&) const;
    void paintBars (juce::Graphics&) const;
    void paintInputMarker (juce::Graphics&) const;
    void paintShapeCurve (juce::Graphics&) const;
    void paintBendHandles (juce::Graphics&) const;
    void paintHoveredPoint (juce::Graphics&) const;

    void rebuildShapePath();
    void repaintColumns (int firstStep, int lastStep);
    void publishDragChip (juce::Point<float> pointer, const juce::String& text);
    void clearDragChip();

    EchoPlan&        plan;
    const ColumnMap& columns;
    const WellBands& bands;

    juce::Path shapePath;

    HoverState hover;
    Gesture    gesture       = Gesture::none;
    int        gestureIndex  = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EchoBarField)
};

} // namespace ctrl
