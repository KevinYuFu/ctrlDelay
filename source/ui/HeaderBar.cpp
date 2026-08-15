#include "HeaderBar.h"

#include "PluginFonts.h"

namespace ctrl
{

namespace
{
    /** A small chevron pointing down, marking something that opens a menu. */
    juce::Path makeDownChevron (juce::Point<float> centre, float width, float height)
    {
        juce::Path chevron;
        chevron.startNewSubPath (centre.x - width * 0.5f, centre.y - height * 0.5f);
        chevron.lineTo (centre.x,                          centre.y + height * 0.5f);
        chevron.lineTo (centre.x + width * 0.5f,           centre.y - height * 0.5f);
        return chevron;
    }

    juce::Path makeSideChevron (juce::Point<float> centre, float size, bool pointingLeft)
    {
        const float direction = pointingLeft ? -1.0f : 1.0f;

        juce::Path chevron;
        chevron.startNewSubPath (centre.x - direction * size * 0.5f, centre.y - size);
        chevron.lineTo (centre.x + direction * size * 0.5f,          centre.y);
        chevron.lineTo (centre.x - direction * size * 0.5f,          centre.y + size);
        return chevron;
    }
} // namespace

HeaderBar::HeaderBar (const EchoPlan& sharedPlan, const GlobalSettings& sharedSettings)
    : plan (sharedPlan), settings (sharedSettings)
{
    setOpaque (true);
}

void HeaderBar::setUiScale (float newScale)
{
    uiScale = newScale;
    repaint();
}

void HeaderBar::setHostTempo (double beatsPerMinute)
{
    if (juce::approximatelyEqual (hostTempo, beatsPerMinute))
        return;

    hostTempo = beatsPerMinute;
    repaint();
}

// The header is laid out from both edges: the identity and the grid settings
// hang off the left, the tempo settings hang off the right. A wider window
// therefore opens up in the middle rather than stretching everything.
float HeaderBar::fromLeft (float designX) const  { return designX * uiScale; }
float HeaderBar::fromRight (float designX) const
{
    return (float) getWidth() - ((float) metrics::designWidth - designX) * uiScale;
}

juce::Rectangle<float> HeaderBar::getBoundsFor (Target target) const
{
    switch (target)
    {
        case Target::stepSize:
            return { fromLeft (164.0f), fromLeft (12.0f), fromLeft (132.0f), fromLeft (40.0f) };

        case Target::patternLength:
            return { fromLeft (312.0f), fromLeft (12.0f), fromLeft (124.0f), fromLeft (40.0f) };

        case Target::previousPreset:
            return { fromLeft (470.0f), fromLeft (18.0f), fromLeft (24.0f), fromLeft (24.0f) };

        case Target::nextPreset:
            return { fromLeft (656.0f), fromLeft (18.0f), fromLeft (24.0f), fromLeft (24.0f) };

        case Target::followTempo:
            return { fromRight (838.0f), fromLeft (32.0f), fromLeft (42.0f), fromLeft (22.0f) };

        case Target::none:
        default:
            return {};
    }
}

HeaderBar::Target HeaderBar::getTargetAt (juce::Point<float> point) const
{
    for (const auto target : { Target::stepSize, Target::patternLength,
                               Target::previousPreset, Target::nextPreset, Target::followTempo })
        if (getBoundsFor (target).contains (point))
            return target;

    return Target::none;
}

void HeaderBar::setHovered (Target target)
{
    if (hovered == target)
        return;

    hovered = target;
    repaint();
}

void HeaderBar::mouseMove (const juce::MouseEvent& event) { setHovered (getTargetAt (event.position)); }
void HeaderBar::mouseExit (const juce::MouseEvent&)       { setHovered (Target::none); }

void HeaderBar::mouseUp (const juce::MouseEvent& event)
{
    switch (getTargetAt (event.position))
    {
        case Target::stepSize:      showStepSizeMenu(); break;
        case Target::patternLength: showPatternLengthMenu(); break;

        case Target::followTempo:
            if (onFollowHostTempoChosen != nullptr)
                onFollowHostTempoChosen (! settings.followHostTempo);
            break;

        // Presets arrive in Stage 6. The buttons are drawn so the space they
        // will need is real, and they do nothing until then.
        case Target::previousPreset:
        case Target::nextPreset:
        case Target::none:
        default:
            break;
    }
}

void HeaderBar::showStepSizeMenu()
{
    juce::PopupMenu menu;
    const auto current = plan.getRhythm().getResolution();

    const GridResolution choices[] = { GridResolution::quarter,
                                       GridResolution::eighth,
                                       GridResolution::sixteenth };

    for (int index = 0; index < 3; ++index)
        menu.addItem (index + 1, getResolutionWords (choices[index]), true, choices[index] == current);

    menu.showMenuAsync (juce::PopupMenu::Options()
                            .withTargetComponent (this)
                            .withTargetScreenArea (localAreaToGlobal (getBoundsFor (Target::stepSize)
                                                                          .getSmallestIntegerContainer())),
                        [this, choices] (int choice)
                        {
                            if (choice > 0 && onResolutionChosen != nullptr)
                                onResolutionChosen (choices[choice - 1]);
                        });
}

void HeaderBar::showPatternLengthMenu()
{
    juce::PopupMenu menu;
    const int current = plan.getStepCount();

    const int choices[] = { 8, 12, 16, 24, 32 };

    for (int index = 0; index < 5; ++index)
        menu.addItem (index + 1,
                      juce::String (choices[index]) + " steps",
                      true,
                      choices[index] == current);

    menu.showMenuAsync (juce::PopupMenu::Options()
                            .withTargetComponent (this)
                            .withTargetScreenArea (localAreaToGlobal (getBoundsFor (Target::patternLength)
                                                                          .getSmallestIntegerContainer())),
                        [this, choices] (int choice)
                        {
                            if (choice > 0 && onStepCountChosen != nullptr)
                                onStepCountChosen (choices[choice - 1]);
                        });
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------

void HeaderBar::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();

    g.setGradientFill ({ juce::Colour (0xff141920).withAlpha (1.0f), 0.0f, area.getY(),
                         findColour (ColourIds::windowGround),       0.0f, area.getBottom(),
                         false });
    g.fillRect (area);

    // A hairline along the bottom edge, separating the header from the well.
    g.setColour (findColour (ColourIds::hairlineBorder));
    g.fillRect (area.withTop (area.getBottom() - 1.0f));

    paintWordmark (g);

    for (const float dividerX : { 148.0f, 456.0f })
    {
        g.setColour (findColour (ColourIds::hairlineBorder));
        g.fillRect (juce::Rectangle<float> (std::round (fromLeft (dividerX)), fromLeft (16.0f),
                                            1.0f, fromLeft (28.0f)));
    }

    paintDropdown (g, Target::stepSize, "Step size",
                   getResolutionWords (plan.getRhythm().getResolution()));

    paintDropdown (g, Target::patternLength, "Pattern length",
                   juce::String (plan.getStepCount()) + " steps");

    paintPresetNavigator (g);
    paintTempoSection (g);
}

void HeaderBar::paintWordmark (juce::Graphics& g) const
{
    const auto font = PluginFonts::get().wordBold (metrics::wordmarkSize * uiScale);
    const int  x    = juce::roundToInt (fromLeft (20.0f));
    const int  y    = juce::roundToInt (fromLeft (38.0f));

    g.setFont (font);
    g.setColour (findColour (ColourIds::textSecondary));
    g.drawSingleLineText ("ctrl", x, y);

    g.setColour (findColour (ColourIds::textPrimary));
    g.drawSingleLineText ("Delay",
                          x + juce::roundToInt (juce::GlyphArrangement::getStringWidth (font, "ctrl")),
                          y);
}

void HeaderBar::paintDropdown (juce::Graphics& g,
                               Target target,
                               const juce::String& label,
                               const juce::String& value) const
{
    const auto bounds = getBoundsFor (target);

    if (hovered == target)
    {
        g.setColour (findColour (ColourIds::cardFillHover));
        g.fillRoundedRectangle (bounds, metrics::pillCornerRadius * uiScale);
    }

    const float textLeft = bounds.getX() + 4.0f * uiScale;

    g.setFont (PluginFonts::get().word (metrics::microLabelSize * uiScale));
    g.setColour (findColour (ColourIds::textDim));
    g.drawSingleLineText (label, juce::roundToInt (textLeft), juce::roundToInt (fromLeft (26.0f)));

    g.setFont (PluginFonts::get().word (metrics::controlValueSize * uiScale));
    g.setColour (findColour (ColourIds::textPrimary));
    g.drawSingleLineText (value, juce::roundToInt (textLeft), juce::roundToInt (fromLeft (46.0f)));

    const auto chevron = makeDownChevron ({ bounds.getRight() - 8.0f * uiScale, fromLeft (42.0f) },
                                          7.0f * uiScale, 4.0f * uiScale);

    g.setColour (findColour (hovered == target ? ColourIds::textPrimary : ColourIds::textDim));
    g.strokePath (chevron, juce::PathStrokeType (1.4f * uiScale,
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
}

void HeaderBar::paintPresetNavigator (juce::Graphics& g) const
{
    for (const auto target : { Target::previousPreset, Target::nextPreset })
    {
        const auto bounds  = getBoundsFor (target);
        const auto chevron = makeSideChevron (bounds.getCentre(), 4.0f * uiScale,
                                              target == Target::previousPreset);

        g.setColour (findColour (hovered == target ? ColourIds::textPrimary
                                                   : ColourIds::textSecondary));
        g.strokePath (chevron, juce::PathStrokeType (1.6f * uiScale,
                                                     juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
    }

    const juce::Rectangle<float> plate { fromLeft (500.0f), fromLeft (17.0f),
                                         fromLeft (150.0f), fromLeft (26.0f) };

    g.setColour (findColour (ColourIds::cardFill));
    g.fillRoundedRectangle (plate, 7.0f * uiScale);

    g.setColour (findColour (ColourIds::hairlineBorder));
    g.drawRoundedRectangle (plate.reduced (0.5f), 7.0f * uiScale, metrics::hairline);

    g.setFont (PluginFonts::get().word (metrics::controlValueSize * uiScale));
    g.setColour (findColour (ColourIds::textPrimary));
    g.drawText (settings.presetName, plate, juce::Justification::centred);
}

void HeaderBar::paintTempoSection (juce::Graphics& g) const
{
    // What the rhythm is measured against: the host's tempo, or a fixed time
    // per step when we are not following it.
    const juce::String tempoText = settings.followHostTempo
        ? juce::String (hostTempo, 1) + " BPM from host"
        : juce::String (juce::roundToInt (settings.millisecondsPerStep)) + " ms per step";

    const auto tempoFont = PluginFonts::get().number (11.0f * uiScale);

    g.setFont (tempoFont);
    g.setColour (findColour (settings.followHostTempo ? ColourIds::textDim
                                                      : ColourIds::textPrimary));
    g.drawSingleLineText (tempoText,
                          juce::roundToInt (fromRight (880.0f)
                                            - juce::GlyphArrangement::getStringWidth (tempoFont, tempoText)),
                          juce::roundToInt (fromLeft (24.0f)));

    const auto labelFont = PluginFonts::get().word (metrics::controlValueSize * uiScale);
    const juce::String label { "Follow host tempo" };

    g.setFont (labelFont);
    g.setColour (findColour (ColourIds::textPrimary));
    g.drawSingleLineText (label,
                          juce::roundToInt (fromRight (830.0f)
                                            - juce::GlyphArrangement::getStringWidth (labelFont, label)),
                          juce::roundToInt (fromLeft (47.0f)));

    // The switch.
    const auto  track       = getBoundsFor (Target::followTempo);
    const float trackRadius = track.getHeight() * 0.5f;
    const bool  isOn        = settings.followHostTempo;
    const auto  violet      = findColour (ColourIds::accentViolet);

    g.setColour (isOn ? violet.withAlpha (0.32f) : findColour (ColourIds::cardFill));
    g.fillRoundedRectangle (track, trackRadius);

    g.setColour (isOn ? violet
                      : findColour (hovered == Target::followTempo ? ColourIds::borderHover
                                                                   : ColourIds::hairlineBorder));
    g.drawRoundedRectangle (track.reduced (0.5f), trackRadius, metrics::hairline);

    const float knobSize   = track.getHeight() - 4.0f * uiScale;
    const float knobCentre = isOn ? track.getRight() - 2.0f * uiScale - knobSize * 0.5f
                                  : track.getX()     + 2.0f * uiScale + knobSize * 0.5f;

    g.setColour (findColour (isOn ? ColourIds::accentVioletBright : ColourIds::textDim));
    g.fillEllipse (juce::Rectangle<float> (knobSize, knobSize)
                       .withCentre ({ knobCentre, track.getCentreY() }));
}

} // namespace ctrl
