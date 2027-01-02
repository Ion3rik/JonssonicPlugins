// Jonssonic Plugin Framework
// Multi-mode polygon GUI owner
// SPDX-License-Identifier: MIT

#pragma once

#include "PolygonPanel.h"
#include "../FontHelper.h"
#include <stdexcept>
#include <utils/ResourceUtils.h>

namespace jnsc::juce_interface {

class PolygonGui : public juce::Component {
  public:
    struct ModeDefinition {
        juce::String name;
        std::vector<juce::String> parameterIDs;
        std::vector<juce::String> randomizableParameterIDs;
        std::vector<juce::String> backPanelParameterIDs;
    };

    std::function<void()> onRandomize;
    std::function<void()> onVersionDoubleClick;
    std::function<void()> onThemeChanged;

    PolygonGui(juce::AudioProcessorValueTreeState& apvts,
               juce::String pluginName,
               juce::String brandText,
               juce::String versionText,
               juce::String selectorParameterID,
               std::vector<ModeDefinition> tabDefinitions)
        : tabDefinitions(std::move(tabDefinitions)), versionText(std::move(versionText)) {
        if (this->tabDefinitions.empty())
            throw std::invalid_argument("PolygonGui requires at least one mode");

        auto* selector = dynamic_cast<juce::RangedAudioParameter*>(apvts.getParameter(selectorParameterID));
        if (selector == nullptr ||
            selector->getAllValueStrings().size() != static_cast<int>(this->tabDefinitions.size()))
            throw std::invalid_argument("PolygonGui selector choices must match the mode definitions");

        for (size_t i = 0; i < this->tabDefinitions.size(); ++i) {
            const auto& definition = this->tabDefinitions[i];
            auto panel = std::make_unique<PolygonPanel>(apvts,
                                                        pluginName,
                                                        brandText,
                                                        juce::String{},
                                                        definition.parameterIDs,
                                                        definition.backPanelParameterIDs);
            addAndMakeVisible(*panel);
            panels.push_back(std::move(panel));

            auto button = std::make_unique<TabButton>(definition.name);
            auto* buttonPtr = button.get();
            buttonPtr->setButtonText(definition.name.toUpperCase());
            buttonPtr->onClick = [this, selector, i] {
                setActiveTab(static_cast<int>(i));
                if (selectorAttachment != nullptr)
                    selectorAttachment->setValueAsCompleteGesture(selector->convertTo0to1(static_cast<float>(i)));
            };
            addAndMakeVisible(*buttonPtr);
            tabButtons.push_back(std::move(button));
        }

        for (size_t i = 0; i < tabButtons.size(); ++i)
            addFooterHelp(*tabButtons[i], "Mode", "Switch to " + this->tabDefinitions[i].name + " mode.");

        auto* selectorPtr = selector;
        selectorAttachment = std::make_unique<juce::ParameterAttachment>(
            *selector,
            [this, selectorPtr](float value) {
                setActiveTab(static_cast<int>(std::lround(selectorPtr->convertFrom0to1(value))));
            },
            nullptr);
        selectorAttachment->sendInitialUpdate();

        versionLabel.setText(this->versionText, juce::dontSendNotification);
        versionLabel.setFont(FontHelper::font(FontHelper::tiny));
        versionLabel.setJustificationType(juce::Justification::centredRight);
        versionLabel.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(versionLabel);
        versionHotspot.onDoubleClick = [this] {
            setBackPanelVisible(!backPanelVisible);
            if (onVersionDoubleClick)
                onVersionDoubleClick();
        };
        addAndMakeVisible(versionHotspot);

        logoDisplay.loadLogo();
        addAndMakeVisible(logoDisplay);

        randomizeButton.setTooltip("Randomize the current mode's main controls");
        randomizeButton.onClick = [this, &apvts] { randomizeActiveMode(apvts); };
        paletteButton.onClick = [this] { cyclePalette(); };
        paletteButton.onPopup = [this] { showPalettePopup(); };
        themeButton.onClick = [this] {
            darkMode = !darkMode;
            applyTheme();
            if (onThemeChanged)
                onThemeChanged();
        };
        addAndMakeVisible(randomizeButton);
        addAndMakeVisible(paletteButton);
        addAndMakeVisible(themeButton);
        applyTheme();

        addFooterHelp(randomizeButton, "Randomize", "Randomize the current mode's main controls. Level stays fixed.");
        addFooterHelp(paletteButton, "Palette", "Click to cycle colors. Right-click to open the color picker.");
        addFooterHelp(themeButton, "Appearance", "Toggle between dark and light modes.");
    }

