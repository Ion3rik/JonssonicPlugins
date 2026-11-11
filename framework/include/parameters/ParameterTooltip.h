#pragma once

#include "ParameterPresentation.h"
#include <utility>

namespace jnsc::juce_interface {

class ParameterTooltip {
  public:
    virtual ~ParameterTooltip() = default;
    virtual const juce::String& getTooltipText() const = 0;
};

template <typename Parameter>
class ParameterWithTooltip final : public Parameter, public ParameterTooltip, public ParameterPresentation {
  public:
    template <typename... Args>
    ParameterWithTooltip(juce::String text, int segment, Args&&... args)
        : Parameter(std::forward<Args>(args)...), tooltipText(std::move(text)), polygonSegment(segment) {}

    const juce::String& getTooltipText() const override { return tooltipText; }
    int getPolygonSegment() const override { return polygonSegment; }

  private:
    juce::String tooltipText;
    int polygonSegment = -1;
};

inline juce::String getParameterTooltip(const juce::AudioProcessorParameter& parameter) {
    if (const auto* described = dynamic_cast<const ParameterTooltip*>(&parameter))
        return described->getTooltipText();
    return {};
}

} // namespace jnsc::juce_interface
