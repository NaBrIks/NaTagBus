# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Oleg Kozhevnikov

if(COMMAND idf_component_register)
    idf_component_register(
        SRCS "src/natagbus.cpp"
        INCLUDE_DIRS "include"
    )
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
    return()
endif()

cmake_minimum_required(VERSION 3.20)
project(NaTagBus VERSION 0.1.0 LANGUAGES CXX)

add_library(natagbus STATIC
    src/natagbus.cpp
)
add_library(NaTagBus::NaTagBus ALIAS natagbus)

target_include_directories(natagbus
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_compile_features(natagbus PUBLIC cxx_std_17)

option(NATAGBUS_BUILD_TESTS "Build NaTagBus C++ unit tests" OFF)
if(NATAGBUS_BUILD_TESTS AND CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    enable_testing()
    add_subdirectory(tests/cpp)
endif()
