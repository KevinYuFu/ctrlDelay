#include "ReadoutBanner.h"

#include <cmath>

#include "PluginFonts.h"

namespace ctrl
{

namespace
{
    /** Musical time in plain words rather than in decimals. "3 and a half
        beats" is read at a glance; "3.50 beats" has to be decoded. */
    juce::String describeBeats (float beats)
    {
        if (beats < 0.001f)
            return "at the input";

        const int   whole    = (int) std::floor (beats);
        const float fraction = beats - (float) whole;

        const juce::String fractionWords =
              fraction < 0.01f                    ? juce::String()
            : std::abs (fraction - 0.25f) < 0.01f ? "a quarter"
            : std::abs (fraction - 0.5f)  < 0.01f ? "a half"
            : std::abs (fraction - 0.75f) < 0.01f ? "three quarters"
                                                  : juce::String (fraction, 2).substring (1);

        // Less than one beat reads better as "half a beat" than as "0 and a half beats".
        if (whole == 0)
        {
            if (fractionWords == "a half")
                return "half a beat after the input";

            return fractionWords + " of a beat after the input";
        }

        if (fractionWords.isEmpty())
            return juce::String (whole)
                 + (whole == 1 ? " beat after the input" : " beats after the input");

        return juce::String (whole) + " and " + fractionWords + " beats after the input";
    }

