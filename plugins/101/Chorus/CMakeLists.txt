# Plugin-specific CMake for Chorus plugin
add_plugin(Chorus
    VERSION 0.3.0
    PLUGIN_NAME "101-Chorus"
    PROD_NAME "101-Chorus"
    PROD_CODE CHOR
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
        knobs/JonssonicRotarySlider_Chorus.png
)