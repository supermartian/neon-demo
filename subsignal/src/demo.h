// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#ifndef DEMO_H
#define DEMO_H
#include "format.h"
#include "compact/plan.h"
#define PI 3.14159265358979323846f
// Parallel jobs join before the next pass reuses stage.
extern Image *const pixels,*const backgroundPixels;
#define pix (*pixels)
#define stage (*backgroundPixels)
typedef struct {
    float t, x, y, h, eye, green, peach, pulse;
    float yaw,pitch,roll,lens,pivot,aimz,surge,sink;
} Frame;

#define COUNT(a) (int)(sizeof(a)/sizeof(*(a)))
static inline float fract(float x){return x-floorf(x);}
static inline float sq(float x){return x*x;}
static inline float fourth(float x){return sq(sq(x));}
static inline uint32_t hash32(uint32_t x){
    x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;return x^(x>>16);
}
static inline float randf(uint32_t x){return (hash32(x)>>8)*0x1p-24f;}
static inline float sat(float x){return x<0?0:x>1?1:x;}
static inline float mixf(float a,float b,float q){return a+(b-a)*q;}
static inline float smooth(float a,float b,float x){float u=sat((x-a)/(b-a));return u*u*(3-2*u);}
// Smooth value noise on a periodic, power-of-two grid.
static inline float noise2(int n,const float m[n][n],float u,float v){
    int x=floorf(u),y=floorf(v),a=(x+1)&(n-1),b=(y+1)&(n-1);
    u-=x;v-=y;x&=n-1;y&=n-1;
    u=u*u*(3-2*u);v=v*v*(3-2*v);
    return mixf(mixf(m[y][x],m[y][a],u),mixf(m[b][x],m[b][a],u),v);
}
// Integral of a smooth velocity ramp, shared by both fly-throughs.
static inline float travel(float t,float a,float b){
    float u=sat((t-a)/(b-a));
    return (b-a)*u*u*u*(1-.5f*u)+fmaxf(0,t-b);
}
static inline int bytecl(int x){return x<0?0:x>255?255:x;}
static inline uint32_t rgb(int r,int g,int b){return 0xff000000u | (bytecl(r)<<16) | (bytecl(g)<<8) | bytecl(b);}
static inline uint32_t avg(uint32_t a,uint32_t b){return (a&b)+(((a^b)&0xfefefefe)>>1);}
static inline uint32_t composite(uint32_t a,uint32_t b,unsigned t){
    unsigned m=0xff00ffu,q=256-t;
    return 0xff000000u|((((a&m)*q+(b&m)*t)>>8)&m)|((((a&0xff00)*q+(b&0xff00)*t)>>8)&0xff00);
}
static inline uint32_t mixc(uint32_t a,uint32_t b,float q){return composite(a,b,256*sat(q));}
static inline void dot(int x,int y,uint32_t c,float a){
    if((unsigned)x<W&&(unsigned)y<H)pix[y][x]=mixc(pix[y][x],c,a);
}
// All drawing accepts 0xRRGGBB or 0xffRRGGBB and separate opacity, 0..1.
void rect(float x0,float y0,float x1,float y1,uint32_t c,float a);
void line(float x0,float y0,float x1,float y1,float thickness,uint32_t c,float a);
void ellipse(float x,float y,float rx,float ry,uint32_t c,float a);
void glow(float x,float y,float rx,float ry,uint32_t c,float strength); // additive
void tri(float x0,float y0,float x1,float y1,float x2,float y2,uint32_t c,float a);
void quad(float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,uint32_t c,float a);
void gradient(uint32_t top,uint32_t bottom);
void figure_init(void);
void figure(const Frame *f);
void forest_init(void);
void forest(const Frame *f,int front);
void cloud_init(void);
void cloud(const Frame *f,int front);
float level(float t,int column);
void parallel(size_t count,void *data,void (*fn)(void *,size_t));
void init(void);
Frame camera(double time);
void render(double time);
#endif
