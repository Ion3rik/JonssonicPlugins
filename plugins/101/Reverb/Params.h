//==============================================================================
// Jonssonic Reverb Plugin Parameters
//==============================================================================

#pragma once

#include <parameters/ParameterGroup.h>
#include <parameters/ParameterSet.h>
#include <parameters/ParameterTypes.h>

struct ReverbParams {

    // Parameter IDs as enum
    enum class ID { PreDelay, Diffusion, ModDepth, ReverbTimeLow, Crossover, ReverbTimeHigh, ModRate, LowCut, Mix };

    // Create parameter definitions
    inline jnsc::juce_interface::ParameterSet<ID> createParams() {
        using namespace jnsc::juce_interface;

        ParameterSet<ID> params;
        // clang-format off
        // Float parameter        ↓ id                 ↓ name              ↓ min   ↓ max       ↓ def     ↓ unit  ↓ skew
        params.add(FloatParam<ID>{ID::ReverbTimeLow,   "RT LOW",           0.2f,   10.0f,      2.0f,     "s",    0.5f});
        params.add(FloatParam<ID>{ID::Crossover,       "CROSSOVER",        100.0f, 5000.0f,    1000.0f,  "Hz",   0.5f});
        params.add(FloatParam<ID>{ID::ReverbTimeHigh,  "RT HIGH",          0.2f,   10.0f,      1.0f,     "s",    0.5f});

        params.add(FloatParam<ID>{ID::Diffusion,       "DIFFUSION",        0.0f,   100.0f,     50.0f,    "%",    1.0f});
        params.add(FloatParam<ID>{ID::ModRate,         "MOD. RATE",        0.1f,   20.0f,       1.0f,    "Hz",    0.5f});
        params.add(FloatParam<ID>{ID::ModDepth,        "MOD. DEPTH",       0.0f,   100.0f,     10.0f,    "%",    1.0f});

        params.add(FloatParam<ID>{ID::PreDelay,        "PRE-DELAY",        0.0f,   200.0f,     0.0f,     "ms",   1.0f});
        params.add(FloatParam<ID>{ID::LowCut,          "LOW CUT",          20.0f,  1000.0f,    20.0f,    "Hz",   0.5f});
        params.add(FloatParam<ID>{ID::Mix,             "MIX",              0.0f,   100.0f,     50.0f,    "%",    1.0f});
        // clang-format on
        return params;
    }
};
