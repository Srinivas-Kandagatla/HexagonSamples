// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause
//
// Host side: feeds a handful of sizes to both the scalar and HVX paths and
// checks the DSP result against a CPU-side reference sum.

#include <errno.h>
#include <getopt.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "AEEStdErr.h"
#include "calculator_hvx.h"
#include "remote.h"
#include "rpcmem.h"
#include "util.h"

static int run(int domain_id, const int * sizes, size_t nsizes) {
    remote_handle64 handle = -1;
    char * uri = NULL;
    int err = get_uri(domain_id, calculator_hvx_URI, strlen(calculator_hvx_URI), &uri);
    if (err) return err;
    err = calculator_hvx_open(uri, &handle);
    if (err) { fprintf(stderr, "open failed: 0x%x\n", err); free(uri); return err; }

    // rpcmem_alloc gives us ION-backed memory that FastRPC maps into the DSP
    // directly instead of copying through its shared-memory ring. Keeps huge
    // vectors from failing with 0x80000583; the ceiling becomes available RAM.
    int fails = 0;
    for (size_t s = 0; s < nsizes; s++) {
        int n = sizes[s];
        if (n <= 0) continue;
        size_t bytes = (size_t) n * sizeof(short);
        short * v = rpcmem_alloc(RPCMEM_HEAP_ID_SYSTEM, RPCMEM_DEFAULT_FLAGS, bytes);
        if (!v) {
            fprintf(stderr, "allocation failed for n=%d (%zu bytes)\n", n, bytes);
            fails++;
            continue;
        }
        int64_t cpu_sum = 0;
        for (int i = 0; i < n; i++) {
            v[i] = (short)((i * 2654435761u) ^ 0xa5a5);
            cpu_sum += v[i];
        }

        for (int m = 0; m < 2; m++) {
            int64_t res = 0; uint64_t cyc = 0;
            err = calculator_hvx_sum(handle, m, v, n, &res, &cyc);
            int bad = (res != cpu_sum);
            printf("%-6s n=%9d err=0x%x sum=%+20" PRId64 " expected=%+20" PRId64 " cyc=%12llu",
                m ? "hvx" : "scalar", n, err, res, cpu_sum, (unsigned long long) cyc);
            if (bad) printf("  MISMATCH");
            printf("\n");
            fails += (err != 0) || bad;
        }
        rpcmem_free(v);
    }

    int c = calculator_hvx_close(handle);
    if (c) fprintf(stderr, "close failed: 0x%x\n", c);
    free(uri);
    printf("%s\n", fails ? "FAIL" : "ALL OK");
    return fails ? -1 : 0;
}

int main(int argc, char * argv[]) {
    int option = 0;
    int domain_id = CDSP_DOMAIN_ID;
    const int default_sizes[] = { 1, 63, 64, 65, 1000, 65536, 1048576 };
    const int * sizes = default_sizes;
    size_t nsizes = sizeof(default_sizes) / sizeof(default_sizes[0]);
    int user_n = 0;
    while ((option = getopt(argc, argv, "d:n:")) != -1) {
        switch (option) {
        case 'd': domain_id = atoi(optarg); break;
        case 'n':
            user_n = atoi(optarg);
            if (user_n <= 0) {
                fprintf(stderr, "-n expects a positive integer, got '%s'\n", optarg);
                return -1;
            }
            sizes = &user_n;
            nsizes = 1;
            break;
        default:
            printf("Usage: calculator_hvx_test [-d domain] [-n N]\n"
                   "    -d 0: ADSP   3: CDSP (default)\n"
                   "    -n N: run a single size instead of the built-in sweep\n");
            return -1;
        }
    }
    if (domain_id == -1) domain_id = CDSP_DOMAIN_ID;

    printf("Starting calculator-hvx on (%s)\n", get_domain_name(domain_id));
    int err = check_and_enable_unsigned_module_loading(domain_id);
    if (err) return err;
    return run(domain_id, sizes, nsizes);
}
