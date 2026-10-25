// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#include "HAP_farf.h"
#include "hexagon.h"

int hexagon_open(const char*uri, remote_handle64* handle) {
	void *tptr = NULL;

      	tptr = (void *)malloc(1);
	*handle = (remote_handle64)tptr;

	return 0;
}

/**
 * @param handle, the value returned by open
 * @retval, 0 for success, should always succeed
 */
int hexagon_close(remote_handle64 handle) {
	if (handle)
		free((void*)handle);

	return 0;
}

int hexagon_hello(remote_handle64 h, char *response, int responseLen)
{
  snprintf(response, responseLen, "Hello Hexagon!");

  return 0;
}
