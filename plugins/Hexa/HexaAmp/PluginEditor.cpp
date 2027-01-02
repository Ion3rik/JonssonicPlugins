#include "PluginEditor.h"
#include "ParamsBass.h"
#include "ParamsGuitar.h"
#include "ParamsIDs.h"
#include <parameters/ParameterIdUtils.h>

namespace {
using jnsc::juce_interface::idToString;
using ID = HexaAmpParamID;

std::vector<juce::String> strings(const std::vector<ID>& ids) {
    std::vector<juce::String> result;
    result.reserve(ids.size());
    for (const auto id : ids)
        result.push_back(idToString(id));
    return result;
}

std::vector<jnsc::juce_interface::PolygonGui::ModeDefinition> makeModes() {
    using Mode = jnsc::juce_interface::PolygonGui::ModeDefinition;
    const auto guitarParams = hexa_amp_params::guitar::polygonParameterIDs();
    const auto bassParams = hexa_amp_params::bass::polygonParameterIDs();
    auto guitarRandom =
        std::vector<ID>{ID::GuitarDrive, ID::GuitarBite, ID::GuitarSquish, ID::GuitarColor, ID::GuitarTilt};
    auto bassRandom = std::vector<ID>{ID::BassDrive, ID::BassBite, ID::BassSquish, ID::BassColor, ID::BassTilt};
    return {Mode{"Guitar",
                 strings(guitarParams),
                 strings(guitarRandom),
                 strings(hexa_amp_params::guitar::trimParameterIDs())},
            Mode{"Bass", strings(bassParams), strings(bassRandom), strings(hexa_amp_params::bass::trimParameterIDs())}};
}
} // namespace

HexaAmpAudioProcessorEditor::HexaAmpAudioProcessorEditor(HexaAmpAudioProcessor& processor)
    : AudioProcessorEditor(processor), audioProcessor(processor),
      polygonGui(audioProcessor.getAPVTS(),
                 "HEXA-AMP",
                 "J O N S S O N I C",
                 juce::String("v") + JucePlugin_VersionString,
                 idToString(ID::AmpMode),
                 makeModes()) {
    setOpaque(true);
    addAndMakeVisible(polygonGui);
    setSize(512, 512);
}

void HexaAmpAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(polygonGui.getBackgroundColour());
}

void HexaAmpAudioProcessorEditor::resized() {
    polygonGui.setBounds(getLocalBounds());
}
