// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause
//
// DSP-side glue for mojo-hello. Owns the FastRPC handle and dispatches
// to the Mojo kernel exported from hex.ll. Upstream clang + public
// FastRPC headers only, no Hexagon SDK.

#include <stdlib.h>
#include <stdint.h>

#include "AEEStdErr.h"
#include "mojo_hello.h"

// Exported from hex.ll (built from kernels.mojo).
void mojo_vec_add_f32(int n, const float * x, float * y);

int mojo_hello_open(const char * uri, remote_handle64 * h) {
    void * p = malloc(1);
    if (!p) return AEE_ENOMEMORY;
    *h = (remote_handle64) p;
    return 0;
}

int mojo_hello_close(remote_handle64 h) {
    if (h) free((void *) h);
    return 0;
}

int mojo_hello_vec_add_f32(remote_handle64 h, const float * x, int nx,
                           float * y, int ny, uint64 * pcycles) {
    if (nx != ny) return AEE_EBADPARM;
    uint64_t c0 = __builtin_readcyclecounter();
    mojo_vec_add_f32(nx, x, y);
    *pcycles = __builtin_readcyclecounter() - c0;
    return 0;
}
