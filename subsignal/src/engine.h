// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#ifndef ENGINE_H
#define ENGINE_H
#include "demo.h"
void neon_reduce(const uint32_t *, uint32_t *, int);
void neon_grade(uint32_t *,const uint32_t *,const uint8_t *,const uint8_t *,int);
void neon_blend(uint32_t *,const uint32_t *,int,int);
void fx_init(void);
void finish(float t);
void focus(const Frame *f,float weight);
void alley_init(void);
void optics(const Frame *f);
void alley(const Frame *f);
void submerged(const Frame *f);
void dive(const Frame *f);
extern float (*const audio)[DURATION*RATE][2];
#define song (*audio)
void music_init(void);
void music(float *out, int start, int frames);
static inline float rnd(uint32_t *s){
    uint32_t x=*s;
    x ^= x<<13; x ^= x>>17; x ^= x<<5;
    *s=x;return (x>>8)*0x1p-24f;
}
#endif
