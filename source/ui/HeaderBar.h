#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Theme.h"
#include "model/EchoPlan.h"
#include "model/GlobalSettings.h"

namespace ctrl
{

/**
    The strip along the top: the plugin's name, the preset in use, and the four
    settings that change what the grid *means* rather than what it contains -
    how long a step is, how many steps there are, and whether the rhythm
    follows the host's tempo or a fixed time.

    Settings that change the contents of the grid live in the grid. Settings
    that change how to read it live up here.
*/
class HeaderBar final : public juce::Component
{
public:
    HeaderBar (const EchoPlan&, const GlobalSettings&);

    void setUiScale (float);

    /** The tempo the host is running at, shown on the right. */
    void setHostTempo (double beatsPerMinute);

    std::function<void (GridResolution)> onResolutionChosen;
    std::function<void (int)>            onStepCountChosen;
    std::function<void (bool)>           onFollowHostTempoChosen;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    enum class Target { none, stepSize, patternLength, followTempo, previousPreset, nextPreset };

    /** A measurement from the design drawing, at the current window size. */
    float scaled (float designValue) const;

    /** An x position anchored to the right edge instead of the left. */
    float fromRight (float designX) const;

    juce::Rectangle<float> getBoundsFor (Target) const;
    Target getTargetAt (juce::Point<float>) const;
    void setHovered (Target);

    void paintWordmark (juce::Graphics&) const;
    void paintDropdown (juce::Graphics&, Target, const juce::String& label, const juce::String& value) const;
    void paintPresetNavigator (juce::Graphics&) const;
    void paintTempoSection (juce::Graphics&) const;

    void showStepSizeMenu();
    void showPatternLengthMenu();

    const EchoPlan&       plan;
    const GlobalSettings& settings;

    float  uiScale   = 1.0f;
    double hostTempo = 120.0;
    Target hovered   = Target::none;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderBar)
};

} // namespace ctrl
