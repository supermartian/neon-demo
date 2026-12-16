// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

.section __TEXT,__sound,regular,no_dead_strip
.p2align 4
.globl _recording, _recordingEnd
_recording:
.incbin "media/Song.m4a"
_recordingEnd:
.globl _curves, _curvesEnd
_curves:
.incbin "build/curves.xz"
_curvesEnd:
