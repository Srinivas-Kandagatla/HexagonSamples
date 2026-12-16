# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause
#
# calculator-hvx: sums an int16 vector on the DSP, scalar vs HVX. The HVX
# version uses the Q6_* intrinsics from clang's <hvx_hexagon_protos.h> and
# builds against upstream clang + the public FastRPC headers only -
# no Hexagon SDK required.

hexagon_add_sample(calculator_hvx POST_QAIC_SED)

# HVX v81 in 128-byte mode. Nothing else to include - hexagon_types.h and
# hvx_hexagon_protos.h ship with clang itself, and AEEStdDef.h / remote.h /
# HAP_farf.h come from the public FastRPC headers.
target_compile_options(calculator_hvx_skel PRIVATE
    -mv81 -mhvx=v81 -mhvx-length=128B)

# qaic emits bare `uint32`/`uint64` which the public AEEStdDef.h doesn't
# declare; a one-file shim covers all three generated units.
set(_types_hdr "${CMAKE_CURRENT_SOURCE_DIR}/calculator_hvx_types.h")
target_compile_options(calculator_hvx_skel PRIVATE -include "${_types_hdr}")
target_compile_options(calculator_hvx_stub PRIVATE -include "${_types_hdr}")
target_compile_options(calculator_hvx_test PRIVATE -include "${_types_hdr}")
