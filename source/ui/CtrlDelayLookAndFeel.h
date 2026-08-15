#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Theme.h"

namespace ctrl
{

/**
    Registers every colour in the interface, and draws the few stock JUCE
    widgets we use.

    This is the only file in the plugin that contains a colour value. Every
    other file asks for a colour by name with findColour(), which walks up to
    here. Changing the whole look means editing one constructor.

    There are deliberately no drawEchoBar() or drawShapeCurve() hooks in here.
    Adding LookAndFeel hooks for components only this plugin will ever have
    would buy an indirection nobody uses and lose type safety. Custom drawing
    lives in the component that owns it.
*/
class CtrlDelayLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    CtrlDelayLookAndFeel();

    void drawRotarySlider (juce::Graphics&,
                           int x, int y, int width, int height,
                           float sliderPositionProportional,
                           float startAngleRadians,
                           float endAngleRadians,
                           juce::Slider&) override;

    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

    /** The rotary controls are drawn brighter while their tile is hovered. */
    static const juce::Identifier tileIsHoveredProperty;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CtrlDelayLookAndFeel)
};

} // namespace ctrl
