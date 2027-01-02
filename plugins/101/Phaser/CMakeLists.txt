# Plugin-specific CMake for Phaser
add_plugin(Phaser
    VERSION 0.3.0
    PLUGIN_NAME "101-Phaser"
    PROD_NAME "101-Phaser"
    PROD_CODE PHSR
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
        knobs/JonssonicRotarySlider_Phaser.png
)