    ~PolygonGui() override {
        if (palettePopup != nullptr) {
            palettePopup->dismiss();
            palettePopup = nullptr;
        }
    }

    void setMonochrome(bool newDarkMode, juce::Colour newPaletteColour = juce::Colours::white) {
        darkMode = newDarkMode;
        selectedColour = newPaletteColour;
        applyTheme();
    }

    void addFooterHelp(juce::Component& component, juce::String title, juce::String text) {
        for (auto& panel : panels)
            panel->addFooterHelp(component, title, text);
    }

    PolygonCentralDisplay& getCentralDisplay() noexcept {
        return panels[static_cast<size_t>(activeTab)]->getCentralDisplay();
    }

    juce::Colour getBackgroundColour() const noexcept { return darkMode ? juce::Colours::black : selectedColour; }
    juce::Colour getInkColour() const noexcept { return darkMode ? selectedColour : juce::Colours::black; }

    void setParameterPagesVisible(bool visible) {
        for (size_t i = 0; i < panels.size(); ++i)
            panels[i]->setVisible(visible && static_cast<int>(i) == activeTab);
    }

    void setBrandingVisible(bool visible) { logoDisplay.setVisible(visible); }

    void setBackPanelVisible(bool visible) {
        backPanelVisible = visible;
        if (activeTab >= 0 && activeTab < static_cast<int>(panels.size()))
            panels[static_cast<size_t>(activeTab)]->setBackPanelVisible(visible);
        logoDisplay.setVisible(!visible);
        for (auto& button : tabButtons)
            button->setVisible(!visible);
        randomizeButton.setVisible(!visible);
        paletteButton.setVisible(!visible);
        themeButton.setVisible(!visible);
    }

    void resized() override {
        for (auto& panel : panels)
            panel->setBounds(getLocalBounds());

        const auto selectorBounds = panels[static_cast<size_t>(activeTab)]->getModeSelectorBounds();
        const int modeButtonWidth = selectorBounds.getWidth() / static_cast<int>(tabButtons.size());
        for (size_t i = 0; i < tabButtons.size(); ++i) {
            const int x = selectorBounds.getX() + static_cast<int>(i) * modeButtonWidth;
            const int width = i + 1 == tabButtons.size() ? selectorBounds.getRight() - x : modeButtonWidth;
            tabButtons[i]->setBounds(x, selectorBounds.getY(), width, selectorBounds.getHeight());
            tabButtons[i]->toFront(false);
        }

        logoDisplay.setBounds(0, 0, 86, 86);
        versionLabel.setBounds(getWidth() - 112, 16, 96, 20);
        versionLabel.setColour(juce::Label::textColourId, getInkColour());
        versionHotspot.setBounds(getWidth() - 112, 16, 96, 20);
        randomizeButton.setBounds(getWidth() - 128, getHeight() - 48, 32, 32);
        paletteButton.setBounds(getWidth() - 88, getHeight() - 48, 32, 32);
        themeButton.setBounds(getWidth() - 48, getHeight() - 48, 32, 32);
    }

    void paint(juce::Graphics& g) override { g.fillAll(getBackgroundColour()); }

  private:
    void randomizeActiveMode(juce::AudioProcessorValueTreeState& apvts) {
        const auto& ids = tabDefinitions[static_cast<size_t>(activeTab)].randomizableParameterIDs;
        if (!ids.empty()) {
            juce::Random random;
            for (const auto& id : ids) {
                if (auto* parameter = apvts.getParameter(id)) {
                    parameter->beginChangeGesture();
                    parameter->setValueNotifyingHost(random.nextFloat());
                    parameter->endChangeGesture();
                }
            }
        }
        if (onRandomize)
            onRandomize();
    }

