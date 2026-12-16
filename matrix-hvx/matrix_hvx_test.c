// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

#include <errno.h>
#include <getopt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "AEEStdErr.h"
#include "matrix_hvx.h"
#include "remote.h"
#include "rpcmem.h"
#include "util.h"

static int run(int domain_id, const int (*shapes)[2], size_t nshapes) {
    remote_handle64 handle = -1;
    char * uri = NULL;
    int err = get_uri(domain_id, matrix_hvx_URI, strlen(matrix_hvx_URI), &uri);
    if (err) return err;
    err = matrix_hvx_open(uri, &handle);
    if (err) { fprintf(stderr, "open failed: 0x%x\n", err); free(uri); return err; }

    // FastRPC copies each plain `in sequence<>` through a shared-memory ring
    // with a few-hundred-MB ceiling per call, which trips as 0x80000583 for
    // big matrices. Using rpcmem_alloc moves the buffers to ION memory that
    // the DSP maps directly, so the limit becomes available RAM instead of
    // the ring size. The reference `ref` stays in plain malloc; it never
    // crosses the FastRPC boundary.
    int fails = 0;
    for (size_t s = 0; s < nshapes; s++) {
        int rows = shapes[s][0], cols = shapes[s][1];
        long n = (long) rows * (long) cols;
        if (n <= 0) continue;
        size_t bytes = (size_t) n * sizeof(int);
        int * a = rpcmem_alloc(RPCMEM_HEAP_ID_SYSTEM, RPCMEM_DEFAULT_FLAGS, bytes);
        int * b = rpcmem_alloc(RPCMEM_HEAP_ID_SYSTEM, RPCMEM_DEFAULT_FLAGS, bytes);
        int * r = rpcmem_alloc(RPCMEM_HEAP_ID_SYSTEM, RPCMEM_DEFAULT_FLAGS, bytes);
        int * ref = malloc(bytes);
        if (!a || !b || !r || !ref) {
            fprintf(stderr, "allocation failed for %d x %d (%zu bytes each)\n",
                rows, cols, bytes);
            if (a)   rpcmem_free(a);
            if (b)   rpcmem_free(b);
            if (r)   rpcmem_free(r);
            free(ref);
            fails++;
            continue;
        }
        for (long i = 0; i < n; i++) {
            a[i] = (int)((i * 2654435761u) ^ 0xa5a5a5a5);
            b[i] = (int)((i * 40503u) ^ 0x5a5a5a5a);
            ref[i] = a[i] + b[i];
        }

        for (int m = 0; m < 2; m++) {
            memset(r, 0, bytes);
            uint64_t cyc = 0;
            err = matrix_hvx_add(handle, m, a, (int) n, b, (int) n, rows, cols,
                                 r, (int) n, &cyc);
            int bad = memcmp(r, ref, bytes) != 0;
            printf("%-6s %5d x %6d err=0x%x cyc=%12llu%s\n",
                m ? "hvx" : "scalar", rows, cols, err, (unsigned long long) cyc,
                bad ? "  MISMATCH" : "");
            fails += (err != 0) || bad;
        }
        rpcmem_free(a); rpcmem_free(b); rpcmem_free(r); free(ref);
    }

    int c = matrix_hvx_close(handle);
    if (c) fprintf(stderr, "close failed: 0x%x\n", c);
    free(uri);
    printf("%s\n", fails ? "FAIL" : "ALL OK");
    return fails ? -1 : 0;
}

int main(int argc, char * argv[]) {
    int option = 0;
    int domain_id = CDSP_DOMAIN_ID;
    const int default_shapes[][2] = { {1,1}, {8,4}, {17,19}, {64,64}, {128,256}, {512,1024} };
    const int (*shapes)[2] = default_shapes;
    size_t nshapes = sizeof(default_shapes) / sizeof(default_shapes[0]);
    int user_shape[1][2] = { {0, 0} };
    int rows = 0, cols = 0;
    while ((option = getopt(argc, argv, "d:r:c:")) != -1) {
        switch (option) {
        case 'd': domain_id = atoi(optarg); break;
        case 'r': rows = atoi(optarg); break;
        case 'c': cols = atoi(optarg); break;
        default:
            printf("Usage: matrix_hvx_test [-d domain] [-r rows -c cols]\n"
                   "    -d 0: ADSP   3: CDSP (default)\n"
                   "    -r R -c C: run a single shape instead of the built-in sweep\n");
            return -1;
        }
    }
    if (domain_id == -1) domain_id = CDSP_DOMAIN_ID;
    if (rows || cols) {
        if (rows <= 0 || cols <= 0) {
            fprintf(stderr, "-r and -c must both be positive and given together\n");
            return -1;
        }
        user_shape[0][0] = rows; user_shape[0][1] = cols;
        shapes = user_shape;
        nshapes = 1;
    }

    printf("Starting matrix-hvx on (%s)\n", get_domain_name(domain_id));
    int err = check_and_enable_unsigned_module_loading(domain_id);
    if (err) return err;
    return run(domain_id, shapes, nshapes);
}
