# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause
#
# mojo-hello: smallest Mojo-on-Hexagon sample. kernels.mojo is compiled
# to LLVM IR; the build just feeds the IR to clang --target=hexagon.
#
# The default build uses the IR checked in next to kernels.mojo, so no
# Mojo compiler is required. Pass -DMOJO=/path/to/mojo at configure time
# to regenerate the IR from kernels.mojo instead - then only clang + a
# Mojo build with Hexagon codegen are needed, still no Hexagon SDK.
#
# Native Hexagon codegen lives in Modular's `mojo` compiler from the
# Dragonfly plugin at https://github.com/modular/modular. A worked
# end-to-end example (Mojo kernel plus FastRPC skel for Snapdragon X2
# Elite's on-device Hexagon NPU) lives there at
# plugins/dragonfly/examples/hexagon-ondevice/.

hexagon_add_sample(mojo_hello)

# HVX v81 in 128-byte mode for the DSP code.
target_compile_options(mojo_hello_skel PRIVATE
    -mv81 -mhvx=v81 -mhvx-length=128B)

# qaic emits bare uint32/uint64 identifiers that the public AEEStdDef.h
# doesn't declare; inject a small typedef header for the three targets.
set(_types_hdr "${CMAKE_CURRENT_SOURCE_DIR}/mojo_hello_types.h")
target_compile_options(mojo_hello_skel PRIVATE -include "${_types_hdr}")
target_compile_options(mojo_hello_stub PRIVATE -include "${_types_hdr}")
target_compile_options(mojo_hello_test PRIVATE -include "${_types_hdr}")

# hex.ll source: either regenerated from kernels.mojo, or the checked-in copy.
set(_kernels "${CMAKE_CURRENT_SOURCE_DIR}/kernels.mojo")
set(_hex_obj "${CMAKE_CURRENT_BINARY_DIR}/hex.o")

if(MOJO)
    set(_hex_ll "${CMAKE_CURRENT_BINARY_DIR}/hex.ll")
    add_custom_command(
        OUTPUT  ${_hex_ll}
        COMMAND ${MOJO} build --emit=llvm
                --target-triple=hexagon-unknown-unknown-elf
                --target-cpu=hexagonv81
                --target-features=+hvx,+hvx-length128b,+hvx-qfloat,+hvxv81,+v81,-long-calls
                ${_kernels} -o ${_hex_ll}
        DEPENDS ${_kernels}
        COMMENT "mojo -> Hexagon LLVM IR (kernels.mojo)"
        VERBATIM)
else()
    set(_hex_ll "${CMAKE_CURRENT_SOURCE_DIR}/hex.ll")
endif()

# hex.ll -> hex.o via clang in HVX mode, linked into the skel.
add_custom_command(
    OUTPUT  ${_hex_obj}
    COMMAND ${CMAKE_C_COMPILER}
            --target=hexagon -mv81 -mhvx=v81 -mhvx-length=128B
            -O2 -fPIC -Wno-override-module
            -x ir -c ${_hex_ll} -o ${_hex_obj}
    DEPENDS ${_hex_ll}
    COMMENT "clang --target=hexagon on Mojo IR (hex.ll)"
    VERBATIM)

target_sources(mojo_hello_skel PRIVATE ${_hex_obj})
