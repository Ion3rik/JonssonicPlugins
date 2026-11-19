#pragma once

#include "ParamsIDs.h"
#include <parameters/ParameterSet.h>
#include <parameters/ParameterTypes.h>
#include <vector>

namespace hexa_amp_params::guitar {
using ID = HexaAmpParamID;

inline void addTo(jnsc::juce_interface::ParameterSet<ID>& params) {
    using namespace jnsc::juce_interface;
    // clang-format off
    params.add(FloatParam<ID>{ID::Drive, "Drive", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::Bite, "Bite", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::Squish, "Squish", 0.0f, 100.0f, 0.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::Level, "Level", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::Color, "Color", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::Tilt, "Tilt", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::PreAmpCompressorAttack, "Pre Amp Compressor Attack", 0.1f, 100.0f, 5.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::PreAmpCompressorRelease, "Pre Amp Compressor Release", 5.0f, 2000.0f, 80.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::PowerAmpCompressorAttack, "Power Amp Compressor Attack", 0.1f, 100.0f, 30.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::PowerAmpCompressorRelease, "Power Amp Compressor Release", 5.0f, 2000.0f, 250.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::MidBoostFrequency, "Bite", 500.0f, 1500.0f, 900.0f, "Hz", 0.5f, false});
    params.add(FloatParam<ID>{ID::PowerAmpShape, "Power Amp Shape", 1.5f, 5.0f, 2.0f, "", 1.0f, false});
    params.add(FloatParam<ID>{ID::PreAmpCompressorThresholdMin, "Pre Amp Compressor TH Min", -60.0f, 0.0f, -32.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::PreAmpCompressorThresholdMax, "Pre Amp Compressor TH Max", -60.0f, 0.0f, -8.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::PowerAmpCompressorThresholdMin, "Power Amp Compressor TH Min", -60.0f, 0.0f, -16.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::PowerAmpCompressorThresholdMax, "Power Amp Compressor TH Max", -60.0f, 0.0f, 0.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::PreAmpMakeup, "Pre Amp Makeup Gain Max", 0.0f, 48.0f, 14.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::PowerAmpMakeup, "Power Amp Makeup Gain Max", 0.0f, 48.0f, 14.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::TiltFrequency, "Tilt", 500.0f, 1500.0f, 800.0f, "Hz", 0.5f, false});

    params.setPolygonSegment(ID::Drive, 0);
    params.setPolygonSegment(ID::Bite, 1);
    params.setPolygonSegment(ID::MidBoostFrequency, 1);
    params.setPolygonSegment(ID::Squish, 2);
    params.setPolygonSegment(ID::Level, 3);
    params.setPolygonSegment(ID::Color, 4);
    params.setPolygonSegment(ID::Tilt, 5);
    params.setPolygonSegment(ID::TiltFrequency, 5);

    params.setTooltip(ID::Drive, "Sets the drive gain.");
    params.setTooltip(ID::Bite, "Boosts or cuts the mids before drive.");
    params.setTooltip(ID::Squish, "Controls compression amount.");
    params.setTooltip(ID::Level, "Sets output volume.");
    params.setTooltip(ID::Color, "Morphs a cabinet filter from dark to bright.");
    params.setTooltip(ID::TiltFrequency, "Sets the pre-tilt EQ pivot frequency.");
    params.setTooltip(ID::Tilt, "Tilts the pre-tilt EQ from dark to bright.");
}
// clang-format on

inline std::vector<ID> polygonParameterIDs() {
    return {ID::Drive, ID::Bite, ID::MidBoostFrequency, ID::Squish, ID::Level, ID::Color, ID::Tilt, ID::TiltFrequency};
}

inline std::vector<ID> trimParameterIDs() {
    return {ID::PreAmpCompressorAttack,
            ID::PreAmpCompressorRelease,
            ID::PreAmpCompressorThresholdMin,
            ID::PreAmpCompressorThresholdMax,
            ID::PowerAmpCompressorAttack,
            ID::PowerAmpCompressorRelease,
            ID::PowerAmpCompressorThresholdMin,
            ID::PowerAmpCompressorThresholdMax,
            ID::PreAmpMakeup,
            ID::PowerAmpMakeup,
            ID::PowerAmpShape};
}
} // namespace hexa_amp_params::guitar
