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
    params.add(FloatParam<ID>{ID::BassStage1CompressorAttack, "Stage 1 Compressor Attack", 0.1f, 100.0f, 8.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::BassStage1CompressorRelease, "Stage 1 Compressor Release", 5.0f, 2000.0f, 120.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::BassStage2CompressorAttack, "Stage 2 Compressor Attack", 0.1f, 100.0f, 25.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::BassStage2CompressorRelease, "Stage 2 Compressor Release", 5.0f, 2000.0f, 900.0f, "ms", 0.4f, false});
    params.add(FloatParam<ID>{ID::BassBiteFrequency, "Bite", 300.0f, 1500.0f, 1100.0f, "Hz", 0.5f, false});
    params.add(FloatParam<ID>{ID::BassStage2Shape, "Power Amp Shape", 1.5f, 5.0f, 2.0f, "", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassStage1CompressorThresholdMin, "Stage 1 Compressor TH Min", -60.0f, 0.0f, -30.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassStage1CompressorThresholdMax, "Stage 1 Compressor TH Max", -60.0f, 0.0f, -12.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassStage2CompressorThresholdMin, "Stage 2 Compressor TH Min", -60.0f, 0.0f, -20.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassStage2CompressorThresholdMax, "Stage 2 Compressor TH Max", -60.0f, 0.0f, -8.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassMakeup, "Makeup Gain Max", 0.0f, 48.0f, 10.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassCrossoverFrequency, "Tilt", 100.0f, 350.0f, 180.0f, "Hz", 0.5f, false});

    params.setPolygonSegment(ID::BassDrive, 0);
    params.setPolygonSegment(ID::BassBite, 1);
    params.setPolygonSegment(ID::BassBiteFrequency, 1);
    params.setPolygonSegment(ID::BassSquish, 2);
    params.setPolygonSegment(ID::BassLevel, 3);
    params.setPolygonSegment(ID::BassColor, 4);
    params.setPolygonSegment(ID::BassTilt, 5);
    params.setPolygonSegment(ID::BassCrossoverFrequency, 5);

    params.setTooltip(ID::BassDrive, "Drive gain for the high band.");
    params.setTooltip(ID::BassBite, "Boosts or cuts mids of the high band.");
    params.setTooltip(ID::BassSquish, "Controls compression amount.");
    params.setTooltip(ID::BassLevel, "Sets output volume.");
    params.setTooltip(ID::BassColor, "Morphs the bass output EQ from dark to bright.");
    params.setTooltip(ID::BassCrossoverFrequency, "Sets the crossover frequency between clean lows and driven highs.");
    params.setTooltip(ID::BassTilt, "Balances bass low and high band output levels.");
    // clang-format on
}

inline std::vector<ID> polygonParameterIDs() {
    return {ID::BassDrive,
            ID::BassBite,
            ID::BassBiteFrequency,
            ID::BassSquish,
            ID::BassLevel,
            ID::BassColor,
            ID::BassTilt,
            ID::BassCrossoverFrequency};
}

inline std::vector<ID> trimParameterIDs() {
    return {ID::BassStage1CompressorAttack,
            ID::BassStage1CompressorRelease,
            ID::BassStage1CompressorThresholdMin,
            ID::BassStage1CompressorThresholdMax,
            ID::BassStage2CompressorAttack,
            ID::BassStage2CompressorRelease,
            ID::BassStage2CompressorThresholdMin,
            ID::BassStage2CompressorThresholdMax,
            ID::BassMakeup,
            ID::BassStage2Shape};
}
} // namespace hexa_amp_params::bass
