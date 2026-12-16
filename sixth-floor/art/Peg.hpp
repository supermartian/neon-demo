// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// One cross-section field for the rounded injection-moulded peg and the two
// halves of the bill. UVs stay fixed to material as the section changes.
inline float neckTurn(float u) {
    return .043f - 1.39f * (1 - smooth(.04f, .90f, u));
}
inline void clasp(float t, float morph) {
    const float clip = 1 - morph, macro = smooth(80.58f, 81.31f, t);
    float angle =
        mix(mix(.008f, .079f, macro), .0011f + .031f * (1 - smooth(83.05f, 83.75f, t)), morph);
    angle += .002f * beat(1) * clip;
    constexpr int N = 84, M = 40;
    for (float side : {-1.f, 1.f}) {
        push(V{}, V{0, 0, side * angle});
        auto section = [&](float u, float a) {
            float x = mix(-.036f - .107f * clip * macro, .918f, u);
            float tip = sqrtf(std::max(0.f, 1.f - powf(sat((x - .857f) / .061f), 2.f)));
            float h = (.289f - .243f * u - .018f * smooth(.81f, 1.f, u)) * mix(.49f, 1.f, macro);
            h = mix(h, (side > 0 ? .091f : .078f) * powf(1 - u, .69f) + .002f, morph);
            float z = mix(.092f - .021f * u, .098f * powf(1 - u, .8f) + .0015f, morph);
            float g = .0003f * morph + .001f * clip + clip * (.005f + .031f * smooth(.23f, .14f, u));
            float c = cosf(a), s = sinf(a);
            // Smooth rectangular section, turning to a keeled ovoid.
            float r = mix(.39f, .94f, morph);
            float cy = c * powf(.001f + c * c, (r - 1) * .5f),
                  cz = s * powf(.001f + s * s, (r - 1) * .5f);
            float yy = mix(cy, std::max(-1.f, 1.14f * c - .14f), morph);
            return V{x, side * (g + h * (.5f + .5f * yy * tip)) - .021f * u * u * morph, z * cz * tip};
        };
        auto shell = [&](float u, float a) {
            V x = section(std::min(1.f, u + .0007f), a) - section(std::max(0.f, u - .0007f), a);
            float w = std::min(u, .9998f);
            V b = section(w, a + .006f) - section(w, a - .006f);
            V normal = unitV(simd_cross(b, x) * side);
            V pt = section(u, a);
            Vertex q = ink(pt, normal, V{morph, cosf(a), side}, RESIN);
            q.p.w = pt.x;
            q.n.w = pt.y + .38f * side;
            return q;
        };
        Vertex prev[M + 1] = {};
        for (int i = 0; i <= N; i++) {
            float u = 1 - powf(1.f - i / float(N), 1.48f);
            Vertex last = {}, p = {};
            for (int j = 0; j <= M; j++) {
                auto q = shell(u, TAU * j / M);
                if (i && j)
                    patch(p, prev[j], q, last);
                p = prev[j];
                prev[j] = q;
                last = q;
            }
        }
        if (clip > .02f) {
            float size = clip * clip;
            box(V{-.222f * size, .112f * side * size, 0}, V{.428f, .112f, .127f} * size, 0xcb2217,
                CERAMIC);
            for (int k = 0; k < 9; k++)
                box(V{(-.365f + .023f * k) * size, .166f * side * size, 0},
                    V{.011f, .012f, .118f} * size, 0xf8381c, CERAMIC);
        }
        if (macro > .01f) {
            // Cotton fibres left on the hot edges where the sheet slipped out.
            for (int i = 0; i < 84; i++) {
                int k = i * 13 + (side > 0 ? 29 : 365);
                float u = .122f + .856f * rnd(k);
                float a = (i % 2 ? -.61f : -2.52f) + .28f * rnd(k + 1);
                V base = section(u, a);
                float len = macro * (.0012f + .0047f * rnd(k + 2) + .008f * float(i % 11 == 1)) *
                            (1 - .71f * morph);
                V prev = base;
                for (int j = 1; j <= 4; j++) {
                    float f = .25f * j;
                    V q = base +
                          len * V{(.33f + 1.52f * rnd(k + 4)) * f + .32f * sinf(f * 6.5f) * rnd(k + 7),
                                  side * (i % 2 ? 1.f : -1.f) *
                                      (.3f * f + .71f * sinf(f * (2.1f + 2.7f * rnd(k + 6)))),
                                  -.45f * f};
                    cone(prev, q, .00045f * (1 - f + .25f), .00045f * (1 - f), 0xffd594, LINT);
                    prev = q;
                }
            }
        }
        if (morph > .11f && side > 0) {
            for (int i = 0; i < 22; i++) {
                auto slot = [&](int j, float sign) {
                    float f = j / 22.f;
                    V q = section(.178f + .132f * f, -1.07f + sign * .1f * morph * sinf(f * PI));
                    return q + V{0, .00086f, -.0014f};
                };
                quad(slot(i, 1), slot(i + 1, 1), slot(i + 1, -1), slot(i, -1), 0x571711);
            }
        }
        pop();
    }
    // Spring windings, outlet and brace are bent from one bright wire.
    float radius = mix(.078f, .036f, morph), wire = mix(.0144f, .0061f, morph);
    auto coil = [&](float u) {
        float a = TAU * (5.42f * u - .30f);
        return V{radius * cosf(a), radius * sinf(a), mix(-.202f, .017f, u) * clip - .107f * morph};
    };
    // A sweep with a shared normal along the whole spring avoids cylinder seams.
    auto tubing = [&](auto path, int count, float radius) {
        Vertex last[21] = {};
        for (int i = 0; i <= count; i++) {
            float u = i / float(count);
            V q = path(u), tangent = unitV(path(u + .00013f) - path(u - .00013f));
            V x = unitV(simd_cross(tangent, V{0, 0, 1})), y = simd_cross(tangent, x);
            Vertex a = {}, b = {};
            for (int j = 0; j <= 20; j++) {
                float a0 = TAU * j / 20.f;
                V n = x * cosf(a0) + y * sinf(a0);
                Vertex c = ink(q + radius * n, n, V{1, 1, 1}, COIL);
                if (i && j)
                    patch(a, b, c, last[j]);
                a = last[j];
                last[j] = c;
                b = c;
            }
        }
    };
    tubing(coil, 376, wire);
    V d = {0, 0, -1};
    rod(d * .001f, d * .048f, radius * .63f, 0x2e1511);
    if (morph > .01f) {
        ring(d * .119f, d, .028f * morph, .004f * morph, 0xffb75c, COIL);
        rod(d * .121f, d * .124f, .021f * morph, 0x352117, METAL);
    }
    float fade = 1 - smooth(.26f, .55f, morph);
    if (fade > .001f) {
        float r = .058f * mix(.68f, 1.f, macro) * fade;
        float a = neckTurn(morph);
        V eye =
            V{-.146f * cosf(a) - .091f * sinf(a), .091f * cosf(a) - .146f * sinf(a), -.207f} * morph;
        V center = lerp(V{.295f, .052f + .076f * macro, -.092f}, eye, smooth(.03f, .54f, morph));
        center.z = std::min(center.z, -.096f);
        ring(center, d, 1.32f * r, .0027f * fade, 0x9c100a, CERAMIC);
        ring(center + d * .003f, d, r * 1.03f, .009f * fade, 0x78100a, CERAMIC);
        ball(center + d * .003f, V{r, r, r * .601f}, 0x210e0b, PUPIL);
        V end = center + V{-.019f, -.035f, -.037f} * fade;
        auto elbow = [&](float u) {
            float a = 1 - u;
            return a * a * coil(0) + 2.f * a * u * V{.052f, -.11f, -.195f} + u * u * end;
        };
        tubing(elbow, 45, wire * fade);
        ball(end, V{.015f, .014f, .014f} * fade, 0xd7e4ed, COIL);
    }
}
