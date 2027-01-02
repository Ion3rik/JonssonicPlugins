# Plugin-specific CMake for EQ plugin
add_plugin(EQ
    VERSION 0.3.0
    PLUGIN_NAME "101-EQ"
    PROD_NAME "101-EQ"
    PROD_CODE EQXX
    SYNTH FALSE

    SOURCES
        PluginProcessor.cpp
        PluginProcessor.h
        PluginEditor.cpp
        PluginEditor.h

    INCLUDE_DIRS
        ${CMAKE_CURRENT_SOURCE_DIR}/../common_includes  # if any shared headers exist, otherwise omit
    RESOURCES
        logos/jonssonic_logo.svg
        knobs/JonssonicRotarySlider.png
        knobs/JonssonicRotarySlider_EQ.png
)