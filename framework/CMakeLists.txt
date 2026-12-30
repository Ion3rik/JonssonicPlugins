# ============================================================
# Jonssonic Plugin Framework
# ============================================================
# A reusable framework for building JUCE audio plugins with
# parameter management and automatic GUI generation.
# ============================================================

cmake_minimum_required(VERSION 3.21)

project(JonssonicFramework VERSION 0.1.0)

# ============================================================
# Collect source files
# ============================================================

file(GLOB_RECURSE FRAMEWORK_HEADERS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
)

file(GLOB_RECURSE FRAMEWORK_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

# ============================================================
# Framework Library
# ============================================================

juce_add_binary_data(PolygonFontResources
    NAMESPACE PolygonFontData
    HEADER_NAME PolygonFontData.h
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/fonts/Jost/JostRegular.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/fonts/Jost/JostBold.ttf
)

add_library(JonssonicFramework STATIC
    ${FRAMEWORK_HEADERS}
    ${FRAMEWORK_SOURCES}
)

add_library(Jonssonic::Framework ALIAS JonssonicFramework)

target_include_directories(JonssonicFramework
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
        $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/resources/juce_binarydata_JonssonicResources/JuceLibraryCode>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Link JUCE dependencies
target_link_libraries(JonssonicFramework
    PUBLIC
        PolygonFontResources
        juce::juce_audio_processors
        juce::juce_gui_basics
        juce::juce_data_structures
)

target_compile_features(JonssonicFramework
    PUBLIC
        cxx_std_17
)

if(linux_defines)
    target_compile_definitions(JonssonicFramework PUBLIC ${linux_defines})
endif()

# Platform-specific settings
if(APPLE)
    target_link_options(JonssonicFramework PRIVATE "-Wl,-ld_classic")
endif()

message(STATUS "Jonssonic Framework configured as static library")
message(STATUS "  Headers: ${CMAKE_CURRENT_SOURCE_DIR}/include")
message(STATUS "  Sources: ${CMAKE_CURRENT_SOURCE_DIR}/src")
