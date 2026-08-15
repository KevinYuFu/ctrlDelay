#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "ColumnMap.h"
#include "HoverState.h"
#include "SentencePainter.h"
#include "model/EchoPlan.h"
#include "model/GlobalSettings.h"

namespace ctrl
{

/**
    One line, always in the same place, that says in whole words what the
    pointer is over and what you can do to it.

    It replaces every tooltip in the plugin. Tooltips appear late, cover the
    thing you are pointing at, and are easy to miss; a fixed line is always
    where you left it. The right-hand half is where every gesture in the plugin
    is discovered, which is why the plugin needs no manual.
*/
class ReadoutBanner final : public juce::Component
{
public:
    ReadoutBanner (const EchoPlan&, const GlobalSettings&, const ColumnMap&);

    void setHoverState (HoverState);

    /** Call when the pattern changed, so the resting summary stays true. */
    void refresh();

    void paint (juce::Graphics&) override;

private:
    std::vector<TextSegment> buildDescription() const;
    std::vector<TextSegment> buildActionHint() const;

    const EchoPlan&       plan;
    const GlobalSettings& settings;
    const ColumnMap&      columns;

    HoverState hover;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReadoutBanner)
};

} // namespace ctrl
