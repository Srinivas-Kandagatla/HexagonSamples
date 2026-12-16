# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.20)

project(HexagonSamples
        VERSION 1.0
        DESCRIPTION "Fastrpc/Hexagon DSP sample applications"
        LANGUAGES C)

# We only support clang because we cross-compile the skel with
# --target=hexagon and link it with ld.lld.
if(NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
  message(FATAL_ERROR
    "Clang is required (CMAKE_C_COMPILER=${CMAKE_C_COMPILER}, id=${CMAKE_C_COMPILER_ID}). "
    "Re-run: cmake -DCMAKE_C_COMPILER=clang -B build")
endif()

include(GNUInstallDirs)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(HexagonSample)

add_subdirectory(hello-world)
add_subdirectory(calculator)
add_subdirectory(matrix)

# Extended samples. Built against upstream clang and the public FastRPC
# headers only; hexagon_types.h and hvx_hexagon_protos.h ship with clang
# itself, so no Hexagon SDK is needed.
add_subdirectory(mojo-hello)
add_subdirectory(calculator-hvx)
add_subdirectory(matrix-hvx)

# qhl-hello also needs a QHLHub checkout; its own CMakeLists fails loud
# if -DQHLHUB_ROOT is not passed.
if(QHLHUB_ROOT)
    add_subdirectory(qhl-hello)
endif()
