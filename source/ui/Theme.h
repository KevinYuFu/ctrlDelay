#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/**
    The names of every colour and every measurement in the interface.

    Two rules keep the look consistent:

      1. No colour value appears anywhere except CtrlDelayLookAndFeel.cpp.
         Everything else asks for a colour by name, with findColour().

      2. No pixel measurement appears anywhere except this file. Everything
         else reads it from ctrl::metrics.

    All measurements here are in "design space": the sizes at the default
    900 x 560 window. The editor works out one scale factor when the window is
    resized and multiplies these by it, so the interface reflows rather than
    being stretched. Stretching is what makes a plugin look blurry.
*/
namespace ctrl
{

/** Colour names. Registered in CtrlDelayLookAndFeel, read with findColour. */
namespace ColourIds
{
    enum : int
    {
        // --- surfaces ---
        windowGround = 0x2000100,  // the flat ground behind everything
        headerTop,                 // top of the header's gradient
        wellTop,                   // top of the Echo Well's gradient
        wellBottom,                // bottom of it, and the colour of the curve's halo
        panelDeep,                 // the step row band - one shade darker than the well
        cardFill,                  // tiles, plates, pills
        cardFillHover,             // any card under the pointer

        // --- lines ---
        hairlineBorder,            // every 1px border and divider
        borderHover,               // border of anything hovered
        gridStepLine,              // a step that is neither a beat nor a bar
        gridBeatLine,              // a step landing on a whole beat
        gridBarLine,               // a step landing on a bar line
        levelRuling,               // the faint horizontal level lines

        // --- the accent ---
        accentViolet,              // bars, lit step cells, dial values
        accentVioletBright,        // the same things, hovered
        accentVioletDeep,          // the bottom of a bar's gradient

        // --- the curve ---
        curveSand,                 // the shape curve. Used nowhere else.
        curveSandDim,              // bend handles at rest

        // --- special ---
        inputWhite,                // the marker at time zero. The only pure white.
        destructiveRed,            // hover state of Clear steps. Never used as a fill.

        // --- text ---
        textPrimary,
        textSecondary,
        textDim,
        textDisabled
    };
}

/** Sizes and spacings, in design space at a 900 x 560 window. */
namespace metrics
{
    // --- the window ---
    inline constexpr int   designWidth   = 900;
    inline constexpr int   designHeight  = 560;
    inline constexpr int   minimumWidth  = 820;
    inline constexpr int   minimumHeight = 520;
    inline constexpr int   maximumWidth  = 1800;
    inline constexpr int   maximumHeight = 1120;

    // --- the horizontal bands, top to bottom ---
    inline constexpr float outerMargin      = 20.0f;
    inline constexpr float headerHeight     = 60.0f;
    inline constexpr float gapUnderHeader   =  8.0f;
    inline constexpr float gapUnderWell     =  8.0f;
    inline constexpr float readoutHeight    = 28.0f;
    inline constexpr float gapUnderReadout  =  6.0f;
    inline constexpr float tileRowHeight    = 86.0f;
    inline constexpr float bottomMargin     =  8.0f;

    // --- the bands inside the Echo Well ---
    inline constexpr float rulerHeight      = 28.0f;
    inline constexpr float gateRowHeight    = 30.0f;
    inline constexpr float nudgeLaneHeight  = 18.0f;
    inline constexpr float levelGutterWidth = 44.0f;
    inline constexpr float wellInsetRight   = 16.0f;

    /** If the plot would be shorter than this, bands get dropped to protect it. */
    inline constexpr float minimumPlotHeight = 140.0f;

    // --- shapes ---
    inline constexpr float cardCornerRadius = 10.0f;
    inline constexpr float pillCornerRadius =  8.0f;
    inline constexpr float cellCornerRadius =  5.0f;
    inline constexpr float barCornerRadius  =  3.0f;
    inline constexpr float hairline         =  1.0f;

    // --- the bars and the curve ---
    inline constexpr float barWidthFraction  = 0.62f;  // of one column's width
    inline constexpr float barWidthCeiling   = 34.0f;
    inline constexpr float barWidthFloor     =  6.0f;
    inline constexpr float curveStroke       =  2.4f;
    inline constexpr float curveHaloStroke   =  6.0f;
    inline constexpr float bendHandleSize    =  7.0f;
    inline constexpr float bendHandleHovered =  9.0f;
    inline constexpr float inputMarkerWidth  =  3.0f;

    /** Below this column width, bend handles are too small to aim at, so they
        are neither drawn nor hit-tested. */
    inline constexpr float minimumPitchForBendHandles = 18.0f;

    /** Step numbers are dropped as columns get narrower, rather than colliding. */
    inline constexpr float pitchForEveryStepNumber = 34.0f;
    inline constexpr float pitchForSomeStepNumbers = 22.0f;

    // --- text sizes ---
    inline constexpr float wordmarkSize        = 20.0f;
    inline constexpr float microLabelSize      = 10.5f;
    inline constexpr float controlValueSize    = 13.0f;
    inline constexpr float tileNameSize        = 13.0f;
    inline constexpr float tileValueSize       = 21.0f;
    inline constexpr float readoutSentenceSize = 13.0f;
    inline constexpr float actionHintSize      = 11.5f;
    inline constexpr float rulerWordSize       = 10.5f;
    inline constexpr float gutterNumberSize    = 10.0f;
    inline constexpr float stepNumberSize      = 11.0f;
    inline constexpr float valueChipSize       = 12.0f;
}

} // namespace ctrl
