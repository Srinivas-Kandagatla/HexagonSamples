# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause
#
# matrix-hvx: elementwise int32 matrix add, scalar vs HVX via the
# compiler intrinsics in <hvx_hexagon_protos.h>. Upstream clang + public
# FastRPC headers only - no Hexagon SDK.

hexagon_add_sample(matrix_hvx POST_QAIC_SED)

target_compile_options(matrix_hvx_skel PRIVATE
    -mv81 -mhvx=v81 -mhvx-length=128B)

set(_types_hdr "${CMAKE_CURRENT_SOURCE_DIR}/matrix_hvx_types.h")
target_compile_options(matrix_hvx_skel PRIVATE -include "${_types_hdr}")
target_compile_options(matrix_hvx_stub PRIVATE -include "${_types_hdr}")
target_compile_options(matrix_hvx_test PRIVATE -include "${_types_hdr}")
