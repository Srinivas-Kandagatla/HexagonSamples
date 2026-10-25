# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause

# HexagonSample.cmake - helper for building QAIC IDL-based DSP samples.
#
# Each sample consists of:
#   NAME.idl               - Interface definition
#   NAME_imp.c             - DSP-side implementation
#   NAME_test.c            - Host-side test program
#
# From these we produce three artifacts:
#   libNAME_skel.so        - runs on the DSP (Hexagon target)
#   libNAME_stub.so        - host proxy that marshals into fastrpc
#   NAME_test              - host executable linked against the stub
#
# qaic generates NAME_skel.c, NAME_stub.c and NAME.h from NAME.idl.
#
# Usage:
#   hexagon_add_sample(hexagon)                          # simple case
#   hexagon_add_sample(calculator POST_QAIC_SED)         # fix up int64 -> int64_t
#
# The optional POST_QAIC_SED flag runs `sed 's/\<int64\>/&_t/g'` on the
# qaic output - QAIC emits `int64` which is not a valid C type; a proper
# fix belongs in qaic, but samples work around it here.

find_program(QAIC_EXECUTABLE qaic REQUIRED)
find_library(CDSPRPC_LIBRARY cdsprpc REQUIRED HINTS /usr/local/lib)
find_path(FASTRPC_INCLUDE_DIR remote.h REQUIRED
          HINTS /usr/local/include/fastrpc /usr/include/fastrpc)

# The skel is cross-compiled with --target=hexagon (ILP32) but has to pull
# stdint.h et al. from the host's multiarch libc headers - there is no
# Hexagon sysroot on typical Debian systems.  The aarch64 multiarch
# bits/wordsize.h unconditionally sets __WORDSIZE=64, which under Hexagon
# ILP32 truncates uint64_t to 32 bits and breaks the fastrpc ABI.  We
# prepend hexagon-shim/ to work around that (see hexagon-shim/bits/wordsize.h).
if(CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "aarch64")
  set(HOST_MULTIARCH_INCLUDE "/usr/include/aarch64-linux-gnu")
elseif(CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "x86_64")
  set(HOST_MULTIARCH_INCLUDE "/usr/include/x86_64-linux-gnu")
else()
  set(HOST_MULTIARCH_INCLUDE "/usr/include")
endif()

# Include search paths that qaic itself uses when parsing .idl files
# (AEEStdDef.idl, remote.idl live under inc/).
set(QAIC_IDL_INCLUDES
    -I "${CMAKE_SOURCE_DIR}/inc"
    -I "${FASTRPC_INCLUDE_DIR}")

function(hexagon_add_sample NAME)
  cmake_parse_arguments(ARG "POST_QAIC_SED" "" "" ${ARGN})

  set(_src_dir "${CMAKE_CURRENT_SOURCE_DIR}")
  set(_bin_dir "${CMAKE_CURRENT_BINARY_DIR}")
  set(_idl     "${_src_dir}/${NAME}.idl")

  set(_gen_skel   "${_bin_dir}/${NAME}_skel.c")
  set(_gen_stub   "${_bin_dir}/${NAME}_stub.c")
  set(_gen_header "${_bin_dir}/${NAME}.h")

  set(_qaic_cmds COMMAND ${QAIC_EXECUTABLE} ${QAIC_IDL_INCLUDES}
                         -o "${_bin_dir}" "${_idl}")
  if(ARG_POST_QAIC_SED)
    list(APPEND _qaic_cmds
         COMMAND sed -i "s/\\<int64\\>/&_t/g"
                 "${_gen_header}" "${_gen_stub}" "${_gen_skel}")
  endif()

  add_custom_command(
    OUTPUT  ${_gen_skel} ${_gen_stub} ${_gen_header}
    ${_qaic_cmds}
    DEPENDS ${_idl}
    COMMENT "qaic ${NAME}.idl"
    VERBATIM)

  # ---------------------------------------------------------------
  # skel: Hexagon (DSP) shared library
  # ---------------------------------------------------------------
  add_library(${NAME}_skel SHARED
              ${_gen_skel}
              "${_src_dir}/${NAME}_imp.c")

  set_target_properties(${NAME}_skel PROPERTIES
    OUTPUT_NAME              "${NAME}_skel"
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD               11)

  target_include_directories(${NAME}_skel PRIVATE
    "${_bin_dir}"
    "${CMAKE_SOURCE_DIR}/hexagon-shim"     # must come before HOST_MULTIARCH_INCLUDE
    "${FASTRPC_INCLUDE_DIR}"
    "${CMAKE_SOURCE_DIR}/inc")

  # /usr/include and the host multiarch dir would normally be stripped by
  # CMake as "implicit host paths".  We do want them for the Hexagon skel
  # build (there is no Hexagon sysroot here), so smuggle them in via raw
  # compile options.
  target_compile_options(${NAME}_skel PRIVATE
    --target=hexagon
    -O2 -Wall -Werror -Wno-unused-function
    -I/usr/include -I${HOST_MULTIARCH_INCLUDE})

  # The autotools build linked with ld.lld directly, so no CRT/libgcc was
  # ever pulled in.  Reproduce that here through clang by disabling all of
  # startfiles/libc/libgcc - the skel is standalone DSP code, symbols like
  # malloc/free/snprintf are resolved by the fastrpc shell at load time.
  target_link_options(${NAME}_skel PRIVATE
    --target=hexagon
    -fuse-ld=lld
    -shared
    -nostartfiles -nodefaultlibs
    "LINKER:-z,separate-loadable-segments"
    "LINKER:-soname,lib${NAME}_skel.so")

  # ---------------------------------------------------------------
  # stub: host (aarch64) shared library
  # ---------------------------------------------------------------
  add_library(${NAME}_stub SHARED ${_gen_stub})

  set_target_properties(${NAME}_stub PROPERTIES
    OUTPUT_NAME              "${NAME}_stub"
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD               11)

  target_include_directories(${NAME}_stub PRIVATE
    "${_bin_dir}"
    "${FASTRPC_INCLUDE_DIR}"
    "${CMAKE_SOURCE_DIR}/inc")

  target_compile_options(${NAME}_stub PRIVATE
    -O2 -Wall -Werror -Wno-unused-function -mno-outline-atomics)

  target_link_options(${NAME}_stub PRIVATE
    "LINKER:-soname,lib${NAME}_stub.so")

  # ---------------------------------------------------------------
  # test: host executable
  # ---------------------------------------------------------------
  add_executable(${NAME}_test
                 "${_src_dir}/${NAME}_test.c"
                 "${CMAKE_SOURCE_DIR}/util/util.c")

  set_target_properties(${NAME}_test PROPERTIES
    C_STANDARD 11)

  target_include_directories(${NAME}_test PRIVATE
    "${_bin_dir}"
    "${FASTRPC_INCLUDE_DIR}"
    "${CMAKE_SOURCE_DIR}/inc")

  target_compile_options(${NAME}_test PRIVATE
    -O2 -Wall -Werror)

  target_link_libraries(${NAME}_test PRIVATE
    ${NAME}_stub
    ${CDSPRPC_LIBRARY})

  # ---------------------------------------------------------------
  # install
  # ---------------------------------------------------------------
  install(TARGETS ${NAME}_skel ${NAME}_stub
          LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
  install(TARGETS ${NAME}_test
          RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endfunction()
