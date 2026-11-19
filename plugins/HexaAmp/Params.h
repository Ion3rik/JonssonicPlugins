//==============================================================================
// Jonssonic HexaAmp Plugin Parameters
//==============================================================================

#pragma once

#include "ParamsIDs.h"
#include "ParamsBass.h"
#include "ParamsGuitar.h"
#include <parameters/ParameterSet.h>
#include <parameters/ParameterTypes.h>

struct HexaAmpParams {
    using ID = HexaAmpParamID;

    inline jnsc::juce_interface::ParameterSet<ID> createParams() {
        using namespace jnsc::juce_interface;
        ParameterSet<ID> params;
        hexa_amp_params::guitar::addTo(params);
        hexa_amp_params::bass::addTo(params);
        params.add(ChoiceParam<ID>{ID::AmpMode, "Amp Mode", {"Guitar", "Bass"}, 0});
        return params;
    }
};
