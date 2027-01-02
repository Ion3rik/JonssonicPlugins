# ============================================================
# CMake Configuration for Jonssonic Audio Plugins
# Author: Jon Fagerström
# SPDX-License-Identifier: MIT
# Description: This CMakeLists.txt sets up the build environment for Jonssonic audio plugins
# using JUCE and the JonssonicDSP library. It supports building universal binaries for macOS,
# Windows, and Linux (limited/unstested).

# ============================================================
# General Project Setup
# ============================================================

cmake_minimum_required(VERSION 3.21)
cmake_policy(SET CMP0175 NEW)
set(CMAKE_SUPPRESS_DEVELOPER_WARNINGS TRUE)


# Suite version setup
project(JonssonicPlugins VERSION 0.3.0)
configure_file(
    ${CMAKE_SOURCE_DIR}/framework/include/Version.h.in
    ${CMAKE_BINARY_DIR}/generated/Version.h
    @ONLY
)

include_directories(${CMAKE_BINARY_DIR}/generated)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_POSITION_INDEPENDENT_CODE ON) 
set(VST3_OUTPUT_DIR "${CMAKE_BINARY_DIR}/VST3") # Output directory for VST3 plugins

# Option to enable Link-Time Optimization (disabled by default for faster local development)
option(ENABLE_LTO "Enable Link-Time Optimization (slower linking, smaller/faster binaries)" OFF)

# MacOs specific settings
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64") # Universal Binary for macOS
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0") # Minimum macOS version
if(APPLE)
    set(xcode_15_linker -Wl,-ld_classic)
else()
    set(xcode_15_linker "")
endif()

# Windows specific settings
if (WIN32)
    set(windows_defines _USE_MATH_DEFINES WIN32_LEAN_AND_MEAN)
endif()

# Linux specific settings
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(linux_defines JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0 JUCE_JACK=1)
endif()

# Variables for vendor information
set(company_name "Jonssonic")
set(company_copyright "Jonssonic © 2025")
set(company_code "JONS")
set(company_bundle_id "com.jonssonic")


# ============================================================
# JonssonicDSP LIBRARY (Safe Hybrid Mode)
# ============================================================
option(USE_LOCAL_DSP "Use local DSP if present" OFF) # Default to fetching from GitHub
if (USE_LOCAL_DSP AND EXISTS ${CMAKE_SOURCE_DIR}/external/JonssonicDSP/CMakeLists.txt)

    message(STATUS "Using LOCAL DSP from external/JonssonicDSP")
    add_subdirectory(external/JonssonicDSP)

else()

    if (USE_LOCAL_DSP)
        message(WARNING "Local DSP requested but NOT found. Falling back to FetchContent.")
    endif()

    message(STATUS "Fetching JonssonicDSP from GitHub")

    include(FetchContent)

    FetchContent_Declare(
        JonssonicDSP
        GIT_REPOSITORY https://github.com/Ion3rik/JonssonicDSP.git
        GIT_TAG main   # Change to version tag later if needed
    )

    FetchContent_MakeAvailable(JonssonicDSP)

endif()

# ============================================================
# JUCE
# ============================================================
include(FetchContent)

FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.2
)

FetchContent_MakeAvailable(juce)

# ============================================================
# Framework Library
# ============================================================



add_subdirectory(framework)