    juce::String describeLevel (float level)
    {
        if (level < 0.001f)
            return "Silent";

        return juce::String (juce::roundToInt (level * 100.0f)) + " % ("
             + juce::String (20.0f * std::log10 (level), 1) + " dB)";
    }
} // namespace

ReadoutBanner::ReadoutBanner (const EchoPlan& sharedPlan,
                              const GlobalSettings& sharedSettings,
                              const ColumnMap& sharedColumns)
    : plan (sharedPlan), settings (sharedSettings), columns (sharedColumns)
{
    setOpaque (false);
    setInterceptsMouseClicks (false, false);
}

void ReadoutBanner::setHoverState (HoverState newHover)
{
    if (hover == newHover)
        return;

    hover = newHover;
    repaint();
}

void ReadoutBanner::refresh()
{
    repaint();
}

std::vector<TextSegment> ReadoutBanner::buildDescription() const
{
    const float scale  = columns.getUiScale();
    const auto  words  = PluginFonts::get().word (metrics::readoutSentenceSize * scale);
    const auto  digits = PluginFonts::get().numberMedium (metrics::readoutSentenceSize * scale);

    const auto wordColour   = findColour (ColourIds::textSecondary);
    const auto numberColour = findColour (ColourIds::textPrimary);
    const auto dividerColour = findColour (ColourIds::textDisabled);

    const TextSegment divider { "   -   ", words, dividerColour };

    std::vector<TextSegment> line;

    const auto& rhythm = plan.getRhythm();
    const auto& shape  = plan.getShape();

    switch (hover.kind)
    {
        case HoverKind::bar:
        case HoverKind::gate:
        {
            const int step = hover.index;

            if (step == 0)
            {
                line.push_back ({ "The input", words, wordColour });
                line.push_back (divider);
                line.push_back ({ "where the sound goes in, and where the shape starts",
                                  words, wordColour });
                break;
            }

            line.push_back ({ "Step ", words, wordColour });
            line.push_back ({ juce::String (step), digits, numberColour });
            line.push_back (divider);
            line.push_back ({ describeBeats (columns.getBeatsForStep (step)), words, wordColour });
            line.push_back (divider);
            line.push_back ({ rhythm.isStepOn (step) ? "On" : "Off", words, numberColour });
            line.push_back (divider);
            line.push_back ({ "Level ", words, wordColour });
            line.push_back ({ describeLevel (shape.getHeight (step)), digits, numberColour });
            break;
        }

        case HoverKind::gap:
        {
            const float bend = shape.getBend (hover.index);

            line.push_back ({ "Between step ", words, wordColour });
            line.push_back ({ juce::String (hover.index), digits, numberColour });
            line.push_back ({ " and step ", words, wordColour });
            line.push_back ({ juce::String (hover.index + 1), digits, numberColour });
            line.push_back (divider);

            if (std::abs (bend) < 0.02f)
            {
                line.push_back ({ "Straight", words, numberColour });
            }
            else
            {
                line.push_back ({ "Bend ", words, wordColour });
                line.push_back ({ juce::String (bend, 2), digits, numberColour });
                line.push_back ({ bend > 0.0f ? ", curving up" : ", curving down",
                                  words, wordColour });
            }
            break;
        }

        case HoverKind::nothing:
        default:
        {
            // At rest the line describes the pattern as a whole, so the window
            // always says something useful.
            const int bars = juce::roundToInt (columns.getBeatsForStep (rhythm.getStepCount()) / 4.0f);

            line.push_back ({ "Pattern", words, wordColour });
            line.push_back (divider);
            line.push_back ({ juce::String (rhythm.countStepsThatAreOn()), digits, numberColour });
            line.push_back ({ " of ", words, wordColour });
            line.push_back ({ juce::String (rhythm.getStepCount()), digits, numberColour });
            line.push_back ({ " steps on", words, wordColour });
            line.push_back (divider);
            line.push_back ({ getResolutionWords (rhythm.getResolution()), words, numberColour });
            line.push_back (divider);
            line.push_back ({ juce::String (bars), digits, numberColour });
            line.push_back ({ bars == 1 ? " bar long" : " bars long", words, wordColour });
            line.push_back (divider);
            line.push_back ({ "Repeats ", words, wordColour });
            line.push_back ({ settings.repeatsAreEndless() ? juce::String ("endlessly")
                                                           : juce::String (settings.repeats) + " times",
                              digits, numberColour });
            break;
        }
    }

    return line;
}

std::vector<TextSegment> ReadoutBanner::buildActionHint() const
{
    const float scale = columns.getUiScale();
    const auto  font  = PluginFonts::get().word (metrics::actionHintSize * scale);
    const auto  tint  = findColour (ColourIds::textDim);

    const auto say = [&font, &tint] (const char* text)
    {
        return std::vector<TextSegment> { { text, font, tint } };
    };

    switch (hover.kind)
    {
        case HoverKind::bar:
            return hover.index == 0
                 ? say ("Drag up or down to move where the shape starts")
                 : say ("Drag up or down to shape this step   -   Double-click to reset it");

        case HoverKind::gap:
            return say ("Drag to bend this segment   -   Double-click to straighten it");

        case HoverKind::gate:
            return plan.getRhythm().isStepOn (hover.index)
                 ? say ("Click to switch this step off   -   Drag sideways to paint several")
                 : say ("Click to switch this step on   -   Drag sideways to paint several");

        case HoverKind::nothing:
        default:
            return say ("Drag the bars to shape the echoes   -   Click the row below to choose which ones play");
    }
}

void ReadoutBanner::paint (juce::Graphics& g)
{
    const float scale = columns.getUiScale();
    const auto  area  = getLocalBounds().toFloat();

    g.setColour (findColour (ColourIds::hairlineBorder));
    g.fillRect (area.withHeight (1.0f));

    const float baseline = area.getY() + area.getHeight() * 0.72f;

    // The two halves are laid out and truncated independently, so a long
    // description can never push the hint off the window.
    const auto description = buildDescription();
    const auto hint        = buildActionHint();

    const float hintWidth      = juce::jmin (SentencePainter::measure (hint), area.getWidth() * 0.5f);
    const float gapBetween     = 24.0f * scale;
    const float availableLeft  = juce::jmax (0.0f, area.getWidth() - hintWidth - gapBetween);

    SentencePainter::drawFromLeft (g, description, { area.getX(), baseline }, availableLeft);
    SentencePainter::drawFromRight (g, hint, { area.getRight(), baseline }, hintWidth);
}

} // namespace ctrl
