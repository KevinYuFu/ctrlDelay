#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "ui/ColumnMap.h"
#include "ui/ControlTile.h"
#include "ui/CtrlDelayLookAndFeel.h"
#include "ui/EchoBarField.h"
#include "ui/GridCanvas.h"
#include "ui/HeaderBar.h"
#include "ui/HoverGlassLayer.h"
#include "ui/HoverState.h"
#include "ui/PatternActionTile.h"
#include "ui/ReadoutBanner.h"
#include "ui/StepGateRow.h"
#include "ui/WellBands.h"

class CtrlDelayProcessor;

/**
    The plugin window.

    This class owns the layout and the wiring between the panels, and nothing
    else. It draws only the flat background; every visible surface belongs to
    one of its children. When something needs to change, it happens here so
    that no panel ever has to reach across and talk to another one.

    The window reflows when it is resized rather than being scaled. Everything
    is laid out from one number, uiScale, worked out from the window's size.
    Scaling with a transform instead is the usual reason plugin interfaces go
    blurry, so it is deliberately not done anywhere in this project.
*/
class CtrlDelayEditor final : public juce::AudioProcessorEditor,
                              private juce::Timer
{
public:
    explicit CtrlDelayEditor (CtrlDelayProcessor&);
    ~CtrlDelayEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    void wireUpPanels();

    /** The pointer moved onto or off something. One place decides, and every
        panel that cares is told, so they can never disagree. */
    void setHoverState (ctrl::HoverState);

    /** Something about the drawn pattern changed. */
    void handlePlanEdited();

    /** The shape of the grid itself changed, so the static layer must be
        redrawn too - which is the one thing an ordinary edit avoids. */
    void handleGridShapeChanged();

    void applyShapePreset (ctrl::ShapePreset);

    CtrlDelayProcessor& delayProcessor;

    ctrl::CtrlDelayLookAndFeel lookAndFeel;
    ctrl::ColumnMap            columns;
    ctrl::WellBands            bands;

    ctrl::HeaderBar         header;
    ctrl::GridCanvas        gridCanvas;
    ctrl::EchoBarField      barField;
    ctrl::StepGateRow       gateRow;
    ctrl::HoverGlassLayer   hoverGlass;
    ctrl::ReadoutBanner     readout;
    ctrl::PatternActionTile patternActions;
    ctrl::ControlTile       repeatsTile, mixTile, outputTile;

    ctrl::HoverState hover;
    float            uiScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CtrlDelayEditor)
};
