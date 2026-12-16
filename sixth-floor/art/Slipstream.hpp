// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// One continuous take. All durations here are seconds on the PCM clock,
// including the two musical accents inside this camera move.
namespace Unfurl {
constexpr V wall = {-6.38f, 17.42f, 3.32f}, perch = {0, 15.98f, 6.06f};
constexpr float heading = -1.49f;
inline float clock() {
    return (sampleTime - ScoreMotion::cuts[23]) * (1.f / 48000);
}
inline bool active() {
    return sampleTime >= ScoreMotion::cuts[23] && sampleTime < ScoreMotion::cuts[25];
}
inline V toWorld(V q) {
    return perch +
           V{cosf(heading) * q.x + sinf(heading) * q.z, q.y, cosf(heading) * q.z - sinf(heading) * q.x};
}
inline V toWing(V p) {
    V d = p - perch;
    return V{cosf(heading) * d.x - sinf(heading) * d.z, d.y, cosf(heading) * d.z + sinf(heading) * d.x};
}
// A shallow spring-back in the unloaded scissor arm. It stays bolted to the wall.
inline V bar(float u, float t) {
    float a = std::max(0.f, t - 1.27f);
    float spring = .043f * sinf(14.f * a) * expf(-3.6f * a);
    return V{.08f + u * 3.14f, -.05f + u * (.15f + spring), -.054f - .24f * u};
}
inline float drift(float u, float t) {
    return smooth(1.09f + .29f * u, 3.37f + .22f * u, t);
}
inline float part(float u, float v, float t) {
    float delay = .62f * u + .34f * smooth(.58f, .79f, u) - .15f * v;
    return smooth(2.42f, 3.85f, t - delay);
}
// Wind catches the free hem first. The inflated belly travels up to the
// seam, the leading edge peels off the bar, and the heavier cuffs lag.
inline V linen(float u, float v, float t) {
    float denim = smooth(.635f, .65f, u);
    float side = sat((u - .069f) / .562f);
    float belly = .49f + .51f * sinf(PI * side);
    float press = smooth(.07f, .98f, t - .24f * u + .15f * v);
    float loose = smooth(.99f + .32f * u, 1.66f + .23f * u, t);
    float sail = press * (1 - smooth(1.42f, 2.74f, t - .22f * v));
    float gust = sinf(4.83f * t - 5.71f * u - 2.8f * v);
    float crease = sinf(53 * u + 2.4f * v + 1.25f * t + .74f * gust);
    float ripple = .071f * crease + .029f * sinf(90 * u - 2 * v + 3.4f * t);
    float d = drift(u, t);
    float arc = sinf(PI * d);
    float bow = sinf(v * PI);
    float lift = 1.33f + .113f * denim;
    float delta = press * (.34f + .42f * belly) + .24f * loose;
    float twist = .09f + .102f * gust + .07f * cosf(3 * t - 7 * u) + delta * (.92f - .68f * denim);
    // Integrate a curved chord with a rotating tangent, preserving its arc
    // length as the sheet fills. The edge above the seam is a fixed boundary.
    float k = .21f + (1.73f * belly - .62f * denim) * sail;
    float mid = twist + k * (.52f - v * .5f) + arc * (.38f - .85f * d);
    mid -= smooth(1.72f, 3.02f, t - .24f * u) * (1.44f - .82f * denim);
    float r = lift * 2.f * sinf(v * .5f * k) / k;
    V hanging = wall + bar(u, t) + V{0, -.104f, .125f};
    V end = toWorld(Span(-1, 0).at(sat((u - .069f) / .917f)));
    V p = lerp(hanging, end, d);
    // Lag the loose corners behind the moving seam; the ripple runs past
    // the peg and into the outside cuff before the primaries separate.
    float wave = smooth(1.39f, 2.61f, t) * (1 - smooth(3.21f, 4.08f, t));
    float ridge = 6.17f * t - 6.58f * u - 2.03f * v;
    p += V{.066f * gust * v, .157f * cosf(ridge) + .113f * sinf(2 * PI * u) * v, .196f * sinf(ridge)} *
         wave;
    p += V{.15f * loose * (1 - d) + .13f * arc * gust,
           .43f * loose * (1 - d) + arc * (1.15f + .223f * sinf(5 * u + 4 * d)),
           .51f * loose * (1 - d) + arc * (.71f + .34f * gust)};
    p += V{v * (.077f + .075f * gust + .216f * sail) - .32f * arc * v,
           -r * cosf(mid) + v * (.04f * crease + .077f * gust) + bow * arc * .061f,
           r * sinf(mid) + ripple * (.09f + .91f * v) * (1 - .47f * sail) + .064f * gust * v};
    // Capture the seam on the spar before the coverts spread over it.
    float lock = smooth(2.66f, 3.27f, t - .28f * u);
    return lerp(p, end, lock * (1 - smooth(0, .43f, v)));
}
inline V headingPoint(float u, float t, float ph) {
    float q = sat((u - .069f) / .917f);
    return lerp(linen(u, 0, t), toWorld(Span(-1, ph).at(q)), part(u, 0, t));
}
// Each original flight feather is a pleat. Its three vertex columns are
// stitched to their neighbours until tension reaches that part of the hem.
struct Fold {
    float a, b, t;
    bool dark;
    Fold(int j) {
        t = clock();
        dark = j >= 17;
        int slot = j < 17 ? j : j < 23 ? j - 17 : j - 23;
        float l = j < 17 ? .069f : j < 23 ? .651f : .834f;
        float h = j < 17 ? .562f / 17 : j < 23 ? .152f / 6 : .152f / 5;
        a = l + h * slot;
        b = l + h * (slot + 1);
    }
    V at(float u, float v) const { return linen(u, v, t); }
    float split(float v) const { return part((a + b) * .5f, v, t); }
    void shape(Vertex& l, Vertex& m, Vertex& r, float v, int k) const {
        float f = split(v);
        if (f >= 1.f)
            return;
        float u = (a + b) * .5f;
        V left = at(a, v), mid = at(u, v), right = at(b, v);
        V axis = at(u, v - .009f) - at(u, v + .009f);
        auto normalAt = [&](float x) {
            V across = at(x + .0015f, v) - at(x - .0015f, v);
            return unitV(simd_cross(across, axis));
        };
        C tone = dark ? (k >= 19 ? 0x181929 : 0x242534) : bone;
        auto bend = [&](Vertex& vert, V p, V normal) {
            V target = vert.p.xyz;
            V nn = vert.n.xyz;
            if (normal.z < 0)
                normal = -normal;
            if (simd_dot(normal, nn) < 0)
                nn = -nn;
            V tint = lerp(pigment(tone), vert.tint.xyz, smooth(dark ? .18f : .66f, 1.f, f));
            // Carry the chord around the shoulder, not through a straight chord
            // midpoint. This keeps the blue hem long during the quarter turn.
            V curl = {-.022f, -.20f, -.20f};
            p = lerp(p, target, f) + curl * (4 * f * (1 - f) * v);
            vert.p = f4(p);
            vert.n = f4(unitV(lerp(normal, nn, f)));
            vert.tint.xyz = tint;
        };
        bend(l, left, normalAt(a));
        bend(m, mid, normalAt(u));
        bend(r, right, normalAt(b));
    }
};
} // namespace Unfurl
