// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

#include <errno.h>
#include <getopt.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "AEEStdErr.h"
#include "qhl_hello.h"
#include "remote.h"
#include "util.h"

static int run(int domain_id) {
    remote_handle64 handle = -1;
    char * uri = NULL;
    int err = get_uri(domain_id, qhl_hello_URI, strlen(qhl_hello_URI), &uri);
    if (err) return err;
    err = qhl_hello_open(uri, &handle);
    if (err) { fprintf(stderr, "open failed: 0x%x\n", err); free(uri); return err; }

    const int sizes[] = { 32, 1024, 65536, 1048576 };
    int fails = 0;
    for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
        int n = sizes[s];
        float * in  = malloc(n * sizeof(float));
        float * out = malloc(n * sizeof(float));
        for (int i = 0; i < n; i++) in[i] = (float) i * 0.001f;

        uint64_t cyc = 0;
        err = qhl_hello_sin_f32(handle, in, n, out, n, &cyc);
        double max_err = 0.0;
        for (int i = 0; i < n; i++) {
            double e = fabs((double) out[i] - sin((double) in[i]));
            if (e > max_err) max_err = e;
        }
        int bad = !(max_err < 1e-3);
        printf("sin  n=%8d err=0x%x max_abs_err=%.2e cyc=%10llu%s\n",
            n, err, max_err, (unsigned long long) cyc,
            bad ? "  BAD" : "");
        fails += (err != 0) || bad;
        free(in); free(out);
    }

    int c = qhl_hello_close(handle);
    if (c) fprintf(stderr, "close failed: 0x%x\n", c);
    free(uri);
    printf("%s\n", fails ? "FAIL" : "ALL OK");
    return fails ? -1 : 0;
}

int main(int argc, char * argv[]) {
    int option = 0;
    int domain_id = CDSP_DOMAIN_ID;
    while ((option = getopt(argc, argv, "d:")) != -1) {
        switch (option) {
        case 'd': domain_id = atoi(optarg); break;
        default:
            printf("Usage: qhl_hello_test [-d domain]\n"
                   "    0: ADSP   3: CDSP (default)\n");
            return -1;
        }
    }
    if (domain_id == -1) domain_id = CDSP_DOMAIN_ID;

    printf("Starting qhl-hello on (%s)\n", get_domain_name(domain_id));
    int err = check_and_enable_unsigned_module_loading(domain_id);
    if (err) return err;
    return run(domain_id);
}
