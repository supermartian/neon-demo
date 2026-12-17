// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once

// Interpolate eye, point of interest, vertical aperture and bank independently.
// A tangent vanishes only on axes which change direction. A long dolly can
// round a corner without overshooting the sill on the short axis.
struct Mark {
    float t;
    V eye, aim;
    float fov, roll = 0;
};
inline F4 tangent(F4 a, F4 b) {
    F4 m = {};
    for (int j = 0; j < 4; ++j)
        if (a[j] * b[j] > 0)
            m[j] = 2 * a[j] * b[j] / (a[j] + b[j]);
    return m;
}
inline void follow(const Mark* key, int count, float t, V origin = {}) {
    int i = 0;
    while (i + 2 < count && key[i + 1].t < t)
        ++i;
    auto& a = key[std::max(0, i - 1)];
    auto& b = key[i];
    auto& c = key[i + 1];
    auto& d = key[std::min(count - 1, i + 2)];
    float h = c.t - b.t, u = sat((t - b.t) / h);
    auto curve = [&](F4 p, F4 q, F4 r, F4 s) {
        F4 v = (r - q) / h;
        F4 enter = tangent((q - p) / std::max(.001f, b.t - a.t), v);
        F4 leave = tangent(v, (s - r) / std::max(.001f, d.t - c.t));
        return q + u * u * (3 - 2 * u) * (r - q) + h * u * (1 - u) * ((1 - u) * enter - u * leave);
    };
    F4 e = curve(f4(a.eye, a.fov), f4(b.eye, b.fov), f4(c.eye, c.fov), f4(d.eye, d.fov));
    F4 f = curve(f4(a.aim, a.roll), f4(b.aim, b.roll), f4(c.aim, c.roll), f4(d.aim, d.roll));
    camera(origin + e.xyz, origin + f.xyz, e.w, f.w);
}
template <int N> inline void travel(const Mark (&key)[N], float t, V origin = {}) {
    follow(key, N, t, origin);
}
// Sun, sky, haze and exposure travel with the lens. Normalise after blending
// to keep the two shadow axes orthogonal even through a low sunset.
inline void relight(float weight, V dir, C key, C zen, C hor, float fog, float exposure,
                    float ambient) {
    auto blend = [weight](F4 a, F4 b) { return a + weight * (b - a); };
    auto sun = blend(frame.sun, f4(unitV(dir), fog));
    frame.sun = f4(unitV(sun.xyz), sun.w);
    frame.key = blend(frame.key, colourVec(key, exposure));
    frame.zen = blend(frame.zen, colourVec(zen, ambient));
    frame.hor = blend(frame.hor, colourVec(hor));
}
