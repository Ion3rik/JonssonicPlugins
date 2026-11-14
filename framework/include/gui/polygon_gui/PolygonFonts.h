#pragma once

#include <PolygonFontData.h>
#include <juce_graphics/juce_graphics.h>

namespace jnsc::juce_interface::PolygonFonts {

inline const juce::Typeface::Ptr& regular() {
    static const auto typeface = juce::Typeface::createSystemTypefaceFor(
        PolygonFontData::JostRegular_ttf, PolygonFontData::JostRegular_ttfSize);
    return typeface;
}

inline const juce::Typeface::Ptr& bold() {
    static const auto typeface = juce::Typeface::createSystemTypefaceFor(
        PolygonFontData::JostBold_ttf, PolygonFontData::JostBold_ttfSize);
    return typeface;
}

inline juce::Font font(float height, bool useBold = false) {
    return juce::Font(juce::FontOptions(useBold ? bold() : regular()).withHeight(height));
}

} // namespace jnsc::juce_interface::PolygonFonts
