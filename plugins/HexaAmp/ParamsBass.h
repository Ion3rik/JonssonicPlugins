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
    params.add(FloatParam<ID>{ID::BassBite, "Focus", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassSquish, "Squish", 0.0f, 100.0f, 0.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassLevel, "Level", 0.0f, 100.0f, 100.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassColor, "Color", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassResonance, "Resonance", 0.0f, 100.0f, 100.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassTilt, "Tilt", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::BassBiteFrequency, "Focus", 150.0f, 2000.0f, 1100.0f, "Hz", 0.5f, false});
    params.add(FloatParam<ID>{ID::BassStage1Bias, "Stage 1 Bias", -0.15f, 0.15f, 0.0f, "", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassStage2Bias, "Stage 2 Bias", -1.0f, 1.0f, 0.0f, "", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassPowerAmpShape, "Power Amp Shape", 1.5f, 5.0f, 2.0f, "", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassMakeup, "Makeup Gain Max", 0.0f, 48.0f, 16.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassLowBandMakeup, "Low Makeup", 0.0f, 24.0f, 0.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassLowBandThreshold, "Low Threshold", -36.0f, 0.0f, -18.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::BassCrossoverFrequency, "Tilt", 100.0f, 350.0f, 180.0f, "Hz", 0.5f, false});

    params.setPolygonSegment(ID::BassDrive, 0);
    params.setPolygonSegment(ID::BassBite, 1);
    params.setPolygonSegment(ID::BassBiteFrequency, 1);
    params.setPolygonSegment(ID::BassSquish, 2);
    params.setPolygonSegment(ID::BassLevel, 3);
    params.setPolygonSegment(ID::BassColor, 4);
    params.setPolygonSegment(ID::BassResonance, 4);
    params.setPolygonSegment(ID::BassTilt, 5);
    params.setPolygonSegment(ID::BassCrossoverFrequency, 5);

    params.setTooltip(ID::BassDrive, "Drive gain for the high band.");
    params.setTooltip(ID::BassBite, "Boosts or cuts mids of the high band.");
    params.setTooltip(ID::BassSquish, "Controls compression amount.");
    params.setTooltip(ID::BassLevel, "Sets output volume.");
    params.setTooltip(ID::BassColor, "Morphs the bass output EQ from dark to bright.");
    params.setTooltip(ID::BassResonance, "Controls the amount of bass Color peak gain.");
    params.setTooltip(ID::BassCrossoverFrequency, "Sets the crossover frequency between clean lows and driven highs.");
    params.setTooltip(ID::BassTilt, "Balances bass low and high band output levels.");
    params.setTooltip(ID::BassPowerAmpShape, "Sets the power-amp waveshaper curve.");
    params.setTooltip(ID::BassLowBandMakeup, "Sets makeup gain after low-band compression.");
    params.setTooltip(ID::BassLowBandThreshold, "Sets the low-band compressor threshold.");
    // clang-format on
}

inline std::vector<ID> polygonParameterIDs() {
    return {ID::BassDrive,
            ID::BassBite,
            ID::BassBiteFrequency,
            ID::BassSquish,
            ID::BassLevel,
            ID::BassColor,
            ID::BassResonance,
            ID::BassTilt,
            ID::BassCrossoverFrequency};
}

inline std::vector<ID> trimParameterIDs() {
    return {ID::BassStage1Bias,
            ID::BassStage2Bias,
            ID::BassMakeup,
            ID::BassPowerAmpShape,
            ID::BassLowBandMakeup,
            ID::BassLowBandThreshold};
}
} // namespace hexa_amp_params::bass
