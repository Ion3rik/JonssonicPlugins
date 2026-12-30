# Plugin-specific CMake for HexaAmp plugin
add_plugin(HexaAmp
    VERSION 0.1.0
    PLUGIN_NAME "HexaAmp"
    PROD_NAME "HexaAmp"
    PROD_CODE HAMP
    SYNTH FALSE
    ICON_BIG "${CMAKE_SOURCE_DIR}/resources/logos/jonssonic_icon.svg"

    SOURCES
        PluginProcessor.cpp
        PluginProcessor.h
        PluginEditor.cpp
        PluginEditor.h
        Params.h
        ParamsIDs.h
        ParamsGuitar.h
        ParamsBass.h
        DSP/HexaGuitar.h
        DSP/HexaGuitar.cpp
        DSP/guitar_cabinet_data.h
        DSP/HexaBass.h
        DSP/HexaBass.cpp
        DSP/bass_cabinet_data.h

    INCLUDE_DIRS
        ${CMAKE_CURRENT_SOURCE_DIR}/../common_includes  # if any shared headers exist, otherwise omit
    RESOURCES
        logos/jonssonic_logo.svg
        fonts/Jost/OFL.txt
)
