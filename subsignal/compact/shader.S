// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// The only operations visible to the CPU shaders.  No file or process APIs.
.text
.p2align 4
.globl _passes
_passes:
    b _init
    b _render
    b _music_init
    b _music

.macro maths name
    .globl _\name
_\name:
    adrp x16, L\name@PAGE
    ldr x16, [x16,L\name@PAGEOFF]
    br x16
    .section __TEXT,__inputs,regular
L\name:
    .quad 0
    .text
.endmacro
.section __TEXT,__inputs,regular
.p2align 3
.globl _pixels,_backgroundPixels,_actorZ,_audio,___stack_chk_guard
_pixels: .quad 0
_backgroundPixels: .quad 0
_actorZ: .quad 0
_audio: .quad 0
___stack_chk_guard: .quad 0
.text
maths sinf
maths cosf
maths __sincosf_stret
maths asinf
maths atan2f
maths atanf
maths expf
maths exp2f
maths logf
maths fmod
maths bzero
maths memcpy
maths parallel
maths __stack_chk_fail
maths __chkstk_darwin
