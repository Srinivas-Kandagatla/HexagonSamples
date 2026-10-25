# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause

# qaic emits `int64` in the generated files; fix it up to `int64_t`.
hexagon_add_sample(calculator POST_QAIC_SED)
