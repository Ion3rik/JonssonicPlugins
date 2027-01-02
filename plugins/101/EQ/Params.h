//==============================================================================
// Jonssonic EQ Plugin Parameters
//==============================================================================

#pragma once

#include <parameters/ParameterGroup.h>
#include <parameters/ParameterSet.h>
#include <parameters/ParameterTypes.h>

struct EQParams {

    // Parameter IDs as enum
    enum class ID {
        // Define your parameter IDs here
        // Example:
        LowCutFreq,
        LowMidGain,
        HighMidGain,
        HighShelfGain,
        LowMidFreq,
        HighMidFreq,
        SoftClipperEnabled
    };

    // Create parameter definitions
    inline jnsc::juce_interface::ParameterSet<ID> createParams() {
        using namespace jnsc::juce_interface;

        ParameterSet<ID> params;

        // clang-format off
    // Float parameter        ↓ id                  ↓ name              ↓ min   ↓ max       ↓ def     ↓ unit  ↓ skew
    params.add(FloatParam<ID>{ID::LowCutFreq,      "LOW CUT",           20.0f,   1000.0f,   20.0f,    "Hz",    0.5f});
    params.add(FloatParam<ID>{ID::LowMidGain,      "LOW MID GAIN",      -15.0f,  15.0f,     0.0f,     "dB",    1.0f});
    params.add(FloatParam<ID>{ID::HighMidGain,     "HIGH MID GAIN",     -15.0f,  15.0f,     0.0f,     "dB",    1.0f});
    params.add(FloatParam<ID>{ID::HighShelfGain,   "HIGH BOOST",   -15.0f,  15.0f,     0.0f,     "dB",    1.0f});
    params.add(FloatParam<ID>{ID::LowMidFreq,      "LOW MID FREQ",      50.0f,   3000.0f,   500.0f,   "Hz",    0.7f});
    params.add(FloatParam<ID>{ID::HighMidFreq,     "HIGH MID FREQ",     300.0f,  8000.0f,   4000.0f,  "Hz",    0.7f});
        // clang-format on
        return params;
    }
};
