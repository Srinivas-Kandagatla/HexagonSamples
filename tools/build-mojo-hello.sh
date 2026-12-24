#!/usr/bin/env bash
# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause
#
# Build mojo-hello with its kernel regenerated from kernels.mojo by a
# Hexagon-capable Mojo: a nightly `mojo` + `max`, plus Modular's Dragonfly
# compiler plugin built from https://github.com/modular/modular (main).
# See "Regenerating the Mojo IR" in README.md for the manual steps.
#
# Usage:
#   tools/build-mojo-hello.sh [extra cmake args...]
#
# Extra args go to the cmake configure step, e.g. FastRPC paths CMake
# can't find on its own:
#   tools/build-mojo-hello.sh -DQAIC_EXECUTABLE=/path/to/qaic \
#       -DCDSPRPC_LIBRARY=/path/to/libcdsprpc.so \
#       -DFASTRPC_INCLUDE_DIR=/path/to/incs
#
# Environment overrides (defaults in brackets):
#   MODULAR_DIR  modular checkout                    [~/modular]
#   VENV         venv for nightly mojo + max         [~/mojo-hexagon]
#   BUILD_DIR    cmake build directory               [<repo>/build_mojo]
#   CC           clang 22 or later                   [clang]
#
# Missing pieces are created (clone, plugin build, venv); existing ones
# are reused. The first plugin build compiles a lot and can take a while.
set -euo pipefail

REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
MODULAR_DIR=${MODULAR_DIR:-$HOME/modular}
VENV=${VENV:-$HOME/mojo-hexagon}
BUILD_DIR=${BUILD_DIR:-$REPO/build_mojo}
CC=${CC:-clang}

PLUGIN_REL=bazel-bin/plugins/dragonfly/Mojo/libmojo-compiler-plugin.so

# 1. Dragonfly compiler plugin. It is on modular main only; no Mojo
#    release tag carries it yet.
if [ ! -d "$MODULAR_DIR" ]; then
    git clone --depth 1 https://github.com/modular/modular.git "$MODULAR_DIR"
fi
if [ ! -e "$MODULAR_DIR/$PLUGIN_REL" ]; then
    (cd "$MODULAR_DIR" && ./bazelw build //plugins/dragonfly/Mojo:mojo-compiler-plugin)
fi
# The plugin links libraries inside Bazel's output tree: use it in place.
export MODULAR_MOJO_MAX_MOJO_PLUGIN_PATHS
MODULAR_MOJO_MAX_MOJO_PLUGIN_PATHS=$(realpath "$MODULAR_DIR/$PLUGIN_REL")
echo "plugin: $MODULAR_MOJO_MAX_MOJO_PLUGIN_PATHS"

# 2. Nightly mojo + max matching the plugin's source revision, read from
#    the checkout's latest "[Release] Pin lockfiles to Mojo X, MAX Y".
#    Without max, mojo stops with "please install MAX for accelerator
#    support".
MOJO=$VENV/bin/mojo
if [ ! -x "$MOJO" ]; then
    pin=$(git -C "$MODULAR_DIR" log -1 --format=%s --grep='Pin lockfiles to Mojo')
    MOJO_VER=$(sed -n 's/.*Mojo \([^,]*\),.*/\1/p' <<<"$pin")
    MAX_VER=$(sed -n 's/.*MAX \(.*\)$/\1/p' <<<"$pin")
    if [ -z "$MOJO_VER" ] || [ -z "$MAX_VER" ]; then
        echo "error: cannot read the pinned Mojo/MAX versions from: '$pin'" >&2
        exit 1
    fi
    python3 -m venv "$VENV"
    "$VENV/bin/pip" install --pre "mojo==$MOJO_VER" "max==$MAX_VER" \
        --extra-index-url https://whl.modular.com/nightly/simple/
fi
echo "mojo:   $MOJO ($("$MOJO" --version 2>/dev/null))"

# 3. With the plugin loaded, mojo must list the Hexagon target.
if ! "$MOJO" build --print-supported-targets 2>/dev/null | grep -q hexagon; then
    echo "error: $MOJO lists no hexagon target with this plugin." >&2
    echo "       Check that the venv's mojo matches the plugin's checkout." >&2
    exit 1
fi
echo "hexagon target: ok"

# 4. Configure and build; CMake checks MOJO once and regenerates hex.ll.
cmake -S "$REPO" -B "$BUILD_DIR" -DCMAKE_C_COMPILER="$CC" -DMOJO="$MOJO" "$@"
cmake --build "$BUILD_DIR" --target mojo_hello_skel mojo_hello_test

cat <<EOF

Built in $BUILD_DIR/mojo-hello. To run on the CDSP:
  cd $BUILD_DIR/mojo-hello
  ADSP_LIBRARY_PATH=\$PWD DSP_LIBRARY_PATH=\$PWD ./mojo_hello_test -d 3
The skel targets v81 (Snapdragon X2 Elite); see "Picking a DSP
architecture" in README.md for older DSPs.
EOF
