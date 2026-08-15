#include "SentencePainter.h"

namespace ctrl::SentencePainter
{

namespace
{
    float widthOf (const TextSegment& segment)
    {
        return juce::GlyphArrangement::getStringWidth (segment.font, segment.text);
    }

    /** Keeps as many whole runs as will fit, and marks the cut with an
        ellipsis borrowed from the last run that survived. */
    std::vector<TextSegment> fitWithin (const std::vector<TextSegment>& segments,
                                        float availableWidth)
    {
        if (measure (segments) <= availableWidth)
            return segments;

        std::vector<TextSegment> kept;
        float used = 0.0f;

        for (const auto& segment : segments)
        {
            const float width = widthOf (segment);

            if (used + width > availableWidth)
                break;

            used += width;
            kept.push_back (segment);
        }

        if (! kept.empty())
            kept.push_back ({ juce::String::fromUTF8 ("\xe2\x80\xa6"),
                              kept.back().font,
                              kept.back().colour });

        return kept;
    }
} // namespace

float measure (const std::vector<TextSegment>& segments)
{
    float total = 0.0f;

    for (const auto& segment : segments)
        total += widthOf (segment);

    return total;
}

void drawFromLeft (juce::Graphics& g,
                   const std::vector<TextSegment>& segments,
                   juce::Point<float> baselineStart,
                   float availableWidth)
{
    float x = baselineStart.x;

    for (const auto& segment : fitWithin (segments, availableWidth))
    {
        g.setFont (segment.font);
        g.setColour (segment.colour);
        g.drawSingleLineText (segment.text,
                              juce::roundToInt (x),
                              juce::roundToInt (baselineStart.y));

        x += widthOf (segment);
    }
}

void drawFromRight (juce::Graphics& g,
                    const std::vector<TextSegment>& segments,
                    juce::Point<float> baselineEnd,
                    float availableWidth)
{
    const auto fitted = fitWithin (segments, availableWidth);

    drawFromLeft (g, fitted, { baselineEnd.x - measure (fitted), baselineEnd.y }, availableWidth);
}

} // namespace ctrl::SentencePainter
