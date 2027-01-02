// Jonssonic Plugin Framework
// Polygon central display
// SPDX-License-Identifier: MIT

#pragma once

#include "../FontHelper.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace jnsc::juce_interface {

/**
 * @brief Center information display used inside PolygonPanel.
 *
 * Renders:
 * - Brand text (e.g. "J O N S S O N I C")
 * - Plugin name
 * - Last active parameter name and value
 */
class PolygonCentralDisplay : public juce::Component {
  public:
    PolygonCentralDisplay() { setOpaque(false); }

    ~PolygonCentralDisplay() override = default;

    juce::Rectangle<int> getModeSelectorBounds() const {
        const auto content = getLocalBounds().toFloat().reduced(10.0f);
        const float topGroupHeight = FontHelper::large + FontHelper::medium + 22.0f;
        const float stackTopY = content.getCentreY() - topGroupHeight * 0.5f;
        const float width = content.getWidth() * 0.78f;
        const float selectorTopPadding = 0.0f;
        const float y = stackTopY + topGroupHeight + selectorTopPadding;
        return juce::Rectangle<float>(content.getCentreX() - width * 0.5f, y, width, 20.0f).toNearestInt();
    }

    void setTypefaces(juce::Typeface::Ptr regular, juce::Typeface::Ptr bold) {
        regularTypeface = std::move(regular);
        boldTypeface = std::move(bold);
        repaint();
    }

    void paint(juce::Graphics& g) override {
        auto bounds = getLocalBounds().toFloat();
        if (bounds.isEmpty())
            return;

        auto content = bounds.reduced(10.0f);

        // Anchor the heading at the panel center; details extend below it.
        const float nameRowHeight = FontHelper::small + 6.0f;
        const float valueRowHeight = FontHelper::small + 6.0f;
        const float interRowGap = 2.0f;

        const float topGroupHeight = FontHelper::large + FontHelper::medium + 22.0f;
        const float middleGap = juce::jmax(36.0f, content.getWidth() * 0.16f);
        const float bottomGroupHeight = nameRowHeight + interRowGap + valueRowHeight;

        const float targetTopGroupCenterY = content.getCentreY();
        const float stackTopY = targetTopGroupCenterY - (topGroupHeight * 0.5f);

        auto topGroupArea = juce::Rectangle<float>(content.getX(), stackTopY, content.getWidth(), topGroupHeight);
        auto bottomGroupArea = juce::Rectangle<float>(content.getX(),
                                                      stackTopY + topGroupHeight + middleGap,
                                                      content.getWidth(),
                                                      bottomGroupHeight);

        auto brandArea = topGroupArea.removeFromTop(FontHelper::large + 6.0f);
        topGroupArea.removeFromTop(6.0f);
        auto pluginArea = topGroupArea;

        if (g.clipRegionIntersects(brandArea.getSmallestIntegerContainer())) {
            g.setColour(getBrandColour());
            g.setFont(juce::Font(fontOptions(FontHelper::large)));
            g.drawFittedText(brandText, brandArea.toNearestInt(), juce::Justification::centred, 1);
        }

        if (g.clipRegionIntersects(pluginArea.getSmallestIntegerContainer())) {
            g.setColour(subTextColour);
            auto pluginNameFont = juce::Font(fontOptions(FontHelper::medium, pluginNameBold));
            g.setFont(pluginNameFont);
            g.drawFittedText(pluginName, pluginArea.toNearestInt(), juce::Justification::centred, 1);
        }

        auto paramArea = bottomGroupArea;

        auto paramNameArea = paramArea.removeFromTop(nameRowHeight);
        paramArea.removeFromTop(interRowGap);
        auto paramValueArea = paramArea.removeFromTop(valueRowHeight);
        const auto valueContentArea = helpText.isEmpty()
                                          ? paramValueArea
                                          : paramValueArea.withHeight(juce::jmax(64.0f, content.getWidth() * 0.34f));
        valueRepaintBounds = valueContentArea.getSmallestIntegerContainer().expanded(1);

        if (g.clipRegionIntersects(paramNameArea.getSmallestIntegerContainer())) {
            g.setColour(textColour);
            auto paramNameFont = juce::Font(fontOptions(FontHelper::small));
            g.setFont(paramNameFont);
            g.drawFittedText(helpTitle.isEmpty() ? activeParameterName : helpTitle,
                             paramNameArea.toNearestInt(),
                             juce::Justification::centred,
                             1);
        }

        if (g.clipRegionIntersects(valueContentArea.getSmallestIntegerContainer())) {
            g.setColour(textColour);
            if (helpText.isNotEmpty()) {
                auto helpFont = juce::Font(fontOptions(FontHelper::small));
                g.setFont(helpFont);
                g.drawFittedText(helpText, valueContentArea.toNearestInt(), juce::Justification::centredTop, 5, 0.85f);
            } else {
                g.setFont(FontHelper::monoFont(FontHelper::small));
                g.drawFittedText(activeParameterValue, paramValueArea.toNearestInt(), juce::Justification::centred, 1);
            }
        }
    }

