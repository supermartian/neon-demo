// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// Distances are measured in the original side-view albedo. An independent oval
// cross section at each station gives the carp its volume and elliptical sweep.
namespace Carp {
struct Station {
    float x, back, belly, thick;
};
constexpr Station stations[] = {
    {310, 282, 498, 1},    {358, 299, 471, 29},   {409, 312, 456, 34},   {464, 315, 453, 37},
    {530, 309, 461, 43},   {590, 300, 476, 50},   {674, 286, 501, 61},   {778, 257, 522, 82},
    {903, 238, 529, 95},   {1040, 228, 539, 106}, {1162, 218, 543, 113}, {1300, 226, 545, 109},
    {1420, 232, 541, 103}, {1540, 251, 528, 94},  {1621, 267, 514, 86},  {1706, 295, 500, 74},
    {1768, 323, 484, 60},  {1812, 352, 469, 44},  {1840, 379, 453, 31},  {1859, 398, 444, 17},
    {1869, 413, 431, 6},   {1871, 421, 422, 1}};
constexpr float scale = .00157f;
inline Station station(float x) {
    int i = 1;
    while (i < int(std::size(stations)) - 1 && stations[i].x < x)
        ++i;
    auto a = stations[i - 1], b = stations[i];
    float u = sat((x - a.x) / (b.x - a.x));
    return {x, mix(a.back, b.back, u), mix(a.belly, b.belly, u), mix(a.thick, b.thick, u)};
}
// The ceramic print and first live shot share the same oval stations. Work in the
// original fish coordinates, integrating the vertebral tangent so a C-start
// bends the body without stretching its skin. q is slow-motion shot time.
struct Leap {
    static constexpr float release = .813f;
    float q, inflate, turn, dive, scaleAt;
    V root;
    Leap(float t)
        : q(t - 22.5f), inflate(smooth(.125f, .68f, q)), turn(smooth(.27f, 1.182f, q)),
          dive(smooth(.74f, 1.73f, q)), scaleAt(.0915f) {
        float coil = smooth(.28f, .79f, q);
        // In air, absolute velocity and gravity operate on a time-dilated clock.
        float dt = std::max(0.f, q - release) * .20f;
        root = v(.003f - .040f * coil + .71f * dt,
                 .0958f + .015f * inflate + .009f * smooth(.70f, .83f, q) + dt * (2.083f - 4.905f * dt),
                 .083f - .031f * coil - .145f * dt);
    }
};
struct Bend {
    static constexpr int count = 48;
    V center[count + 1], up[count + 1], out[count + 1];
    void pose(Leap hop) {
        V prev = {};
        float q = hop.q;
        for (int j = 0; j <= count; j++) {
            float u = j / float(count), tail = 1 - u;
            float force = smooth(.195f, .64f, q) * (1.f - smooth(.745f, 1.218f, q));
            float bow = smooth(.26, .95, q) * (1.f - smooth(1.17, 1.78, q));
            float breath = sinf(9.39f * q + 4.4f * u);
            float roll =
                -.5f * PI * (1.f - hop.turn) + force * (u - .5f) * .62f + .127f * breath * hop.dive;
            roll *= 1 - smooth(1.54f, 1.875f, q);
            float pitch = .62f * bow + hop.inflate * .093f * breath;
            // The jaw leads, followed first by a vertical arch, then the caudal flick.
            pitch += .52f * bow * cosf(4.47f * u + 2.8f * smooth(.47, 1.24, q));
            pitch += .81f * tail * tail * sinf(10.f * q + 3.7f * u - 2.4f) * smooth(.72, .945, q);
            pitch *= smooth(.18, .68, q) * (1 - smooth(1.24, 1.875, q));
            pitch += .098f * (.5f - u) * hop.inflate * (1.f - hop.turn);
            float yaw = .12f * hop.turn - .71f * (u - .5f) * (1 - hop.inflate);
            yaw -= 1.40f * force * sinf(tail * 4.1f - .21f);
            yaw += 1.45f * tail * tail * sinf(11.2f * q + 4.4f * u) * smooth(.435, .85, q);
            yaw *= 1.f - smooth(1.49, 1.875, q);
            float c = cosf(yaw), s = sinf(yaw), a = cosf(pitch), b = sinf(pitch);
            V tangent = v(c * a, b, s * a), normal = v(-c * b, a, -s * b), side = v(-s, 0, c);
            center[j] = j ? center[j - 1] + (prev + tangent) * (.5f * 1888.f * scale / count) : V{};
            up[j] = normal * cosf(roll) + side * sinf(roll);
            out[j] = side * cosf(roll) - normal * sinf(roll);
            prev = tangent;
        }
        V pivot = center[count / 2];
        for (auto& c : center)
            c -= pivot;
    }
    V sample(float x, float y, float z) const {
        float a = std::clamp(x * (count / 1888.f), 0.f, float(count));
        int i = std::min(count - 1, int(a));
        float t = a - i;
        return lerp(center[i], center[i + 1], t) + lerp(up[i], up[i + 1], t) * y +
               lerp(out[i], out[i + 1], t) * z;
    }
};
struct Body {
    float time, lift, phase, scan;
    bool live;
    Bend bend;
    Body(float t, float h, bool swim = false)
        : time(t), lift(h), phase(t * 4.3f + .63f * sinf(1.5f * t)),
          scan(swim ? smooth(26.85f, 30.13f, t) : 0), live(swim) {
        if (!swim)
            bend.pose(Leap(t));
    }
    V pixel(float x, float y, float z) const {
        if (!live)
            return bend.sample(x, (386 - y) * scale, z * scale * (.015f + .985f * lift));
        float q = sat((1610 - x) / 1510);
        float wave = sinf(phase - 4.28f * q);
        float rise = (.018f + .061f * q) * sinf(phase * .61f - 4.6f * q);
        float dy = (386 - y) * scale;
        float lateral = q * q * (.48f * wave + .21f * sinf(.5f * phase - .6f));
        float depth = lift * lateral + z * scale * (.032f + .968f * lift);
        // Leave the air pose tangent to the first swimming pose. The
        // radiograph inherits the skin before its first lateral tail beat.
        return lerp(v((x - 944) * scale, dy, z * scale),
                    v((x - 944) * scale + .11f * wave * wave * q * q, dy + lift * rise, depth),
                    smooth(24.375f, 25.13f, time));
    }
    V at(float x, float a) const {
        auto s = station(x);
        float h = .5f * (s.belly - s.back), cy = s.back + h;
        float gill = .028f * sinf(phase * 1.9f) * expf(-.00021f * (x - 1550) * (x - 1550));
        return pixel(x, cy - h * sinf(a), cosf(a) * s.thick * (1 + gill));
    }
    Vertex texel(V p, V n, float x, float y, int mat) const {
        auto r = point(p, n, v(scan, lift, 0), mat);
        r.p.w = x / 1902.f;
        r.n.w = y / 827.f;
        return r;
    }
    void shell() const {
        grid(144, 64, [&](float u, float w, int) {
            float x = 310 + 1561 * u;
            float a = TAU * w;
            auto s = station(x);
            float y = mix(s.belly, s.back, .5f + .5f * sinf(a));
            V p = at(x, a);
            V dx = at(x + 3, a) - at(x - 3, a);
            V da = at(x, a + .021) - at(x, a - .021);
            V n = unitV(simd_cross(dx, da));
            if (!live)
                n = unitV(lerp(v(0, 1, 0), n, .21f + .79f * lift));
            return texel(p, n, x, y, KOI);
        });
    }
    // Parametric fin webs. Their root follows the vertebral column and their
    // trailing edges lag in a second wave, so the silhouette changes in depth.
    void fins() const {
        auto fan = [&](auto eval, int w, int h) {
            grid(w, h, [&](float u, float j, int) {
                V xyz = eval(u, j), p = pixel(xyz.x, xyz.y, xyz.z);
                auto sample = [&](float x, float y) {
                    V a = eval(x, y);
                    return pixel(a.x, a.y, a.z);
                };
                V n = unitV(simd_cross(sample(u + .003, j) - sample(u - .003, j),
                                       sample(u, j + .003) - sample(u, j - .003)));
                if (n.z < 0)
                    n = -n;
                return texel(p, n, xyz.x, xyz.y, FIN);
            });
        };
        for (float side : {1.f, -1.f}) {
            fan(
                [&](float u, float w) {
                    float y = 389 + side * u * (87 + 135 * w);
                    float x = 365 + 22 * u - (181 + 180 * u + 36 * sinf(u * PI)) * w;
                    return v(x, y,
                             w * lift *
                                 (27 * sinf(phase - 4.65f - 2 * w + u) + 14 * side * sinf(3 * u)));
                },
                40, 24);
        }
        fan(
            [&](float u, float w) {
                float x = 552 + 634 * u;
                float top = station(x).back;
                return v(x, top + 6 - 235 * w, 7 * sinf(phase - 2.2f * u) * w * lift);
            },
            54, 12);
        for (int k = 0; k < 2; k++) {
            fan(
                [&](float u, float w) {
                    float x = (k ? 808 : 459) + u * (k ? 314 : 256);
                    return v(x, station(x).belly - 14 + 161 * w, 27 * w * sinf(phase - 2 * u) * lift);
                },
                28, 9);
        }
        // Pectorals sit on the convex sides and fan out on the return stroke.
        for (float side : {-1.f, 1.f}) {
            fan(
                [&](float u, float w) {
                    float x = 1501 - 276 * w;
                    float y = 475 + 16 * u + (.85f - u) * (-55 * w) + u * 62 * w;
                    auto r = station(x);
                    float q = (2 * y - r.back - r.belly) / (r.belly - r.back);
                    float height = r.thick * sqrtf(sat(1 - q * q)) + 4 +
                                   lift * w * (61 + 27 * sinf(phase + 2 * u));
                    return v(x, y, side * height);
                },
                20, 16);
        }
    }
    void surface() const {
        // A dedicated last draw blends the radiograph shell over the skeleton.
        if (live)
            skin.swap(tris);
        fins();
        shell();
        if (live)
            skin.swap(tris);
        if (lift > .15f) {
            for (float side : {-1, 1}) {
                V a = pixel(1827, 439, side * 30);
                if (!live) {
                    V p = pixel(1795, 484, side * 53), b = pixel(1732, 515, side * 70);
                    path(a, p, b, .0047, 0xc99457, CERAMIC, 14, .0007);
                    continue;
                }
                path(a, a + v(-.029, -.046, .027 * side), a + v(-.043, -.105, .077 * side), .0046,
                     scan > .72 ? 0xa1c4cd : 0xe8a066, scan > .72 ? XRAY : CERAMIC, 14, .0007);
            }
        }
    }
};
} // namespace Carp
