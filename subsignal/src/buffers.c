// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// The host owns the output buffers and dispatches parallel renderer jobs.
#include "format.h"
#include <dispatch/dispatch.h>
_Alignas(128) Image pix,stage;
_Alignas(128) float depth3[H][W];
float song[DURATION*RATE][2];

void parallel(size_t n,void *data,void (*fn)(void *,size_t)){
    dispatch_apply_f(n,dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE,0),data,fn);
}
