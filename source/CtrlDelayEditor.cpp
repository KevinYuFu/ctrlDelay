#include "CtrlDelayEditor.h"

#include "CtrlDelayProcessor.h"

using namespace ctrl;

namespace
{
    juce::String formatRepeats (double value)
    {
        const int times = juce::roundToInt (value);

        if (times >= GlobalSettings::maximumRepeats)
            return "Endless";

        return juce::String (times) + (times == 1 ? " time" : " times");
    }

    juce::String formatMix (double value)
    {
        return juce::String (juce::roundToInt (value)) + " %";
    }

    juce::String formatOutput (double value)
    {
        return juce::String (value, 1) + " dB";
    }
} // namespace

CtrlDelayEditor::CtrlDelayEditor (CtrlDelayProcessor& owner)
    : AudioProcessorEditor (&owner),
      delayProcessor (owner),
      header (owner.getEchoPlan(), owner.getSettings()),
      gridCanvas (columns, bands),
      barField (owner.getEchoPlan(), columns, bands),
      gateRow (owner.getEchoPlan(), columns, bands),
      hoverGlass (owner.getEchoPlan(), columns, bands),
      readout (owner.getEchoPlan(), owner.getSettings(), columns),
      repeatsTile ("Repeats",
                   { (double) GlobalSettings::minimumRepeats, (double) GlobalSettings::maximumRepeats },
                   1.0, owner.getSettings().repeats, formatRepeats),
      mixTile ("Mix", { 0.0, 100.0 }, 1.0, owner.getSettings().mixPercent, formatMix),
      outputTile ("Output",
                  { (double) GlobalSettings::minimumOutputDecibels,
                    (double) GlobalSettings::maximumOutputDecibels },
                  0.1, owner.getSettings().outputDecibels, formatOutput)
{
    setLookAndFeel (&lookAndFeel);

    // Added back to front. The layers of the well all take the same bounds and
    // each restricts itself to its own band, so they share one coordinate
    // system and a column means the same thing to all of them.
    addAndMakeVisible (header);
    addAndMakeVisible (gridCanvas);
    addAndMakeVisible (barField);
    addAndMakeVisible (gateRow);
    addAndMakeVisible (hoverGlass);
    addAndMakeVisible (readout);
    addAndMakeVisible (patternActions);
    addAndMakeVisible (repeatsTile);
    addAndMakeVisible (mixTile);
    addAndMakeVisible (outputTile);

    wireUpPanels();

    // The order of these three matters. setResizeLimits installs the object
    // that enforces the limits, and setResizable captures it, so swapping them
    // round silently gives you a window with no limits at all.
    setResizeLimits (metrics::minimumWidth, metrics::minimumHeight,
                     metrics::maximumWidth, metrics::maximumHeight);
    setResizable (true, true);
    setSize (metrics::designWidth, metrics::designHeight);

    // Slow, and it only repaints when the tempo has actually changed, so a
    // resting window still costs nothing.
    startTimerHz (4);
}

CtrlDelayEditor::~CtrlDelayEditor()
{
    // Leaving a dangling look and feel behind is a common cause of hosts
    // crashing when a plugin window closes.
    setLookAndFeel (nullptr);
}

void CtrlDelayEditor::timerCallback()
{
    header.setHostTempo (delayProcessor.getHostTempo());
}

// ---------------------------------------------------------------------------
// Wiring
// ---------------------------------------------------------------------------

void CtrlDelayEditor::wireUpPanels()
{
    auto& plan     = delayProcessor.getEchoPlan();
    auto& settings = delayProcessor.getSettings();

    barField.onHoverChanged    = [this] (HoverState state) { setHoverState (state); };
    barField.onPlanEdited      = [this] { handlePlanEdited(); };
    barField.onDragChipChanged = [this] (const DragChip& chip) { hoverGlass.setDragChip (chip); };

    gateRow.onHoverChanged = [this] (HoverState state) { setHoverState (state); };
    gateRow.onPlanEdited   = [this] { handlePlanEdited(); };

    header.onResolutionChosen = [this, &plan] (GridResolution resolution)
    {
        plan.getRhythm().setResolution (resolution);
        handleGridShapeChanged();
    };

    header.onStepCountChosen = [this, &plan] (int stepCount)
    {
        plan.setStepCount (stepCount);
        handleGridShapeChanged();
    };

    header.onFollowHostTempoChosen = [this, &settings] (bool shouldFollow)
    {
        settings.followHostTempo = shouldFollow;
        header.repaint();
        readout.refresh();
    };

    patternActions.onClearSteps = [this, &plan]
    {
        plan.getRhythm().clear();
        handlePlanEdited();
    };

    patternActions.onShapeChosen = [this] (ShapePreset preset) { applyShapePreset (preset); };

    repeatsTile.onValueChanged = [this, &settings] (double value)
    {
        settings.repeats = juce::roundToInt (value);
        readout.refresh();
    };

    mixTile.onValueChanged = [&settings] (double value)
    {
        settings.mixPercent = (float) value;
    };

    outputTile.onValueChanged = [&settings] (double value)
    {
        settings.outputDecibels = (float) value;
    };
}

void CtrlDelayEditor::setHoverState (HoverState newHover)
{
    if (hover == newHover)
        return;

    hover = newHover;

    barField.setHoverState (hover);
    gateRow.setHoverState (hover);
    hoverGlass.setHoverState (hover);
    readout.setHoverState (hover);
}

