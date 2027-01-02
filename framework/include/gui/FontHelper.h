#pragma once

#include <GeistFontData.h>
#include <juce_graphics/juce_graphics.h>

namespace jnsc::juce_interface {

class FontHelper {
  public:
    static constexpr float tiny = 12.0f;
    static constexpr float small = 16.0f;
    static constexpr float medium = 20.0f;
    static constexpr float large = 32.0f;

    static const juce::Typeface::Ptr& regular() {
        static const auto typeface = juce::Typeface::createSystemTypefaceFor(
            GeistFontData::GeistRegular_ttf, GeistFontData::GeistRegular_ttfSize);
        return typeface;
    }

    static const juce::Typeface::Ptr& bold() {
        static const auto typeface = juce::Typeface::createSystemTypefaceFor(
            GeistFontData::GeistBold_ttf, GeistFontData::GeistBold_ttfSize);
        return typeface;
    }

    static const juce::Typeface::Ptr& monoRegular() {
        static const auto typeface = juce::Typeface::createSystemTypefaceFor(
            GeistFontData::GeistMonoRegular_ttf, GeistFontData::GeistMonoRegular_ttfSize);
        return typeface;
    }

    static const juce::Typeface::Ptr& monoBold() {
        static const auto typeface = juce::Typeface::createSystemTypefaceFor(
            GeistFontData::GeistMonoBold_ttf, GeistFontData::GeistMonoBold_ttfSize);
        return typeface;
    }

    static juce::Font font(float height, bool useBold = false) {
        return monoFont(height, useBold);
    }

    static juce::Font monoFont(float height, bool useBold = false) {
        return juce::Font(juce::FontOptions(useBold ? monoBold() : monoRegular()).withHeight(height));
    }

    static juce::Font font(float height, const juce::String& fontName, int style) {
        if (fontName.isNotEmpty())
            return juce::Font(juce::FontOptions(fontName, height, style));
        return monoFont(height, style == juce::Font::bold);
    }
};

} // namespace jnsc::juce_interface