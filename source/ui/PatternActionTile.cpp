#include "PatternActionTile.h"

#include "PluginFonts.h"

namespace ctrl
{

PatternActionTile::PatternActionTile()
{
    setOpaque (false);
}

void PatternActionTile::setUiScale (float newScale)
{
    uiScale = newScale;
    repaint();
}

juce::Rectangle<float> PatternActionTile::getPillBounds (Pill pill) const
{
    const float left   = 12.0f * uiScale;
    const float width  = (float) getWidth() - left * 2.0f;
    const float height = 28.0f * uiScale;

    const float top = (pill == Pill::clearSteps ? 12.0f : 46.0f) * uiScale;

    return { left, top, width, height };
}

PatternActionTile::Pill PatternActionTile::getPillAt (juce::Point<float> point) const
{
    if (getPillBounds (Pill::clearSteps).contains (point))
        return Pill::clearSteps;

    if (getPillBounds (Pill::resetShape).contains (point))
        return Pill::resetShape;

    return Pill::none;
}

void PatternActionTile::setHoveredPill (Pill pill)
{
    if (hoveredPill == pill)
        return;

    hoveredPill = pill;
    repaint();
}

void PatternActionTile::mouseMove (const juce::MouseEvent& event)
{
    setHoveredPill (getPillAt (event.position));
}

void PatternActionTile::mouseExit (const juce::MouseEvent&)
{
    setHoveredPill (Pill::none);
}

void PatternActionTile::mouseDown (const juce::MouseEvent& event)
{
    pressedPill = getPillAt (event.position);
    repaint();
}

void PatternActionTile::mouseUp (const juce::MouseEvent& event)
{
    const auto released = getPillAt (event.position);
    const auto pressed  = pressedPill;

    pressedPill = Pill::none;
    repaint();

    if (released != pressed)
        return;

    if (released == Pill::clearSteps && onClearSteps != nullptr)
        onClearSteps();
    else if (released == Pill::resetShape)
        showShapeMenu();
}

void PatternActionTile::showShapeMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Straight fall");
    menu.addItem (2, "Straight rise");
    menu.addItem (3, "Flat - every step full");
    menu.addSeparator();
    menu.addItem (4, "Straighten every bend");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                        [this] (int choice)
                        {
                            if (choice == 0 || onShapeChosen == nullptr)
                                return;

                            switch (choice)
                            {
                                case 1: onShapeChosen (ShapePreset::straightFall); break;
                                case 2: onShapeChosen (ShapePreset::straightRise); break;
                                case 3: onShapeChosen (ShapePreset::flatFullLevel); break;
                                case 4: onShapeChosen (ShapePreset::straightenEveryBend); break;
                                default: break;
                            }
                        });
}

void PatternActionTile::paint (juce::Graphics& g)
{
    const auto  card   = getLocalBounds().toFloat().reduced (0.5f);
    const float radius = metrics::cardCornerRadius * uiScale;

    g.setColour (findColour (ColourIds::cardFill));
    g.fillRoundedRectangle (card, radius);

    g.setColour (findColour (ColourIds::hairlineBorder));
    g.drawRoundedRectangle (card, radius, metrics::hairline);

    const auto font        = PluginFonts::get().wordBold (metrics::controlValueSize * uiScale);
    const float pillRadius = metrics::pillCornerRadius * uiScale;

    for (const auto pill : { Pill::clearSteps, Pill::resetShape })
    {
        const auto bounds    = getPillBounds (pill);
        const bool isHovered = hoveredPill == pill;
        const bool isPressed = pressedPill == pill;

        g.setColour (findColour (isPressed ? ColourIds::windowGround : ColourIds::cardFillHover));
        g.fillRoundedRectangle (bounds, pillRadius);

        // Clear steps is the only thing here that can lose work, so it is the
        // only thing that turns red - and only its outline, never its fill.
        const bool isDestructive = pill == Pill::clearSteps;

        const auto borderColour = isHovered && isDestructive ? findColour (ColourIds::destructiveRed)
                                : isHovered                  ? findColour (ColourIds::borderHover)
                                                             : findColour (ColourIds::hairlineBorder);

        g.setColour (borderColour);
        g.drawRoundedRectangle (bounds.reduced (0.5f), pillRadius, metrics::hairline);

        const auto textColour = isHovered && isDestructive
                              ? findColour (ColourIds::destructiveRed).brighter (0.6f)
                              : findColour (ColourIds::textPrimary);

        g.setFont (font);
        g.setColour (textColour);
        g.drawText (isDestructive ? "Clear steps" : "Reset shape",
                    bounds, juce::Justification::centred);
    }
}

} // namespace ctrl