    static const std::array<juce::Colour, 12>& paletteColors() {
        static const std::array<juce::Colour, 12> colors{juce::Colours::white,
                                                         juce::Colour(0xffe08079),
                                                         juce::Colour(0xffe79d6d),
                                                         juce::Colour(0xffe1b45a),
                                                         juce::Colour(0xffe0cf67),
                                                         juce::Colour(0xffc4d16d),
                                                         juce::Colour(0xff91c17b),
                                                         juce::Colour(0xff62b99a),
                                                         juce::Colour(0xff6cbec8),
                                                         juce::Colour(0xff74abda),
                                                         juce::Colour(0xff8996d6),
                                                         juce::Colour(0xffaa82cf)};
        return colors;
    }

    class TabButton : public juce::TextButton {
      public:
        explicit TabButton(const juce::String& name) : juce::TextButton(name) {
            setClickingTogglesState(false);
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        void setInk(juce::Colour colour) {
            ink = colour;
            repaint();
        }
        void paintButton(juce::Graphics& g, bool hovered, bool down) override {
            const auto area = getLocalBounds().toFloat();
            const bool active = getToggleState();
            const auto colour = ink.withAlpha(active ? 1.0f : (hovered || down ? 0.75f : 0.42f));
            const auto text = getButtonText().toUpperCase();
            if (active) {
                const float textWidth =
                    juce::jmin(area.getWidth() * 0.72f, juce::jmax(40.0f, static_cast<float>(text.length()) * 8.4f));
                const float capsuleHeight = juce::jmin(18.0f, area.getHeight() - 4.0f);
                const auto capsule = juce::Rectangle<float>(area.getCentreX() - textWidth * 0.5f,
                                                            area.getCentreY() - capsuleHeight * 0.5f,
                                                            textWidth,
                                                            capsuleHeight);
                g.setColour(ink.withAlpha(0.9f));
                g.drawRoundedRectangle(capsule, capsuleHeight * 0.5f, 1.0f);
            }
            g.setColour(colour);
            g.setFont(juce::FontOptions(FontHelper::monoRegular()).withHeight(FontHelper::small));
            g.drawFittedText(text, area.toNearestInt(), juce::Justification::centred, 1);
        }

      private:
        juce::Colour ink = juce::Colours::white;
    };

    class UtilityButton : public juce::Button {
      public:
        enum class Icon { Dice, Palette, Theme };
        UtilityButton(const juce::String& name, Icon icon) : juce::Button(name), icon(icon) {
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        std::function<void()> onPopup;
        void setInk(juce::Colour colour) {
            ink = colour;
            repaint();
        }
        void setTheme(bool dark, juce::Colour palette) {
            darkMode = dark;
            paletteColour = palette;
            repaint();
        }
        void mouseDown(const juce::MouseEvent& event) override {
            popupPress = event.mods.isPopupMenu();
            if (popupPress) {
                if (onPopup)
                    onPopup();
            } else {
                juce::Button::mouseDown(event);
            }
        }
        void mouseUp(const juce::MouseEvent& event) override {
            if (popupPress) {
                popupPress = false;
                return;
            }
            juce::Button::mouseUp(event);
        }
        void paintButton(juce::Graphics& g, bool, bool) override {
            const auto area = getLocalBounds().toFloat().reduced(6.0f);
            g.setColour(ink);
            if (icon == Icon::Dice) {
                g.drawRoundedRectangle(area, 3.0f, 1.2f);
                for (auto p : {juce::Point<float>(0.28f, 0.25f),
                               {0.72f, 0.25f},
                               {0.28f, 0.5f},
                               {0.72f, 0.5f},
                               {0.28f, 0.75f},
                               {0.72f, 0.75f}})
                    g.fillEllipse(area.getX() + p.x * area.getWidth() - 1.3f,
                                  area.getY() + p.y * area.getHeight() - 1.3f,
                                  2.6f,
                                  2.6f);
            } else if (icon == Icon::Palette) {
                juce::Path path;
                path.startNewSubPath(area.getRight(), area.getCentreY());
                path.cubicTo(area.getRight(),
                             area.getY() - 4.0f,
                             area.getX(),
                             area.getY() - 4.0f,
                             area.getX(),
                             area.getCentreY());
                path.cubicTo(area.getX(),
                             area.getBottom() + 2.0f,
                             area.getRight(),
                             area.getBottom() + 2.0f,
                             area.getCentreX(),
                             area.getCentreY() + 3.0f);
                path.closeSubPath();
                g.strokePath(path, juce::PathStrokeType(1.2f));
                for (auto p : {juce::Point<float>(0.28f, 0.35f), {0.5f, 0.22f}, {0.72f, 0.35f}})
                    g.fillEllipse(area.getX() + p.x * area.getWidth() - 1.5f,
                                  area.getY() + p.y * area.getHeight() - 1.5f,
                                  3.0f,
                                  3.0f);
            } else {
                const auto circle = getLocalBounds().toFloat().reduced(5.0f);
                juce::Path mask;
                mask.addEllipse(circle);
                {
                    juce::Graphics::ScopedSaveState state(g);
                    g.reduceClipRegion(mask);
                    g.setColour(darkMode ? juce::Colours::black : paletteColour);
                    g.fillRect(circle);
                    g.setColour(darkMode ? paletteColour : juce::Colours::black);
                    g.fillRect(circle.withLeft(circle.getCentreX()));
                }
                g.setColour(darkMode ? paletteColour : juce::Colours::black);
                g.drawEllipse(circle, 1.0f);
            }
        }

      private:
        Icon icon;
        juce::Colour ink = juce::Colours::white;
        juce::Colour paletteColour = juce::Colours::white;
        bool darkMode = true;
        bool popupPress = false;
    };

