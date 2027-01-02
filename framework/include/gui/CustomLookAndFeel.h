// Jonssonic Plugin Framework
// Jonssonic Custom LookAndFeel
// SPDX-License-Identifier: MIT

#pragma once
#include "../utils/ResourceUtils.h"
#include "ControlPanelConfig.h"
#include "FontHelper.h"
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace jnsc::juce_interface {
class CustomLookAndFeel : public juce::LookAndFeel_V4 {
  public:
    /**
     * @brief Constructor
     * @param config Pointer to ControlPanelConfig for accessing configuration settings
     */
    CustomLookAndFeel(const ControlPanelConfig* config) {
        // save pointer to config
        this->config = config;

        // Load the default knob strip from the plugin bundle's Resources folder at runtime
        juce::File knobFile = getResourceFile("knobs/JonssonicRotarySlider.png");
        if (knobFile.existsAsFile()) {
            knobStrip = juce::ImageFileFormat::loadFrom(knobFile);
        }
        numFrames = knobStrip.isValid() ? knobStrip.getHeight() / knobStrip.getWidth() : 0;

        // Load the logo from the plugin bundle's Resources folder at runtime
        juce::File logoFile = getResourceFile("logos/jonssonic_logo.svg");
        if (logoFile.existsAsFile()) {
            logo = juce::Drawable::createFromSVGFile(logoFile);
            if (logo != nullptr)
                logo->replaceColour(juce::Colours::black, juce::Colours::white);
        }
    }

    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override {
        return configuredFont(std::max(14.0f, buttonHeight * 0.55f), juce::Font::plain);
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override {
        return configuredFont(15.0f, juce::Font::plain);
    }

    juce::Label* createSliderTextBox(juce::Slider& slider) override {
        auto* textBox = juce::LookAndFeel_V4::createSliderTextBox(slider);
        textBox->setFont(FontHelper::monoFont(FontHelper::small));
        textBox->setJustificationType(juce::Justification::centred);
        return textBox;
    }

    juce::Font getPopupMenuFont() override {
        return configuredFont(15.0f, juce::Font::plain);
    }

    /**
     * @brief Generates the main background with gradient and noise overlay.
     * Caches the generated background for efficient redrawing.
     * @param width Width of the area to draw.
     * @param height Height of the area to draw.
     * @note Call this method when the component is resized to regenerate the background.
     */
    void generateMainBackground(int width, int height) {
        if (width <= 0 || height <= 0)
            return;
        cachedBackground = juce::Image(juce::Image::ARGB, width, height, true);
        juce::Graphics g(cachedBackground);
        // Main diagonal gradient using base colour from config (or fallback)
        juce::Colour base = config ? config->gradientBaseColour : juce::Colours::darkgrey;
        juce::Colour base2 = base.darker(0.3f);
        juce::ColourGradient grad(base, 0, 0, base2, width, height, false);
        g.setGradientFill(grad);
        g.fillRect(juce::Rectangle<float>(0.0f, 0.0f, (float)width, (float)height));

        // Noise overlay (simple random dots)
        juce::Image noise(juce::Image::ARGB, width, height, true);
        juce::Graphics ng(noise);
        juce::Random rng;
        for (int i = 0; i < width * height / 8; ++i) {
            float alpha = 0.04f + 0.04f * rng.nextFloat();
            juce::Colour c = juce::Colour(0xffffffff).withAlpha(alpha);
            int nx = rng.nextInt(width);
            int ny = rng.nextInt(height);
            ng.setColour(c);
            ng.fillRect(nx, ny, 1, 1);
        }
        g.setOpacity(0.20f);
        g.drawImageAt(noise, 0, 0);
        g.setOpacity(1.0f);

        drawLogo(g, width, height);
    }

    /**
     * @brief Draws the cached main background onto the provided Graphics context.
     * @param g Graphics context to draw onto.
     * @note Call this from the JUCE component's paint() method.
     */
    void drawCachedMainBackground(juce::Graphics& g) {
        if (!cachedBackground.isValid())
            return;
        g.drawImageAt(cachedBackground, 0, 0);
    }

    /**
     * @brief Custom drawing for rotary sliders using a knob strip image.
     * @param g Graphics context
     * @param x X position of the slider
     * @param y Y position of the slider
     * @param width Width of the slider
     * @param height Height of the slider
     * @param sliderPosProportional Proportional position of the slider (0.0 to 1.0)
     * @param rotaryStartAngle Start angle for the rotary slider
     * @param rotaryEndAngle End angle for the rotary slider
     * @param slider Reference to the slider being drawn
     */
    void drawRotarySlider(juce::Graphics& g,
                          int x,
                          int y,
                          int width,
                          int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override {
        if (knobStrip.isValid() && numFrames > 0) {
            const int frameSize = knobStrip.getWidth();
            const int frame =
                juce::jlimit(0, numFrames - 1, static_cast<int>(std::round(sliderPosProportional * (numFrames - 1))));
            const float scale = 1.0f;
            const int baseSize = std::min(width, height);
            const int size = static_cast<int>(baseSize * scale);
            const int cx = x + (width - size) / 2;
            const int cy = y + (height - size) / 2;
            g.drawImage(knobStrip,
                        cx,
                        cy,
                        size,
                        size, // dest: centered square, scaled
                        0,
                        frame * frameSize,
                        frameSize,
                        frameSize // source
            );
        } else {
            // fallback: default rotary
            juce::LookAndFeel_V4::drawRotarySlider(g,
                                                   x,
                                                   y,
                                                   width,
                                                   height,
                                                   sliderPosProportional,
                                                   rotaryStartAngle,
                                                   rotaryEndAngle,
                                                   slider);
        }
    }

    /**
     * @brief Custom drawing for labels with rounded corners and custom styling.
     * @param g Graphics context
     * @param label Label to draw
     */
    void drawLabel(juce::Graphics& g, juce::Label& label) override {
        auto& lf = getDefaultLookAndFeel();
        auto text = label.getText();
        auto area = label.getLocalBounds().toFloat();

        // Background
        g.setColour(label.findColour(juce::Label::backgroundColourId));
        g.fillRoundedRectangle(area, 6.0f); // <-- rounded corners

        // Border
        g.setColour(label.findColour(juce::Label::outlineColourId));
        g.drawRoundedRectangle(area, 6.0f, 1.0f);

        // Text with font from label's property (set by ControlPanel)
        g.setColour(label.findColour(juce::Label::textColourId));
        g.setFont(label.getFont());
        g.drawFittedText(text, label.getLocalBounds(), label.getJustificationType(), 1);
    }

    /**
     * @brief Sets a custom knob strip image for rotary sliders.
     * @param image Image containing the knob strip (vertical frames).
     */
    void setKnobStrip(const juce::Image& image) {
        knobStrip = image;
        numFrames = knobStrip.isValid() ? knobStrip.getHeight() / knobStrip.getWidth() : 0;
    }

  private:
    void drawLogo(juce::Graphics& g, int width, int height) {
        if (logo == nullptr || config == nullptr)
            return;

        const int logoHeight = static_cast<int>(config->logoHeight);
        const int logoWidth = logoHeight;
        int logoX = config->logoMarginX;
        int logoY = config->logoMarginY;

        switch (config->logoHorizontalPlacement) {
        case ControlPanelConfig::HorizontalPlacement::Left:
            break;
        case ControlPanelConfig::HorizontalPlacement::Center:
            logoX = (width - logoWidth) / 2 + config->logoMarginX;
            break;
        case ControlPanelConfig::HorizontalPlacement::Right:
            logoX = width - logoWidth - config->logoMarginX;
            break;
        }

        switch (config->logoVerticalPlacement) {
        case ControlPanelConfig::VerticalPlacement::Top:
            break;
        case ControlPanelConfig::VerticalPlacement::Center:
            logoY = (height - logoHeight) / 2 + config->logoMarginY;
            break;
        case ControlPanelConfig::VerticalPlacement::Bottom:
            logoY = height - logoHeight - config->logoMarginY;
            break;
        }

        const juce::Rectangle<float> logoBounds(static_cast<float>(logoX), static_cast<float>(logoY),
                                                 static_cast<float>(logoWidth), static_cast<float>(logoHeight));
        logo->drawWithin(g, logoBounds, juce::RectanglePlacement::centred, 1.0f);
    }

        juce::Font configuredFont(float height, int style) const {
                return FontHelper::font(height, config != nullptr ? config->fontName : juce::String(), style);
        }

    const ControlPanelConfig* config = nullptr;
    juce::Image knobStrip;
    int numFrames = 0;
    std::unique_ptr<juce::Drawable> logo;
    juce::Image cachedBackground;
};
} // namespace jnsc::juce_interface