    void resized() override { valueRepaintBounds = {}; }

    void setHelpText(const juce::String& text, const juce::String& title = {}) {
        const auto resolvedTitle = title.isEmpty() ? juce::String{} : toSpacedLetters(title, true);
        if (helpText == text && helpTitle == resolvedTitle)
            return;
        helpText = text;
        helpTitle = resolvedTitle;
        valueRepaintBounds = {};
        repaint();
    }

    juce::Colour getBrandColour() const noexcept { return textColour; }

    void setBrandText(const juce::String& newBrandText) {
        const auto spaced = toSpacedLetters(newBrandText, true);
        if (brandText == spaced)
            return;
        brandText = spaced;
        repaint();
    }

    void setPluginName(const juce::String& newPluginName) {
        const auto spaced = toSpacedLetters(newPluginName, true);
        const bool useBold = newPluginName.toUpperCase().removeCharacters(" -_") == "HEXAAMP";
        if (pluginName == spaced && pluginNameBold == useBold)
            return;
        pluginName = spaced;
        pluginNameBold = useBold;
        repaint();
    }

    void setActiveParameter(const juce::String& paramName, const juce::String& valueText) {
        const auto resolvedName =
            paramName == lastParameterName
                ? activeParameterName
                : (paramName.trim().isNotEmpty() ? toSpacedLetters(paramName, true) : juce::String("P A R A M"));
        const auto resolvedValue = valueText.trim().isNotEmpty() ? valueText : juce::String("--");

        if (activeParameterName == resolvedName && activeParameterValue == resolvedValue)
            return;

        const bool nameChanged = activeParameterName != resolvedName;
        lastParameterName = paramName;
        activeParameterName = resolvedName;
        activeParameterValue = resolvedValue;
        if (nameChanged || valueRepaintBounds.isEmpty())
            repaint();
        else
            repaint(valueRepaintBounds);
    }

    void clearActiveParameter() {
        lastParameterName.clear();
        activeParameterName = defaultParameterName;
        activeParameterValue = defaultParameterValue;
        repaint();
    }

    void setPalette(juce::Colour newTextColour, juce::Colour newSubTextColour, juce::Colour newOutlineColour) {
        textColour = newTextColour.withAlpha(1.0f);
        subTextColour = newSubTextColour.withAlpha(1.0f);
        outlineColour = newOutlineColour.withAlpha(1.0f);
        repaint();
    }

  private:
    juce::FontOptions fontOptions(float height, bool useBold = false) const {
        const auto& typeface = useBold ? boldTypeface : regularTypeface;
        const auto& fallbackTypeface = useBold ? FontHelper::monoBold() : FontHelper::monoRegular();
        return juce::FontOptions(typeface != nullptr ? typeface : fallbackTypeface).withHeight(height);
    }

    juce::Typeface::Ptr regularTypeface;
    juce::Typeface::Ptr boldTypeface;
    juce::Rectangle<int> valueRepaintBounds;
    juce::String lastParameterName;
    juce::String helpText;
    juce::String helpTitle;

    static juce::String toSpacedLetters(const juce::String& source, bool uppercase) {
        juce::String text = source.trim();
        if (uppercase)
            text = text.toUpperCase();

        juce::String compact;
        for (int i = 0; i < text.length(); ++i) {
            const juce::juce_wchar c = text[i];
            if (!juce::CharacterFunctions::isWhitespace(c))
                compact << juce::String::charToString(c);
        }

        juce::String spaced;
        for (int i = 0; i < compact.length(); ++i) {
            if (i > 0)
                spaced << " ";
            spaced << juce::String::charToString(compact[i]);
        }

        return spaced;
    }

    juce::String brandText = "J O N S S O N I C";
    juce::String pluginName = "PLUGIN";
    bool pluginNameBold = false;

    const juce::String defaultParameterName = "PARAM";
    const juce::String defaultParameterValue = "--";
    juce::String activeParameterName = defaultParameterName;
    juce::String activeParameterValue = defaultParameterValue;

    juce::Colour textColour = juce::Colours::white;
    juce::Colour subTextColour = juce::Colours::white;
    juce::Colour outlineColour = juce::Colours::white;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PolygonCentralDisplay)
};

} // namespace jnsc::juce_interface
