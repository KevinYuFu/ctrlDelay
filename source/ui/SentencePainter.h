#pragma once

#include <vector>

#include <juce_graphics/juce_graphics.h>

namespace ctrl
{

/** One run of text that shares a face and a colour. */
struct TextSegment
{
    juce::String text;
    juce::Font   font;
    juce::Colour colour;
};

/**
    Draws one line made of several runs of text - words in the readable face,
    numbers in the monospaced one - as a single sentence.

    It exists because the readout is the most-read thing in the window and is
    updated whenever the pointer moves onto something new. Laying it out with
    juce::AttributedString would re-measure the whole line every time; measuring
    a handful of pre-split runs costs almost nothing.

    When a sentence does not fit, whole runs are dropped from the right and an
    ellipsis is added, so a number is never cut in half.
*/
namespace SentencePainter
{
    float measure (const std::vector<TextSegment>&);

    void drawFromLeft (juce::Graphics&,
                       const std::vector<TextSegment>&,
                       juce::Point<float> baselineStart,
                       float availableWidth);

    void drawFromRight (juce::Graphics&,
                        const std::vector<TextSegment>&,
                        juce::Point<float> baselineEnd,
                        float availableWidth);
}

} // namespace ctrl
