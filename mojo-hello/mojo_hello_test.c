// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause
//
// Smallest useful host for the Mojo-on-Hexagon pipeline:
//   fill x and y, call vec_add_f32 on the DSP, check y against a CPU reference.

#include <errno.h>
#include <getopt.h>
#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "AEEStdErr.h"
#include "mojo_hello.h"
#include "remote.h"
#include "rpcmem.h"
#include "util.h"

static int mojo_hello_run(int domain_id, int n) {
    remote_handle64 handle = -1;
    char * uri = NULL;
    int err = get_uri(domain_id, mojo_hello_URI, strlen(mojo_hello_URI), &uri);
    if (err) return err;

    err = mojo_hello_open(uri, &handle);
    if (err) { fprintf(stderr, "open failed: 0x%x\n", err); goto out; }

    // rpcmem_alloc for the FastRPC-visible buffers so big n doesn't trip the
    // shared-memory copy ring (0x80000583); the reference stays on the host.
    size_t bytes = (size_t) n * sizeof(float);
    int fails = 0;
    float * x = rpcmem_alloc(RPCMEM_HEAP_ID_SYSTEM, RPCMEM_DEFAULT_FLAGS, bytes);
    float * y = rpcmem_alloc(RPCMEM_HEAP_ID_SYSTEM, RPCMEM_DEFAULT_FLAGS, bytes);
    float * r = malloc(bytes);
    if (!x || !y || !r) {
        fprintf(stderr, "allocation failed for n=%d\n", n);
        fails = 1;
    } else {
        for (int i = 0; i < n; i++) {
            x[i] = (i % 97) * 0.25f - 7.0f;
            y[i] = r[i] = (i % 13) * 0.5f;
            r[i] += x[i];
        }

        uint64_t pc = 0;
        err = mojo_hello_vec_add_f32(handle, x, n, y, n, &pc);
        float maxerr = 0.0f;
        for (int i = 0; i < n; i++) {
            float d = fabsf(y[i] - r[i]);
            if (d > maxerr) maxerr = d;
        }
        printf("n=%d err=0x%x maxabserr=%g cycles=%" PRIu64 " cyc/elem=%.3f\n",
            n, err, maxerr, pc, (double) pc / n);
        fails = (err != 0) || !(maxerr < 1e-5f);
    }
    if (x) rpcmem_free(x);
    if (y) rpcmem_free(y);
    free(r);

    int c = mojo_hello_close(handle);
    if (c) fprintf(stderr, "close failed: 0x%x\n", c);
    handle = -1;

    printf("%s\n", fails ? "FAIL" : "ALL OK");
    err = fails ? -1 : 0;

out:
    free(uri);
    return err;
}

int main(int argc, char * argv[]) {
    int option = 0;
    int domain_id = CDSP_DOMAIN_ID;
    int n = 4096;

    while ((option = getopt(argc, argv, "d:n:")) != -1) {
        switch (option) {
        case 'd': domain_id = atoi(optarg); break;
        case 'n':
            n = atoi(optarg);
            if (n <= 0) {
                fprintf(stderr, "-n expects a positive integer, got '%s'\n", optarg);
                return -1;
            }
            break;
        default:
            printf("Usage: mojo_hello_test [-d domain] [-n N]\n"
                   "    -d 0: ADSP   3: CDSP (default)\n"
                   "    -n N: vector length (default 4096)\n");
            return -1;
        }
    }
    if (domain_id == -1) domain_id = CDSP_DOMAIN_ID;

    printf("Starting mojo-hello on (%s)\n", get_domain_name(domain_id));
    int err = check_and_enable_unsigned_module_loading(domain_id);
    if (err) return err;
    return mojo_hello_run(domain_id, n);
}
