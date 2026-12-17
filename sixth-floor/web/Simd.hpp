// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT
#pragma once
#include <cmath>

// Clang vectors preserve Apple's padded float3 stride and swizzle semantics.
using simd_float2 = float __attribute__((ext_vector_type(2)));
using simd_float3 = float __attribute__((ext_vector_type(3)));
using simd_float4 = float __attribute__((ext_vector_type(4)));
inline float simd_dot(simd_float3 a, simd_float3 b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}
inline float simd_dot(simd_float2 a, simd_float2 b) { return a.x*b.x + a.y*b.y; }
inline simd_float3 simd_cross(simd_float3 a, simd_float3 b) {
    return a.yzx*b.zxy - a.zxy*b.yzx;
}
template<class T> inline float simd_length_squared(T v) { return simd_dot(v, v); }
template<class T> inline float simd_length(T v) { return sqrtf(simd_length_squared(v)); }
template<class T> inline float simd_distance(T a,T b) { return simd_length(a-b); }
inline float simd_rsqrt(float x) { return 1.f/sqrtf(x); }
struct simd_quatf { simd_float3 v; float w; };
inline simd_quatf simd_quaternion(float angle, simd_float3 axis) {
    return {axis*sinf(angle*.5f), cosf(angle*.5f)};
}
inline simd_quatf simd_quaternion(simd_float3 from, simd_float3 to) {
    simd_float3 v = simd_cross(from, to);
    float w = 1+simd_dot(from, to);
    if(w < 1e-6f) {
        v = simd_cross(from, fabsf(from.x)<.8f ? simd_float3{1,0,0} : simd_float3{0,1,0});
        w = 0;
    }
    float r = simd_rsqrt(simd_dot(v,v)+w*w);
    return {v*r,w*r};
}
inline simd_quatf simd_mul(simd_quatf a, simd_quatf b) {
    return {a.v*b.w+b.v*a.w+simd_cross(a.v,b.v), a.w*b.w-simd_dot(a.v,b.v)};
}
inline simd_float3 simd_act(simd_quatf q, simd_float3 v) {
    return v+2.f*simd_cross(q.v,simd_cross(q.v,v)+q.w*v);
}
struct Axes { simd_float3 columns[3]; };
inline Axes simd_matrix3x3(simd_quatf q) {
    return {{simd_act(q,simd_float3{1,0,0}),simd_act(q,simd_float3{0,1,0}),simd_act(q,simd_float3{0,0,1})}};
}
