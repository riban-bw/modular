cmake_minimum_required(VERSION 3.16)
project("riban modular" VERSION 0.0.2 LANGUAGES CXX)

include(GNUInstallDirs)

# Language standard and build defaults
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    message(STATUS "No build type specified - defaulting to Release")
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

# Warnings for first-party code (third party sources are built without them)
set(RMCORE_WARNINGS -Wall -Wextra)

# Install locations
set(RMCORE_LIB_DIR ${CMAKE_INSTALL_LIBDIR}/rmcore)
set(RMCORE_PLUGIN_INSTALL_DIR ${RMCORE_LIB_DIR}/plugins)
set(RMCORE_DATA_DIR ${CMAKE_INSTALL_DATADIR}/rmcore)

# Generated headers are written to the build tree, not the source tree
set(GENERATED_INCLUDE_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GENERATED_INCLUDE_DIR})

# Date Variables
string(TIMESTAMP TODAY "%Y-%m-%d")
string(TIMESTAMP THIS_YEAR "%Y")
set(PROJECT_BUILD_DATE ${TODAY})
set(PROJECT_BUILD_YEAR ${THIS_YEAR})

# Configure version.h
configure_file(version.h.in ${GENERATED_INCLUDE_DIR}/version.h @ONLY)

# Add the buildWavetable executable
add_executable(buildWavetable src/buildWavetable.cpp)

# Generate wavetable.h
set(WAVETABLE_HEADER ${GENERATED_INCLUDE_DIR}/wavetable.h)
add_custom_command(
    OUTPUT ${WAVETABLE_HEADER}
    COMMAND buildWavetable ${WAVETABLE_HEADER}
    DEPENDS buildWavetable
    COMMENT "Generating wavetable.h"
    VERBATIM
)
add_custom_target(generate_wavetable DEPENDS ${WAVETABLE_HEADER})

# Add rmcore sources
add_executable(rmcore
    src/rmcore.cpp
    src/usart.cpp
    src/moduleManager.cpp
    src/util.cpp
)

target_include_directories(rmcore PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${GENERATED_INCLUDE_DIR}
)

target_compile_options(rmcore PRIVATE ${RMCORE_WARNINGS})

# Default locations searched for plugins and the default configuration (after ./plugins and the source tree)
target_compile_definitions(rmcore PRIVATE
    RMCORE_PLUGIN_DIR="${CMAKE_INSTALL_FULL_LIBDIR}/rmcore/plugins"
    RMCORE_DEFAULT_CONFIG="${CMAKE_INSTALL_FULL_DATADIR}/rmcore/config.json"
    RMCORE_SOURCE_CONFIG="${CMAKE_CURRENT_SOURCE_DIR}/../../config/config.json"
)

# Link with JACK, readline and libdl (plugin loading)
target_link_libraries(rmcore PRIVATE jack readline ${CMAKE_DL_LIBS})

# Build Bogaudio DSP shared lib
file(GLOB BOG_SOURCES "plugins/BogaudioModules/src/dsp/*.cpp")
add_library(bogaudiodsp SHARED ${BOG_SOURCES})
target_include_directories(bogaudiodsp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/BogaudioModules/src/dsp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/BogaudioModules/lib
)

# MoogLadders includes "Util.h" but ships "util.h", which fails on case-sensitive file systems.
# Provide a forwarding header in the build tree rather than patching the submodule.
set(MOOG_COMPAT_DIR ${CMAKE_CURRENT_BINARY_DIR}/moogladders_compat)
file(WRITE ${MOOG_COMPAT_DIR}/Util.h
    "#pragma once\n#include \"${CMAKE_CURRENT_SOURCE_DIR}/plugins/include/MoogLadders/src/util.h\"\n")

# Configure plugins - each source file in plugins/src builds a shared library
file(GLOB PLUGIN_SOURCES "plugins/src/*.cpp")
set(PLUGIN_TARGETS "")
foreach(plugin_src ${PLUGIN_SOURCES})
    get_filename_component(plugin_name ${plugin_src} NAME_WE)

    add_library(${plugin_name} SHARED ${plugin_src} src/util.cpp)
    list(APPEND PLUGIN_TARGETS ${plugin_name})

    target_include_directories(${plugin_name} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include # rmcore includes, e.g. module.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include # global includes, e.g. global.h
        ${CMAKE_CURRENT_SOURCE_DIR}/plugins/include # plugin includes
        ${GENERATED_INCLUDE_DIR} # generated headers, e.g. wavetable.h
    )
    target_compile_options(${plugin_name} PRIVATE ${RMCORE_WARNINGS})

    set_target_properties(${plugin_name} PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/plugins
        INSTALL_RPATH "$ORIGIN/.."
    )

    if(plugin_name MATCHES "^bog")
        target_include_directories(${plugin_name} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/plugins/BogaudioModules/src
            ${CMAKE_CURRENT_SOURCE_DIR}/plugins/BogaudioModules/src/dsp
        )
        target_link_libraries(${plugin_name} PRIVATE bogaudiodsp)
    endif()
endforeach()

# Plugins that use generated headers
add_dependencies(vco generate_wavetable)

# Plugins that use MoogLadders
target_include_directories(ladder PRIVATE ${MOOG_COMPAT_DIR})

# Source for each Bogaudio plugin files
target_sources(bogslew PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/plugins/BogaudioModules/src/slew_common.cpp)

target_sources(bogvcf PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/plugins/BogaudioModules/src/dsp/filters/multimode.cpp)

target_sources(bogvco PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/BogaudioModules/src/dsp/filters/experiments.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/BogaudioModules/src/dsp/filters/resample.cpp
)

# Install
#   bin/rmcore
#   lib/rmcore/libbogaudiodsp.so
#   lib/rmcore/plugins/lib<plugin>.so
#   share/rmcore/config.json (default configuration, copied to user config dir on first run)
install(TARGETS rmcore RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS bogaudiodsp LIBRARY DESTINATION ${RMCORE_LIB_DIR})
install(TARGETS ${PLUGIN_TARGETS} LIBRARY DESTINATION ${RMCORE_PLUGIN_INSTALL_DIR})
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/../../config/config.json DESTINATION ${RMCORE_DATA_DIR})
