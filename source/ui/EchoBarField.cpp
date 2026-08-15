#include "EchoBarField.h"

#include <cmath>

#include "PluginFonts.h"

namespace ctrl
{

namespace
{
    /** How a level from 0 to 1 reads as a number the user can act on. */
    juce::String describeLevel (float level)
    {
        if (level < 0.001f)
            return "Silent";

        const int   percent  = juce::roundToInt (level * 100.0f);
        const float decibels = 20.0f * std::log10 (level);

        return juce::String (percent) + " %  -  "
             + juce::String (decibels, 1) + " dB";
    }

    juce::String describeBend (float bend)
    {
        if (std::abs (bend) < 0.02f)
            return "Straight";

        return "Bend " + juce::String (bend, 2)
             + (bend > 0.0f ? ", curving up" : ", curving down");
    }
} // namespace

EchoBarField::EchoBarField (EchoPlan& sharedPlan,
                            const ColumnMap& sharedColumns,
                            const WellBands& sharedBands)
    : plan (sharedPlan), columns (sharedColumns), bands (sharedBands)
{
    setOpaque (false);
}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------

float EchoBarField::levelToY (float level) const noexcept
{
    return bands.plot.getBottom() - level * bands.plot.getHeight();
}

float EchoBarField::yToLevel (float y) const noexcept
{
    return juce::jlimit (0.0f, 1.0f,
                         (bands.plot.getBottom() - y) / juce::jmax (1.0f, bands.plot.getHeight()));
}

juce::Rectangle<float> EchoBarField::getBarBounds (int stepIndex) const
{
    const float width  = columns.getBarWidth();
    const float centre = columns.getCentreForStep (stepIndex);
    const float top    = levelToY (plan.getShape().getHeight (stepIndex));

    return { centre - width * 0.5f, top, width, bands.plot.getBottom() - top };
}

juce::Point<float> EchoBarField::getBendHandleCentre (int segmentIndex) const
{
    const float left  = columns.getCentreForStep (segmentIndex);
    const float right = columns.getCentreForStep (segmentIndex + 1);
    const float x     = (left + right) * 0.5f;

    const float span     = juce::jmax (1.0f, columns.getCurveRight() - columns.getCurveLeft());
    const float position = (x - columns.getCurveLeft()) / span;

    return { x, levelToY (plan.getShape().getHeightAtPosition (position)) };
}

bool EchoBarField::bendHandlesAreVisible() const noexcept
{
    return columns.getPitch() >= metrics::minimumPitchForBendHandles * columns.getUiScale();
}

HoverState EchoBarField::findTargetAt (juce::Point<float> point) const
{
    const int   step   = columns.getStepForX (point.x);
    const float centre = columns.getCentreForStep (step);
    const float reach  = columns.getBarWidth() * 0.5f;

    if (std::abs (point.x - centre) <= reach)
        return { HoverKind::bar, step };

    if (! bendHandlesAreVisible())
        return {};

    // Between two bars. Which segment depends on which side of the column
    // centre the pointer fell.
    const int segment = point.x > centre ? step : step - 1;

    if (segment >= 0 && segment < columns.getStepCount() - 1)
        return { HoverKind::gap, segment };

    return {};
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------

void EchoBarField::refresh()
{
    rebuildShapePath();
    repaint();
}

void EchoBarField::setHoverState (HoverState newHover)
{
    if (hover == newHover)
        return;

    const auto previous = hover;
    hover = newHover;

    if (previous.index >= 0)
        repaintColumns (previous.index, previous.index + 1);

    if (hover.index >= 0)
        repaintColumns (hover.index, hover.index + 1);
}

void EchoBarField::rebuildShapePath()
{
    shapePath.clear();

    const float left  = columns.getCurveLeft();
    const float right = columns.getCurveRight();
    const float span  = right - left;

    if (span <= 1.0f)
        return;

    // One sample every couple of pixels. Sampling the same function the model
    // exposes means the line you see is exactly the line the Stage 2 engine
    // will read - the drawing cannot drift away from the sound.
    const int sampleCount = juce::jmax (2, (int) (span / 2.0f));

    shapePath.preallocateSpace (sampleCount * 3 + 8);

    for (int sample = 0; sample <= sampleCount; ++sample)
    {
        const float position = (float) sample / (float) sampleCount;
        const auto  point    = juce::Point<float> (left + position * span,
                                                   levelToY (plan.getShape().getHeightAtPosition (position)));

        if (sample == 0)
            shapePath.startNewSubPath (point);
        else
            shapePath.lineTo (point);
    }
}

void EchoBarField::paint (juce::Graphics& g)
{
    paintColumnWash (g);
    paintBars (g);
    paintInputMarker (g);
    paintShapeCurve (g);
    paintBendHandles (g);
    paintHoveredPoint (g);
}

void EchoBarField::paintColumnWash (juce::Graphics& g) const
{
    // A very faint tint over the whole column of every step that is on, so you
    // can tell a live column from a silent one even in the empty air above a
    // short bar.
    const auto violet = findColour (ColourIds::accentViolet);
    const auto plot   = bands.plot;

    for (int step = 0; step < columns.getStepCount(); ++step)
    {
        if (! plan.getRhythm().isStepOn (step))
            continue;

        const auto cell = columns.getCellForStep (step)
                              .withY (plot.getY())
                              .withHeight (plot.getHeight());

        g.setGradientFill ({ violet.withAlpha (0.00f), 0.0f, plot.getY(),
                             violet.withAlpha (0.07f), 0.0f, plot.getBottom(),
                             false });
        g.fillRect (cell);
    }
}

void EchoBarField::paintBars (juce::Graphics& g) const
{
    const float radius = metrics::barCornerRadius * columns.getUiScale();
    const auto  violet = findColour (ColourIds::accentViolet);
    const auto  deep   = findColour (ColourIds::accentVioletDeep);
    const auto  bright = findColour (ColourIds::accentVioletBright);

    // Step 0 is the input, not an echo, so it never draws a bar. Its curve
    // point is still editable - that is where the shape starts.
    for (int step = 1; step < columns.getStepCount(); ++step)
    {
        const auto bar = getBarBounds (step);

        if (bar.getHeight() < 0.5f)
            continue;

        juce::Path shape;
        shape.addRoundedRectangle (bar.getX(), bar.getY(), bar.getWidth(), bar.getHeight(),
                                   radius, radius,
                                   true, true,     // rounded along the top
                                   false, false);  // square where it meets the floor

        if (plan.getRhythm().isStepOn (step))
        {
            g.setGradientFill ({ violet.withAlpha (0.88f), 0.0f, bar.getY(),
                                 deep.withAlpha (0.55f),   0.0f, bar.getBottom(),
                                 false });
            g.fillPath (shape);
        }
        else
        {
            // A ghost. The step is off, but it still owns its curve point, so
            // its height is still meaningful and still draggable.
            g.setColour (violet.withAlpha (0.09f));
            g.fillPath (shape);

            g.setColour (violet.withAlpha (0.26f));
            g.strokePath (shape, juce::PathStrokeType (metrics::hairline));
        }

        if (hover.index == step && hover.kind != HoverKind::gap)
        {
            g.setColour (bright.withAlpha (0.12f));
            g.fillPath (shape);
        }
    }
}

void EchoBarField::paintInputMarker (juce::Graphics& g) const
{
    // The only pure white in the window, spent on the one moment that matters
    // most: time zero, where the sound goes in.
    const float centre = columns.getCentreForStep (0);
    const float width  = metrics::inputMarkerWidth * columns.getUiScale();
    const auto  plot   = bands.plot;

    g.setColour (findColour (ColourIds::inputWhite));
    g.fillRect (juce::Rectangle<float> (centre - width * 0.5f, plot.getY(), width, plot.getHeight()));

    const float tip = 7.0f * columns.getUiScale();

    juce::Path arrow;
    arrow.addTriangle (centre - tip, plot.getY(),
                       centre + tip, plot.getY(),
                       centre,       plot.getY() + tip);
    g.fillPath (arrow);
}

void EchoBarField::paintShapeCurve (juce::Graphics& g) const
{
    const float scale = columns.getUiScale();

    const auto stroke = [] (float width)
    {
        return juce::PathStrokeType (width,
                                     juce::PathStrokeType::curved,
                                     juce::PathStrokeType::rounded);
    };

    // The halo carves a channel of the well's own background through whatever
    // the curve crosses. It is why a sand line stays readable over violet bars
    // at any density, with no blend modes and no transparency tricks.
    g.setColour (findColour (ColourIds::wellBottom));
    g.strokePath (shapePath, stroke (metrics::curveHaloStroke * scale));

    g.setColour (findColour (ColourIds::curveSand));
    g.strokePath (shapePath, stroke (metrics::curveStroke * scale));
}

void EchoBarField::paintBendHandles (juce::Graphics& g) const
{
    if (! bendHandlesAreVisible())
        return;

    const float scale = columns.getUiScale();

    for (int segment = 0; segment < columns.getStepCount() - 1; ++segment)
    {
        const bool isActive = (hover.kind == HoverKind::gap && hover.index == segment)
                           || (gesture == Gesture::bendSegment && gestureIndex == segment);

        const float size = (isActive ? metrics::bendHandleHovered : metrics::bendHandleSize) * scale;
        const auto  at   = getBendHandleCentre (segment);

        // A diamond rather than a circle, so a bend handle never reads as a
        // curve point.
        juce::Path diamond;
        diamond.addQuadrilateral (at.x, at.y - size * 0.5f,
                                  at.x + size * 0.5f, at.y,
                                  at.x, at.y + size * 0.5f,
                                  at.x - size * 0.5f, at.y);

        g.setColour (findColour (isActive ? ColourIds::curveSand : ColourIds::curveSandDim));
        g.fillPath (diamond);
    }
}

void EchoBarField::paintHoveredPoint (juce::Graphics& g) const
{
    // Only the point under the pointer is marked. At rest the curve stays a
    // clean line with no dots on it.
    const bool showing = (hover.kind == HoverKind::bar)
                      || (gesture == Gesture::shapeStep);

    if (! showing)
        return;

    const int step = gesture == Gesture::shapeStep ? gestureIndex : hover.index;

    if (step < 0 || step >= columns.getStepCount())
        return;

    const float scale = columns.getUiScale();
    const auto  at    = juce::Point<float> (columns.getCentreForStep (step),
                                            levelToY (plan.getShape().getHeight (step)));

    g.setColour (findColour (ColourIds::wellBottom));
    g.fillEllipse (juce::Rectangle<float> (10.0f * scale, 10.0f * scale).withCentre (at));

    g.setColour (findColour (ColourIds::curveSand));
    g.drawEllipse (juce::Rectangle<float> (10.0f * scale, 10.0f * scale).withCentre (at),
                   2.2f * scale);
}

// ---------------------------------------------------------------------------
// Mouse
// ---------------------------------------------------------------------------

bool EchoBarField::hitTest (int x, int y)
{
    // Only the plot band belongs to this layer. The step row below it is a
    // different component, which is what makes the two gestures impossible to
    // confuse.
    return bands.plot.contains ((float) x, (float) y);
}

void EchoBarField::mouseMove (const juce::MouseEvent& event)
{
    const auto target = findTargetAt (event.position);

    if (onHoverChanged != nullptr)
        onHoverChanged (target);
}

void EchoBarField::mouseExit (const juce::MouseEvent&)
{
    if (onHoverChanged != nullptr)
        onHoverChanged ({});
}

void EchoBarField::mouseDown (const juce::MouseEvent& event)
{
    const auto target = findTargetAt (event.position);

    if (target.kind == HoverKind::bar)
    {
        gesture      = Gesture::shapeStep;
        gestureIndex = target.index;
    }
    else if (target.kind == HoverKind::gap)
    {
        gesture      = Gesture::bendSegment;
        gestureIndex = target.index;
    }
    else
    {
        gesture      = Gesture::none;
        gestureIndex = -1;
        return;
    }

    mouseDrag (event);
}

void EchoBarField::mouseDrag (const juce::MouseEvent& event)
{
    auto& shape = plan.getShape();

    if (gesture == Gesture::shapeStep)
    {
        const float level = yToLevel (event.position.y);

        shape.setHeight (gestureIndex, level);
        rebuildShapePath();
        repaintColumns (gestureIndex - 1, gestureIndex + 1);
        publishDragChip (event.position, describeLevel (level));
    }
    else if (gesture == Gesture::bendSegment)
    {
        const float startHeight = shape.getHeight (gestureIndex);
        const float endHeight   = shape.getHeight (gestureIndex + 1);
        const float difference  = endHeight - startHeight;

        // A flat segment has no shape to bend: both ends are at the same
        // height, so every curve between them is the same straight line.
        if (std::abs (difference) < 0.001f)
        {
            publishDragChip (event.position, "This segment is flat - nothing to bend");
            return;
        }

        // Where the user dragged, expressed as a fraction of the way from the
        // segment's start height to its end height. That fraction is exactly
        // how ShapeCurve stores a bend, so what is dragged is what is stored.
        const float draggedFraction = (yToLevel (event.position.y) - startHeight) / difference;
        const float bend            = juce::jlimit (-1.0f, 1.0f, (draggedFraction - 0.5f) / 0.49f);

        shape.setBend (gestureIndex, bend);
        rebuildShapePath();
        repaintColumns (gestureIndex, gestureIndex + 1);
        publishDragChip (event.position, describeBend (bend));
    }
    else
    {
        return;
    }

    if (onPlanEdited != nullptr)
        onPlanEdited();
}

void EchoBarField::mouseUp (const juce::MouseEvent& event)
{
    gesture      = Gesture::none;
    gestureIndex = -1;

    clearDragChip();

    if (onHoverChanged != nullptr)
        onHoverChanged (findTargetAt (event.position));
}

void EchoBarField::mouseDoubleClick (const juce::MouseEvent& event)
{
    const auto target = findTargetAt (event.position);

    // Double-clicking a bend straightens it. Double-clicking a bar takes it
    // back to full level. Both are the ordinary "put it back" gesture.
    if (target.kind == HoverKind::gap)
        plan.getShape().setBend (target.index, 0.0f);
    else if (target.kind == HoverKind::bar)
        plan.getShape().setHeight (target.index, 1.0f);
    else
        return;

    refresh();

    if (onPlanEdited != nullptr)
        onPlanEdited();
}

// ---------------------------------------------------------------------------
// Housekeeping
// ---------------------------------------------------------------------------

void EchoBarField::repaintColumns (int firstStep, int lastStep)
{
    const int first = juce::jlimit (0, columns.getStepCount() - 1, firstStep);
    const int last  = juce::jlimit (0, columns.getStepCount() - 1, lastStep);

    // The cells carry no vertical extent of their own, so give them the plot's
    // height before joining them - a zero-height rectangle counts as empty and
    // would be dropped by getUnion.
    const auto toPlotHeight = [this] (juce::Rectangle<float> cell)
    {
        return cell.withY (bands.plot.getY()).withHeight (bands.plot.getHeight());
    };

    const auto area = toPlotHeight (columns.getCellForStep (first))
                          .getUnion (toPlotHeight (columns.getCellForStep (last)));

    // A little wider than the columns themselves, to take in the curve's halo
    // and the rounded ends of a stroke.
    repaint (area.expanded (metrics::curveHaloStroke * columns.getUiScale()).getSmallestIntegerContainer());
}

void EchoBarField::publishDragChip (juce::Point<float> pointer, const juce::String& text)
{
    if (onDragChipChanged != nullptr)
        onDragChipChanged ({ true, pointer, text });
}

void EchoBarField::clearDragChip()
{
    if (onDragChipChanged != nullptr)
        onDragChipChanged ({});
}

} // namespace ctrl
