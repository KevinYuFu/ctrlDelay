#include "GridCanvas.h"

#include "PluginFonts.h"

namespace ctrl
{

namespace
{
    /** A crisp one-pixel line. Axis-aligned lines are filled rectangles, never
        drawLine - JUCE's own documentation says so, and drawLine is the main
        reason grids look soft. */
    void fillHairline (juce::Graphics& g, float x, float y, float width, float height)
    {
        g.fillRect (juce::Rectangle<float> (std::round (x), std::round (y),
                                            juce::jmax (1.0f, width),
                                            juce::jmax (1.0f, height)));
    }

    /** The five level lines across the plot, as fractions of full level. */
    constexpr float levelLines[] = { 1.0f, 0.75f, 0.5f, 0.25f, 0.0f };
} // namespace

GridCanvas::GridCanvas (const ColumnMap& sharedColumns, const WellBands& sharedBands)
    : columns (sharedColumns), bands (sharedBands)
{
    setOpaque (true);
    setInterceptsMouseClicks (false, false);
    setBufferedToImage (true);
}

void GridCanvas::refresh()
{
    repaint();
}

void GridCanvas::paint (juce::Graphics& g)
{
    g.fillAll (findColour (ColourIds::windowGround));

    paintWellCard (g);
    paintLevelRulings (g);
    paintStepRulings (g);
    paintTimeRuler (g);
    paintLevelGutter (g);
    paintStepRowBackground (g);
    paintNudgeLane (g);
}

void GridCanvas::paintWellCard (juce::Graphics& g) const
{
    const auto card   = getLocalBounds().toFloat().reduced (0.5f);
    const float radius = metrics::cardCornerRadius * columns.getUiScale();

    juce::Path cardPath;
    cardPath.addRoundedRectangle (card, radius);

    g.setGradientFill ({ findColour (ColourIds::wellTop),    0.0f, card.getY(),
                         findColour (ColourIds::wellBottom), 0.0f, card.getBottom(),
                         false });
    g.fillPath (cardPath);

    // A shadow along the inside of the top edge and a highlight on the edge
    // itself. Together they read as a surface recessed into the window rather
    // than a panel sitting on top of it.
    {
        juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (cardPath);

        const float recessDepth = 10.0f * columns.getUiScale();
        g.setGradientFill ({ juce::Colours::black.withAlpha (0.30f), 0.0f, card.getY(),
                             juce::Colours::transparentBlack,        0.0f, card.getY() + recessDepth,
                             false });
        g.fillRect (card.withHeight (recessDepth));

        g.setColour (findColour (ColourIds::borderHover).withAlpha (0.22f));
        g.fillRect (card.withHeight (1.0f));
    }

    g.setColour (findColour (ColourIds::hairlineBorder));
    g.drawRoundedRectangle (card, radius, metrics::hairline);
}

void GridCanvas::paintLevelRulings (juce::Graphics& g) const
{
    const auto plot = bands.plot;

    for (const float level : levelLines)
    {
        const float y = plot.getBottom() - level * plot.getHeight();

        // The floor is the strongest line, the halfway mark is the anchor your
        // eye uses to judge a level, and the rest stay quiet.
        const auto colour = juce::approximatelyEqual (level, 0.0f)  ? ColourIds::gridBarLine
                          : juce::approximatelyEqual (level, 0.5f)  ? ColourIds::gridBeatLine
                                                                    : ColourIds::levelRuling;

        g.setColour (findColour (colour));
        fillHairline (g, plot.getX(), y, plot.getWidth(), 1.0f);
    }
}

void GridCanvas::paintStepRulings (juce::Graphics& g) const
{
    // Each step's line runs from the top of the plot right through the bottom
    // of the step row, so the two bands read as one object rather than two.
    const float top    = bands.plot.getY();
    const float bottom = bands.gate.getBottom();

    for (int step = 0; step < columns.getStepCount(); ++step)
    {
        const auto emphasis = columns.getEmphasisForStep (step);

        const auto colour = emphasis == StepEmphasis::onBar  ? ColourIds::gridBarLine
                          : emphasis == StepEmphasis::onBeat ? ColourIds::gridBeatLine
                                                             : ColourIds::gridStepLine;

        g.setColour (findColour (colour));
        fillHairline (g, columns.getCentreForStep (step), top, 1.0f, bottom - top);
    }
}

void GridCanvas::paintTimeRuler (juce::Graphics& g) const
{
    const auto  ruler    = bands.ruler;
    const float scale    = columns.getUiScale();
    const auto  wordFont = PluginFonts::get().wordBold (metrics::rulerWordSize * scale);

    for (int step = 0; step < columns.getStepCount(); ++step)
    {
        const auto  emphasis = columns.getEmphasisForStep (step);
        const float centre   = columns.getCentreForStep (step);

        // A tick under every step, longer where the moment matters more.
        const float tickLength = (emphasis == StepEmphasis::onBar  ? 8.0f
                                : emphasis == StepEmphasis::onBeat ? 5.0f
                                                                   : 3.0f) * scale;

        const auto tickColour = emphasis == StepEmphasis::onBar  ? ColourIds::gridBarLine
                              : emphasis == StepEmphasis::onBeat ? ColourIds::gridBeatLine
                                                                 : ColourIds::gridStepLine;

        g.setColour (findColour (tickColour));
        fillHairline (g, centre, ruler.getBottom() - tickLength, 1.0f, tickLength);

        if (emphasis != StepEmphasis::onBar)
            continue;

        // Whole words at the bar lines, worked out from musical time so they
        // stay right whatever the step size is.
        const int bars = juce::roundToInt (columns.getBeatsForStep (step) / 4.0f);

        const juce::String word = step == 0 ? juce::String ("Input")
                                : bars == 1 ? juce::String ("1 bar")
                                            : juce::String (bars) + " bars";

        const float wordWidth = juce::GlyphArrangement::getStringWidth (wordFont, word);

        g.setFont (wordFont);
        g.setColour (findColour (ColourIds::textDim));
        g.drawSingleLineText (word,
                              juce::roundToInt (centre - wordWidth * 0.5f),
                              juce::roundToInt (ruler.getY() + wordFont.getHeight()));
    }
}

void GridCanvas::paintLevelGutter (juce::Graphics& g) const
{
    const auto  plot  = bands.plot;
    const float scale = columns.getUiScale();
    const auto  font  = PluginFonts::get().number (metrics::gutterNumberSize * scale);

    g.setFont (font);
    g.setColour (findColour (ColourIds::textDim));

    for (const float level : levelLines)
    {
        const float y      = plot.getBottom() - level * plot.getHeight();
        const auto  text   = juce::String (juce::roundToInt (level * 100.0f));
        const float width  = juce::GlyphArrangement::getStringWidth (font, text);
        const float right  = bands.levelGutter.getRight() - 8.0f * scale;

        g.drawSingleLineText (text,
                              juce::roundToInt (right - width),
                              juce::roundToInt (y + font.getHeight() * 0.35f));
    }
}

void GridCanvas::paintStepRowBackground (juce::Graphics& g) const
{
    const auto gate = bands.gate;

    g.setColour (findColour (ColourIds::panelDeep));
    g.fillRect (gate);

    g.setColour (findColour (ColourIds::hairlineBorder));
    fillHairline (g, gate.getX(), gate.getY(), gate.getWidth(), 1.0f);
}

void GridCanvas::paintNudgeLane (juce::Graphics& g) const
{
    if (! bands.hasNudgeLane())
        return;

    // Reserved space, drawn dim and labelled in plain words so it reads as
    // "not yet" rather than as something broken. Stage 4 fills it in.
    const auto  lane  = bands.nudge;
    const float scale = columns.getUiScale();

    const auto font = PluginFonts::get().word (metrics::actionHintSize * scale);
    const juce::String note { "Nudge - per-step feel, arrives in a later version" };

    g.setFont (font);
    g.setColour (findColour (ColourIds::textDisabled));
    g.drawSingleLineText (note,
                          juce::roundToInt (lane.getX()),
                          juce::roundToInt (lane.getCentreY() + font.getHeight() * 0.32f));

    // The rail starts after the words rather than running underneath them.
    const float textWidth = juce::GlyphArrangement::getStringWidth (font, note);
    const float railLeft  = lane.getX() + textWidth + 12.0f * scale;

    if (railLeft < lane.getRight())
    {
        g.setColour (findColour (ColourIds::hairlineBorder));
        fillHairline (g, railLeft, lane.getCentreY(), lane.getRight() - railLeft, 1.0f);
    }
}

} // namespace ctrl
