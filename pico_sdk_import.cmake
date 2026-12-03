# Raspberry Pi Pico SDK import for an external CMake project.
# Based on the official Raspberry Pi Pico SDK import file:
# https://github.com/raspberrypi/pico-sdk/blob/master/external/pico_sdk_import.cmake
# Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
# SPDX-License-Identifier: BSD-3-Clause
# Use this file before the project() command.

if(DEFINED ENV{PICO_SDK_PATH} AND NOT PICO_SDK_PATH)
    set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
endif()
if(DEFINED ENV{PICO_SDK_FETCH_FROM_GIT} AND NOT PICO_SDK_FETCH_FROM_GIT)
    set(PICO_SDK_FETCH_FROM_GIT "$ENV{PICO_SDK_FETCH_FROM_GIT}")
endif()
if(DEFINED ENV{PICO_SDK_FETCH_FROM_GIT_PATH} AND NOT PICO_SDK_FETCH_FROM_GIT_PATH)
    set(PICO_SDK_FETCH_FROM_GIT_PATH "$ENV{PICO_SDK_FETCH_FROM_GIT_PATH}")
endif()
if(DEFINED ENV{PICO_SDK_FETCH_FROM_GIT_TAG} AND NOT PICO_SDK_FETCH_FROM_GIT_TAG)
    set(PICO_SDK_FETCH_FROM_GIT_TAG "$ENV{PICO_SDK_FETCH_FROM_GIT_TAG}")
endif()

if(PICO_SDK_FETCH_FROM_GIT AND NOT PICO_SDK_FETCH_FROM_GIT_TAG)
    set(PICO_SDK_FETCH_FROM_GIT_TAG "master")
endif()

set(PICO_SDK_PATH "${PICO_SDK_PATH}" CACHE PATH "Path to Raspberry Pi Pico SDK")
set(PICO_SDK_FETCH_FROM_GIT "${PICO_SDK_FETCH_FROM_GIT}" CACHE BOOL "Fetch Pico SDK from Git")
set(PICO_SDK_FETCH_FROM_GIT_PATH "${PICO_SDK_FETCH_FROM_GIT_PATH}" CACHE PATH "Pico SDK download location")
set(PICO_SDK_FETCH_FROM_GIT_TAG "${PICO_SDK_FETCH_FROM_GIT_TAG}" CACHE STRING "Pico SDK Git tag")

if(NOT PICO_SDK_PATH)
    if(NOT PICO_SDK_FETCH_FROM_GIT)
        message(FATAL_ERROR "Pico SDK not found. Set PICO_SDK_PATH or PICO_SDK_FETCH_FROM_GIT=ON.")
    endif()

    include(FetchContent)
    # The SDK's import pattern predates CMake 3.30. Keep it working on CLion's CMake 4.x.
    if(POLICY CMP0169)
        cmake_policy(SET CMP0169 OLD)
    endif()

    if(PICO_SDK_FETCH_FROM_GIT_PATH)
        get_filename_component(FETCHCONTENT_BASE_DIR "${PICO_SDK_FETCH_FROM_GIT_PATH}" ABSOLUTE BASE_DIR "${CMAKE_SOURCE_DIR}")
    endif()

    FetchContent_Declare(pico_sdk
        GIT_REPOSITORY https://github.com/raspberrypi/pico-sdk.git
        GIT_TAG "${PICO_SDK_FETCH_FROM_GIT_TAG}"
        GIT_SUBMODULES_RECURSE FALSE
    )
    FetchContent_GetProperties(pico_sdk)
    if(NOT pico_sdk_POPULATED)
        message(STATUS "Downloading Raspberry Pi Pico SDK (once per build directory)")
        FetchContent_Populate(pico_sdk)
    endif()
    set(PICO_SDK_PATH "${pico_sdk_SOURCE_DIR}")
endif()

get_filename_component(PICO_SDK_PATH "${PICO_SDK_PATH}" ABSOLUTE BASE_DIR "${CMAKE_BINARY_DIR}")
if(NOT EXISTS "${PICO_SDK_PATH}/pico_sdk_init.cmake")
    message(FATAL_ERROR "PICO_SDK_PATH does not point to a Pico SDK: ${PICO_SDK_PATH}")
endif()

set(PICO_SDK_PATH "${PICO_SDK_PATH}" CACHE PATH "Path to Raspberry Pi Pico SDK" FORCE)
include("${PICO_SDK_PATH}/pico_sdk_init.cmake")
