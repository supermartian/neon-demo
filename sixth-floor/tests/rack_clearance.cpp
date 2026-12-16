// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include "src/Show.hpp"
using namespace Stork;
struct Bounds {
    float left = 1, right = 0, top = 1, bottom = 0;
    void include(V p) {
        V d = p - frame.eye.xyz;
        float z = simd_dot(d, frame.fwd.xyz) * frame.eye.w;
        assert(z > 0);
        float x = .5f + .28125f * simd_dot(d, frame.right.xyz) / z;
        float y = .5f - .5f * simd_dot(d, frame.up.xyz) / z;
        left = std::min(x, left);
        top = std::min(y, top);
        right = std::max(x, right);
        bottom = std::max(y, bottom);
    }
    void report(const char* name) const {
        printf("%s x=[%.5f %.5f] y=[%.5f %.5f]\n", name, left, right, top, bottom);
        assert(left > 0 && right < 1 && top > 0 && bottom < 1 && left < right && top < bottom);
    }
};
int main() {
    // Absolute sample times keep the moving shot independent of seek order.
    int first = ScoreMotion::cuts[23], lift = ScoreMotion::cuts[25], last = ScoreMotion::cuts[26];
    int n = 0, closeups = 0;
    Bounds fabric, clip, load;
    Frame prev{};
    float delta = 0, rotation = 0, zoom = 0, solar = 0, separation = 1000;
    auto angle = [](V a, V b) {
        return atan2f(simd_length(simd_cross(a, b)), simd_dot(a, b)) * 180 / PI;
    };
    for (int i = first; i < last; i += 400) {
        compose(i);
        if (n > 0) {
            delta = std::max(delta, simd_distance(frame.eye.xyz, prev.eye.xyz));
            rotation = std::max(rotation, angle(frame.fwd.xyz, prev.fwd.xyz));
            zoom = std::max(zoom, fabsf(atanf(frame.eye.w) - atanf(prev.eye.w)) * 360 / PI);
            solar = std::max(solar, angle(frame.sun.xyz, prev.sun.xyz));
        }
        prev = frame;
        n++;
        if (i >= lift) {
            // Include every flying triangle and all instanced strut/box endpoints.
            for (auto& v : tris)
                if (v.tint.w >= 32)
                    load.include(v.p.xyz);
            for (auto& o : batches[CylMesh])
                if (o.tint.w >= 32) {
                    load.include(o.p.xyz);
                    load.include(o.p.xyz + o.b.xyz);
                }
            for (auto& o : batches[BoxMesh])
                if (o.tint.w >= 32)
                    for (float a : {-.5f, .5f})
                        for (float b : {-.5f, .5f})
                            for (float c : {-.5f, .5f})
                                load.include(o.p.xyz + a * o.a.xyz + b * o.b.xyz + c * o.c.xyz);
            continue;
        }
        for (auto& v : tris)
            if (v.tint.w == 32 + RESIN)
                clip.include(v.p.xyz);
        // Project only the changing wing, in the same transform as the live bird.
        beginScene(i);
        frame = prev;
        flight = 1;
        push(Unfurl::perch, V{0, Unfurl::heading, 0});
        wing(-1, phaseAt(timeSec), 0);
        pop();
        for (auto& v : tris) {
            fabric.include(v.p.xyz);
            if (Unfurl::clock() > 1.90f)
                separation = std::min(separation, v.p.z - Unfurl::wall.z);
        }
        for (auto& v : batches[CylMesh]) {
            fabric.include(v.p.xyz);
            fabric.include(v.p.xyz + v.b.xyz);
        }
        closeups++;
    }
    printf("120 Hz n=%d closeups=%d  post-release z gap %.4f m\n", n, closeups, separation);
    printf("max per step eye %.5f m, forward %.5f deg, fov %.5f deg, sun %.5f deg\n", delta, rotation,
           zoom, solar);
    assert(n == (last - first + 399) / 400 && delta < .11f && rotation < .4f && zoom < .07f &&
           solar < .6f);
    assert(separation > .1f);
    fabric.report("sewn wing");
    clip.report("red clip");
    load.report("crane + balcony");
}
