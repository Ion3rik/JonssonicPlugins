// Jonssonic Plugin Framework
// Polygon panel for APVTS parameters
// SPDX-License-Identifier: MIT

#pragma once

#include "PolygonCentralDisplay.h"
#include "../FontHelper.h"
#include "PolygonSegmentSlider.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <stdexcept>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <parameters/ParameterTooltip.h>

namespace jnsc::juce_interface {

/**
 * @brief Polygon-based parameter panel.
 *
 * Creates one PolygonSegmentSlider per APVTS ranged parameter and places each
 * slider as an edge in a regular polygon. The center display shows the brand,
 * plugin name, and the last interacted parameter value.
 */
class PolygonPanel : public juce::Component, private juce::Timer {
  public:
    PolygonPanel(juce::AudioProcessorValueTreeState& newApvts,
                 juce::String newPluginName,
                 juce::String newBrandText = "J O N S S O N I C",
                 juce::String newVersionText = {},
                 std::vector<juce::String> visibleParameterIDs = {},
                 std::vector<juce::String> backPanelParameterIDs = {})
        : apvts(newApvts), versionText(std::move(newVersionText)),
          visibleParameterIDs(std::move(visibleParameterIDs)),
          backPanelParameterIDs(std::move(backPanelParameterIDs)) {
        centralDisplay.setPluginName(newPluginName);
        centralDisplay.setBrandText(newBrandText);
        addAndMakeVisible(centralDisplay);
        buildControls();
        buildBackPanel();
    }

    ~PolygonPanel() override { stopTimer(); }

    void setTypefaces(juce::Typeface::Ptr regular, juce::Typeface::Ptr bold) {
        regularTypeface = regular;
        centralDisplay.setTypefaces(std::move(regular), std::move(bold));
        for (auto& label : ownedLabels)
            label->setFont(juce::Font(fontOptions(FontHelper::small)));
        layoutControls();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        if (versionText.isEmpty())
            return;

        g.setColour(centralDisplay.getBrandColour());
        g.setFont(juce::Font(fontOptions(FontHelper::tiny)));
        g.drawText(versionText, getWidth() - 112, 16, 96, 20, juce::Justification::centredRight);
    }

    void resized() override {
        layoutControls();
        layoutBackPanel();
    }

    void setBackPanelVisible(bool visible) {
        backPanelVisible = visible;
        backPanel.setVisible(visible);
        for (auto& slider : ownedSliders)
            slider->setVisible(!visible);
        for (auto& label : ownedLabels)
            label->setVisible(!visible);
        centralDisplay.setVisible(!visible);
        layoutBackPanel();
    }

    juce::Rectangle<int> getModeSelectorBounds() const {
        auto bounds = centralDisplay.getModeSelectorBounds();
        bounds.translate(centralDisplay.getX(), centralDisplay.getY());
        return bounds;
    }

    void showFirstParameter() {
        if (!segments.empty())
            publishActiveValue(*segments.front().slider, segments.front().paramName);
        else
            centralDisplay.clearActiveParameter();
    }

    void parentHierarchyChanged() override { updateTooltipWindow(); }

    void setMonochrome(bool dark, juce::Colour light = juce::Colours::white) {
        const auto ink = dark ? light : juce::Colours::black;
        centralDisplay.setPalette(ink, ink, ink);
        for (auto& segment : segments) {
            segment.slider->setFillColour(ink);
            segment.label->setColour(juce::Label::textColourId, ink);
        }
        for (auto& label : backPanelLabels)
            label->setColour(juce::Label::textColourId, ink);
        for (auto& slider : backPanelSliders) {
            slider->setColour(juce::Slider::rotarySliderFillColourId, ink);
            slider->setColour(juce::Slider::textBoxTextColourId, ink);
            slider->setColour(juce::Slider::textBoxBackgroundColourId, dark ? juce::Colours::black : light);
            slider->setColour(juce::Slider::textBoxOutlineColourId, ink);
        }
        backPanel.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, ink);
        backPanel.getVerticalScrollBar().setColour(juce::ScrollBar::backgroundColourId,
                                                   dark ? juce::Colours::black : light);
        repaint();
    }

