# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause
#
# qhl-hello: computes sin on the DSP by linking QHL's HVX math library
# (qhmath_hvx_sin_af from https://github.com/qualcomm/QHLHub). The sample
# itself has no intrinsics or assembly - QHL does all the HVX work.
#
# Upstream clang + public FastRPC headers + a QHLHub checkout. No
# Hexagon SDK required.
#
# Pass the QHLHub path with -DQHLHUB_ROOT=<path>.

set(QHLHUB_ROOT "" CACHE PATH
    "Path to a https://github.com/qualcomm/QHLHub checkout")

if(NOT QHLHUB_ROOT)
    message(FATAL_ERROR
        "qhl-hello needs QHLHUB_ROOT set to a QHLHub checkout. "
        "Re-run cmake with -DQHLHUB_ROOT=<path>.")
endif()

hexagon_add_sample(qhl_hello POST_QAIC_SED)

target_compile_options(qhl_hello_skel PRIVATE
    -mv81 -mhvx=v81 -mhvx-length=128B -mhvx-ieee-fp)

# Pull in exactly the QHL source files qhmath_hvx_sin_af needs plus its
# public and internal headers. Keeping the surface this small means
# qhl-hello builds without dragging in the rest of QHLHub.
target_sources(qhl_hello_skel PRIVATE
    "${QHLHUB_ROOT}/qhl/vector/src/qhmath_hvx/qhmath_hvx_sin_af.c")

target_include_directories(qhl_hello_skel BEFORE PRIVATE
    "${QHLHUB_ROOT}/qhl/vector/inc/qhmath_hvx"
    "${QHLHUB_ROOT}/qhl/vector/inc/internal")

# QHL ships quiet warnings; silence the ones -Werror would trip on.
target_compile_options(qhl_hello_skel PRIVATE
    -Wno-unused-but-set-variable -Wno-unused-variable)

# qaic emits bare uint32/uint64 identifiers the public AEEStdDef.h
# doesn't declare; cover all three generated units with a small shim.
set(_types_hdr "${CMAKE_CURRENT_SOURCE_DIR}/qhl_hello_types.h")
target_compile_options(qhl_hello_skel PRIVATE -include "${_types_hdr}")
target_compile_options(qhl_hello_stub PRIVATE -include "${_types_hdr}")
target_compile_options(qhl_hello_test PRIVATE -include "${_types_hdr}")

# The test on the host side compares DSP output against libm's sin().
target_link_libraries(qhl_hello_test PRIVATE m)
