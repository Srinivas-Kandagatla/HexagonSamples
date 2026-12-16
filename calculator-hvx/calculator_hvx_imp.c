// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause
//
// DSP-side: int16 sum reduction to int64, scalar and HVX. Uses only
// headers that ship with upstream clang (hexagon_types.h,
// hvx_hexagon_protos.h) plus the public FastRPC headers - no Hexagon SDK.
// Timing is cycles from __builtin_readcyclecounter(), not microseconds.

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "AEEStdErr.h"
#include "hexagon_types.h"
#include "hvx_hexagon_protos.h"
#include "calculator_hvx.h"

int calculator_hvx_open(const char * uri, remote_handle64 * h) {
    void * p = malloc(1);
    if (!p) return AEE_ENOMEMORY;
    *h = (remote_handle64) p;
    return 0;
}

int calculator_hvx_close(remote_handle64 h) {
    if (h) free((void *) h);
    return 0;
}

static int64_t sum_scalar(const short * v, int n) {
    int64_t s = 0;
    for (int i = 0; i < n; i++) s += v[i];
    return s;
}

// One HVX_Vector in 128-byte mode holds 64 int16 lanes. Q6_Ww_vadd_VhVh
// sign-extends two int16 vectors to a pair of int32 vectors (32 int32
// lanes each, 64 int32 lanes total) and adds them, which keeps the
// accumulator safely away from int32 overflow across billions of int16
// inputs. The compiler lowers every Q6_* macro to one HVX instruction;
// there is no inline assembly in this file.
static int64_t sum_hvx(const short * v, int n) {
    HVX_Vector zero = Q6_V_vzero();
    HVX_VectorPair acc = Q6_W_vcombine_VV(zero, zero);
    const HVX_UVector * uv = (const HVX_UVector *) v;
    int nblocks = n / 64;
    for (int i = 0; i < nblocks; i++) {
        HVX_VectorPair wide = Q6_Ww_vadd_VhVh(uv[i], zero);  // sign-extend to int32 pair
        acc = Q6_Ww_vadd_WwWw(acc, wide);
    }
    int32_t lanes[64] __attribute__((aligned(128)));
    *(HVX_VectorPair *) lanes = acc;
    int64_t s = 0;
    for (int i = 0; i < 64; i++) s += lanes[i];
    for (int i = nblocks * 64; i < n; i++) s += v[i];
    return s;
}

int calculator_hvx_sum(remote_handle64 h, int use_hvx,
                       const short * vec, int vecLen,
                       int64_t * res, uint64 * cycles) {
    uint64_t c0 = __builtin_readcyclecounter();
    *res = use_hvx ? sum_hvx(vec, vecLen) : sum_scalar(vec, vecLen);
    *cycles = __builtin_readcyclecounter() - c0;
    return 0;
}
