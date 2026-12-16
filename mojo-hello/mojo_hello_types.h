// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause
//
// qaic emits bare `uint32` / `uint64` in the generated stub and skel, but
// only `_t` variants live in the public FastRPC AEEStdDef.h. Pulled in via
// -include for the host stub and test so the generated sources compile
// unchanged. The DSP skel instead picks up the Hexagon SDK's AEEStdDef.h
// which already defines them.

#ifndef MOJO_HELLO_TYPES_H
#define MOJO_HELLO_TYPES_H

#include <stdint.h>

typedef uint32_t uint32;
typedef uint64_t uint64;

#endif
