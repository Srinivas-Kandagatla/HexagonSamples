// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

/*
 * Shim for Hexagon skel builds.
 *
 * The Hexagon target is ILP32 (long == 32 bits) but we include the aarch64
 * multiarch libc headers to satisfy stdint.h et al.  Those headers ship a
 * bits/wordsize.h that unconditionally declares __WORDSIZE 64, which makes
 * bits/types.h typedef __uint64_t to `unsigned long` — 32 bits under Hexagon
 * — and silently breaks 64-bit types (remote_handle64, uint64_t, etc.).
 *
 * Prepending this directory via -I ensures the ILP32 branch is picked and
 * uint64_t stays 8 bytes for the skel.
 */
#define __WORDSIZE 32
#define __WORDSIZE_TIME64_COMPAT32 0
