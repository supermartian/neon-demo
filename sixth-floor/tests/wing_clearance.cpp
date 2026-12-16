// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include "src/Show.hpp"
int main() {
    using namespace Stork;
    for (int lod = 0; lod < 4; lod++) {
        V m = {1000, 1000, 1000}, M = -m;
        float nearest = 10, neck = 10, grip = 10, zMin = 10;
        for (int i = -102; i < 1286; i++) {
            float seconds = i / 120.f + 85.6f;
            beginScene(int(seconds * 48000));
            float t = timeSec, phase = phaseAt(t);
            float yaw =
                t >= 84.375f && t < 93.75f ? Unfurl::heading * (1 - smooth(90.41f, 93.75f, t)) : 0.f;
            if (t < 84.375f || (lod && t < 90))
                continue;
            bool sewing = Unfurl::active();
            flight = 1;
            if (i >= 1103) {
                yaw = 0;
                phase = i * TAU / 180.f;
                flight = 1.f;
            }
            float c = cosf(yaw), d = sinf(yaw);
            auto check = [&](V p, float r) {
                if (sewing)
                    p = Unfurl::toWing(p);
                m = simd_min(m, p - r);
                M = simd_max(M, p + r);
                p = V{c * p.x + d * p.z, p.y, c * p.z - d * p.x};
                float x = fabsf(p.x), z = fabsf(p.z);
                auto dist = simd_length(simd_max(V{x - 1.91f, p.y + 1.28f, z - 1.07f}, V{}));
                nearest = std::min(nearest, dist - r);
                if (x < 1.91f && z < 1.07f)
                    neck = std::min(neck, p.y + 1.28f - r);
                zMin = std::min(zMin, p.z - r);
                if (x < 2 && z < 1.2) {
                    float tilt = rollAt(phase);
                    float u = p.x < 0 ? -1.f : 1.f, s = p.z < 0 ? -1.f : 1.f;
                    V a = {u * .249f, -.414f, s * .156f};
                    V b = {u * 1.49f * cosf(tilt) - 3 * sinf(tilt),
                           -4.42f + 3 * cosf(tilt) + u * 1.49f * sinf(tilt) + .073f, s * .803f};
                    float draw = sewing ? smooth(3.58f, 4.01f, Unfurl::clock()) : 1;
                    if (draw < .002f)
                        return;
                    a = lerp(b, a, draw);
                    V mid = lerp(a, b, .33f);
                    if (sewing)
                        mid +=
                            V{0, -.30f, .38f * s} * (1 - smooth(4.18f, 5.48f, Unfurl::clock())) * draw;
                    for (V end : {a, b}) {
                        V h = end - mid;
                        float f = sat(simd_dot(p - mid, h) / std::max(1.e-12f, simd_dot(h, h)));
                        grip = std::min(grip, simd_length(mid + f * h - p) - r - .06f);
                    }
                }
            };
            if (sewing)
                push(Unfurl::perch, V{0, yaw, 0});
            wing(-1, phase, lod);
            if (sewing) {
                float turn = smooth(3.47f, 5.03f, Unfurl::clock());
                if (turn > .001f) {
                    push(V{}, V{-.58f * (1 - turn), 0, 0}, V{.39f + .61f * turn, turn, turn});
                    wing(1, phase, lod);
                    pop();
                }
                pop();
            } else
                wing(1, phase, lod);
            for (auto& v : tris)
                check(v.p.xyz, 0.f);
            for (auto& v : batches[CylMesh]) {
                check(v.p.xyz, v.a.w);
                check(v.p.xyz + v.b.xyz, v.b.w);
            }
            for (auto& v : batches[RingMesh])
                check(v.p.xyz, v.a.w + v.b.w);
        }
        printf("lod%u extent x=[%.3f %.3f] y=[%.3f %.3f] z=[%.3f %.3f] rotatedZmin=%.3f min.roof=%.3f "
               "min.above=%.3f min.harness=%.3f\n",
               lod, m.x, M.x, m.y, M.y, m.z, M.z, zMin, nearest, neck, grip);
    }
}
