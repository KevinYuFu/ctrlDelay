#pragma once

#include <BinaryData.h>
#include <juce_graphics/juce_graphics.h>

#include "Theme.h"

namespace ctrl
{

/**
    The two typefaces the interface uses, loaded once and shared.

    **Atkinson Hyperlegible** is used for every word. It was designed by the
    Braille Institute specifically to make similar-looking letters tell
    themselves apart - capital I, lowercase l and the digit 1 are all clearly
    different, as are b, d, p and q. That is why it is here.

    **JetBrains Mono** is used for every number. Monospaced digits mean a value
    that ticks from 9 to 10 while you drag does not make the text jump sideways.

    Both are embedded in the plugin binary, so there is nothing to install and
    the interface looks the same on every machine.
*/
class PluginFonts
{
public:
    static const PluginFonts& get()
    {
        static const PluginFonts instance;
        return instance;
    }

    /** A word, in the readable face. */
    juce::Font word (float height) const { return build (atkinsonRegular, height); }

    /** A word that needs emphasis. */
    juce::Font wordBold (float height) const { return build (atkinsonBold, height); }

    /** A number, monospaced so it does not jitter while it changes. */
    juce::Font number (float height) const { return build (jetBrainsRegular, height); }

    /** A number that carries weight, such as a control's main value. */
    juce::Font numberMedium (float height) const { return build (jetBrainsMedium, height); }

    juce::Typeface::Ptr getWordTypeface() const     { return atkinsonRegular; }
    juce::Typeface::Ptr getWordBoldTypeface() const { return atkinsonBold; }

private:
    PluginFonts()
        : atkinsonRegular (load (BinaryData::AtkinsonHyperlegibleRegular_ttf,
                                 BinaryData::AtkinsonHyperlegibleRegular_ttfSize)),
          atkinsonBold    (load (BinaryData::AtkinsonHyperlegibleBold_ttf,
                                 BinaryData::AtkinsonHyperlegibleBold_ttfSize)),
          jetBrainsRegular (load (BinaryData::JetBrainsMonoRegular_ttf,
                                  BinaryData::JetBrainsMonoRegular_ttfSize)),
          jetBrainsMedium  (load (BinaryData::JetBrainsMonoMedium_ttf,
                                  BinaryData::JetBrainsMonoMedium_ttfSize))
    {
    }

    static juce::Typeface::Ptr load (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }

    // FontOptions rather than the old Font constructors: the old ones are
    // deprecated in JUCE 8 and measure text slightly differently, which would
    // make neighbouring labels render at subtly different sizes.
    static juce::Font build (const juce::Typeface::Ptr& face, float height)
    {
        return juce::Font (juce::FontOptions (face).withHeight (height));
    }

    juce::Typeface::Ptr atkinsonRegular, atkinsonBold;
    juce::Typeface::Ptr jetBrainsRegular, jetBrainsMedium;
};

} // namespace ctrl
