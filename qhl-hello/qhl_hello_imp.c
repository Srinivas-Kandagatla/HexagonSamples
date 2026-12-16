// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause
//
// DSP side. The HVX implementation of sin lives in QHL's qhmath_hvx
// library; this file just hands buffers to it and times the call with
// clang's __builtin_readcyclecounter(). No HAP_power/HAP_perf, no SDK.

#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "AEEStdErr.h"
#include "qhmath_hvx.h"
#include "qhl_hello.h"

int qhl_hello_open(const char * uri, remote_handle64 * h) {
    void * p = malloc(1);
    if (!p) return AEE_ENOMEMORY;
    *h = (remote_handle64) p;
    return 0;
}

int qhl_hello_close(remote_handle64 h) {
    if (h) free((void *) h);
    return 0;
}

// qhmath_hvx_sin_af needs VLEN(128)-byte aligned input and output. The
// fastrpc pool only guarantees 8-byte alignment, so memcpy into aligned
// scratch buffers and back, the same way QHLHub's own qhl_smoke sample does.
int qhl_hello_sin_f32(remote_handle64 h,
                      const float * input, int inputLen,
                      float * output, int outputLen,
                      uint64 * cycles) {
    if (inputLen != outputLen || inputLen <= 0) return AEE_EBADPARM;

    float * aligned_in  = (float *) memalign(128, inputLen * sizeof(float));
    float * aligned_out = (float *) memalign(128, outputLen * sizeof(float));
    if (!aligned_in || !aligned_out) {
        free(aligned_in); free(aligned_out);
        return AEE_ENOMEMORY;
    }
    memcpy(aligned_in, input, inputLen * sizeof(float));

    uint64_t c0 = __builtin_readcyclecounter();
    int rc = qhmath_hvx_sin_af(aligned_in, aligned_out, (uint32_t) inputLen);
    *cycles = __builtin_readcyclecounter() - c0;

    memcpy(output, aligned_out, outputLen * sizeof(float));
    free(aligned_in); free(aligned_out);
    return rc ? AEE_EFAILED : 0;
}