    void addFooterHelp(juce::Component& component, juce::String title, juce::String text) {
        footerHelp.push_back({&component, std::move(title), std::move(text)});
        startTimerHz(30);
    }

    PolygonCentralDisplay& getCentralDisplay() noexcept { return centralDisplay; }

    PolygonSegmentSlider* getSegmentForParam(const juce::String& paramID) noexcept {
        for (const auto& segment : segments) {
            if (segment.paramID == paramID)
                return segment.slider;
        }
        return nullptr;
    }

  private:
    void buildBackPanel() {
        if (backPanelParameterIDs.empty())
            return;
        addAndMakeVisible(backPanel);
        backPanel.setVisible(false);
        backPanel.setViewedComponent(&backPanelContent, false);
        backPanel.setScrollBarsShown(true, false);
        backPanel.setScrollBarThickness(10);
        for (const auto& id : backPanelParameterIDs) {
            auto* parameter = dynamic_cast<juce::RangedAudioParameter*>(apvts.getParameter(id));
            if (parameter == nullptr)
                continue;
            auto label = std::make_unique<juce::Label>();
            label->setText(parameter->getName(64), juce::dontSendNotification);
            label->setFont(FontHelper::font(FontHelper::small));
            label->setColour(juce::Label::textColourId, juce::Colours::white);
            backPanelContent.addAndMakeVisible(*label);
            backPanelLabels.push_back(std::move(label));
            auto slider = std::make_unique<juce::Slider>();
            slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            slider->setLookAndFeel(&backPanelLookAndFeel);
            slider->setTextBoxStyle(juce::Slider::TextBoxRight, false, 90, 24);
            slider->setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                        juce::MathConstants<float>::pi * 2.75f, true);
            slider->setDoubleClickReturnValue(true, parameter->convertFrom0to1(parameter->getDefaultValue()));
            const auto unit = parameter->getLabel();
            slider->setTextValueSuffix(unit.isEmpty() ? juce::String{} : " " + unit);
            backPanelContent.addAndMakeVisible(*slider);
            backPanelAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, *slider));
            backPanelSliders.push_back(std::move(slider));
        }
    }

    void layoutBackPanel() {
        if (backPanel.isVisible()) {
            backPanel.setBounds(getLocalBounds().reduced(24, 48));
            constexpr int rowHeight = 42;
            backPanelContent.setSize(juce::jmax(0, backPanel.getWidth() - 14),
                                    static_cast<int>(backPanelSliders.size()) * rowHeight);
            const int labelWidth = juce::jmax(120, backPanelContent.getWidth() / 2);
            for (size_t i = 0; i < backPanelSliders.size(); ++i) {
                const int y = static_cast<int>(i) * rowHeight;
                backPanelLabels[i]->setBounds(8, y, labelWidth, rowHeight);
                backPanelSliders[i]->setBounds(labelWidth + 20, y + 3,
                                               juce::jmax(160, backPanelContent.getWidth() - labelWidth - 28), 36);
            }
        }
    }

    void setSecondaryParameter(const juce::String& primaryID, const juce::String& secondaryID) {
        auto* segment = getSegmentForParam(primaryID);
        auto* parameter = apvts.getParameter(secondaryID);
        if (segment == nullptr || parameter == nullptr)
            return;
        auto& slider = segment->addSecondarySlider();
        const auto secondaryName = parameter->getName(64);
        const auto secondaryTooltip = getParameterTooltip(*parameter);
        slider.setName(secondaryName);
        slider.setTooltip(secondaryTooltip);
        slider.setDoubleClickReturnValue(true, parameter->convertFrom0to1(parameter->getDefaultValue()));
        slider.setTextValueSuffix(" " + parameter->getLabel());
        slider.onDragStart = [this, segment, secondaryName] { publishActiveValue(*segment, secondaryName); };
        slider.onValueChange = [this, segment, secondaryName] {
            segment->repaint();
            if (activeSegment == segment)
                publishActiveValue(*segment, secondaryName);
        };
        for (auto& info : segments)
            if (info.paramID == primaryID)
                info.secondaryHelpText = secondaryTooltip;
        sliderAttachments.emplace_back(
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, secondaryID, slider));
        startTimerHz(30);
    }

    juce::FontOptions fontOptions(float height) const {
        return juce::FontOptions(regularTypeface != nullptr ? regularTypeface : FontHelper::monoRegular())
            .withHeight(height);
    }

    juce::Typeface::Ptr regularTypeface;

    class BackPanelLookAndFeel : public juce::LookAndFeel_V4 {
      public:
                juce::Label* createSliderTextBox(juce::Slider& slider) override {
                        auto* textBox = juce::LookAndFeel_V4::createSliderTextBox(slider);
                        textBox->setFont(FontHelper::monoFont(FontHelper::small));
                        textBox->setJustificationType(juce::Justification::centred);
                        return textBox;
                }

        void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float,
                              float startAngle, float endAngle, juce::Slider& slider) override {
            const auto colour = slider.findColour(juce::Slider::rotarySliderFillColourId);
            const auto centre = juce::Point<float>(x + width * 0.5f, y + height * 0.5f);
            const float diameter = juce::jmin(40.0f, static_cast<float>(juce::jmin(width, height)));
            const auto body = juce::Rectangle<float>(diameter, diameter).withCentre(centre);
            g.setColour(colour);
            g.drawRoundedRectangle(body, 4.0f, 1.0f);
            g.drawEllipse(body.reduced(7.0f), 1.0f);
            juce::Graphics::ScopedSaveState state(g);
            const float position = static_cast<float>(slider.valueToProportionOfLength(slider.getValue()));
            g.addTransform(juce::AffineTransform::rotation(startAngle + position * (endAngle - startAngle),
                                                           centre.x, centre.y));
            g.fillRoundedRectangle(centre.x - 2.0f, centre.y - 9.0f, 4.0f, 18.0f, 1.0f);
            g.fillEllipse(centre.x - 1.5f, centre.y - 11.0f, 3.0f, 3.0f);
        }
    };

    class ParameterLabel : public juce::Label {
      public:
        void paint(juce::Graphics& g) override {
            g.setColour(findColour(juce::Label::textColourId));
            g.setFont(getFont());
            g.drawFittedText(getText(), getBorderSize().subtractedFrom(getLocalBounds()),
                             getJustificationType(), 1, getMinimumHorizontalScale());
        }
    };

    struct SegmentInfo {
        juce::String paramID;
        juce::String paramName;
        juce::String paramUnit;
        juce::String helpText;
        PolygonSegmentSlider* slider = nullptr;
        juce::Label* label = nullptr;
        juce::String secondaryHelpText;
    };

    juce::AudioProcessorValueTreeState& apvts;
    PolygonCentralDisplay centralDisplay;
    BackPanelLookAndFeel backPanelLookAndFeel;

    std::vector<std::unique_ptr<PolygonSegmentSlider>> ownedSliders;
    std::vector<std::unique_ptr<juce::Label>> ownedLabels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<SegmentInfo> segments;
    std::vector<juce::String> visibleParameterIDs;
    juce::String versionText;
    PolygonSegmentSlider* activeSegment = nullptr;
    struct FooterHelp {
        juce::Component::SafePointer<juce::Component> component;
        juce::String title, text;
    };
    std::vector<FooterHelp> footerHelp;
    juce::Component* helpCandidate = nullptr;
    double helpHoverStarted = 0.0;
    bool hasParameterTooltips = false;
    juce::Component::SafePointer<juce::Component> tooltipParent;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    void timerCallback() override {
        const bool secondaryActive = isShowing() && isEnabled() &&
                                     juce::ModifierKeys::getCurrentModifiersRealtime().isShiftDown();
        for (auto& segment : segments)
            segment.slider->updateSecondaryMode(secondaryActive);
        if (isShowing() && !juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown()) {
            for (const auto& help : footerHelp) {
                if (help.component != nullptr && help.component->isMouseOver(true)) {
                    if (helpCandidate != help.component.getComponent()) {
                        centralDisplay.setHelpText({});
                        helpCandidate = help.component.getComponent();
                        helpHoverStarted = juce::Time::getMillisecondCounterHiRes();
                    }
                    if (juce::Time::getMillisecondCounterHiRes() - helpHoverStarted >= 2000.0)
                        centralDisplay.setHelpText(help.text, help.title);
                    return;
                }
            }
        }
        SegmentInfo* hovered = nullptr;
        if (isShowing() && isEnabled() && isMouseOver(true) &&
            !juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown()) {
            const auto position = getMouseXYRelative();
            auto* component = getComponentAt(position);
            for (auto& segment : segments) {
                if (component == segment.slider || segment.label->getBounds().contains(position)) {
                    hovered = &segment;
                    break;
                }
            }
        }
        const auto activeHelpText = hovered == nullptr
                                        ? juce::String{}
                                        : (hovered->slider->isSecondaryActive() &&
                                                   hovered->secondaryHelpText.trim().isNotEmpty()
                                               ? hovered->secondaryHelpText
                                               : hovered->helpText);
        if (hovered == nullptr || activeHelpText.trim().isEmpty()) {
            helpCandidate = nullptr;
            centralDisplay.setHelpText({});
            return;
        }
        if (helpCandidate != hovered->slider) {
            publishActiveValue(*hovered->slider, hovered->slider->getActiveSlider().getName());
            helpCandidate = hovered->slider;
            helpHoverStarted = juce::Time::getMillisecondCounterHiRes();
        }
        if (juce::Time::getMillisecondCounterHiRes() - helpHoverStarted >= 2000.0)
            centralDisplay.setHelpText(activeHelpText);
    }

    void updateTooltipWindow() {
        if (!hasParameterTooltips || getParentComponent() == nullptr) {
            tooltipWindow.reset();
            tooltipParent = nullptr;
            return;
        }

        auto* parent = static_cast<juce::Component*>(findParentComponentOfClass<juce::AudioProcessorEditor>());
        if (parent == nullptr)
            parent = getTopLevelComponent();
        if (tooltipWindow != nullptr && tooltipParent.getComponent() == parent)
            return;
        tooltipWindow.reset();
        tooltipParent = parent;
        tooltipWindow = std::make_unique<juce::TooltipWindow>(parent, 2000);
    }

    float polygonRadiusInset = 58.0f;
    // Larger interaction height makes dragging easier without changing track thickness.
    float segmentVisualHeight = 36.0f;
    float labelWidth = 130.0f;
    float labelHeight = 24.0f;
    float labelDistance = 2.0f;
    float sideLabelLetterOffsetPx = 3.0f;
    int sideLabelLetterBaseline = 1;
    std::vector<juce::String> backPanelParameterIDs;
    juce::Viewport backPanel;
    juce::Component backPanelContent;
    std::vector<std::unique_ptr<juce::Label>> backPanelLabels;
    std::vector<std::unique_ptr<juce::Slider>> backPanelSliders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> backPanelAttachments;
    bool backPanelVisible = false;

    void buildControls() {
        hasParameterTooltips = false;
        for (const auto* parameter : apvts.processor.getParameters()) {
            if (getParameterTooltip(*parameter).trim().isNotEmpty()) {
                hasParameterTooltips = true;
                break;
            }
        }
        updateTooltipWindow();
        ownedSliders.clear();
        ownedLabels.clear();
        sliderAttachments.clear();
        segments.clear();

        removeAllChildren();
        addAndMakeVisible(centralDisplay);

        struct ParamInput {
            juce::AudioProcessorParameter* base = nullptr;
            juce::AudioProcessorParameterWithID* withID = nullptr;
            juce::RangedAudioParameter* ranged = nullptr;
        };

        std::map<int, std::vector<ParamInput>> segmentParams;
        for (auto* paramBase : apvts.processor.getParameters()) {
            auto* paramWithID = dynamic_cast<juce::AudioProcessorParameterWithID*>(paramBase);
            if (!visibleParameterIDs.empty() &&
                (paramWithID == nullptr ||
                 std::find(visibleParameterIDs.begin(), visibleParameterIDs.end(), paramWithID->paramID) ==
                     visibleParameterIDs.end()))
                continue;
            const int segment = getParameterPolygonSegment(*paramBase);
            if (segment < 0)
                continue;
            auto* rangedParam = dynamic_cast<juce::RangedAudioParameter*>(paramBase);
            if (paramWithID == nullptr || rangedParam == nullptr)
                throw std::invalid_argument("Polygon segment requires a ranged parameter");
            auto& parameters = segmentParams[segment];
            parameters.push_back({paramBase, paramWithID, rangedParam});
            if (parameters.size() > 2)
                throw std::invalid_argument("Polygon segment cannot contain more than two parameters");
        }

        for (const auto& entry : segmentParams) {
            const auto& parameters = entry.second;
            const auto& input = parameters.front();
            auto* paramBase = input.base;
            auto* paramWithID = input.withID;
            auto* rangedParam = input.ranged;

            auto slider = std::make_unique<PolygonSegmentSlider>();
            auto* sliderPtr = slider.get();
            sliderPtr->setName(paramBase->getName(64));

            const auto range = rangedParam->getNormalisableRange();
            const double interval = range.interval > 0.0f ? static_cast<double>(range.interval) : 0.0;
            sliderPtr->setRange(range.start, range.end, interval);
            sliderPtr->setDoubleClickReturnValue(true, rangedParam->convertFrom0to1(rangedParam->getDefaultValue()));
            sliderPtr->setValue(rangedParam->convertFrom0to1(rangedParam->getValue()), juce::dontSendNotification);
            sliderPtr->setTextValueSuffix(" " + rangedParam->getLabel());

            auto label = std::make_unique<ParameterLabel>();
            auto* labelPtr = label.get();
            labelPtr->setInterceptsMouseClicks(false, false);
            labelPtr->setJustificationType(juce::Justification::centred);
            labelPtr->setColour(juce::Label::textColourId, juce::Colours::white);
            labelPtr->setText(toSpacedLetters(paramBase->getName(36), true), juce::dontSendNotification);
            auto labelFont = juce::Font(fontOptions(FontHelper::small));
            labelPtr->setFont(labelFont);

            addAndMakeVisible(*sliderPtr);
            addAndMakeVisible(*labelPtr);

            const juce::String paramID = paramWithID->paramID;
            const juce::String paramName = paramBase->getName(64);
            const juce::String paramUnit = rangedParam->getLabel();

            sliderPtr->onDragStart = [this, sliderPtr, paramName] { publishActiveValue(*sliderPtr, paramName); };

            sliderPtr->onValueChange = [this, sliderPtr, paramName] {
                if (activeSegment == sliderPtr)
                    publishActiveValue(*sliderPtr, paramName);
            };

            sliderPtr->onHover = [this, sliderPtr] {
                publishActiveValue(*sliderPtr, sliderPtr->getActiveSlider().getName());
            };
            sliderPtr->onSecondaryModeChange = [this, sliderPtr] {
                if (activeSegment == sliderPtr)
                    publishActiveValue(*sliderPtr, sliderPtr->getActiveSlider().getName());
            };

            sliderAttachments.emplace_back(
                std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramID, *sliderPtr));

            segments.push_back({paramID, paramName, paramUnit, getParameterTooltip(*paramBase), sliderPtr, labelPtr});
            ownedSliders.push_back(std::move(slider));
            ownedLabels.push_back(std::move(label));
            if (parameters.size() == 2)
                setSecondaryParameter(paramID, parameters[1].withID->paramID);
        }

        if (!segments.empty())
            publishActiveValue(*segments.front().slider, segments.front().paramName);
        if (!segments.empty())
            startTimerHz(30);
        else
            stopTimer();
    }

    void layoutControls() {
        const auto bounds = getLocalBounds().toFloat();
        if (bounds.getWidth() < 10.0f || bounds.getHeight() < 10.0f)
            return;

        const auto center = bounds.getCentre();
        const float outerRadius =
            juce::jmax(40.0f, juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f - polygonRadiusInset);

        const int numSegments = static_cast<int>(segments.size());
        if (numSegments == 0) {
            centralDisplay.setBounds(bounds.toNearestInt());
            return;
        }

        std::vector<juce::Point<float>> vertices;
        vertices.reserve(static_cast<size_t>(numSegments));

        const float angleStep = juce::MathConstants<float>::twoPi / static_cast<float>(numSegments);
        // Offset by half a step so the first edge midpoint sits at top center.
        const float startAngle = -juce::MathConstants<float>::halfPi - (angleStep * 0.5f);

        for (int i = 0; i < numSegments; ++i) {
            const float angle = startAngle + angleStep * static_cast<float>(i);
            vertices.emplace_back(center.x + std::cos(angle) * outerRadius, center.y + std::sin(angle) * outerRadius);
        }

        for (int i = 0; i < numSegments; ++i) {
            auto& segment = segments[static_cast<size_t>(i)];
            if (segment.slider == nullptr || segment.label == nullptr)
                continue;

            const auto a = vertices[static_cast<size_t>(i)];
            const auto b = vertices[static_cast<size_t>((i + 1) % numSegments)];
            const auto mid = (a + b) * 0.5f;

            const float dx = b.x - a.x;
            const float dy = b.y - a.y;
            const float edgeLength = juce::jmax(24.0f, std::sqrt(dx * dx + dy * dy));
            const float edgeAngle = std::atan2(dy, dx);

            // Preserve the track length and interaction padding.
            const int sliderWidth = static_cast<int>(edgeLength) + 2 * PolygonSegmentSlider::endPadding;
            const float sliderCentreX = static_cast<float>(sliderWidth) * 0.5f;
            segment.slider->setBounds(0, 0, sliderWidth, static_cast<int>(segmentVisualHeight));
            segment.slider->setTransform(
                juce::AffineTransform::rotation(edgeAngle, sliderCentreX, segmentVisualHeight * 0.5f)
                    .translated(mid.x - sliderCentreX, mid.y - segmentVisualHeight * 0.5f));

            auto normal = mid - center;
            const auto normalLength = normal.getDistanceFromOrigin();
            if (normalLength > 0.001f)
                normal = normal / normalLength;
            else
                normal = {0.0f, -1.0f};

            // Keep a uniform center-based spacing, then add side-only extra
            // offset for longer labels to avoid side overlap.
            const bool isSideSegment = std::abs(normal.x) > std::abs(normal.y);
            const float supportExtent = labelHeight * 0.5f;
            const int letterCount = countNonWhitespaceChars(segment.label->getText());
            const int extraLetters = juce::jmax(0, letterCount - sideLabelLetterBaseline);
            const float sideLetterOffset =
                isSideSegment ? (static_cast<float>(extraLetters) * sideLabelLetterOffsetPx) : 0.0f;
            const float sliderHalfThickness = segmentVisualHeight * 0.5f;
            const float outwardOffset = sliderHalfThickness + supportExtent + labelDistance + sideLetterOffset;

            const auto labelCenter = mid + normal * outwardOffset;

            segment.label->setBounds(juce::Rectangle<int>(static_cast<int>(labelCenter.x - labelWidth * 0.5f),
                                                          static_cast<int>(labelCenter.y - labelHeight * 0.5f),
                                                          static_cast<int>(labelWidth),
                                                          static_cast<int>(labelHeight)));
        }

        const float centralDiameter = juce::jmax(140.0f, outerRadius * 1.12f);
        centralDisplay.setBounds(static_cast<int>(center.x - centralDiameter * 0.5f),
                                 0,
                                 static_cast<int>(centralDiameter),
                                 getHeight());
        centralDisplay.toBack();
    }

    void publishActiveValue(juce::Slider& slider, const juce::String& paramName) {
        if (!isEnabled())
            return;
        helpCandidate = nullptr;
        centralDisplay.setHelpText({});
        auto* segment = dynamic_cast<PolygonSegmentSlider*>(&slider);
        auto& valueSlider = segment != nullptr ? segment->getActiveSlider() : slider;
        const double value = valueSlider.getValue();
        juce::String valueText(static_cast<int>(std::round(value)));

        const auto suffix = valueSlider.getTextValueSuffix().trim();
        if (suffix.isNotEmpty())
            valueText << " " << suffix;

        setActiveSegment(dynamic_cast<PolygonSegmentSlider*>(&slider));
        centralDisplay.setActiveParameter(paramName, valueText);
    }

    void setActiveSegment(PolygonSegmentSlider* slider) {
        if (activeSegment == slider)
            return;
        activeSegment = slider;


    }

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

    static int countNonWhitespaceChars(const juce::String& text) {
        int count = 0;
        for (int i = 0; i < text.length(); ++i) {
            if (!juce::CharacterFunctions::isWhitespace(text[i]))
                ++count;
        }
        return count;
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PolygonPanel)
};

} // namespace jnsc::juce_interface
