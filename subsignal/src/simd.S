// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// BGRA. Volatile registers only. Counts are multiples of the loop width.
.text
.p2align 4
.globl _neon_grade
// x0 framebuffer, x1 bloom, x2 gain, x3 biased grain, w4 pixels
_neon_grade:
    movi v16.8b, #128
    movi v27.8b, #255
1:  ld4 {v0.8b,v1.8b,v2.8b,v3.8b}, [x0]
    ldr d17, [x2], #8
    ldr d18, [x3], #8
    ld4 {v4.8b,v5.8b,v6.8b,v7.8b}, [x1], #32
    umull v19.8h, v0.8b, v17.8b
    umull v20.8h, v1.8b, v17.8b
    umull v21.8h, v2.8b, v17.8b
    usubl v22.8h, v18.8b, v16.8b
    uaddw v0.8h, v22.8h, v4.8b
    uaddw v1.8h, v22.8h, v5.8b
    uaddw v2.8h, v22.8h, v6.8b
    ursra v0.8h, v19.8h, #8
    ursra v1.8h, v20.8h, #8
    ursra v2.8h, v21.8h, #8
    sqxtun v24.8b, v0.8h
    sqxtun v25.8b, v1.8h
    sqxtun v26.8b, v2.8h
    st4 {v24.8b,v25.8b,v26.8b,v27.8b}, [x0], #32
    subs w4,w4,#8
    b.ne 1b
    ret

.p2align 4
.globl _neon_blend
// src + round((overlay-src)*alpha/256). Modulo arithmetic covers 0..256.
_neon_blend:
    dup v16.8h, w2
1:  ldr q0,[x0]
    ldr q1,[x1],#16
    usubl v2.8h,v1.8b,v0.8b
    usubl2 v3.8h,v1.16b,v0.16b
    mul v2.8h,v2.8h,v16.8h
    mul v3.8h,v3.8h,v16.8h
    rshrn v2.8b,v2.8h,#8
    rshrn2 v2.16b,v3.8h,#8
    add v0.16b,v0.16b,v2.16b
    str q0,[x0],#16
    subs w3,w3,#4
    b.ne 1b
    ret

.globl _neon_reduce
// 2x2 box on a pair of scanlines.
_neon_reduce:
    add x3, x0, w2, uxtw #2
1:  ld2 {v0.4s,v1.4s}, [x0], #32
    ld2 {v2.4s,v3.4s}, [x3], #32
    urhadd v0.16b, v0.16b, v1.16b
    urhadd v2.16b, v2.16b, v3.16b
    urhadd v0.16b, v0.16b, v2.16b
    str q0, [x1], #16
    subs w2,w2,#8
    b.ne 1b
    ret
