// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#ifndef MESH_H
#define MESH_H
#include "demo.h"

// +X right, +Y down from crown, +Z toward viewer. Roll follows projection.
typedef struct {float x,y,z;} V3;
typedef struct {float x,y,q,r,g,b;} Vert; // pixel position, lens/depth, color 0..255
static inline V3 v3(float x,float y,float z){return (V3){x,y,z};}
static inline V3 add3(V3 a,V3 b){return v3(a.x+b.x,a.y+b.y,a.z+b.z);}
static inline V3 sub3(V3 a,V3 b){return v3(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline V3 mul3(V3 a,float k){return v3(a.x*k,a.y*k,a.z*k);}
static inline V3 blend3(V3 a,V3 b,float t){return add3(a,mul3(sub3(b,a),t));}
static inline float dot3(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V3 cross3(V3 a,V3 b){return v3(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static inline V3 unit3(V3 a){return mul3(a,1/sqrtf(fmaxf(dot3(a,a),1e-16f)));}
enum { STEEL, DARK, GOLD, SKIN, GLASS, LIGHT }; // cool metal, black metal, warm, softer, glossy, unlit
V3 project3(V3 p); // returns x, y, q=lens/depth in .z; q<=0 behind camera
V3 view3(V3 p); // normalized vector from p towards camera
Vert lit3(V3 p,V3 normal,uint32_t color,int material); // outward normal, unlit base color
Vert raw3(V3 p,uint32_t color); // unlit fixed color same as LIGHT
void tri3(Vert a,Vert b,Vert c); // two-sided, per-vertex shading
void quad3(Vert a,Vert b,Vert c,Vert d); // perimeter order
void face3(V3 a,V3 b,V3 c,uint32_t color,int material); // flat; either winding
void panel3(V3 a,V3 b,V3 c,V3 d,uint32_t color,int material); // flat; either winding
// Zero marks the background. Larger q is closer.
extern float (*const actorZ)[H][W];
#define depth3 (*actorZ)
void setup3(const Frame *f); // called before scene, then figure() clears depth and draws
void mirror(const Frame *f,V3 foot);
void head_init(void);
void armor_init(void);
void aura3d(const Frame *f);
typedef struct {V3 x,y,z,p;} Bone;
void place(Bone b);
float pose(float t);
static inline float skim(float t){return smooth(42.2f,43.8f,t)*smooth(57.1f,55.1f,t);}
V3 posed(int i,V3 v);
void tether(const Frame *f);
void head3d(const Frame *f);
void armor3d(const Frame *f);
#endif
