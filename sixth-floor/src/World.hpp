// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
#ifdef __wasm__
#include "../web/Simd.hpp"
#else
#include <simd/simd.h>
#include <arm_neon.h>
#include <thread>
#endif
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>
#include <cstdint>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <chrono>
using V = simd_float3;
using F4 = simd_float4;
using C = uint32_t;
constexpr float PI = 3.141592654f, TAU = 2 * PI;
inline float sat(float x) {
    return std::clamp(x, 0.f, 1.f);
}
inline float smooth(float a, float b, float x) {
    float u = sat((x - a) / (b - a));
    return u * u * (3.f - 2.f * u);
}
inline float mix(float a, float b, float u) {
    return a + (b - a) * u;
}
inline V lerp(V a, V b, float u) {
    return a + (b - a) * u;
}
inline float rnd(int x) {
    uint32_t v = uint32_t(x) * 747796405u + 2891336453u;
    v = ((v >> ((v >> 28) + 4)) ^ v) * 277803737u;
    return float(((v >> 22) ^ v) >> 8) * (1.f / 16777216.f);
}
inline V unitV(V v) {
    return v * simd_rsqrt(std::max(1e-20f, simd_dot(v, v)));
}
inline F4 f4(V v, float w = 0) {
    return F4{v.x, v.y, v.z, w};
}
inline F4 colourVec(C c, float w = 0) {
    return F4{float(c >> 16 & 255) / 255, float(c >> 8 & 255) / 255, float(c & 255) / 255, w};
}
enum Material {
    MATTE,
    CONCRETE,
    GLASS,
    METAL,
    WOOD,
    CLOTH,
    LEAF,
    WATER,
    GLOW,
    CLAY,
    XRAY,
    FEATHER,
    PAPER,
    CERAMIC,
    FUR,
    DARKGLASS,
    DROP,
    KOI,
    FIN,
    PADDY,
    CROWN,
    ENAMEL,
    SPRAY,
    WAKE,
    RESIN,
    COIL,
    PUPIL,
    LINT
};
inline float style = 0, timeSec = 0;
inline int sampleTime = 0;
#include "../sound/PCM.hpp"
#include "ScoreMotion.hpp"
#include "Landing.hpp"
inline float beat(int track, float decay = .18f) {
    return Music::pulse(track, sampleTime, decay);
}
// This layout is mirrored by Frame in scene.metal. Each field occupies one
// float4 so the camera and light uniforms have identical alignment on the GPU.
struct Frame {
    F4 eye, right, up, fwd, sun, key, zen, hor, params, shadowR, shadowU, shadowC, timing;
    F4 shafts[9], lastEye, lastRight, lastUp, lastForward;
};
inline Frame frame;
inline V focus;
inline void camera(V e, V at, float fov, float roll = 0) {
    V f = unitV(at - e), r = unitV(simd_cross(f, fabsf(f.y) > .99999f ? V{0, 0, -1} : V{0, 1, 0})),
      u = simd_cross(r, f);
    float s = sinf(roll), c = cosf(roll);
    frame.eye = f4(e, tanf(fov * PI / 360));
    frame.right = f4(r * c + u * s);
    frame.up = f4(u * c - r * s);
    frame.fwd = f4(f);
    focus = at;
}
inline void light(V dir, C key, C zen, C hor, float fog, float exposure = 1, float ambient = .45f) {
    frame.sun = f4(unitV(dir), fog);
    frame.key = colourVec(key, exposure);
    frame.zen = colourVec(zen, ambient);
    frame.hor = colourVec(hor);
}
#include "Camera.hpp"
struct Basis {
    V a = {1, 0, 0}, b = {0, 1, 0}, c = {0, 0, 1}, p = {0, 0, 0};
    inline V dir(V q) const { return a * q.x + b * q.y + c * q.z; }
    inline V pt(V q) const { return dir(q) + p; }
};
// The transform stack stores a full affine basis per nesting level. Scaled
// children inherit their parent's axes, including any nonuniform scaling.
inline Basis xf[96];
inline int level = 0;
inline void push(V p, V e = {0, 0, 0}, V s = {1, 1, 1}) {
    assert(level + 1 < 96);
    auto& m = xf[level];
    auto& o = xf[++level];
    float x = cosf(e.x), y = cosf(e.y), z = cosf(e.z), i = sinf(e.x), j = sinf(e.y), k = sinf(e.z);
    o.p = m.pt(p);
    o.a = m.dir({z * y, k * y, -j}) * s.x;
    o.b = m.dir({z * j * i - k * x, k * j * i + z * x, y * i}) * s.y;
    o.c = m.dir({z * j * x + k * i, k * j * x - z * i, y * x}) * s.z;
}
inline void pop() {
    assert(level > 0);
    --level;
}
struct Instance {
    F4 a, b, c, p, tint;
};
struct Vertex {
    F4 p, n, tint;
};
enum ShapeId { BoxMesh, BallMesh, CylMesh, RingMesh, RawMesh, MeshCount };
inline std::vector<Instance> batches[MeshCount];
inline std::vector<Vertex> tris, skin;
// Carry the moving-object flag through both instanced and dynamic mesh materials.
inline int following = 0;
struct InFlight {
    InFlight() { ++following; }
    ~InFlight() { --following; }
};
inline float surfaceId(int m) {
    return float(m + (following ? 32 : 0));
}
inline void obj(int type, V p, V a, V b, V c, C col, int mat, float x = 1, float y = 1) {
    const auto& m = xf[level];
    batches[type].push_back(
        {f4(m.dir(a), x), f4(m.dir(b), y), f4(m.dir(c)), f4(m.pt(p)), colourVec(col, surfaceId(mat))});
}
inline void box(V p, V size, C col, int mat = MATTE) {
    obj(BoxMesh, p, V{size.x, 0, 0}, V{0, size.y, 0}, V{0, 0, size.z}, col, mat);
}
inline void ball(V p, V rad, C col, int mat = MATTE) {
    obj(BallMesh, p, V{rad.x, 0, 0}, V{0, rad.y, 0}, V{0, 0, rad.z}, col, mat);
}
inline V sideOf(V n) {
    return unitV(simd_cross(fabsf(n.z) < .98f ? V{0, 0, 1} : V{1, 0, 0}, n));
}
inline void cone(V a, V b, float r, float R, C c, int mat = MATTE) {
    V d = b - a;
    if (simd_length_squared(d) < 1e-14f)
        return;
    V n = unitV(d), u = sideOf(n), v = simd_cross(u, n);
    obj(CylMesh, a, u, d, v, c, mat, r, R);
}
inline void rod(V a, V b, float r, C c, int mat = MATTE) {
    cone(a, b, r, r, c, mat);
}
inline void ring(V p, V n, float r, float w, C c, int mat = MATTE) {
    n = unitV(n);
    V u = sideOf(n);
    obj(RingMesh, p, u, n, simd_cross(u, n), c, mat, r, w);
}
inline void tri(V a, V b, V c, C col, int mat = MATTE) {
    auto& m = xf[level];
    a = m.pt(a);
    b = m.pt(b);
    c = m.pt(c);
    auto n = f4(unitV(simd_cross(b - a, c - a)));
    auto t = colourVec(col, surfaceId(mat));
    tris.push_back({f4(a), n, t});
    tris.push_back({f4(b), n, t});
    tris.push_back({f4(c), n, t});
}
inline void quad(V a, V b, V c, V d, C col, int mat = MATTE) {
    tri(a, b, c, col, mat);
    tri(a, c, d, col, mat);
}
inline void beginScene(int p) {
    for (auto& b : batches)
        b.clear();
    tris.clear();
    skin.clear();
    level = 0;
    sampleTime = p;
    timeSec = ScoreMotion::localTime(p);
    style = 0;
    frame = {};
    camera(V{0, 0, 5}, V{0, 0, 0}, 50);
    light(V{-.4f, .85f, .45f}, 0xffedcc, 0x367bd7, 0xe4edfb, .007f);
}
inline void endScene() {
    if (level != 0) {
        fprintf(stderr, "Unbalanced transform at %.3f, depth %d\n", timeSec, level);
        abort();
    }
    auto n = frame.sun.xyz, u = sideOf(n);
    float span = std::clamp(simd_distance(focus, frame.eye.xyz) * 1.05f, .025f, 100.f);
    frame.shadowC = f4(focus, span);
    frame.shadowR = f4(u);
    frame.shadowU = f4(simd_cross(n, u));
    frame.params = F4{timeSec, style, beat(0), beat(4)};
    frame.timing = F4{beat(1), beat(2), beat(3), beat(5)};
}
namespace Puppet {
inline void cat(float, float);
inline void basin(float);
inline void scene(float);
} // namespace Puppet
namespace Stork {
inline void bird(float, int);
}
namespace Block {
inline void balcony(int, int);
inline void tower(int, int);
inline void field(float);
inline void scene(float);
} // namespace Block
