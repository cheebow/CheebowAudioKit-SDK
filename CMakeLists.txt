# SPDX-License-Identifier: AGPL-3.0-or-later
# CheebowAudioKit SDK — the parts of CheebowAudioKit that published CHEEBOW products build from.
# This tree is generated from the CheebowAudioKit development repository (see README.md and
# SDK-MANIFEST.json). Do not edit it here: changes are made in the development repository and exported.
#
# Use it as a dependency, pinned to a full commit SHA of this repository:
#   include(FetchContent)
#   FetchContent_Declare(CheebowAudioKit
#       GIT_REPOSITORY https://github.com/cheebow/CheebowAudioKit-SDK.git
#       GIT_TAG <full commit SHA> EXCLUDE_FROM_ALL)
#   FetchContent_MakeAvailable(CheebowAudioKit)
#   target_link_libraries(<your target> PRIVATE CheebowAudioKit::core)
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")
endif()

project(CheebowAudioKitSDK VERSION 0.2.0 LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
set(CHEEBOW_KIT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}" CACHE INTERNAL "CheebowAudioKit source root")
set(CHEEBOW_KIT_IS_SDK ON CACHE INTERNAL "CheebowAudioKit is the exported SDK (not the development repository)")

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
endif()

include(CheebowWarnings)

# The SDK has only the JUCE-independent Core. It has no JUCE targets, tests, apps or examples.
add_subdirectory(core)
