// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// This file is included inside namespace Puppet after the common primitives.
// Hand-shaped shells with smooth normals, brush colour and surface-bound fibres.
inline V rgb(C c) {
    return colourVec(c).xyz;
}
inline V paint(C a, C b, float k) {
    return lerp(rgb(a), rgb(b), sat(k));
}
inline Vertex point(V p, V n, V pigment, int m) {
    const auto& g = xf[level];
    V normal = g.a * (n.x / std::max(1e-14f, simd_dot(g.a, g.a))) +
               g.b * (n.y / std::max(1e-14f, simd_dot(g.b, g.b))) +
               g.c * (n.z / std::max(1e-14f, simd_dot(g.c, g.c)));
    return {f4(g.pt(p)), f4(unitV(normal)), f4(pigment, m)};
}
inline void face(const Vertex& a, const Vertex& b, const Vertex& c) {
    tris.push_back(a);
    tris.push_back(b);
    tris.push_back(c);
}
inline void panel(const Vertex& a, const Vertex& b, const Vertex& c, const Vertex& d) {
    face(a, b, c);
    face(a, c, d);
}
template <class F> inline void grid(int w, int h, F emit) {
    Vertex last[257];
    assert(w <= 256);
    for (int j = 0; j <= h; j++) {
        Vertex a = {}, b = {};
        for (int i = 0; i <= w; i++) {
            auto q = emit(float(i) / w, float(j) / h, j * (w + 1) + i);
            if (j && i)
                panel(a, last[i], q, b);
            b = q;
            if (j)
                a = last[i];
            last[i] = q;
        }
    }
}
inline V latlon(float a, float b) {
    return v(cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b));
}
// Fleece and ceramic material over a laid-out sculpt, with tuft direction tied to
// the surface normal. The same longitudinal parameterization drives the stripes.
template <class Surface, class Color>
inline void sculpt(int n, int fibres, int mat, Surface shape, Color tint, float roughness = 1) {
    auto sample = [&](V q, int k) {
        V p = shape(q);
        V noisy = v(rnd(7 * k + 17), rnd(7 * k + 27), rnd(7 * k + 33)) - .5f;
        float clay = .00084f * (.5f * sinf(q.y * 23 + 3 * sinf(q.x * 12)) + .8f * noisy.y);
        V color = tint(q) * (.99f + noisy.x * .092f * roughness);
        return point(p + q * (clay * roughness), q + noisy * (.19f * roughness), color, mat);
    };
    grid(n, n / 2, [&](float u, float w, int i) { return sample(latlon(TAU * u, (w - .5f) * PI), i); });
    for (int i = 0; i < fibres; i++) {
        float a = TAU * rnd(i * 19 + 1332), h = 2 * rnd(i * 19 + 1333) - 1;
        V q = v(cosf(a) * sqrtf(1 - h * h), h, sinf(a) * sqrtf(1 - h * h));
        V p = shape(q) + q * (.00071f * roughness);
        V wind = v(-.78 - .17 * rnd(3 * i), -.35 - .37 * rnd(5 * i), q.z * .31);
        V side = unitV(simd_cross(wind, q));
        V sweep = unitV(simd_cross(q, side));
        float len = .0029f + .005f * rnd(i * 17 + 193), shade = .72f + .49f * rnd(i * 7 + 77);
        V c = tint(q) * (.5f + .5f * shade), l = side * (.00063f + .00062f * rnd(i * 78 + 41));
        V d = p + sweep * len + q * (.001f + .0017f * rnd(i * 17 + 17));
        face(point(p - l, q - .48f * side, c, mat), point(p + l, q + .48f * side, c, mat),
             point(d, q + .43f * sweep, c * 1.10f, mat));
    }
}
inline void clay(V center, V radii, C c, int n = 24, float rough = .36f) {
    sculpt(n, 0, CLAY, [&](V q) { return center + q * radii; }, [&](V) { return rgb(c); }, rough);
}
#include "Tabby.hpp"

