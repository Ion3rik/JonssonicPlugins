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

juce_add_binary_data(GeistFontResources
    NAMESPACE GeistFontData
    HEADER_NAME GeistFontData.h
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/fonts/Geist-Regular.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/fonts/Geist-Bold.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/fonts/GeistMono-Regular.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/fonts/GeistMono-Bold.ttf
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
        GeistFontResources
        juce::juce_audio_processors
        juce::juce_gui_basics
        juce::juce_data_structures
        ${CMAKE_DL_LIBS}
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
