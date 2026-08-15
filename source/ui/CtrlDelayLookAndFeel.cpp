#include "CtrlDelayLookAndFeel.h"

#include "PluginFonts.h"

namespace ctrl
{

const juce::Identifier CtrlDelayLookAndFeel::tileIsHoveredProperty { "tileIsHovered" };

CtrlDelayLookAndFeel::CtrlDelayLookAndFeel()
{
    using namespace ColourIds;

    // ---------------------------------------------------------------------
    // The palette. This block is the entire look of the plugin.
    //
    // It is a cool, near-black interface with one violet accent and one warm
    // sand. Violet rather than orange on purpose: Ableton's own chrome is
    // heavily orange, and a warm plugin dissolves into the host around it.
    // Sand is reserved for the shape curve and appears nowhere else, so the
    // curve is always the thing your eye finds first.
    // ---------------------------------------------------------------------

    const auto violet       = juce::Colour (0xff8b7cff);
    const auto violetBright = juce::Colour (0xffb3a8ff);
    const auto violetDeep   = juce::Colour (0xff4a3ea6);
    const auto sand         = juce::Colour (0xfff0c879);

    // surfaces
    setColour (windowGround,   juce::Colour (0xff0c0e12));
    setColour (headerTop,      juce::Colour (0xff141920));
    setColour (wellTop,        juce::Colour (0xff171c24));
    setColour (wellBottom,     juce::Colour (0xff101318));
    setColour (panelDeep,      juce::Colour (0xff12161c));
    setColour (cardFill,       juce::Colour (0xff171b21));
    setColour (cardFillHover,  juce::Colour (0xff1c2129));

    // lines
    setColour (hairlineBorder, juce::Colour (0xff242b34));
    setColour (borderHover,    juce::Colour (0xff3a4552));
    setColour (gridStepLine,   juce::Colour (0xff191d24));
    setColour (gridBeatLine,   juce::Colour (0xff232b34));
    setColour (gridBarLine,    juce::Colour (0xff364252));
    setColour (levelRuling,    juce::Colour (0xff1b2028));

    // the accent
    setColour (accentViolet,       violet);
    setColour (accentVioletBright, violetBright);
    setColour (accentVioletDeep,   violetDeep);

    // the curve
    setColour (curveSand,    sand);
    setColour (curveSandDim, juce::Colour (0xff8a7448));

    // special
    setColour (inputWhite,     juce::Colour (0xffffffff));
    setColour (destructiveRed, juce::Colour (0xffff6b6b));

    // text
    setColour (textPrimary,   juce::Colour (0xffeceff4));
    setColour (textSecondary, juce::Colour (0xff93a0b0));
    setColour (textDim,       juce::Colour (0xff7a8799));
    setColour (textDisabled,  juce::Colour (0xff4c5666));

    // ---------------------------------------------------------------------
    // Stock JUCE widgets, mapped onto the same palette.
    // ---------------------------------------------------------------------
    setColour (juce::Slider::rotarySliderFillColourId,    violet);
    setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff242b34));
    setColour (juce::Label::textColourId,                 juce::Colour (0xffeceff4));

    setColour (juce::PopupMenu::backgroundColourId,            juce::Colour (0xff171b21));
    setColour (juce::PopupMenu::textColourId,                  juce::Colour (0xffeceff4));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, violet.withAlpha (0.26f));
    setColour (juce::PopupMenu::highlightedTextColourId,       juce::Colour (0xffeceff4));

    setDefaultSansSerifTypeface (PluginFonts::get().getWordTypeface());
}

juce::Typeface::Ptr CtrlDelayLookAndFeel::getTypefaceForFont (const juce::Font& font)
{
    return font.isBold() ? PluginFonts::get().getWordBoldTypeface()
                         : PluginFonts::get().getWordTypeface();
}

void CtrlDelayLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                             int x, int y, int width, int height,
                                             float sliderPositionProportional,
                                             float startAngleRadians,
                                             float endAngleRadians,
                                             juce::Slider& slider)
{
    const auto area   = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto centre = area.getCentre();
    const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;

    const float trackWidth   = juce::jmax (2.0f, radius * 4.0f / 26.0f);
    const float arcRadius    = radius - trackWidth * 0.5f;
    const float valueAngle   = startAngleRadians
                             + sliderPositionProportional * (endAngleRadians - startAngleRadians);

    const bool tileIsHovered = (bool) slider.getProperties()
                                            .getWithDefault (tileIsHoveredProperty, false);

    const auto stroke = juce::PathStrokeType (trackWidth,
                                              juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded);

    // The unfilled track, all the way round.
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                         startAngleRadians, endAngleRadians, true);
    g.setColour (slider.findColour (juce::Slider::rotarySliderOutlineColourId));
    g.strokePath (track, stroke);

    // The part that is filled in, up to the current value.
    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                         startAngleRadians, valueAngle, true);
    g.setColour (slider.findColour (tileIsHovered ? ColourIds::accentVioletBright
                                                  : ColourIds::accentViolet));
    g.strokePath (value, stroke);

    // A short tick so the exact position is readable at a glance, not just
    // inferred from the length of the arc.
    const auto tickInner = centre.getPointOnCircumference (arcRadius * 0.65f, valueAngle);
    const auto tickOuter = centre.getPointOnCircumference (arcRadius,         valueAngle);
    g.setColour (slider.findColour (ColourIds::accentVioletBright));
    g.drawLine ({ tickInner, tickOuter }, juce::jmax (1.5f, trackWidth * 0.5f));

    // A disc in the middle so the arc reads as a ring rather than a pie.
    g.setColour (slider.findColour (ColourIds::panelDeep));
    g.fillEllipse (juce::Rectangle<float> (arcRadius * 1.46f, arcRadius * 1.46f)
                       .withCentre (centre));
}

void CtrlDelayLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    const auto area = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height)
                          .reduced (0.5f);

    g.setColour (findColour (juce::PopupMenu::backgroundColourId));
    g.fillRoundedRectangle (area, metrics::pillCornerRadius);

    g.setColour (findColour (ColourIds::hairlineBorder));
    g.drawRoundedRectangle (area, metrics::pillCornerRadius, metrics::hairline);
}

} // namespace ctrl
