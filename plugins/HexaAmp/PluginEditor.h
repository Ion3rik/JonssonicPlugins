#pragma once

#include "PluginProcessor.h"
#include <MinimalJuceHeader.h>
#include <gui/polygon_gui/PolygonGui.h>

class HexaAmpAudioProcessorEditor : public juce::AudioProcessorEditor {
  public:
    explicit HexaAmpAudioProcessorEditor(HexaAmpAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

  private:
    HexaAmpAudioProcessor& audioProcessor;
    jnsc::juce_interface::PolygonGui polygonGui;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HexaAmpAudioProcessorEditor)
};
