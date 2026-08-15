#include "HoverGlassLayer.h"

#include "PluginFonts.h"

namespace ctrl
{

HoverGlassLayer::HoverGlassLayer (const EchoPlan& sharedPlan,
                                  const ColumnMap& sharedColumns,
                                  const WellBands& sharedBands)
    : plan (sharedPlan), columns (sharedColumns), bands (sharedBands)
{
    setOpaque (false);
    setInterceptsMouseClicks (false, false);
}

void HoverGlassLayer::setHoverState (HoverState newHover)
{
    if (hover == newHover)
        return;

    const auto previous = hover;
    hover = newHover;

    // Repaint only the two columns involved, never the whole layer.
    for (const auto& state : { previous, hover })
    {
        if (state.index < 0)
            continue;

        const auto column = columns.getCellForStep (state.index)
                                .withY (bands.plot.getY())
                                .withHeight (bands.gate.getBottom() - bands.plot.getY());

        repaint (column.expanded (4.0f).getSmallestIntegerContainer());
    }
}

void HoverGlassLayer::setDragChip (const DragChip& newChip)
{
    const bool wasVisible = chip.isVisible;
    chip = newChip;

    // The chip moves with the pointer, so its old and new positions both need
    // clearing. Repainting the plot band is cheap enough and much simpler than
    // tracking the exact label rectangle.
    if (wasVisible || chip.isVisible)
        repaint (bands.plot.expanded (40.0f).getSmallestIntegerContainer());
}

juce::Rectangle<float> HoverGlassLayer::getTrackedColumn() const
{
    return columns.getCellForStep (hover.index)
        .withY (bands.plot.getY())
        .withHeight (bands.gate.getBottom() - bands.plot.getY());
}

void HoverGlassLayer::paint (juce::Graphics& g)
{
    paintColumnTracker (g);
    paintGhostPreview (g);
    paintDragChip (g);
}

void HoverGlassLayer::paintColumnTracker (juce::Graphics& g) const
{
    if (hover.kind == HoverKind::nothing || hover.index < 0)
        return;

    // A bend handle belongs to the gap between two columns, so tracking one
    // column would point at the wrong thing.
    if (hover.kind == HoverKind::gap)
        return;

    const auto column = getTrackedColumn();

    g.setColour (juce::Colours::white.withAlpha (0.035f));
    g.fillRect (column);

    // One continuous line crossing the plot and the step row together, so
    // which bar belongs to which cell is never in doubt.
    g.setColour (findColour (ColourIds::accentViolet).withAlpha (0.45f));
    g.fillRect (juce::Rectangle<float> (std::round (columns.getCentreForStep (hover.index)),
                                        column.getY(), 1.0f, column.getHeight()));
}

void HoverGlassLayer::paintGhostPreview (juce::Graphics& g) const
{
    if (hover.kind != HoverKind::gate || hover.index < 1)
        return;

    if (plan.getRhythm().isStepOn (hover.index))
        return;

    // Show the bar that clicking would create, at the height the curve already
    // has here. This is how the plugin teaches its central rule - that a step
    // which is off still owns its curve point - without a word of explanation.
    const float scale  = columns.getUiScale();
    const float width  = columns.getBarWidth();
    const float centre = columns.getCentreForStep (hover.index);
    const float top    = bands.plot.getBottom()
                       - plan.getShape().getHeight (hover.index) * bands.plot.getHeight();

    const juce::Rectangle<float> ghost { centre - width * 0.5f, top,
                                         width, bands.plot.getBottom() - top };

    if (ghost.getHeight() < 1.0f)
        return;

    const float radius = metrics::barCornerRadius * scale;

    juce::Path shape;
    shape.addRoundedRectangle (ghost.getX(), ghost.getY(), ghost.getWidth(), ghost.getHeight(),
                               radius, radius, true, true, false, false);

    g.setColour (findColour (ColourIds::accentViolet).withAlpha (0.14f));
    g.fillPath (shape);

    g.setColour (findColour (ColourIds::accentVioletBright).withAlpha (0.70f));
    g.strokePath (shape, juce::PathStrokeType (metrics::hairline));
}

void HoverGlassLayer::paintDragChip (juce::Graphics& g) const
{
    if (! chip.isVisible || chip.text.isEmpty())
        return;

    const float scale = columns.getUiScale();
    const auto  font  = PluginFonts::get().numberMedium (metrics::valueChipSize * scale);

    const float paddingX = 7.0f * scale;
    const float paddingY = 4.0f * scale;
    const float textWidth = juce::GlyphArrangement::getStringWidth (font, chip.text);

    auto label = juce::Rectangle<float> (textWidth + paddingX * 2.0f,
                                         font.getHeight() + paddingY * 2.0f);

    // Sits above the pointer, and flips below when there is no room above.
    const float offset = 16.0f * scale;
    label = label.withCentre ({ chip.pointer.x, chip.pointer.y - offset });

    if (label.getY() < bands.plot.getY())
        label = label.withCentre ({ chip.pointer.x, chip.pointer.y + offset });

    label = label.constrainedWithin (bands.plot);

    g.setColour (findColour (ColourIds::windowGround).withAlpha (0.92f));
    g.fillRoundedRectangle (label, metrics::cellCornerRadius * scale);

    g.setColour (findColour (ColourIds::borderHover));
    g.drawRoundedRectangle (label.reduced (0.5f), metrics::cellCornerRadius * scale, metrics::hairline);

    g.setFont (font);
    g.setColour (findColour (ColourIds::textPrimary));
    g.drawText (chip.text, label, juce::Justification::centred);
}

} // namespace ctrl