# ============================================================
# Helper Function to Add Plugins
# ============================================================
function(add_plugin target)
    # parse input args
    set(one_value_args TARGET VERSION PLUGIN_NAME PROD_NAME PROD_CODE SYNTH ICON_BIG ICON_SMALL)
    set(multi_value_args SOURCES INCLUDE_DIRS RESOURCES)
    cmake_parse_arguments(AP "" "${one_value_args}" "${multi_value_args}" ${ARGN})

    if(NOT AP_VERSION)
        message(FATAL_ERROR "${target}: specify VERSION in the plugin's CMakeLists.txt")
    endif()

    message(STATUS "Adding JUCE plugin target: ${target}")
    message(STATUS "  PLUGIN_NAME: ${AP_PLUGIN_NAME}")
    message(STATUS "  VERSION: ${AP_VERSION}")
    message(STATUS "  PROD_NAME: ${AP_PROD_NAME}")
    message(STATUS "  PROD_CODE: ${AP_PROD_CODE}")
    message(STATUS "  SYNTH: ${AP_SYNTH}")
    if(AP_RESOURCES)
        message(STATUS "  RESOURCES: ${AP_RESOURCES}")
    endif()

    # All plugins inherit the brand icon unless they provide their own artwork.
    if(NOT AP_ICON_BIG)
        set(AP_ICON_BIG "${PROJECT_SOURCE_DIR}/resources/logos/jonssonic_icon.svg")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${AP_ICON_BIG}")
    if(AP_ICON_SMALL)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${AP_ICON_SMALL}")
    endif()

    set(plugin_icon_args)
    if(AP_ICON_BIG)
        list(APPEND plugin_icon_args ICON_BIG "${AP_ICON_BIG}")
    endif()
    if(AP_ICON_SMALL)
        list(APPEND plugin_icon_args ICON_SMALL "${AP_ICON_SMALL}")
    endif()

    # Add juce plugin target
    juce_add_plugin(${target}
        ${plugin_icon_args}
        PRODUCT_NAME ${AP_PROD_NAME}
        VERSION ${AP_VERSION}
        MICROPHONE_PERMISSION_ENABLED TRUE
        COMPANY_COPYRIGHT ${company_copyright}
        COMPANY_NAME ${company_name}
        FORMATS VST3 AU Standalone
        PLUGIN_NAME ${AP_PLUGIN_NAME}
        PLUGIN_MANUFACTURER_CODE ${company_code}
        PLUGIN_CODE ${AP_PROD_CODE}
        BUNDLE_ID ${company_bundle_id}.${AP_PROD_NAME}
        IS_SYNTH ${AP_SYNTH}
        NEEDS_MIDI_INPUT ${AP_SYNTH}
        NEEDS_MIDI_OUTPUT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE)

    juce_generate_juce_header(${target})

    # Add plugin source files and include directories
    target_sources(${target}
        PRIVATE
            ${AP_SOURCES})
    target_include_directories(${target}
        PRIVATE
            ${AP_INCLUDE_DIRS})
    target_compile_features(${target}
        PUBLIC
            cxx_std_17)

    # Link against JonssonicDSP and JonssonicFramework globally for all plugins
    target_link_libraries(${target}
        PRIVATE
            JonssonicDSP
            JonssonicFramework
    )
    # Include JonssonicDSP headers 
    if(USE_LOCAL_DSP AND EXISTS "${CMAKE_SOURCE_DIR}/external/JonssonicDSP/include")
        target_include_directories(${target} PRIVATE "${CMAKE_SOURCE_DIR}/external/JonssonicDSP/include")
    elseif(EXISTS "${CMAKE_BINARY_DIR}/_deps/jonssonicdsp-src/include")
        target_include_directories(${target} PRIVATE "${CMAKE_BINARY_DIR}/_deps/jonssonicdsp-src/include")
    endif()

    # Platform-specific settings
    if(WIN32)
        set(ASIO_SDK_PATH "${CMAKE_SOURCE_DIR}/external/asiosdk")
        if(EXISTS "${ASIO_SDK_PATH}/common")
            message(STATUS "Using local ASIO SDK at ${ASIO_SDK_PATH}")
            target_include_directories(${target} PRIVATE "${ASIO_SDK_PATH}/common")
            target_compile_definitions(${target} PRIVATE JUCE_ASIO=1 _USE_MATH_DEFINES WIN32_LEAN_AND_MEAN)
        else()
            message(STATUS "ASIO SDK not found, building without ASIO")
            target_compile_definitions(${target} PRIVATE JUCE_ASIO=0 _USE_MATH_DEFINES WIN32_LEAN_AND_MEAN)
        endif()
    else()
        target_compile_definitions(${target} PRIVATE JUCE_ASIO=0)
    endif()

    if(APPLE)
        target_link_options(${target} PRIVATE "-Wl,-ld_classic")
    endif()

    target_link_libraries(${target}
        PRIVATE
            juce::juce_audio_utils
            juce::juce_audio_devices
            juce::juce_core
            juce::juce_audio_processors
            juce::juce_gui_basics
            juce::juce_graphics
        PUBLIC
            juce::juce_recommended_config_flags)
    
    # Only enable LTO if explicitly requested (e.g., for GitHub release builds)
    if(ENABLE_LTO)
        target_link_libraries(${target} PUBLIC juce::juce_recommended_lto_flags)
        message(STATUS "  LTO enabled for ${target}")
    endif()

    # Resource handling
    if(AP_RESOURCES)
        set(_formats Standalone AU VST3)
        foreach(_fmt IN LISTS _formats)
            set(_real_target "${target}_${_fmt}")
            if(TARGET ${_real_target})
                foreach(_res IN LISTS AP_RESOURCES)
                    set_property(TARGET ${_real_target} APPEND PROPERTY LINK_DEPENDS
                        "${CMAKE_SOURCE_DIR}/resources/${_res}")
                endforeach()
                # Copy individual resources for Apple (bundle structure)
                if(APPLE)
                    foreach(_res IN LISTS AP_RESOURCES)
                        get_filename_component(_res_dir "${_res}" DIRECTORY)
                        if(_res_dir)
                            add_custom_command(TARGET ${_real_target} POST_BUILD
                                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_DIR:${_real_target}>/Contents/Resources/${_res_dir}"
                                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/resources/${_res}" "$<TARGET_BUNDLE_DIR:${_real_target}>/Contents/Resources/${_res_dir}"
                                COMMENT "Copying resource ${_res} to bundle for ${_real_target}"
                                VERBATIM)
                        else()
                            add_custom_command(TARGET ${_real_target} POST_BUILD
                                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_DIR:${_real_target}>/Contents/Resources"
                                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/resources/${_res}" "$<TARGET_BUNDLE_DIR:${_real_target}>/Contents/Resources"
                                COMMENT "Copying resource ${_res} to bundle for ${_real_target}"
                                VERBATIM)
                        endif()
                    endforeach()
                elseif(WIN32)
                    # On Windows, place resources beside the VST3 bundle contents.
                    foreach(_res IN LISTS AP_RESOURCES)
                        get_filename_component(_res_dir "${_res}" DIRECTORY)
                        set(_vst3_artefact_dir "${CMAKE_BINARY_DIR}/plugins/${target}/${target}_artefacts/$<CONFIG>/VST3/${AP_PROD_NAME}.vst3")
                        if(_res_dir)
                            add_custom_command(TARGET ${_real_target} POST_BUILD
                                COMMAND ${CMAKE_COMMAND} -E make_directory "${_vst3_artefact_dir}/resources/${_res_dir}"
                                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/resources/${_res}" "${_vst3_artefact_dir}/resources/${_res_dir}"
                                COMMENT "Copying resource ${_res} to VST3 artefact resources for ${_real_target}"
                                VERBATIM)
                        else()
                            add_custom_command(TARGET ${_real_target} POST_BUILD
                                COMMAND ${CMAKE_COMMAND} -E make_directory "${_vst3_artefact_dir}/resources"
                                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/resources/${_res}" "${_vst3_artefact_dir}/resources"
                                COMMENT "Copying resource ${_res} to VST3 artefact resources for ${_real_target}"
                                VERBATIM)
                        endif()
                    endforeach()
                else()
                    foreach(_res IN LISTS AP_RESOURCES)
                        get_filename_component(_res_dir "${_res}" DIRECTORY)
                        if(_fmt STREQUAL "VST3")
                            set(_resource_destination "${CMAKE_BINARY_DIR}/plugins/${target}/${target}_artefacts/$<CONFIG>/VST3/${AP_PROD_NAME}.vst3/Contents/Resources")
                        elseif(_fmt STREQUAL "Standalone")
                            set(_resource_destination "$<TARGET_FILE_DIR:${_real_target}>/Resources")
                        else()
                            continue()
                        endif()
                        add_custom_command(TARGET ${_real_target} POST_BUILD
                            COMMAND ${CMAKE_COMMAND} -E make_directory "${_resource_destination}/${_res_dir}"
                            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/resources/${_res}" "${_resource_destination}/${_res_dir}"
                            COMMENT "Copying resource ${_res} for ${_real_target}"
                            VERBATIM)
                    endforeach()
                endif()
            endif()
        endforeach()
    endif()
    

    juce_enable_copy_plugin_step(${target})

    # Copy AU and VST3 plugins to a release staging directory for easy packaging
    if(APPLE AND TARGET ${target}_AU)
        add_custom_command(TARGET ${target}_AU POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/release-staging/AU"
            COMMAND ${CMAKE_COMMAND} -E copy_directory "$<TARGET_BUNDLE_DIR:${target}_AU>" "${CMAKE_BINARY_DIR}/release-staging/AU/${AP_PROD_NAME}.component"
            COMMENT "Staging ${AP_PROD_NAME}.component for release"
            VERBATIM)
    endif()
    
    if(TARGET ${target}_VST3)
        if(NOT APPLE)
            # On Windows and Linux, VST3 is in the artefacts directory.
            set(_vst3_artefact_dir "${CMAKE_BINARY_DIR}/plugins/${target}/${target}_artefacts/$<CONFIG>/VST3/${AP_PROD_NAME}.vst3")
            add_custom_command(TARGET ${target}_VST3 POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/release-staging/VST3"
                COMMAND ${CMAKE_COMMAND} -E copy_directory "${_vst3_artefact_dir}" "${CMAKE_BINARY_DIR}/release-staging/VST3/${AP_PROD_NAME}.vst3"
                COMMENT "Staging ${AP_PROD_NAME}.vst3 for release"
                VERBATIM)
        else()
            # On macOS, use the bundle directory.
            add_custom_command(TARGET ${target}_VST3 POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/release-staging/VST3"
                COMMAND ${CMAKE_COMMAND} -E copy_directory "$<TARGET_BUNDLE_DIR:${target}_VST3>" "${CMAKE_BINARY_DIR}/release-staging/VST3/${AP_PROD_NAME}.vst3"
                COMMENT "Staging ${AP_PROD_NAME}.vst3 for release"
                VERBATIM)
        endif()
    endif()
