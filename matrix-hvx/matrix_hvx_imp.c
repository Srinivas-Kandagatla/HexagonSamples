// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause
//
// DSP-side: int32 elementwise matrix add, scalar vs HVX. Upstream clang +
// public FastRPC headers only; no Hexagon SDK.

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "AEEStdErr.h"
#include "hexagon_types.h"
#include "hvx_hexagon_protos.h"
#include "matrix_hvx.h"

int matrix_hvx_open(const char * uri, remote_handle64 * h) {
    void * p = malloc(1);
    if (!p) return AEE_ENOMEMORY;
    *h = (remote_handle64) p;
    return 0;
}

int matrix_hvx_close(remote_handle64 h) {
    if (h) free((void *) h);
    return 0;
}

static void add_scalar(const int * a, const int * b, int * r, int n) {
    for (int i = 0; i < n; i++) r[i] = a[i] + b[i];
}

// Each HVX_Vector holds 32 int32 lanes in 128-byte mode. Unaligned loads
// (HVX_UVector) make the demo work regardless of how fastrpc aligned the
// input buffers.
static void add_hvx(const int * a, const int * b, int * r, int n) {
    const HVX_UVector * ua = (const HVX_UVector *) a;
    const HVX_UVector * ub = (const HVX_UVector *) b;
    HVX_UVector * ur = (HVX_UVector *) r;
    int nblocks = n / 32;
    for (int i = 0; i < nblocks; i++) {
        ur[i] = Q6_Vw_vadd_VwVw(ua[i], ub[i]);
    }
    for (int i = nblocks * 32; i < n; i++) r[i] = a[i] + b[i];
}

int matrix_hvx_add(remote_handle64 h, int use_hvx,
                   const int * a, int aLen, const int * b, int bLen,
                   int rows, int cols,
                   int * result, int resultLen, uint64 * cycles) {
    int n = rows * cols;
    if (aLen < n || bLen < n || resultLen < n) return AEE_EBADPARM;

    uint64_t c0 = __builtin_readcyclecounter();
    if (use_hvx) add_hvx(a, b, result, n);
    else         add_scalar(a, b, result, n);
    *cycles = __builtin_readcyclecounter() - c0;
    return 0;
}