    class LogoDisplay : public juce::Component {
      public:
        LogoDisplay() { setInterceptsMouseClicks(false, false); }
        void loadLogo() {
            auto file = getResourceFile("logos/jonssonic_logo.svg");
            auto xml = juce::XmlDocument::parse(file);
            if (xml != nullptr)
                drawable = juce::Drawable::createFromSVG(*xml);
        }
        void setInk(juce::Colour colour) {
            ink = colour;
            repaint();
        }
        void paint(juce::Graphics& g) override {
            if (drawable == nullptr || getWidth() <= 32 || getHeight() <= 32)
                return;
            if (ink != drawableInk) {
                drawable->replaceColour(drawableInk, ink);
                drawableInk = ink;
            }
            drawable->drawWithin(g,
                                 getLocalBounds().toFloat().withSizeKeepingCentre(42.0f, 42.0f),
                                 juce::RectanglePlacement::centred,
                                 1.0f);
        }

      private:
        std::unique_ptr<juce::Drawable> drawable;
        juce::Colour drawableInk = juce::Colours::black;
        juce::Colour ink = juce::Colours::white;
    };

    class VersionHotspot : public juce::Component {
      public:
        std::function<void()> onDoubleClick;
        void mouseDoubleClick(const juce::MouseEvent&) override {
            if (onDoubleClick)
                onDoubleClick();
        }
    };

    class Swatch : public juce::Button {
      public:
        Swatch(juce::Colour colour,
               juce::Colour ink,
               juce::Colour paper,
               bool selected,
               std::function<void(juce::Colour)> choose)
            : juce::Button("Palette color"), colour(colour), ink(ink), paper(paper), selected(selected),
              choose(std::move(choose)) {}
        void paintButton(juce::Graphics& g, bool, bool) override {
            const auto circle = getLocalBounds().toFloat().reduced(6.0f);
            g.setColour(colour);
            g.fillEllipse(circle);
            g.setColour(ink);
            if (colour == paper)
                g.drawEllipse(circle, 1.0f);
            if (selected)
                g.drawEllipse(circle.expanded(3.0f), 1.0f);
        }
        void clicked() override { choose(colour); }

      private:
        juce::Colour colour, ink, paper;
        bool selected;
        std::function<void(juce::Colour)> choose;
    };

