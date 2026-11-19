#pragma once

#include "ParamsIDs.h"
#include <parameters/ParameterSet.h>
#include <parameters/ParameterTypes.h>
#include <vector>

namespace hexa_amp_params::bass {
using ID = HexaAmpParamID;
inline void addTo(jnsc::juce_interface::ParameterSet<ID>& params) {
    using namespace jnsc::juce_interface;
    // clang-format off
    params.add(FloatParam<ID>{ID::BassDrive, "Drive", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassBite, "Bite", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassSquish, "Squish", 0.0f, 100.0f, 0.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassLevel, "Level", 0.0f, 100.0f, 100.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassColor, "Color", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassTilt, "Tilt", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassPreAmpCompressorAttack, "Low Band Compressor Attack", 0.1f, 100.0f, 5.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::BassPreAmpCompressorRelease, "Low Band Compressor Release", 5.0f, 2000.0f, 80.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::BassPowerAmpCompressorAttack, "High Band Compressor Attack", 0.1f, 100.0f, 30.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::BassPowerAmpCompressorRelease, "High Band Compressor Release", 5.0f, 2000.0f, 250.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::BassMidBoostFrequency, "Bite", 300.0f, 1500.0f, 1100.0f, "Hz", 0.5f, false});
    params.add(FloatParam<ID>{ID::BassPowerAmpShape, "Power Amp Shape", 1.5f, 5.0f, 2.0f, "", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassPreAmpCompressorThresholdMin, "Low Band Compressor TH Min", -60.0f, 0.0f, -32.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassPreAmpCompressorThresholdMax, "Low Band Compressor TH Max", -60.0f, 0.0f, -8.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassPowerAmpCompressorThresholdMin, "High Band Compressor TH Min", -60.0f, 0.0f, -16.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassPowerAmpCompressorThresholdMax, "High Band Compressor TH Max", -60.0f, 0.0f, 0.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassPreAmpMakeup, "Low Band Makeup Gain Max", 0.0f, 48.0f, 14.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassPowerAmpMakeup, "High Band Makeup Gain Max", 0.0f, 48.0f, 14.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassTiltFrequency, "Tilt", 150.0f, 500.0f, 200.0f, "Hz", 0.5f, false});

    params.setPolygonSegment(ID::BassDrive, 0);
    params.setPolygonSegment(ID::BassBite, 1);
    params.setPolygonSegment(ID::BassMidBoostFrequency, 1);
    params.setPolygonSegment(ID::BassSquish, 2);
    params.setPolygonSegment(ID::BassLevel, 3);
    params.setPolygonSegment(ID::BassColor, 4);
    params.setPolygonSegment(ID::BassTilt, 5);
    params.setPolygonSegment(ID::BassTiltFrequency, 5);

    params.setTooltip(ID::BassDrive, "Drive gain for the high band.");
    params.setTooltip(ID::BassBite, "Boosts or cuts mids of the high band.");
    params.setTooltip(ID::BassSquish, "Controls compression amount.");
    params.setTooltip(ID::BassLevel, "Sets output volume.");
    params.setTooltip(ID::BassColor, "Morphs the bass output EQ from dark to bright.");
    params.setTooltip(ID::BassTiltFrequency, "Sets the crossover frequency between clean lows and driven highs.");
    params.setTooltip(ID::BassTilt, "Balances bass low and high band output levels.");
    // clang-format on
}

inline std::vector<ID> polygonParameterIDs() {
    return {ID::BassDrive,
            ID::BassBite,
            ID::BassMidBoostFrequency,
            ID::BassSquish,
            ID::BassLevel,
            ID::BassColor,
            ID::BassTilt,
            ID::BassTiltFrequency};
}

inline std::vector<ID> trimParameterIDs() {
    return {ID::BassPreAmpCompressorAttack,
            ID::BassPreAmpCompressorRelease,
            ID::BassPreAmpCompressorThresholdMin,
            ID::BassPreAmpCompressorThresholdMax,
            ID::BassPowerAmpCompressorAttack,
            ID::BassPowerAmpCompressorRelease,
            ID::BassPowerAmpCompressorThresholdMin,
            ID::BassPowerAmpCompressorThresholdMax,
            ID::BassPreAmpMakeup,
            ID::BassPowerAmpMakeup,
            ID::BassPowerAmpShape};
}
} // namespace hexa_amp_params::bass