endfunction(add_plugin)

# ============================================================
# PLUGINS (Only build when this is the top-level project)
# ============================================================
if(PROJECT_IS_TOP_LEVEL)
    message(STATUS "Building example plugins...")
    

    file(GLOB_RECURSE plugin_cmake_files CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/plugins/*/CMakeLists.txt")
    list(SORT plugin_cmake_files)

    set(ALL_PLUGIN_TARGETS "")
    set(ALL_PLUGIN_AU_TARGETS "")
    set(ALL_PLUGIN_STANDALONE_TARGETS "")
    set(ALL_PLUGIN_VST3_TARGETS "")
    set(PLUGIN_101_TARGETS "")
    set(PLUGIN_101_AU_TARGETS "")
    set(PLUGIN_101_STANDALONE_TARGETS "")
    set(PLUGIN_101_VST3_TARGETS "")
    set(PLUGIN_HEXA_TARGETS "")
    set(PLUGIN_HEXA_AU_TARGETS "")
    set(PLUGIN_HEXA_STANDALONE_TARGETS "")
    set(PLUGIN_HEXA_VST3_TARGETS "")

    foreach(plugin_cmake_file IN LISTS plugin_cmake_files)
        file(READ "${plugin_cmake_file}" plugin_cmake_content)
        if(NOT plugin_cmake_content MATCHES "add_plugin\\(")
            continue()
        endif()

        get_filename_component(plugin_source_dir "${plugin_cmake_file}" DIRECTORY)
        get_filename_component(plugin_target_base "${plugin_source_dir}" NAME)
        file(RELATIVE_PATH plugin_relative_dir "${CMAKE_SOURCE_DIR}/plugins" "${plugin_source_dir}")

        message(STATUS "Adding plugin directory: ${plugin_relative_dir}")
        add_subdirectory("${plugin_source_dir}" "${CMAKE_BINARY_DIR}/plugins/${plugin_target_base}")

        string(SUBSTRING "${plugin_target_base}" 0 1 first_char)
        if(first_char STREQUAL "." OR first_char STREQUAL "_")
            continue()
        endif()

        list(APPEND ALL_PLUGIN_TARGETS "${plugin_target_base}_AU" "${plugin_target_base}_Standalone" "${plugin_target_base}_VST3")
        list(APPEND ALL_PLUGIN_AU_TARGETS "${plugin_target_base}_AU")
        list(APPEND ALL_PLUGIN_STANDALONE_TARGETS "${plugin_target_base}_Standalone")
        list(APPEND ALL_PLUGIN_VST3_TARGETS "${plugin_target_base}_VST3")

        if(plugin_relative_dir MATCHES "^101/")
            list(APPEND PLUGIN_101_TARGETS "${plugin_target_base}_AU" "${plugin_target_base}_Standalone" "${plugin_target_base}_VST3")
            list(APPEND PLUGIN_101_AU_TARGETS "${plugin_target_base}_AU")
            list(APPEND PLUGIN_101_STANDALONE_TARGETS "${plugin_target_base}_Standalone")
            list(APPEND PLUGIN_101_VST3_TARGETS "${plugin_target_base}_VST3")
        elseif(plugin_relative_dir MATCHES "^Hexa/")
            list(APPEND PLUGIN_HEXA_TARGETS "${plugin_target_base}_AU" "${plugin_target_base}_Standalone" "${plugin_target_base}_VST3")
            list(APPEND PLUGIN_HEXA_AU_TARGETS "${plugin_target_base}_AU")
            list(APPEND PLUGIN_HEXA_STANDALONE_TARGETS "${plugin_target_base}_Standalone")
            list(APPEND PLUGIN_HEXA_VST3_TARGETS "${plugin_target_base}_VST3")
        endif()
    endforeach()

    # Add custom targets for all plugins and each format
    add_custom_target(all_plugins_All_Formats DEPENDS ${ALL_PLUGIN_TARGETS})
    add_custom_target(all_plugins_AU DEPENDS ${ALL_PLUGIN_AU_TARGETS})
    add_custom_target(all_plugins_Standalone DEPENDS ${ALL_PLUGIN_STANDALONE_TARGETS})
    add_custom_target(all_plugins_VST3 DEPENDS ${ALL_PLUGIN_VST3_TARGETS})

    add_custom_target(all_plugins_101_All_Formats DEPENDS ${PLUGIN_101_TARGETS})
    add_custom_target(all_plugins_101_AU DEPENDS ${PLUGIN_101_AU_TARGETS})
    add_custom_target(all_plugins_101_Standalone DEPENDS ${PLUGIN_101_STANDALONE_TARGETS})
    add_custom_target(all_plugins_101_VST3 DEPENDS ${PLUGIN_101_VST3_TARGETS})

    add_custom_target(all_plugins_Hexa_All_Formats DEPENDS ${PLUGIN_HEXA_TARGETS})
    add_custom_target(all_plugins_Hexa_AU DEPENDS ${PLUGIN_HEXA_AU_TARGETS})
    add_custom_target(all_plugins_Hexa_Standalone DEPENDS ${PLUGIN_HEXA_STANDALONE_TARGETS})
    add_custom_target(all_plugins_Hexa_VST3 DEPENDS ${PLUGIN_HEXA_VST3_TARGETS})

    # ============================================================
    # DEMOS (Only build when this is the top-level project)
    # ============================================================

    # Scan all folders inside demos/ and automatically add them as subdirectories
    file(GLOB demo_dirs RELATIVE ${CMAKE_SOURCE_DIR}/demos ${CMAKE_SOURCE_DIR}/demos/*)

    foreach(demo_dir IN LISTS demo_dirs)
        if(IS_DIRECTORY "${CMAKE_SOURCE_DIR}/demos/${demo_dir}")
            message(STATUS "Adding demo directory: ${demo_dir}")
            add_subdirectory(demos/${demo_dir})
        endif()
    endforeach()
else()
    message(STATUS "Skipping example plugins and demos (not top-level project)")
endif()