    class PaletteChoices : public juce::Component {
      public:
        PaletteChoices(juce::Colour selected,
                       juce::Colour ink,
                       juce::Colour paper,
                       std::function<void(juce::Colour)> choose)
            : paper(paper) {
            const auto& colors = paletteColors();
            for (size_t i = 0; i < colors.size(); ++i) {
                auto swatch = std::make_unique<Swatch>(colors[i], ink, paper, colors[i] == selected, choose);
                swatch->setBounds(8 + static_cast<int>(i % 6) * 32, 8 + static_cast<int>(i / 6) * 32, 32, 32);
                addAndMakeVisible(*swatch);
                swatches.push_back(std::move(swatch));
            }
            setSize(208, 80);
        }
        void paint(juce::Graphics& g) override { g.fillAll(paper); }
        void setPaper(juce::Colour value) {
            paper = value;
            repaint();
        }

      private:
        juce::Colour paper = juce::Colours::black;
        std::vector<std::unique_ptr<Swatch>> swatches;
    };

    void setActiveTab(int index) {
        activeTab = juce::jlimit(0, static_cast<int>(panels.size()) - 1, index);
        for (size_t i = 0; i < panels.size(); ++i)
            panels[i]->setVisible(pagesVisible && static_cast<int>(i) == activeTab);
        panels[static_cast<size_t>(activeTab)]->setBackPanelVisible(backPanelVisible);
        for (size_t i = 0; i < tabButtons.size(); ++i)
            tabButtons[i]->setToggleState(static_cast<int>(i) == activeTab, juce::dontSendNotification);
        panels[static_cast<size_t>(activeTab)]->showFirstParameter();
        resized();
    }

    void cyclePalette() {
        const auto& colors = paletteColors();
        size_t index = 0;
        for (size_t i = 0; i < colors.size(); ++i)
            if (colors[i] == selectedColour)
                index = i;
        selectedColour = colors[(index + 1) % colors.size()];
        applyTheme();
        if (onThemeChanged)
            onThemeChanged();
    }

    void showPalettePopup() {
        auto safe = juce::Component::SafePointer<PolygonGui>(this);
        auto choices = std::make_unique<PaletteChoices>(selectedColour,
                                                        getInkColour(),
                                                        getBackgroundColour(),
                                                        [safe](juce::Colour colour) {
                                                            if (safe != nullptr) {
                                                                safe->selectedColour = colour;
                                                                safe->applyTheme();
                                                                if (safe->onThemeChanged)
                                                                    safe->onThemeChanged();
                                                            }
                                                        });
        palettePopup = &juce::CallOutBox::launchAsynchronously(std::move(choices), paletteButton.getBounds(), this);
    }

    void applyTheme() {
        const auto ink = getInkColour();
        for (auto& panel : panels)
            panel->setMonochrome(darkMode, selectedColour);
        for (auto& button : tabButtons)
            button->setInk(ink);
        randomizeButton.setInk(ink);
        paletteButton.setInk(ink);
        themeButton.setInk(ink);
        themeButton.setTheme(darkMode, selectedColour);
        versionLabel.setColour(juce::Label::textColourId, ink);
        logoDisplay.setInk(ink);
        repaint();
    }

    std::vector<ModeDefinition> tabDefinitions;
    std::vector<std::unique_ptr<PolygonPanel>> panels;
    std::vector<std::unique_ptr<TabButton>> tabButtons;
    std::unique_ptr<juce::ParameterAttachment> selectorAttachment;
    juce::Label versionLabel;
    VersionHotspot versionHotspot;
    LogoDisplay logoDisplay;
    UtilityButton randomizeButton{"Randomize controls", UtilityButton::Icon::Dice};
    UtilityButton paletteButton{"Choose palette", UtilityButton::Icon::Palette};
    UtilityButton themeButton{"Switch theme", UtilityButton::Icon::Theme};
    juce::Component::SafePointer<juce::CallOutBox> palettePopup;
    juce::String versionText;
    juce::Colour selectedColour = juce::Colours::white;
    int activeTab = 0;
    bool darkMode = true;
    bool pagesVisible = true;
    bool backPanelVisible = false;
};

} // namespace jnsc::juce_interface