void CtrlDelayEditor::handlePlanEdited()
{
    // The static layer is untouched here on purpose: an ordinary edit changes
    // the bars and the curve, never the grid behind them.
    barField.refresh();
    gateRow.refresh();
    readout.refresh();
}

void CtrlDelayEditor::handleGridShapeChanged()
{
    // The columns themselves moved, so everything has to be worked out again -
    // including the cached background, which resized() already refreshes.
    resized();
    gateRow.refresh();
    header.repaint();
    readout.refresh();
}

void CtrlDelayEditor::applyShapePreset (ShapePreset preset)
{
    auto& shape = delayProcessor.getEchoPlan().getShape();

    switch (preset)
    {
        case ShapePreset::straightFall:  shape.resetToFall(); break;
        case ShapePreset::straightRise:  shape.resetToRise(); break;
        case ShapePreset::flatFullLevel: shape.resetToFlat(); break;

        case ShapePreset::straightenEveryBend:
            for (int segment = 0; segment < shape.getPointCount() - 1; ++segment)
                shape.setBend (segment, 0.0f);
            break;
    }

    handlePlanEdited();
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

void CtrlDelayEditor::paint (juce::Graphics& g)
{
    g.fillAll (findColour (ColourIds::windowGround));
}

void CtrlDelayEditor::resized()
{
    // One number drives every measurement in the window. Nothing is ever
    // transformed; the layout is worked out again at the new size.
    uiScale = juce::jlimit (0.90f, 2.00f,
                            juce::jmin ((float) getWidth()  / (float) metrics::designWidth,
                                        (float) getHeight() / (float) metrics::designHeight));

    const auto scaled = [this] (float designValue) { return juce::roundToInt (designValue * uiScale); };

    auto area = getLocalBounds();

    // --- the bands, top to bottom -----------------------------------------
    header.setBounds (area.removeFromTop (scaled (metrics::headerHeight)));
    area.removeFromTop (scaled (metrics::gapUnderHeader));

    area.removeFromBottom (scaled (metrics::bottomMargin));
    auto tileRow = area.removeFromBottom (scaled (metrics::tileRowHeight));
    area.removeFromBottom (scaled (metrics::gapUnderReadout));
    auto readoutRow = area.removeFromBottom (scaled (metrics::readoutHeight));
    area.removeFromBottom (scaled (metrics::gapUnderWell));

    const int sideMargin = scaled (metrics::outerMargin);

    auto well = area.reduced (sideMargin, 0);
    readoutRow = readoutRow.reduced (sideMargin, 0);
    tileRow    = tileRow.reduced (sideMargin, 0);

    // --- the bands inside the well, in the well's own coordinates ---------
    auto wellLocal = well.withZeroOrigin().toFloat();

    bands.ruler = wellLocal.removeFromTop (metrics::rulerHeight * uiScale);

    // The nudge lane is reserved space for Stage 4. If the window is too short
    // to keep the plot readable, it is the first thing to give up its height.
    const float gateHeight  = metrics::gateRowHeight * uiScale;
    const float nudgeHeight = metrics::nudgeLaneHeight * uiScale;
    const bool  keepNudgeLane =
        wellLocal.getHeight() - gateHeight - nudgeHeight >= metrics::minimumPlotHeight * uiScale;

    bands.nudge = keepNudgeLane ? wellLocal.removeFromBottom (nudgeHeight)
                                : juce::Rectangle<float>();
    bands.gate  = wellLocal.removeFromBottom (gateHeight);
    bands.plot  = wellLocal;

    const float gutterWidth = metrics::levelGutterWidth * uiScale;
    const float rightInset  = metrics::wellInsetRight * uiScale;

    bands.levelGutter = bands.plot.withWidth (gutterWidth);

    const float contentLeft  = gutterWidth;
    const float contentWidth = (float) well.getWidth() - gutterWidth - rightInset;

    // Every band is measured across the same content span, so the ruler, the
    // bars and the step row cannot drift out of line with each other.
    for (auto* band : { &bands.ruler, &bands.plot, &bands.gate, &bands.nudge })
        *band = band->withX (contentLeft).withWidth (contentWidth);

    columns.update (contentLeft, contentWidth,
                    delayProcessor.getEchoPlan().getStepCount(),
                    getStepLengthInBeats (delayProcessor.getEchoPlan().getRhythm().getResolution()),
                    uiScale);

    juce::Component* wellLayers[] = { &gridCanvas, &barField, &gateRow, &hoverGlass };

    for (auto* layer : wellLayers)
        layer->setBounds (well);

    readout.setBounds (readoutRow);

    // --- the tile row ------------------------------------------------------
    const int gap        = scaled (12.0f);
    const int actionWide = scaled (146.0f);

    patternActions.setBounds (tileRow.removeFromLeft (actionWide));
    tileRow.removeFromLeft (gap);

    const int tileWide = (tileRow.getWidth() - gap * 2) / 3;

    repeatsTile.setBounds (tileRow.removeFromLeft (tileWide));
    tileRow.removeFromLeft (gap);
    mixTile.setBounds (tileRow.removeFromLeft (tileWide));
    tileRow.removeFromLeft (gap);
    outputTile.setBounds (tileRow);

    // --- pass the new scale down ------------------------------------------
    header.setUiScale (uiScale);
    patternActions.setUiScale (uiScale);

    for (auto* tile : { &repeatsTile, &mixTile, &outputTile })
        tile->setUiScale (uiScale);

    barField.refresh();
    gridCanvas.refresh();
}
