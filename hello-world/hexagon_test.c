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
#include "hexagon.h"
#include "rpcmem.h"
#include "remote.h"
#include "util.h"

#define MAX_HELLO_SZ	64

int hexagon_hello_test(int domain_id) {
	remote_handle64 handle;
	char *buffer = NULL, *uri = NULL;
	int err;

	buffer = (char *)rpcmem_alloc(RPCMEM_HEAP_ID_SYSTEM, RPCMEM_DEFAULT_FLAGS, MAX_HELLO_SZ);
	if (!buffer)
		return -ENOMEM;

	err = get_uri(domain_id, hexagon_URI, strlen(hexagon_URI), &uri);
	if (err)
		goto error;

	err = hexagon_open(uri, &handle);
	if (!err) {
		err = hexagon_hello(handle, buffer, MAX_HELLO_SZ);
		if (!err) {
			printf("Reply for Hello from DSP = [%s]\n", buffer);
		} else {
			printf("Error invoking hello method [%x]\n", err);
		}
		err = hexagon_close(handle);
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

	while ((option = getopt(argc, argv, "d:")) != -1) {
		switch (option) {
	    	case 'd' : 
			domain_id = atoi(optarg);
		break;
		default:
			printf("Usage:\n"
				"    hexagon_test [-d domain]\n\n"
				"-d domain: Run on a specific domain.\n"
				"    0: Run the example on ADSP\n"
	     			"    3: Run the example on CDSP\n"
		     		"        Default Value: 3(CDSP) for targets having CDSP and 0(ADSP) for targets not having CDSP like Agatti.\n");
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

	return hexagon_hello_test(domain_id);
}
