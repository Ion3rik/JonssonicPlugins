#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace jnsc::juce_interface {

class ParameterPresentation {
  public:
    virtual ~ParameterPresentation() = default;
    virtual int getPolygonSegment() const = 0;
};

inline int getParameterPolygonSegment(const juce::AudioProcessorParameter& parameter) {
    if (const auto* presentation = dynamic_cast<const ParameterPresentation*>(&parameter))
        return presentation->getPolygonSegment();
    return -1;
}

} // namespace jnsc::juce_interface
