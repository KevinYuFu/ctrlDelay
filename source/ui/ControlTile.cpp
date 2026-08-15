#include "ControlTile.h"

#include "CtrlDelayLookAndFeel.h"
#include "PluginFonts.h"

namespace ctrl
{

ControlTile::ControlTile (juce::String tileName,
                          juce::Range<double> range,
                          double stepSize,
                          double initialValue,
                          std::function<juce::String (double)> valueFormatter)
    : name (std::move (tileName)), formatValue (std::move (valueFormatter))
{
    // The gap at the bottom of the dial is where the value starts and ends, so
    // the whole range is visible rather than wrapping round out of sight.
    dial.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                              juce::MathConstants<float>::pi * 2.75f,
                              true);
    dial.setRange (range.getStart(), range.getEnd(), stepSize);
    dial.setValue (initialValue, juce::dontSendNotification);
    dial.setDoubleClickReturnValue (true, initialValue);

    dial.onValueChange = [this]
    {
        repaint();

        if (onValueChanged != nullptr)
            onValueChanged (dial.getValue());
    };

    addAndMakeVisible (dial);
}

ControlTile::~ControlTile()
{
    dial.setLookAndFeel (nullptr);
}

void ControlTile::setUiScale (float newScale)
{
    uiScale = newScale;
    resized();
    repaint();
}

void ControlTile::mouseEnter (const juce::MouseEvent&) { setHovered (true); }
void ControlTile::mouseExit  (const juce::MouseEvent&) { setHovered (false); }

void ControlTile::setHovered (bool nowHovered)
{
    if (isHovered == nowHovered)
        return;

    isHovered = nowHovered;

    // The look and feel reads this when it draws the dial, so the arc brightens
    // with the card rather than only when the pointer is exactly on the dial.
    dial.getProperties().set (CtrlDelayLookAndFeel::tileIsHoveredProperty, isHovered);

    repaint();
    dial.repaint();
}

void ControlTile::resized()
{
    const float dialSize = 52.0f * uiScale;
    const float centreX  = 54.0f * uiScale;
    const float centreY  = 43.0f * uiScale;

    dial.setBounds (juce::Rectangle<float> (dialSize, dialSize)
                        .withCentre ({ centreX, centreY })
                        .getSmallestIntegerContainer());
}

void ControlTile::paint (juce::Graphics& g)
{
    const auto  card   = getLocalBounds().toFloat().reduced (0.5f);
    const float radius = metrics::cardCornerRadius * uiScale;

    g.setColour (findColour (isHovered ? ColourIds::cardFillHover : ColourIds::cardFill));
    g.fillRoundedRectangle (card, radius);

    g.setColour (findColour (ColourIds::hairlineBorder));
    g.drawRoundedRectangle (card, radius, metrics::hairline);

    const float textLeft = 96.0f * uiScale;

    g.setFont (PluginFonts::get().wordBold (metrics::tileNameSize * uiScale));
    g.setColour (findColour (ColourIds::textPrimary));
    g.drawSingleLineText (name,
                          juce::roundToInt (textLeft),
                          juce::roundToInt (36.0f * uiScale));

    g.setFont (PluginFonts::get().numberMedium (metrics::tileValueSize * uiScale));
    g.setColour (findColour (ColourIds::textPrimary));
    g.drawSingleLineText (formatValue (dial.getValue()),
                          juce::roundToInt (textLeft),
                          juce::roundToInt (66.0f * uiScale));
}

} // namespace ctrl
