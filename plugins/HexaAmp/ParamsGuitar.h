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
    params.add(FloatParam<ID>{ID::GuitarDrive, "Drive", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::GuitarBite, "Focus", 0.0f, 100.0f, 0.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::GuitarSquish, "Squish", 0.0f, 100.0f, 0.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::GuitarLevel, "Level", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::GuitarColor, "Color", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::GuitarResonance, "Resonance", 0.0f, 100.0f, 100.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::GuitarTilt, "Tilt", 0.0f, 100.0f, 50.0f, "%", 1.0f});
    params.add(FloatParam<ID>{ID::GuitarBiteFrequency, "Focus", 150.0f, 2000.0f, 600.0f, "Hz", 0.5f, false});
    params.add(FloatParam<ID>{ID::GuitarPowerAmpShape, "Power Amp Shape", 1.0f, 5.0f, 3.0f, "", 1.0f, false});
    params.add(FloatParam<ID>{ID::GuitarStage1Bias, "Stage 1 Bias", -0.5f, 0.5f, 0.0f, "", 1.0f, false});
    params.add(FloatParam<ID>{ID::GuitarStage2Bias, "Stage 2 Bias", -0.5f, 0.5f, 0.0f, "", 1.0f, false});
    params.add(FloatParam<ID>{ID::GuitarTiltFrequency, "Tilt", 500.0f, 1500.0f, 800.0f, "Hz", 0.5f, false});
    params.add(FloatParam<ID>{ID::GuitarSquishMaxGainReduction, "Squish Max Gain Reduction", 0.0f, 40.0f, 10.0f, "dB", 1.0f, false});
    params.add(FloatParam<ID>{ID::GuitarBiasMemoryMax, "Bias Memory Max", 0.0f, 0.5f, 0.15f, "", 0.01f, false});
    params.add(FloatParam<ID>{ID::GuitarSupplySagMax, "Supply Sag Max", 0.0f, 20.0f, 3.5f, "dB", 0.1f, false});

    params.setPolygonSegment(ID::GuitarDrive, 0);
    params.setPolygonSegment(ID::GuitarBite, 1);
    params.setPolygonSegment(ID::GuitarBiteFrequency, 1);
    params.setPolygonSegment(ID::GuitarSquish, 2);
    params.setPolygonSegment(ID::GuitarLevel, 3);
    params.setPolygonSegment(ID::GuitarColor, 4);
    params.setPolygonSegment(ID::GuitarResonance, 4);
    params.setPolygonSegment(ID::GuitarTilt, 5);
    params.setPolygonSegment(ID::GuitarTiltFrequency, 5);

    params.setTooltip(ID::GuitarDrive, "Sets the drive gain.");
    params.setTooltip(ID::GuitarBite, "Boosts or cuts the mids before drive.");
    params.setTooltip(ID::GuitarSquish, "Controls dynamic compression, bias memory, and supply sag.");
    params.setTooltip(ID::GuitarLevel, "Sets output volume.");
    params.setTooltip(ID::GuitarColor, "Morphs a cabinet filter from dark to bright.");
    params.setTooltip(ID::GuitarResonance, "Controls the amount of cabinet peak gain.");
    params.setTooltip(ID::GuitarTiltFrequency, "Sets the output tilt EQ pivot frequency.");
    params.setTooltip(ID::GuitarTilt, "Tilts the output EQ from dark to bright.");
    params.setTooltip(ID::GuitarStage1Bias, "Sets the preamp waveshaper bias.");
    params.setTooltip(ID::GuitarStage2Bias, "Sets the power-amp waveshaper bias.");
    params.setTooltip(ID::GuitarSquishMaxGainReduction, "Sets the maximum envelope-driven gain reduction from Squish.");
    params.setTooltip(ID::GuitarBiasMemoryMax, "Sets the maximum signal-history bias shift from Squish.");
    params.setTooltip(ID::GuitarSupplySagMax, "Sets the maximum power-supply sag from Squish.");
}
// clang-format on

inline std::vector<ID> polygonParameterIDs() {
    return {ID::GuitarDrive,
            ID::GuitarBite,
            ID::GuitarBiteFrequency,
            ID::GuitarSquish,
            ID::GuitarLevel,
            ID::GuitarColor,
            ID::GuitarResonance,
            ID::GuitarTilt,
            ID::GuitarTiltFrequency};
}

inline std::vector<ID> trimParameterIDs() {
    return {ID::GuitarPowerAmpShape,
            ID::GuitarStage1Bias,
            ID::GuitarStage2Bias,
            ID::GuitarSquishMaxGainReduction,
            ID::GuitarBiasMemoryMax,
            ID::GuitarSupplySagMax};
}
} // namespace hexa_amp_params::guitar
