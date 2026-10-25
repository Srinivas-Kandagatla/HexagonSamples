// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#include "HAP_farf.h"
#include "matrix.h"

int matrix_open(const char*uri, remote_handle64* handle) {
   void *tptr = NULL;
   tptr = (void *)malloc(1);
   *handle = (remote_handle64)tptr;
   return 0;
}

int matrix_close(remote_handle64 handle) {
   if (handle)
      free((void*)handle);
   return 0;
}

int matrix_add(remote_handle64 h, const int* a, int aLen, const int* b, int bLen, int rows, int clos, int* result, int resultLen) {
	return 0;
}

int matrix_multiply(remote_handle64 h, const int* a, int aLen, const int* b, int bLen, int rows, int cols, int* result, int resultLen)
{
	for (int i = 0; i < rows; i++) {
		for (int j = 0; j < cols; j++) {
			for (int k = 0; k < rows; k++) {
				*(result + i * rows + j) += (*(a + i *rows + k)) * (*(b + k * rows + j));
			}
		}
	}

	return 0;
}