// Enamel basin. The reflected bands and the changing normal use the same wave.
// The painted pattern fills out in depth as the carp clears the water.
#include "Koi.hpp"
inline void basin(float t) {
    constexpr V y = {0, 1, 0};
    auto polar = [](float r, float a, float y) { return v(r * cosf(a), y, r * sinf(a)); };
    auto patina = [&](float a, float w, int k) {
        float d = cosf(a * 5) * sinf(a * 17 + w * 15) + sinf(w * 55 + a * 37) * sinf(a * 3);
        float f = smooth(.4, 1.65, d + .68 * rnd(k));
        return paint(0xffeed9, 0x917456, f * .54) * (.921f + .098f * rnd(479 + k));
    };
    grid(144, 22, [&](float u, float w, int k) {
        float a = u * TAU, h = .12 * w;
        float r = .154 + .071 * w + .014 * sinf(w * PI * .5);
        V c = patina(a, w, k);
        c = lerp(c, rgb(0x2e4770), smooth(.95, .99, w));
        return point(polar(r, a, h), polar(.87, a, -.49), c, CERAMIC);
    });
    rod(v(0, 0, 0), v(0, .007, 0), .155, 0xfbf0d8, CERAMIC);
    // Rolled cobalt lip. Worn areas backed by ochre, smaller dark pits at their cores.
    grid(206, 16, [&](float u, float w, int i) {
        float a = u * TAU, b = w * TAU;
        float chip = sinf(a * 14) * cosf(29 * a + b) + .59 * sinf(81 * a + w * 3) + .54 * rnd(i);
        V c = paint(0x113273, 0xe8ca91, smooth(.72, 1.08, chip));
        c = lerp(c, rgb(0x6e361d), smooth(1.12, 1.42, chip));
        return point(polar(.239 + .006 * cosf(b), a, .12 + .006 * sinf(b)), polar(cosf(b), a, sinf(b)),
                     c, CERAMIC);
    });
    for (int i = 0; i < 129; i++) {
        float a = rnd(i + 46) * TAU, b = rnd(i + 749) * 1.9 + .28, r = .00052 + .00142 * rnd(i * 7 + 3);
        ball(polar(.239 + .006 * cosf(b), a, .12 + .006 * sinf(b)), v(r, .62 * r, r * 1.4),
             i % 3 ? 0x704526 : 0x2c2920, CERAMIC);
    }
    // The optical floor is lifted by refraction. Packet fronts on it share a pair
    // of coordinates with the caustic and reflection field in the enamel shader.
    const bool first = t < 120;
    float q = first ? t - 22.5f : t - ScoreMotion::splash;
    auto packet = [](float r, float age, float speed, float spread) {
        float d = r - age * speed, z = d / spread;
        return smooth(0, .066, age) * (1 - smooth(.38, 1.28, age)) * expf(-z * z) * sinf(218.f * d);
    };
    auto height = [&](float x, float z) {
        float r = hypotf(x, z);
        float h = .093f + .00352f * packet(r, q, .288f, .052f);
        if (first) {
            h += .0061f * packet(hypotf((x + .038f) * .8f, z - .067f), q - .731f, .268f, .061f);
            h += .0034f * packet(hypotf(x + .12f, z - .046f), q - 1.036f, .297f, .041f);
        }
        return h + .0016f * smooth(.201, .227, r) +
               .00016f * (sinf(x * 143 + q * 4) + sinf(94 * z + 54 * x - q * 3));
    };
    grid(192, 88, [&](float u, float w, int i) {
        V a = polar(.2255f * w, u * TAU, 0);
        float e = .00075f;
        a.y = height(a.x, a.z);
        V grad = v(height(a.x - e, a.z) - height(a.x + e, a.z), 2 * e,
                   height(a.x, a.z - e) - height(a.x, a.z + e));
        auto out = point(a, unitV(grad), v(1, 1, 1), ENAMEL);
        out.p.w = a.x;
        out.n.w = a.z;
        return out;
    });
    // The matching half of the transfer peels into a free swimming carp.
    if (first && q >= .031f) {
        Carp::Leap hop(t);
        push(hop.root, v(0, 0, 0), all(hop.scaleAt));
        Carp::Body(t, hop.inflate).surface();
        pop();
    }
    // A scalloped crown sheds connected glass ligaments and then droplets.
    // All spray is drawn through the translucent pass after fish, floor and rim.
    auto burst = [&](float x, float z, float dt, float size, int seed, int count) {
        if (dt <= 0 || dt > .425f * size)
            return;
        skin.swap(tris);
        V origin = v(x, .0935, z);
        float age = dt / size;
        auto edge = [&](float a, float u) {
            float l = 1.f + .243f * sinf(a * 7 + seed) + .18f * cosf(13 * a + seed) +
                      .08f * cosf(a * 23 - 8 * age);
            float spike = sat(.5f + .23f * sinf(19 * a + seed) + .33f * cosf(35 * a + seed + .6f * u));
            float radial = cosf(7 * a + seed) * .18f + .16f * sinf(15 * a - 7 * age) +
                           .034f * cosf(67 * a + 6 * u);
            float r = size * (.014f + age * (.28f + u * u * .37f + radial) +
                              .007f * cosf(8 * u + .8f * sinf(7 * a)));
            float h = size * age * ((.92f + .51f * spike * u) * l - 6.75f * age) * u;
            h += size * .005f * sinf(12. * u + 8 * a) * sinf(a * 21. + 12 * age) * u;
            float twist = a + .072f * sinf(a * 4.f + 2 * u);
            return origin + polar(r, twist, h - .0018f);
        };
        if (age < .295f) {
            grid(196, 13, [&](float u, float f, int j) {
                float a = u * TAU;
                V p = edge(a, f);
                V n = unitV(simd_cross(edge(a + .002f, f) - p, edge(a, f + .002f) - p));
                return point(p, n, v(.21f + u * .11f, f, age), SPRAY);
            });
            // Uneven edge beads separate the film and the free drops.
            for (int k = 0; k < 52; k++) {
                float a = TAU * k / 52 + .022f * sinf(seed + k);
                V tip = edge(a, 1);
                if (tip.y < .094f)
                    continue;
                float radius = size * (.001f + .0029f * rnd(seed + 103 * k)) * smooth(.005f, .09f, age);
                grid(6, 4, [&](float u, float w, int) {
                    V n = latlon(u * TAU, (w - .5f) * PI);
                    return point(tip + radius * n, n, v(1, 1, 1), SPRAY);
                });
            }
        }
        // Every droplet starts on a break in the crest. Ballistic paths continue
        // after the crown falls. Tail impact ejects finer, higher drops.
        for (int i = 0; i < count; i++) {
            int k = seed + 43 * i;
            float lag = .016f + .09f * rnd(k);
            float flight = age - lag, speed = (.77f + 1.92f * rnd(k + 12));
            if (flight <= 0)
                continue;
            float a = rnd(k + 1) * TAU, radial = .28f + .73f * rnd(k + 7);
            V start = origin + polar(size * (.019f + lag * .48f), a, lag * (1.07f - 3.9f * lag) * size);
            V vel = polar(radial, a, speed);
            V p = start + size * (vel * flight - v(0, 4.905f * flight * flight, 0));
            if (p.y < .093f)
                continue;
            float r = size * (.00073f + .0035f * rnd(k + 8) * rnd(k + 10));
            r *= smooth(0, .009, flight) * (1 - smooth(.315, .423, age));
            if (r < .00012f)
                continue;
            V rise = unitV(vel - v(0, 9.81f * flight, 0));
            V side = unitV(simd_cross(rise, y)), cross = simd_cross(rise, side);
            float stretch = 1.f + 1.76f * expf(-29 * flight);
            grid(8, 5, [&](float u, float w, int j) {
                V n = latlon(u * TAU, (w - .5) * PI);
                V unit = side * n.x + cross * n.z;
                return point(p + (unit + rise * (stretch * n.y)) * r, unit + rise * (n.y / stretch),
                             v(1, 1, 1), SPRAY);
            });
        }
        skin.swap(tris);
    };
    if (first && q > 0) {
        burst(0, 0, q * .42f, .47f, 63, 129);
        burst(.017f, -.027f, (q - .448f) * .302f, .44f, 31, 99);
        burst(-.036f, .041f, (q - .673f) * .265f, .78f, 90, 208);
        burst(-.085f, .106f, (q - .830f) * .269f, .86f, 22, 212);
        burst(-.098f, .041f, (q - .968f) * .263f, .561f, 16, 92);
    }
    // Strands detach from the moving fin tips. Launch points are evaluated at
    // the actual release time, so scrubbing and playback give the same arcs.
    if (first && q > .73f) {
        skin.swap(tris);
        for (int j = 0; j < 108; j++) {
            float born = .732f + .547f * rnd(77 * j + 5);
            float age = (q - born) * .20f;
            if (age < 0 || age > .195f)
                continue;
            float x = (j % 3 == 0 ? 183.f : 871.f) + 476.f * rnd(83 * j + 72);
            auto section = Carp::station(x);
            auto seedPoint = [&](float t) {
                Carp::Leap hop(22.5f + t);
                Carp::Body sample(22.5f + t, hop.inflate);
                float h = x < 350.f ? section.belly + 35.f : section.belly;
                return hop.root + hop.scaleAt * sample.pixel(x, h, 22.f * sinf(11.f * j));
            };
            V base = seedPoint(born);
            if (base.y < .098f)
                continue;
            V velocity = (base - seedPoint(born - .025f)) * (66.f + 74.f * rnd(122 + j * 5));
            velocity += v(.16f * cosf(j * 1.97f), -.044f, .34f * sinf(j * 1.58f));
            V p = base + age * velocity - v(0, 4.905f * age * age, 0);
            if (p.y < .093f)
                continue;
            float size = (.00043f + .00143f * rnd(54 + j * 31)) * smooth(0, .003, age) *
                         (1 - smooth(1.56, 1.83, q));
            if (size < .00009f)
                continue;
            float drop = 1.f + 2.13f * expf(-65.f * age);
            V up = unitV(velocity - v(0, 9.81f * age, 0)), side = unitV(simd_cross(up, y)),
              across = simd_cross(up, side);
            grid(7, 5, [&](float u, float f, int j) {
                V b = latlon(TAU * u, PI * (f - .5f)), n = side * b.x + across * b.z;
                return point(p + (n + up * b.y * drop) * size, n + up * (b.y / drop), v(1, 1, 1),
                             SPRAY);
            });
        }
        skin.swap(tris);
    }
}
