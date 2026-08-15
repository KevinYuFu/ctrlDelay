#include "StepGateRow.h"

#include "PluginFonts.h"

namespace ctrl
{

StepGateRow::StepGateRow (EchoPlan& sharedPlan,
                          const ColumnMap& sharedColumns,
                          const WellBands& sharedBands)
    : plan (sharedPlan), columns (sharedColumns), bands (sharedBands)
{
    setOpaque (false);
}

void StepGateRow::refresh()
{
    repaint();
}

void StepGateRow::setHoverState (HoverState newHover)
{
    if (hover == newHover)
        return;

    const auto previous = hover;
    hover = newHover;

    repaintCell (previous.index);
    repaintCell (hover.index);
}

juce::Rectangle<float> StepGateRow::getCellBounds (int stepIndex) const
{
    const float scale = columns.getUiScale();

    return columns.getCellForStep (stepIndex)
        .withY (bands.gate.getY())
        .withHeight (bands.gate.getHeight())
        .reduced (2.0f * scale, 4.0f * scale);
}

bool StepGateRow::shouldDrawNumberFor (int stepIndex) const
{
    const float pitch = columns.getPitch();
    const float scale = columns.getUiScale();

    if (pitch >= metrics::pitchForEveryStepNumber * scale)
        return true;

    if (pitch >= metrics::pitchForSomeStepNumbers * scale)
        return stepIndex % 4 == 0;

    return false;
}

void StepGateRow::paint (juce::Graphics& g)
{
    const float scale  = columns.getUiScale();
    const float radius = metrics::cellCornerRadius * scale;
    const auto  font   = PluginFonts::get().number (metrics::stepNumberSize * scale);

    g.setFont (font);

    for (int step = 0; step < columns.getStepCount(); ++step)
    {
        const auto cell      = getCellBounds (step);
        const bool isHovered = hover.index == step && hover.kind == HoverKind::gate;

        // The first cell is the input, not an echo. It is a label, not a
        // switch, so it has no hover state and does not respond to clicks.
        if (step == 0)
        {
            g.setColour (findColour (ColourIds::panelDeep));
            g.fillRoundedRectangle (cell, radius);

            g.setColour (findColour (ColourIds::textDim));
            g.drawText ("In", cell, juce::Justification::centred);
            continue;
        }

        const bool isOn = plan.getRhythm().isStepOn (step);

        if (isOn)
        {
            const auto fill = findColour (isHovered ? ColourIds::accentVioletBright
                                                    : ColourIds::accentViolet);

            g.setColour (fill.withAlpha (isHovered ? 0.88f : 0.82f));
            g.fillRoundedRectangle (cell, radius);

            // A single bright pixel along the top edge, so a lit cell reads as
            // catching the light rather than as a flat block of colour.
            juce::Path cellPath;
            cellPath.addRoundedRectangle (cell, radius);

            juce::Graphics::ScopedSaveState saved (g);
            g.reduceClipRegion (cellPath);
            g.setColour (juce::Colours::white.withAlpha (0.16f));
            g.fillRect (cell.withHeight (1.0f));
        }
        else
        {
            g.setColour (findColour (isHovered ? ColourIds::cardFillHover : ColourIds::cardFill));
            g.fillRoundedRectangle (cell, radius);

            if (isHovered)
            {
                g.setColour (findColour (ColourIds::borderHover));
                g.drawRoundedRectangle (cell.reduced (0.5f), radius, metrics::hairline);
            }
        }

        if (shouldDrawNumberFor (step))
        {
            g.setColour (findColour (isOn ? ColourIds::textPrimary : ColourIds::textDim));
            g.drawText (juce::String (step), cell, juce::Justification::centred);
        }
    }
}

// ---------------------------------------------------------------------------
// Mouse
// ---------------------------------------------------------------------------

bool StepGateRow::hitTest (int x, int y)
{
    return bands.gate.contains ((float) x, (float) y);
}

void StepGateRow::mouseMove (const juce::MouseEvent& event)
{
    const int step = columns.getStepForX (event.position.x);

    if (onHoverChanged != nullptr)
        onHoverChanged (step == 0 ? HoverState {} : HoverState { HoverKind::gate, step });
}

void StepGateRow::mouseExit (const juce::MouseEvent&)
{
    if (onHoverChanged != nullptr)
        onHoverChanged ({});
}

void StepGateRow::mouseDown (const juce::MouseEvent& event)
{
    const int step = columns.getStepForX (event.position.x);

    if (step == 0)
        return;

    // The first cell decides what the whole drag does. Everything the pointer
    // then crosses is set to the same value, so a drag paints a clean run
    // instead of flipping cells back and forth.
    isPainting      = true;
    paintingValue   = ! plan.getRhythm().isStepOn (step);
    lastPaintedStep = -1;

    applyPaintToStepAt (event.position);
}

void StepGateRow::mouseDrag (const juce::MouseEvent& event)
{
    if (isPainting)
        applyPaintToStepAt (event.position);
}

void StepGateRow::mouseUp (const juce::MouseEvent& event)
{
    isPainting      = false;
    lastPaintedStep = -1;

    const int step = columns.getStepForX (event.position.x);

    if (onHoverChanged != nullptr)
        onHoverChanged (step == 0 ? HoverState {} : HoverState { HoverKind::gate, step });
}

void StepGateRow::applyPaintToStepAt (juce::Point<float> point)
{
    const int step = columns.getStepForX (point.x);

    if (step == 0 || step == lastPaintedStep)
        return;

    lastPaintedStep = step;

    if (plan.getRhythm().isStepOn (step) == paintingValue)
        return;

    plan.getRhythm().setStepOn (step, paintingValue);
    repaintCell (step);

    if (onPlanEdited != nullptr)
        onPlanEdited();
}

void StepGateRow::repaintCell (int stepIndex)
{
    if (stepIndex < 0 || stepIndex >= columns.getStepCount())
        return;

    repaint (getCellBounds (stepIndex).expanded (3.0f).getSmallestIntegerContainer());
}

} // namespace ctrl
