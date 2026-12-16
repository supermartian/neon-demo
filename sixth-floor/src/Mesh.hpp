// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
#include "World.hpp"
// Cached object-space templates. Rings and tapered rods are scaled in the vertex stage.
struct Geometry {
    std::vector<Vertex> v;
    std::vector<unsigned short> i;
    unsigned first[MeshCount] = {}, count[MeshCount] = {};
    void point(V p, V n) { v.push_back({f4(p), f4(n), {}}); }
    void rect(int a, int b, int c, int d) {
        for (int k : {a, b, c, a, c, d})
            i.push_back(k);
    }
    void finish(int m) {
        count[m] = unsigned(i.size()) - first[m];
        first[m + 1] = unsigned(i.size());
    }
    Geometry() {
        for (int d = 0; d < 3; d++)
            for (float f : {-1.f, 1.f}) {
                V n = {}, u = {}, w = {};
                n[d] = f;
                u[(d + 1) % 3] = f;
                w[(d + 2) % 3] = 1;
                int o = v.size();
                for (auto p : {n - u - w, n + u - w, n + u + w, n - u + w})
                    point(p * .5f, n);
                rect(o, o + 1, o + 2, o + 3);
            }
        finish(BoxMesh);
        auto grid = [&](int nx, int ny, auto add) {
            int base = v.size();
            for (int y = 0; y <= ny; y++)
                for (int x = 0; x <= nx; x++) {
                    int a = base + y * (nx + 1) + x;
                    add(float(x) * TAU / nx, float(y) / ny);
                    if (x < nx && y < ny)
                        rect(a, a + 1, a + nx + 2, a + nx + 1);
                }
        };
        grid(16, 10, [&](float x, float y) {
            float t = PI * (y - .5f);
            V n = {cosf(x) * cosf(t), sinf(t), sinf(x) * cosf(t)};
            point(n, n);
        });
        finish(BallMesh);
        grid(12, 1, [&](float x, float y) { point(V{cosf(x), y, sinf(x)}, V{cosf(x), 0, sinf(x)}); });
        for (float y : {0.f, 1.f}) {
            int o = v.size();
            V n = {0, y * 2 - 1, 0};
            point(V{0, y, 0}, n);
            for (int k = 0; k <= 12; k++) {
                float x = k * TAU / 12;
                point(V{cosf(x), y, sinf(x)}, n);
                if (k > 0)
                    for (int j : {o, o + k, o + k + 1})
                        i.push_back(j);
            }
        }
        finish(CylMesh);
        grid(36, 8, [&](float x, float y) {
            V a = {cosf(x), 0, sinf(x)};
            point(a, a * cosf(y * TAU) + V{0, sinf(y * TAU), 0});
        });
        finish(RingMesh);
    }
};
