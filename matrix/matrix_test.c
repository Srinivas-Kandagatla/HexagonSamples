// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <inttypes.h>
#include <unistd.h>

#include "AEEStdErr.h"
#include "matrix.h"
#include "rpcmem.h"
#include "remote.h"
#include "util.h"

void matrix_init(int *matrix1, int *matrix2, int row_sz) {
	int k = 0;
	for (int i = 0; i < row_sz; i++) {
		for (int j = 0; j < row_sz; j++) {
			*(matrix1 + i * row_sz + j) = k++;
			*(matrix2 + i * row_sz + j) = *(matrix1 + i * row_sz + j);
		}
	}
}

void matrix_print(int *matrix, int row_sz) {
	for (int i = 0; i < row_sz; i++) {
		for (int j = 0; j < row_sz; j++)
			printf("%d ", *(matrix + i * row_sz + j));
		printf("\n");
	}
}

int matrix_test(int domain_id, int row_sz) {
	remote_handle64 handle;
	char *buffer = NULL, *uri = NULL;
	int err;
	int matrix_sz = row_sz * row_sz;
	int matrix_sz_bytes = matrix_sz * sizeof(int);
	int *matrix_a = NULL, *matrix_b = NULL, *matrix_result = NULL;

	err = get_uri(domain_id, matrix_URI, strlen(matrix_URI), &uri);
	if (err)
		goto error;


	err = matrix_open(uri, &handle);
	if (!err) {
		/* allocate just one buffer for all the 3 matrix */
		buffer = (char *)rpcmem_alloc(RPCMEM_HEAP_ID_SYSTEM, RPCMEM_DEFAULT_FLAGS, matrix_sz_bytes * 3);
		if (!buffer)
			return -ENOMEM;
	
		matrix_a = (int *)buffer;
		matrix_b = (int *) (buffer + matrix_sz_bytes);
		matrix_result = (int *) ( buffer + matrix_sz_bytes * 2);
	
		matrix_init(matrix_a, matrix_b, row_sz);

		err = matrix_multiply(handle, matrix_a, matrix_sz, matrix_b, matrix_sz, row_sz, row_sz, matrix_result, matrix_sz);

		if (!err) {
			printf("Result from Matrix Multiply\n");
			matrix_print(matrix_result, row_sz);
		} else {
			printf("Error invoking matrix multiply method [%x]\n", err);
		}
		err = matrix_close(handle);
		if (err) 
			printf("ERROR 0x%x: Failed to close handle\n", err);
		handle = -1;
	}

error:
	if (uri)
		free(uri);

	rpcmem_free(buffer);
	return err;
}

int main(int argc, char* argv[])
{
	int option = 0, err;
	int domain_id = CDSP_DOMAIN_ID;
	int matrix_sz = 5;

	while ((option = getopt(argc, argv, "d:s:")) != -1) {
		switch (option) {
	    	case 'd' : 
			domain_id = atoi(optarg);
		break;
	    	case 's' : 
			matrix_sz = atoi(optarg);
		break;
		default:
			printf("Usage:\n"
				"    matrix_test [-d domain]\n\n"
				"-d domain: Run on a specific domain.\n"
				"    0: Run the example on ADSP\n"
	     			"    3: Run the example on CDSP\n"
		     		"        Default Value: 3(CDSP) for targets having CDSP and 0(ADSP) for targets not having CDSP like Agatti.\n"
				"-s matrix size: Row size for square matrix.\n"
				"    Default Value: 5\n");
                return -1;
		}
	}

	/* default to CDSP */
	if (domain_id == -1)
		domain_id = CDSP_DOMAIN_ID;

	printf("Starting test on (%s)\n", get_domain_name(domain_id));
	/* We only support Unsigned module loading */
	err = check_and_enable_unsigned_module_loading(domain_id);
	if (err)
		return err;

	return matrix_test(domain_id, matrix_sz);
}
