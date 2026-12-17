// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// The jaw and the washing peg share a torsion spring and a fixed transverse axle.
inline void pivot(V o, float s, float size) {
    V n = {0, 0, s};
    rod(o, o + n * (size * .35f), size, 0x6e4b32, METAL);
    ring(o + n * (size * .34f), n, .82f * size, .14f * size, 0xeac790, METAL);
    rod(o + n * (size * .32f), o + n * (size * .52f), size * .61f, 0x302522, METAL);
    rod(o + n * (size * .43f), o + n * (size * .54f), size * .34f, 0xaaa185, METAL);
}
inline void spring(float amount, float morph) {
    float r = mix(.064f, .043f, morph);
    auto coil = [&](float u) {
        return V{r * cosf(u * TAU * 6), r * sinf(u * TAU * 6), .124f * (u - .5f)};
    };
    for (int i = 0; i < 84; i++)
        rod(coil(i / 84.f), coil((i + 1) / 84.f), .011f, 0x998976, METAL);
    for (float s : {-1.f, 1.f}) {
        V a = coil(s > 0 ? 1 : 0), b = a + V{-.037f, s * .062f, s * .012f},
          c = {-.152f, s * (.087f - .12f * amount), s * .075f};
        rod(a, b, .010f, 0xc1a886, METAL);
        rod(b, c, .010f, 0xc9b088, METAL);
        rod(c, V{c.x, c.y, 0}, .010f, 0x674637, METAL);
        pivot(V{0, 0, (.063f + .045f * morph) * s}, s, .047f - .009f * morph);
    }
}
inline void peg(float amount, float morph, bool macro = true) {
    float f = 1 - morph;
    for (float s : {-1.f, 1.f}) {
        push(V{}, V{0, 0, s * amount});
        // Curved culmen and distinctly chamfered cutting edges.
        int N = macro ? 22 : 5;
        auto section = [&](float u, int j) {
            float x = u * .9f;
            float slope = morph * powf(u, 1.6f) * .026f;
            x -= .071f * morph * (1 - u);
            float thick = mix(.073f, .090f * powf(1.f - u, .75f) + .002f, morph);
            float g = .003f + .014f * f * smooth(.15f, .75f, 1 - u) + morph * .017f * (1 - u);
            float w = mix(.057f, .071f * (1 - u) + .002f, morph);
            const float ys[] = {0, .12f, .83f, .98f, 1, .98f, .83f, .12f, 0};
            const float zs[] = {-.8f, -1, -1, -.76f, 0, .76f, 1, 1, .8f};
            return V{x, s * (g + thick * ys[j]) - slope, w * zs[j]};
        };
        for (int i = 0; i < N; i++)
            for (int j = 0; j < 9; j++) {
                float u = float(i) / N, v = float(i + 1) / N;
                int k = (j + 1) % 9;
                C c = j == 8             ? 0x8a150c
                      : j == 2 || j == 5 ? 0xff5f33
                      : j == 0 || j == 7 ? 0xbf2512
                                         : red;
                quad(section(u, j), section(v, j), section(v, k), section(u, k), c, CERAMIC);
                if (i == N - 1)
                    tri(section(v, j), section(v, k), (section(v, 0) + section(v, 4)) * .5f, c,
                        CERAMIC);
            }
        if (f > .01f) {
            float x = -.18f * f;
            box(V{x, s * .095f, 0}, V{.37f * f, .071f * f, .118f * f}, 0xd72512, CERAMIC);
            if (macro)
                for (int k = 0; k < 10; k++)
                    box(V{(-.335f + .016f * k) * f, s * .132f, 0}, V{.007f, .009f, .113f} * f, 0xff5431,
                        CERAMIC);
            for (int k = 0; k < 6; k++)
                box(V{.756f + .025f * k, -s * .004f, 0}, V{.013f, .018f, .093f} * f, 0xad2614, CERAMIC);
            for (float z : {-1.f, 1.f}) {
                V p = {-.147f * f, s * .092f, .061f * z};
                ball(p, V{.039f, .037f, .011f} * f, 0x552420, METAL);
                if (macro)
                    ring(p + V{0, 0, .007f * z}, V{0, 0, z}, .037f * f, .005f * f, 0xf86837, CERAMIC);
            }
        }
        if (morph > .1f && s > 0)
            for (float z : {-1.f, 1.f}) {
                push(V{.208f, .067f, z * .055f}, V{0, 0, -.064f});
                ball(V{}, V{.065f, .007f, .005f} * morph, 0x651606);
                ball(V{-.006f, -.008f, 0}, V{.062f, .002f, .004f} * morph, 0xff8057, CERAMIC);
                pop();
            }
        pop();
    }
    if (macro)
        spring(amount, morph);
    else
        rod(V{0, 0, -.075f}, V{0, 0, .075f}, .046f, 0x806242, METAL);
}

// A shared longitudinal spline spans the breast, scapulae, neck, throat and
// skull. Both ends of every feather are evaluated in the same surface frame.
struct Contour {
    float x, y, h, w;
};
constexpr Contour profile[] = {
    {-1.155f, .044f, .015f, .030f}, {-.927f, .046f, .113f, .173f}, {-.742f, .027f, .176f, .243f},
    {-.55f, .008f, .267f, .322f},   {-.34f, .005f, .315f, .373f},  {-.06f, -.013f, .375f, .433f},
    {.184f, -.022f, .387f, .423f},  {.362f, -.033f, .343f, .377f}, {.536f, -.035f, .282f, .292f},
    {.674f, -.014f, .229f, .215f},  {.815f, .004f, .173f, .159f},  {.975f, .047f, .131f, .119f},
    {1.165f, .092f, .107f, .103f},  {1.343f, .145f, .094f, .092f}, {1.495f, .187f, .099f, .097f},
    {1.602f, .223f, .119f, .108f},  {1.685f, .278f, .147f, .139f}, {1.772f, .322f, .176f, .166f},
    {1.863f, .347f, .196f, .191f},  {1.935f, .353f, .197f, .203f}, {1.996f, .352f, .185f, .189f},
    {2.045f, .347f, .162f, .168f},  {2.094f, .333f, .135f, .144f}, {2.132f, .312f, .11f, .106f},
    {2.178f, .314f, .082f, .081f},  {2.201f, .324f, .059f, .050f}, {2.214f, .338f, .035f, .023f},
    {2.22f, .342f, .003f, .002f}};
constexpr int nape = 16, tip = int(std::size(profile)) - 1;
inline V pigment(C c) {
    return colourVec(c).xyz;
}
inline Vertex ink(V p, V n, V color, int m = FEATHER) {
    const auto& b = xf[level];
    return Vertex{f4(b.pt(p)), f4(unitV(b.dir(n))), f4(color, surfaceId(m))};
}
inline void patch(Vertex a, Vertex b, Vertex c, Vertex d) {
    tris.push_back(a);
    tris.push_back(b);
    tris.push_back(c);
    tris.push_back(c);
    tris.push_back(d);
    tris.push_back(a);
}
inline V loft(float t, float co, float si) {
    auto at = [&](int i) {
        i = std::clamp(i, 0, tip);
        auto& c = profile[i];
        if (timeSec >= 82.35f && timeSec < 84.375f && i < 19) {
            // The bird is still upright. Follow the curved nape down into the breast.
            struct Section {
                float throat, low, crest, high, width;
            };
            constexpr Section neck[] = {
                {2.209f, -.72f, 1.49f, -.72f, .313f},    {2.127f, -.531f, 1.51f, -.52f, .288f},
                {2.047f, -.345f, 1.531f, -.331f, .252f}, {1.99f, -.201f, 1.56f, -.165f, .225f},
                {1.932f, -.072f, 1.595f, .015f, .198f},  {1.89f, .035f, 1.619f, .163f, .179f},
                {1.874f, .114f, 1.651f, .309f, .151f},   {1.88f, .15f, 1.69f, .414f, .157f},
                {1.91f, .16f, 1.765f, .482f, .176f},     {1.921f, .16f, 1.838f, .523f, .195f}};
            auto q = neck[std::max(0, i - 9)];
            float u = .5f + .5f * co;
            return V{mix(q.throat, q.crest, u) + .033f * u * std::max(0, 9 - i),
                     mix(q.low, q.high, u) - .33f * std::max(0, 9 - i), q.width * si};
        }
        return V{c.x, c.y + c.h * co, c.w * si};
    };
    int i = std::clamp(int(t), 0, tip - 1);
    float f = sat(t - i);
    V a = at(i), b = at(i + 1), m = (b - at(i - 1)) * .5f, n = (at(i + 2) - a) * .5f;
    return a + f * (m + f * (3 * (b - a) - 2 * m - n + f * (m + n - 2 * (b - a))));
}
inline V outward(V axis, float co, float si) {
    return unitV(V{-axis.y * co - axis.z * si, axis.x * co, axis.x * si});
}
inline V mantle(V p, float co) {
    float rear = sat(1 - p.x);
    float wine = smooth(-.5f, -1.f, co);
    V white = lerp(V{1.f, .985f, .945f}, V{.87f, .828f, .771f}, .68f * wine + .18f * rear);
    float brow =
        1. -
        smooth(.15f, .39f, simd_length((p.xy - simd_float2{1.966f, .372f}) * simd_float2{1.3f, 1.8f}));
    return white * (1.f - .065f * brow);
}
inline void mantleShell(bool head, int lod, bool macro) {
    float first = head ? nape : 0, last = head ? tip : nape;
    int n = (last - first) * (macro ? 5 : lod ? 1 : 2);
    int segments = macro ? 76 : lod ? 9 : 24;
    Vertex previous[5 * tip + 1];
    for (int j = 0; j <= segments; j++) {
        float a = TAU * j / segments, co = cosf(a), si = sinf(a);
        Vertex left = {}, corner = {};
        for (int i = 0; i <= n; i++) {
            float t = mix(first, last, float(i) / n);
            V p = loft(t, co, si), axis = loft(t + .0625f, co, si) - loft(t - .0625f, co, si);
            V normal = outward(axis, co, si);
            if (macro)
                normal = unitV(simd_cross(loft(t, co - .01f * si, si + .01f * co) - p, axis));
            Vertex q = ink(p, normal, mantle(p, co));
            if (j && i)
                patch(corner, previous[i], q, left);
            if (j)
                corner = previous[i];
            previous[i] = q;
            left = q;
        }
    }
    if (lod)
        return;
    // The rachis hugs the surface. Tips curl gently toward the nape, and
    // longer pennaceous feathers overlap the short down on the neck.
    int total = macro ? (head ? 3950 : 2000) : (head ? 183 : 556);
    for (int k = 0; k < total; k++) {
        int id = 43 * k + (head ? 621 : 357);
        float f = rnd(id + 1), t = mix(first, last - .28f, f), a = TAU * rnd(id + 2);
        float co = cosf(a), si = sinf(a);
        V p = loft(t, co, si);
        if (p.x > 1.954f && p.y > .305f && p.y < .405f && p.x < 2.138f)
            continue;
        if (p.x > 2.12f && p.y < .369f)
            continue;
        if (p.x < -.79f || (!head && macro && p.x < .8f))
            continue;
        float feather = smooth(1.97f, -.06f, p.x);
        float size = (.044f + .175f * feather) * (.71f + .79f * rnd(id + 3));
        float width = (macro ? .0035f : .016f) + feather * .023f;
        width *= .63f + .92f * rnd(id + 4);
        V axis = unitV(loft(t + .228f, co, si) - loft(t - .228f, co, si));
        V normal = outward(axis, co, si), w = unitV(simd_cross(axis, normal));
        V tangent = -axis + normal * (.116f + .13f * rnd(id + 7)) + w * ((rnd(id + 5) - .5f) * .35f);
        V end = p + tangent * size;
        V col = mantle(p, co) * (.886f + .148f * rnd(id + 6));
        V center = p + size * (tangent * .533f + normal * .015f);
        Vertex stem = ink(p - normal * .0018f, normal, col * .86f);
        Vertex a1 = ink(center - w * width, normal - .33f * w, col * .926f);
        Vertex b1 = ink(center + normal * (width * .22f), normal, col);
        Vertex c1 = ink(center + w * width, normal + .28f * w, col * .985f);
        Vertex terminal = ink(end, normal - axis * .135f, col * 1.07f);
        patch(stem, a1, b1, c1);
        patch(terminal, c1, b1, a1);
    }
}
// An elliptical corneal dome looks through two sculpted lids. The thin
// spectacle, iris fibres and catchlights are all inside this aperture.
inline void orbit(float s, bool macro) {
    push(V{2.016f, .365f, s * .177f}, V{0, s * .397f, .103f});
    V d = {0, 0, s};
    float blink = macro ? 1. - smooth(.009f, .109f, fabsf(timeSec - 83.739f)) : 0.f;
    float narrow = 1. - .932f * blink;
    auto lid = [&](float u, float side) {
        float bulge = sqrtf(sat(1. - u * u));
        float z = .026f - .012f * u * u;
        float y = (side > 0 ? .036f : -.031f) * bulge * narrow - .0085f * u + .0035f;
        return V{.049f * u, y, z * s};
    };
    // A tapered black lore, a short raised brow and the white lower eye-ring.
    for (float k : {-1.f, 1.f}) {
        int n = macro ? 58 : 10;
        for (int i = 0; i < n; i++) {
            float u = 2.f * i / n - 1, v = 2.f * (i + 1) / n - 1;
            auto contour = [&](float f) {
                V p = lid(f, k);
                return V{p.x * 1.55f - .004f, p.y * 1.04f + k * (.003f + .009f * (1 - f * f)),
                         s * (.013f - .016f * f * f)};
            };
            V a = lid(u, k), b = lid(v, k), aa = contour(u), bb = contour(v);
            quad(a, b, bb, aa, k > 0 ? 0x36251e : 0x483734);
            rod(a, b, macro ? .003f : .004f, k > 0 ? 0x1c1717 : 0x53382b);
            if (macro) {
                rod(aa, bb, .0027f, k > 0 ? 0x796552 : 0xad9176);
                for (int j = 0; j < 3; j++) {
                    int seed = i * 67 + 17 * j;
                    V p = lerp(a, aa, .30f + .18f * j);
                    V q = p + V{-.035f - rnd(seed) * .035f, k * (.012f + .024f * rnd(seed + 24)),
                                s * (.019f + .009f * rnd(seed + 2))};
                    V width = V{.0037f, .0031f * k, 0};
                    tri(p - width, p + width, q, j == 0 ? 0x75604c : (j == 1 ? 0xe3d3bb : bone),
                        FEATHER);
                }
            }
        }
    }
    // Sector-shaped pigment and a dark limbal ring under a clear bulging lens.
    auto iris = [&](float u, float t) {
        float x = cosf(t), y = sinf(t), h = y > 0 ? .0357f : .031f;
        V p = {.049f * u * x, h * u * y * narrow - .0085f * x * u + .0035f, .026f * s};
        p += d * ((1.f - u * u) * .016f * narrow - .012f * u * u * x * x);
        return p;
    };
    if (macro && s < 0)
        frame.shafts[8] = f4(xf[level].pt(iris(0, 0)), narrow);
    int parts = macro ? 143 : 16;
    constexpr float radii[] = {0, .375f, .628f, .718f, .915f, 1.f};
    for (int j = 0; j < parts; j++) {
        float u = TAU * j / parts, v = TAU * (j + 1) / parts;
        for (int r = 0; r < 5; r++) {
            float a = radii[r], b = radii[r + 1];
            C hue = 0x0d0b10;
            if (r >= 2 && r < 4)
                hue = sinf(u) > .21f ? (j % 2 ? 0x42251c : 0x30211a)
                      : r == 2       ? (rnd(j + 535) > .59f ? 0x764526 : 0x956135)
                                     : (rnd(j + 801) > .82f ? 0x916335 : 0x56351f);
            quad(iris(a, u), iris(a, v), iris(b, v), iris(b, u), hue);
        }
    }
    if (narrow > .27f) {
        float offset = .17f * sinf(timeSec * 4.7f);
        V a = iris(.46f, 1.02f + offset), b = iris(.58f, 2.41f + offset);
        ball(a + d * .001f, V{.0059f, .0036f * narrow, .0014f}, 0xfffce8, GLOW);
        ball(b + d * .001f, V{.0021f, .0019f * narrow, .001f}, 0x9dcbee, GLOW);
        if (macro)
            for (int j = 0; j < 12; j++) {
                V p = iris(.45f, 1.39f + j * .081f), q = iris(.45f, 1.471f + j * .081f);
                rod(p + d * .0006f, q + d * .0006f, .0016f, 0x58708a);
            }
    }
    pop();
}
inline void bill(float amount, float morph, bool macro) {
    // Retain the hinge and spring as the peg becomes a slightly bowed,
    // tapering bill. The two mandibles share a dark cutting edge.
    for (float s : {-1.f, 1.f}) {
        push(V{}, V{0, 0, s * amount});
        auto edge = [&](float u, float t) {
            float x = mix(-.066f, .918f, u);
            float h = mix(.071f, (s > 0 ? .092f : .080f) * powf(1.f - u, .78f) + .001f, morph);
            float w = mix(.055f, .087f * powf(1.f - u, .91f) + .001f, morph);
            float g = .0015f + .004f * (1 - u);
            float a = cosf(t), b = sinf(t);
            return V{x,
                     s * (g + h * (.37f + .63f * std::max(-.58f, a))) - .023f * u * u +
                         .008f * sinf(u * PI),
                     w * b};
        };
        int n = macro ? 38 : 9, m = macro ? 36 : 10;
        for (int i = 0; i < n; i++)
            for (int j = 0; j < m; j++) {
                float u = float(i) / n, v = float(i + 1) / n, a = TAU * j / m, b = TAU * (j + 1) / m;
                float h = cosf((a + b) * .5f);
                C c = h < -.55f   ? 0x782018
                      : h < -.27f ? 0xa93422
                      : h > .81f  ? 0xf75125
                      : s > 0     ? 0xe43217
                                  : 0xda2814;
                quad(edge(u, a), edge(v, a), edge(v, b), edge(u, b), c);
                if (i == n - 1)
                    tri(edge(v, a), edge(v, b), edge(v, 0), c);
            }
        if (macro) {
            for (float q : {-1.f, 1.f}) {
                for (int i = 0; i < n; i++) {
                    float a = float(i) / n, b = float(i + 1) / n;
                    cone(edge(a, 2.015f * q), edge(b, 2.015f * q), .0024f * (1 - a), .0024f * (1 - b),
                         0xff8151);
                    cone(edge(a, .44f * q), edge(b, .44f * q), .0014f * (1 - a), .0014f * (1 - b),
                         0xffa263);
                    if (s > 0 && i > 4 && i < 11) {
                        float shift = 1.105f + .19f * sinf((i - 5) * PI / 6.f);
                        float next = 1.105f + .19f * sinf((i - 4) * PI / 6.f);
                        V d = {0, 0, q * .00186f};
                        quad(edge(a, shift * q) + d, edge(b, next * q) + d, edge(b, 1.065f * q) + d,
                             edge(a, 1.065f * q) + d, 0x571810);
                    }
                }
                for (int i = 0; i < 90; i++) {
                    float u = rnd(i + 23) * .896f, t = .585f + rnd(i + 14) * 1.26f;
                    V p = edge(u, t * q) + V{0, 0, .0005f * q};
                    V r = edge(u + .017f + .051f * rnd(i + 5), t * q) + V{0, 0, .0005f * q};
                    cone(p, r, .00061f, .00016f, i % 3 ? 0xea5528 : 0xc93721);
                }
            }
        }
        pop();
    }
    if (macro && morph < .999f) {
        float r = 1 - morph;
        push(V{}, V{}, V{r, r, r});
        spring(amount, morph);
        pop();
    }
    for (float s : {-1.f, 1.f}) {
        V d = {0, 0, s}, axis = d * .105f;
        rod(d * .069f, d * .112f, .043f, 0x493229, METAL);
        ring(axis + d * .006f, d, .036f, .0055f, 0xd7a652, METAL);
        rod(axis + d * .005f, axis + d * .016f, .024f, 0x2c2016, METAL);
        ring(axis + d * .016f, d, .021f, .0025f, 0xfbc584, METAL);
        rod(axis + d * .015f, axis + d * .018f, .011f, 0x947663, METAL);
        rod(axis + d * .019f + V{-.008f, -.004f, 0}, axis + d * .019f + V{.008f, .004f, 0}, .0018f,
            0x342c22);
    }
}
inline void skull(float open, float morph, int lod, bool macro = false) {
    if (lod) {
        ball(V{1.91f, .343f, 0}, V{.264f, .207f, .196f}, bone, FEATHER);
        cone(V{2.055f, .292f, 0}, V{3.075f, .199f, 0}, .089f, .003f, red);
        for (float s : {-1.f, 1.f})
            ball(V{2.013f, .368f, s * .176f}, V{.052f, .039f, .029f}, 0x211913);
        return;
    }
    mantleShell(true, 0, macro);
    for (float s : {-1.f, 1.f}) {
        orbit(s, macro);
        for (int i = 0; i < 15; i++) {
            auto line = [&](int j) {
                float t = j / 15.f;
                return V{2.046f + .115f * t, .364f - .071f * t + .0065f * sinf(PI * t),
                         s * (.167f - .048f * t * t - .027f * t)};
            };
            auto border = [&](int j, float d) {
                float u = sin(j * PI / 15.f);
                return line(j) + V{0, d * (.009f + .007f * u), s * .009f};
            };
            quad(border(i, -1), border(i, 1), border(i + 1, 1), border(i + 1, -1), 0x503729);
            if (macro)
                for (int j = 0; j < 11; j++) {
                    float q = rnd(i * 77 + j * 27), len = .018f + .026f * rnd(i * 173 + j * 6);
                    V a = lerp(line(i), line(i + 1), q) +
                          V{0, (rnd(i * 23 + j + 891) - .46f) * .028f, s * .009f};
                    V w = {0, .00131f, 0};
                    tri(a - w, a + w, a + V{-len, .008f, s * len * .63f}, j % 3 ? 0x503729 : 0xb39574,
                        FEATHER);
                }
        }
        if (macro) {
            // A feathered cheek runs from the eye to the hinge of the bill.
            for (int i = 0; i < 245; i++) {
                float x = rnd(i * 5 + 851), y = rnd(i * 2 + 67);
                V p = {2.118f - .115f * x, .319f - .043f * y + .014f * x,
                       (.144f + .054f * x - .023f * y) * s};
                V q = p + V{-.054f, .011f + .016f * (1.f - y), s * .022f};
                V w = {0, .0037f, 0};
                tri(p - w, p + w, q, i % 5 ? bone : 0xe7d7bf, FEATHER);
            }
        }
    }
    push(V{2.162f, .274f, 0}, V{0, 0, -.049f});
    bill(open, morph, macro);
    pop();
}
inline void chest(float phase, int lod, bool macro = false) {
    mantleShell(false, lod, macro);
}
// A bent forearm and a delayed wrist carry the flight feathers. The fan
// splays on the power stroke, and narrows and twists through the recovery.
struct Span {
    float s, extend, upper, elbow, wrist, hand, lag, wind, fan;
    Span(float side, float ph) {
        s = side;
        extend = .39f + .61f * flight;
        upper = sinf(ph);
        elbow = sinf(ph - .31f);
        wrist = sinf(ph - .61f);
        hand = sinf(ph - 1.127f);
        lag = cosf(ph - .7f);
        wind = sinf(ph - 1.52f);
        fan = (1 - .20f * std::max(0.f, lag)) * (.68f + .32f * flight);
    }
    V at(float q) const {
        float shoulder = smooth(0, .45f, q), a = smooth(.14f, .68f, q), b = smooth(.51f, 1.f, q);
        float x = .282f - .237f * shoulder + .427f * a - .239f * b - .15f * q * lag;
        float span = .23f + (3.73f - .51f * upper * upper - .39f * std::max(0.f, lag) * b) * q * extend;
        float y = .194f + .394f * sinf(q * PI) + 1.52f * (1.f - flight) * q;
        y += q * (1.02f * upper + .45f * elbow + .86f * wrist * a + .39f * hand * b) * extend;
        // At takeoff the wings span both diagonals of the sunroom. The elbow
        // arches over the load and begins the downstroke outside the cables.
        float clearance = .19f - .078f * span * span - .40f * smooth(1.91f, 3.f, span);
        float floor = clearance - 1.76f * smooth(2.17f, 3.2f, span);
        y = .5f * (y + floor + sqrtf((y - floor) * (y - floor) + .046f));
        if (timeSec >= 84.f && timeSec < 90.f) {
            float rest = 1 - smooth(89.18f, 90.f, timeSec);
            float loft = .62f + .61f * smooth(85.f, 87.93f, timeSec);
            y = mix(y,
                    .233f + .31f * sinf(q * PI) +
                        q * (loft + .055f * wind * smooth(88.15f, 89.18f, timeSec)),
                    rest);
            x = mix(x, .161f + .078f * sinf(PI * q) + .115f * q, rest);
            span = mix(span, .24f + (2.46f + 1.37f * flight) * q, rest);
        }
        return V{x, y, s * span};
    }
    V axis(float q) const { return unitV(at(q + .01f) - at(q - .01f)); }
    V normal(float q) const {
        V u = axis(q);
        return unitV(V{-.085f + lag * .141f * q, s * u.z, -s * u.y});
    }
    V trailing(float q) const {
        float primary = sat((q - .61f) / .39f), f = smooth(.03f, 1.05f, primary);
        float length = 1.57f + .46f * sinf(PI * q) - .11f * q;
        float x = -(length * (1.f - .945f * f) + .33f * f * (1.f - f));
        float dz = .087f + .28f * smooth(0, .67f, q) + (1.61f * f + .31f * sinf(primary * PI)) * fan;
        float y = -.151f + q * (.223f * wind + .31f * lag) + .127f * hand * f;
        x += .215f * f * f;
        return V{x, y, s * dz};
    }
};
#include "Slipstream.hpp"
// Plumes ride in two slightly offset ranks on either side of a central
// shaft. Rounded tapered tips give way to separated black fingers.
inline void vane(V start, V back, V spread, V normal, float bend, float roll, C face, C underside,
                 int n, bool shafts, bool finger = false, const Unfurl::Fold* fold = nullptr) {
    V stem = unitV(back);
    V tone = pigment(face), shade = pigment(underside);
    float width = simd_length(spread);
    V side = unitV(spread);
    V upper = unitV(simd_cross(stem, side));
    if (simd_dot(upper, normal) < 0)
        upper = -upper;
    Vertex a = ink(start, upper, shade), b = a, c = a;
    if (fold) {
        fold->shape(a, b, c, 0, 1);
    }
    V prev = fold ? Unfurl::toWing(b.p.xyz) : start;
    for (int k = 1; k <= n; k++) {
        float f = float(k) / n, u = f * f, r = sinf(f * PI);
        float bulge = sqrtf(sat((1 - f) * (finger ? 4.6f : 5.92f)));
        float shape = (.73f + .27f * sinf(PI * f)) * bulge;
        if (finger)
            shape *= 1 - .45f * smooth(.39f, .88f, f);
        V p = start + back * f + upper * (r * bend) + spread * (.347f * u * r);
        V w = (spread + upper * (roll * f)) * shape;
        V nd = unitV(upper - side * (roll * f / width) -
                     stem * (bend * PI * cosf(PI * f) / simd_length(back)));
        V center = p + nd * (.256f * shape * width);
        V tint = lerp(shade, tone, smooth(.09f, .85f, f));
        Vertex l = ink(p - w * .95f, nd - side * .47f, tint * .91f), m = ink(center, nd, tint * 1.065f),
               h = ink(p + w * .84f, nd + side * .319f, tint * .881f);
        float split = 1;
        if (fold) {
            fold->shape(l, m, h, f, k);
            split = fold->split(f);
            if (k == 18 || k == 19 || k == 20) {
                auto edge = [](V x, V y, float r, C tone) {
                    rod(Unfurl::toWing(x), Unfurl::toWing(y), r, tone, CLOTH);
                };
                float radius = .0055f * (1 - split);
                C col = fold->dark ? 0xcc9c65 : k == 18 ? 0x254786 : 0xfaf2d4;
                if (split < .99f) {
                    edge(l.p.xyz, m.p.xyz, radius, col);
                    if (!fold->dark)
                        edge(m.p.xyz, h.p.xyz, radius, col);
                }
            }
            center = Unfurl::toWing(m.p.xyz);
            if (split < .97f) {
                p = center;
                w = (Unfurl::toWing(h.p.xyz) - Unfurl::toWing(l.p.xyz)) * .5f;
            }
        }
        if (fold && split < 1 && k >= 18 && !fold->dark) {
            V tint = pigment(k == 18 ? 0x254786 : k == 20 ? 0x4c5a8c : bone);
            float e = smooth(.66f, 1.f, split);
            for (auto v : {&a, &b, &c, &l, &m, &h})
                v->tint.xyz = lerp(tint, v->tint.xyz, e);
        }
        patch(a, b, m, l);
        patch(b, c, h, m);
        if (shafts && split > .001f) {
            V t = w * .027f + side * (.00064f * (1 - f));
            V lift = upper * .0025f;
            t *= split;
            quad(prev - t + lift, prev + t + lift, center + t + lift, center - t + lift,
                 finger ? 0x746660 : 0xfff4d5, FEATHER);
            if (k > 1 && k < n)
                for (int dir : {-1, 1})
                    for (int j = 0; j < 3; j++) {
                        float b = (j + .11f) / 3.f;
                        V i = lerp(prev, center, b) + lift;
                        V tip = p + w * (dir * (dir > 0 ? .87f : 1.006f)) +
                                stem * (.03f + .025f * rnd(51 * k + 23 * j));
                        tri(i, tip, tip - stem * (.013f * split), dir > 0 ? face : underside, FEATHER);
                    }
        }
        a = l;
        b = m;
        c = h;
        prev = center;
    }
}
inline void wing(float s, float phase, int lod) {
    Span arm(s, phase);
    bool sewing = !lod && s < 0 && Unfurl::active();
    float breeze = sewing ? Unfurl::clock() : 9;
    auto open = [&](float u) { return smooth(3.14f, 3.8f, breeze - .62f * u); };

    if (lod >= 2) {
        int pieces = lod == 2 ? 9 : 4;
        V a = arm.at(0), tail = arm.trailing(0);
        for (int i = 1; i <= pieces; i++) {
            float q = float(i) / pieces;
            V b = arm.at(q), end = arm.trailing(q);
            quad(a, b, b + end * .64f, a + tail * .64f, bone, FEATHER);
            quad(a + tail * .64f, b + end * .64f, b + end * .94f, a + tail * .94f, quill, FEATHER);
            a = b;
            tail = end;
        }
        int n = lod == 2 ? 8 : 4;
        for (int i = 0; i < n; i++) {
            float q = .58f + .418f * (i + .47f) / n;
            V origin = arm.at(q), tip = origin + arm.trailing(q);
            V across = unitV(V{arm.trailing(q).z * s, 0, -arm.trailing(q).x * s});
            V p = lerp(origin, tip, .45f), edge = across * (1.55f / n);
            quad(p - edge, p + edge, tip + edge * .55f, tip - edge * .93f, quill, FEATHER);
            tri(tip - edge * .94f, tip + edge * .55f, tip + arm.trailing(q) * .107f, quill, FEATHER);
        }
        return;
    }
    // Cambered and continuous as the leading edges of both wings flex.
    int n = lod ? 12 : 30;
    for (int i = 0; i < n; i++) {
        float u = float(i) / n, v = float(i + 1) / n;
        V p = arm.at(u), q = arm.at(v), a = arm.trailing(u), b = arm.trailing(v);
        V nd = arm.normal(u), nd2 = arm.normal(v);
        float taper = 1.f - u;
        float g = open(u), h2 = open(v);
        if (g < .001f)
            continue;
        a *= g;
        b *= h2;
        nd *= g;
        nd2 *= h2;
        cone(p, q, (.11f * taper + .035f) * g, (.11f * (1.f - v) + .035f) * h2, bone, FEATHER);
        if (lod) {
            quad(p, q, q + b * .59f, p + a * .59f, bone, FEATHER);
            continue;
        }
        for (float sign : {-1.f, 1.f}) {
            V edge = p + nd * (sign * .078f * taper), edge2 = q + nd2 * (sign * .078f * (1 - v));
            for (int j = 1; j <= 4; j++) {
                float f = j / 4.f;
                float h = (1.f - f) * sign * (.078f + .086f * sinf(PI * f));
                V x = p + a * (f * .53f) + nd * (h * taper),
                  y = q + b * (f * .53f) + nd2 * (h * (1 - v));
                quad(edge, edge2, y, x, j == 4 ? 0xddd1ba : bone, FEATHER);
                edge = x;
                edge2 = y;
            }
        }
    }
    auto feather = [&](float f, int row, int index) {
        float outer = smooth(.58f, .94f, f);
        V origin = arm.at(f), back = arm.trailing(f);
        V normal = arm.normal(f);
        V spread = unitV(simd_cross(normal, back)) * s;
        float size = 1 + (rnd(183 * index + 37 * row) - .5f) * .051f;
        float stream = rnd(index + 241), pulse = sinf(index * 4.63f + phase);
        bool finger = f > .613f && row == 0;
        float droop = .059f * arm.wind * f + .011f * pulse;
        if (!row) {
            if (finger) {
                back.y += .117f * pulse + arm.wind * outer * .089f;
                back.z += s * (.005f + .206f * stream - .11f * smooth(.93f, 1.f, f));
                back.x += outer * (.165f * stream + .082f * arm.wind - .047f);
            }
            C dark = index % 5 == 0 ? 0x333443 : 0x232534;
            C c = f < .046f ? ivory : dark;
            float width = lod ? .268f : (finger ? .236f : .165f);
            Unfurl::Fold pleat(index);
            int slices = lod ? 3 : (s < 0 && timeSec >= 84.375f && timeSec < 93.75f ? 20 : 10);
            vane(origin, back * size, spread * width, normal, .044f + droop, droop * .69f, c,
                 f < .046f ? 0xcfc7b6 : 0x15141d, slices, !lod, finger, sewing ? &pleat : nullptr);
        } else {
            float grow = smooth(3.09f, 3.86f,
                                breeze - .558f * f - .10f * smooth(.58f, .87f, f) - .046f * row +
                                    .036f * (stream - .5f));
            grow *= smooth(0, .17f, open(f));
            if (grow < .01f)
                return;
            float rank = (row - 1) / 2;
            float direction = (row & 1) ? 1.f : -1.f;
            normal *= direction;
            origin += normal * grow * ((.043f + rank * .038f) * (1 - .32f * f));
            float len = (.693f - rank * .221f) * (1 - .23f * outer);
            V chord = back * (size * len);
            chord.z *= .87f;
            float width = lod ? .254f : (.151f + .063f * outer);
            C fill = index % 4 ? bone : 0xf0e7da;
            vane(origin, chord * grow, spread * (width * grow), normal, (.092f - .008f * rank) * grow,
                 .026f * pulse * grow, fill, rank ? 0xede2ce : 0xd9cebc, lod ? 3 : 7, !lod && row <= 2);
        }
    };
    int secondary = lod ? 10 : 17, primary = lod ? 7 : 11;
    for (int j = 0; j < secondary; j++)
        feather(.611f * (j + .31f) / secondary, 0, j);
    for (int j = 0; j < primary; j++)
        feather(.611f + .389f * (j + .43f) / primary, 0, j + secondary);
    if (lod) {
        for (int j = 0; j < 16; j++)
            feather((j + .51f) / 16, 1, j);
        return;
    }
    for (int row = 1; row <= 6; row++) {
        int count = row <= 2 ? 29 : row <= 4 ? 32 : 36;
        for (int j = 0; j < count; j++)
            feather((j + .24f + .093f * row) / count, row, j);
    }
    // Polished scissor spars sit ahead of the leading edge. Rivets catch
    // the light at the elbow and wrist as the canted rack unfolds.
    for (int j = 0; j < 8; j++) {
        float u = .044f + j * .114f, v = u + .114f;
        float g = smooth(3.23f, 4.06f, breeze - .58f * u);
        if (g < .01f)
            continue;
        V a = arm.at(u), b = arm.at(v);
        V up = arm.normal(u) * (.148f - .067f * u), up2 = arm.normal(v) * (.148f - .067f * v);
        V r = a + V{.156f - .086f * u, 0, 0}, q = b + V{.156f - .086f * v, 0, 0};
        if (g < 1) {
            r = lerp(a, r, g);
            q = lerp(a, q, g);
            up *= g;
            up2 *= g;
        }
        for (float sign : {-1.f, 1.f}) {
            V p = r + up * sign, t = q - up2 * sign;
            rod(p, t, .0197f, 0x665d55, METAL);
            rod(p + V{.014f, 0, 0}, t + V{.014f, 0, 0}, .0125f, 0xebd39e, METAL);
            rod(p - V{.073f, 0, 0}, p + V{.042f, 0, 0}, .026f, 0x91512a, METAL);
            rod(p + V{.042f, 0, 0}, p + V{.052f, 0, 0}, .016f, 0xd1a870, METAL);
            if (sign > 0)
                rod(p, r - up * sign, .011f, 0xc19658, METAL);
        }
        // A cobalt binding is sewn into the leading edge below the rivets.
        V t0 = arm.at(u) + V{.098f - .062f * u, -.067f, 0};
        V t1 = arm.at(v) + V{.098f - .062f * v, -.067f, 0};
        if (g < 1)
            t1 = lerp(t0, t1, g);
        rod(t0, t1, .016f, 0x304473, CLOTH);
        rod(t0 + V{0, -.014f, 0}, t1 + V{0, -.014f, 0}, .005f, 0xe8f0ef, CLOTH);
        V mid = (q + r) * .5f;
        rod(mid - V{.063f, 0, 0}, mid + V{.047f, 0, 0}, .035f, 0x916337, METAL);
        ring(mid + V{.048f, 0, 0}, V{1, 0, 0}, .024f, .006f, 0xeacf92, METAL);
    }
}
// The load's bearing plate is in world heading. A swivel lets the leading
// bird turn before the sunroom. Anchor bolts follow the rolling roof.
inline float rollAt(float phase) {
    float swing = (timeSec >= 84.375f && timeSec < 93.75f) ? smooth(90.f, 91.32f, timeSec) : 1.f;
    return .028f * sinf(phase - .52f) * swing;
}
inline void harness(float s, float phase, int lod) {
    float tilt = rollAt(phase);
    for (float x : {-1.f, 1.f}) {
        V root = {x * .249f, -.414f, s * .156f};
        V end = {x * 1.49f * cosf(tilt) - 3 * sinf(tilt),
                 -4.42f + 3 * cosf(tilt) + x * 1.49f * sinf(tilt) + .073f, s * .803f};
        if (Unfurl::active()) {
            float draw = smooth(3.58f, 4.01f, Unfurl::clock());
            if (draw < .002f)
                continue;
            root = lerp(end, root, draw);
        }
        if (lod) {
            if (lod == 3)
                quad(root, root + V{.047f, 0, 0}, end + V{.052f, 0, 0}, end, 0x4b3723);
            else
                rod(root, end, .023f, 0x60402a, WOOD);
            continue;
        }
        V d = unitV(end - root), b = unitV(simd_cross(d, V{0, 1, 0})), middle = lerp(root, end, .33f);
        if (Unfurl::active())
            middle += V{0, -.30f, .38f * s} * (1 - smooth(4.18f, 5.48f, Unfurl::clock())) *
                      smooth(3.58f, 4.01f, Unfurl::clock());
        for (float side : {-1.f, 1.f}) {
            V dp = b * .034f * side;
            rod(root + dp, middle + dp, .012f, 0xc08a46, WOOD);
            rod(middle + dp, end + dp, .010f, 0x563b25, WOOD);
            rod(end + dp, end + dp - V{0, .127f, 0}, .016f, 0x664229, METAL);
            V c = middle + dp * 1.75f;
            rod(c - d * .082f, c + d * .082f, .012f, 0xb18052, METAL);
            for (float sig : {-1.f, 1.f})
                rod(c + d * .082f * sig, middle + d * .082f * sig, .012f, 0xe2c684, METAL);
        }
        quad(root - b * .037f, middle - b * .037f, middle + b * .037f, root + b * .037f, 0x926444,
             WOOD);
        quad(middle - b * .037f, end - b * .037f, end + b * .037f, middle + b * .037f, 0x71402b, WOOD);
        ring(end, V{0, 0, s}, .054f, .012f, 0xe3b97f, METAL);
        box(end - V{0, .078f, 0}, V{.14f, .057f, .149f}, 0x57402d, METAL);
    }
}
inline V ankle(float s, float phase) {
    return V{-1.47f, -.226f + .047f * sinf(phase - .31f), s * .144f};
}
inline V heel(float s, float phase) {
    return V{-2.67f, -.385f + .07f * sinf(phase - .70f), s * .17f};
}
inline V tiePoint(float phase) {
    return lerp(ankle(1, phase), heel(1, phase), .908f);
}
inline void legs(float s, float phase, int lod) {
    V hock = ankle(s, phase), foot = heel(s, phase), hip = {-.34f, -.153f, s * .124f};
    if (lod >= 2) {
        V w = {0, .045f, 0};
        quad(hip - w, hip + w, foot + w * .59f, foot - w * .59f, 0xe13d12);
        tri(foot + w, foot - w, foot + V{-.204f, 0, s * .085f}, red);
        return;
    }
    cone(hip, hock, .060f, .032f, 0xb5311c);
    cone(hip, lerp(hip, hock, .48f), .125f, .052f, ivory, FEATHER);
    ball(hock, V{.059f, .048f, .044f}, 0xd83919);
    cone(hock, foot, .034f, .026f, 0xe43b15);
    ball(foot, V{.058f, .046f, .041f}, 0xc93414);
    V axis = unitV(foot - hock), normal = unitV(simd_cross(axis, V{0, 0, 1}));
    if (!lod) {
        for (int i = 0; i < 41; i++) {
            float q = (i + .78f) / 42;
            V p = lerp(hock, foot, q);
            ring(p, axis, .033f - .007f * q, .0021f + .0017f * rnd(12 * i),
                 i % 4 ? 0xe66138 : 0xad2e1a);
        }
        rod(hock + normal * .028f, foot + normal * .021f, .007f, 0xeb5b28);
        ring(hock, axis, .039f, .006f, 0x903215);
    }
    for (int k = -1; k <= 1; k++) {
        V a = foot + V{-.084f, .014f + .024f * k, -s * .039f * k};
        V b = a + V{-.095f, .013f + .029f * k, -s * .029f * k};
        V c = b + V{-.082f + .019f * abs(k), -.021f + .007f * k, -s * .019f * k};
        cone(foot, a, .022f, .016f, red);
        cone(a, b, .016f, .015f, 0xd9371a);
        cone(b, c, .015f, .009f, 0xa42713);
        if (!lod) {
            ball(a, V{.022f, .017f, .018f}, 0xbc3115);
            ball(b, V{.019f, .016f, .014f}, 0xbc3115);
            V nail = c + V{-.017f, -.016f, 0};
            cone(c, nail, .011f, .007f, 0x532416);
            cone(nail, nail + V{-.016f, -.021f, 0}, .007f, .0008f, 0x422219);
        }
    }
    if (!lod) {
        V spur = foot + V{.036f, -.057f, -s * .023f};
        cone(foot, spur, .016f, .009f, 0xcb3013);
        cone(spur, spur + V{.029f, -.013f, 0}, .011f, .001f, 0x5b291f);
    }
}
// A dipping bird lowers both trailing legs through the hip. The wading
// toe position drives the independent spray and ripple simulation.
constexpr V hipPoint = {-.34f, -.153f, 0};
inline float dipAngle(float s, float dip) {
    return (s > 0 ? 1.205f : 1.01f) * dip;
}
inline V toe(float phase, float dip) {
    float f = dipAngle(1, dip), c = cosf(f), h = sinf(f);
    V lowest = {0, 1, 0};
    for (int k = -1; k <= 1; k++) {
        V nail = heel(1, phase) + V{-.294f + .019f * abs(k), -.031f + .060f * k, -.087f * k} - hipPoint;
        V tip = hipPoint + V{c * nail.x - h * nail.y, h * nail.x + c * nail.y, nail.z};
        if (tip.y < lowest.y)
            lowest = tip;
    }
    return lowest;
}
inline void wader(float phase, int lod, float dip) {
#ifdef TRACK_BIRD_BOUNDS
    BoundsGuard guard;
#endif
    InFlight scope;
    // Bank into a glide with the lowered feet clear of the primaries.
    float stroke = dip > 0 ? .48f + .66f * sinf(phase) : phase;
    bool unfolding = !lod && Unfurl::active();
    if (unfolding) {
        wing(-1, stroke, 0);
        float seconds = Unfurl::clock();
        float turn = smooth(3.47f, 5.03f, seconds);
        float body = smooth(3.17f, 3.93f, seconds);
        if (turn > .001f) {
            push(V{}, V{-.58f * (1 - turn), 0, 0}, V{.39f + .61f * turn, turn, turn});
            wing(1, stroke, 0);
            pop();
        }
        if (body < .001f)
            return;
        V joint = Span(-1, stroke).at(0);
        push(joint, V{0, 0, .31f * (1 - body)}, V{body, body, body});
        push(-joint);
    } else
        for (float s : {-1.f, 1.f})
            wing(s, stroke, lod);
    if (lod >= 3) {
        quad(V{-1.49f, .08f, 0}, V{.26f, .251f, 0}, V{.71f, -.163f, 0}, V{-.22f, -.255f, 0}, ivory,
             FEATHER);
        quad(V{.23f, .132f, 0}, V{1.94f, .51f, 0}, V{2.2f, .219f, 0}, V{.21f, -.226f, 0}, bone,
             FEATHER);
        tri(V{2.06f, .408f, 0}, V{3.08f, .21f, 0}, V{2.04f, .233f, 0}, red);
        tri(V{-1.54f, .06f, -.39f}, V{-.32f, 0, 0}, V{-1.57f, .06f, .39f}, bone, FEATHER);
    } else {
        if (lod < 2) {
            chest(phase, lod);
            skull(hinge, 1, lod);
            int m = lod ? 3 : 7;
            for (int k = -m; k <= m; k++) {
                float a = float(k) / m;
                V root = {-.62f, .055f, .211f * a};
                V end = {-1.75f + .22f * a * a, .072f + .081f * sinf(phase - .3f) + .034f * a * a,
                         .519f * a};
                vane(root, end - root, V{0, 0, lod ? .182f : .093f}, V{0, 1, 0}, .046f, .019f, bone,
                     0xc1b8a6, lod ? 3 : 7, false);
            }
        } else {
            cone(V{-1.4f, .038f, 0}, V{.35f, -.021f, 0}, .10f, .33f, ivory, FEATHER);
            cone(V{.32f, 0, 0}, V{1.847f, .275f, 0}, .223f, .089f, bone, FEATHER);
            ball(V{1.91f, .343f, 0}, V{.264f, .207f, .196f}, bone, FEATHER);
            cone(V{2.004f, .282f, 0}, V{3.069f, .19f, 0}, .107f, .003f, red);
            tri(V{-.76f, .08f, 0}, V{-1.58f, .066f, -.408f}, V{-1.61f, .066f, .408f}, bone, FEATHER);
        }
    }
    for (float s : {-1.f, 1.f}) {
        push(hipPoint, V{0, 0, dipAngle(s, dip)});
        push(-hipPoint);
        legs(s, phase, lod);
        pop();
        pop();
    }
    if (unfolding) {
        pop();
        pop();
    }
}
inline void freeBird(float phase, int lod) {
#ifdef TRACK_BIRD_BOUNDS
    BoundsGuard guard;
#endif
    wader(phase, lod, 0);
}
inline void bird(float phase, int lod) {
#ifdef TRACK_BIRD_BOUNDS
    BoundsGuard guard;
#endif
    InFlight scope;
    float yaw = timeSec >= 84.375f && timeSec < 93.75f
                    ? Unfurl::heading * (1 - smooth(90.41f, 93.75f, timeSec))
                    : 0.f;
    push(V{}, V{0, yaw, 0});
    freeBird(phase, lod);
    pop();
    float plate = Unfurl::active() ? smooth(3.71f, 4.f, Unfurl::clock()) : 1;
    if (lod < 3 && plate > .001f) {
        if (plate < 1)
            push(V{0, -.32f * (1 - plate), 0}, V{}, V{plate, plate, plate});
        rod(V{0, -.234f, 0}, V{0, -.407f, 0}, .107f, 0x554234, METAL);
        box(V{0, -.403f, 0}, V{.56f, .057f, .375f}, 0x593e2e, WOOD);
        ring(V{0, -.436f, 0}, V{0, 1, 0}, .164f, .015f, 0xb28f59, METAL);
        if (plate < 1)
            pop();
    }
    for (float s : {-1.f, 1.f})
        harness(s, phase, lod);
    push(V{0, -4.42f, 0}, V{0, 0, rollAt(phase)});
    Block::balcony(14, lod);
    pop();
}

// A split bamboo cage, suspended on one crooked hook.
inline void cage(float wind) {
    constexpr C bamboo = 0xffe7bc;
    V up = {0, 1, 0};
    push(V{0, 1.36f, 0}, V{.043f * sinf(wind * .7f), .14f * sinf(wind), .098f * sinf(wind * .83f)});
    ring(V{0, -.045f, 0}, V{0, 0, 1}, .075f, .014f, 0xd8b165, METAL);
    rod(V{0, -.118f, 0}, V{0, -.26f, 0}, .024f, bamboo, WOOD);
    cone(V{0, -.176f, 0}, V{0, -.237f, 0}, .082f, .114f, bamboo, WOOD);
    for (int j = 0; j < 33; j++) {
        float a = TAU * j / 33;
        V d = {cosf(a), 0, sinf(a)};
        V prev = V{0, -.233f, 0} + d * .094f;
        for (int i = 1; i <= 7; i++) {
            float b = PI * .5f * i / 7;
            V p = V{0, -.536f + .303f * cosf(b), 0} + d * (.094f + .347f * sinf(b));
            rod(prev, p, .008f, bamboo, CLOTH);
            prev = p;
        }
        rod(prev, V{0, -1.23f, 0} + d * .441f, .0085f, bamboo, CLOTH);
    }
    for (float y : {-.527f, -.559f, -.964f, -1.17f, -1.222f, -1.288f})
        ring(up * y, up, .442f, .013f, bamboo, CLOTH);
    cone(up * -1.218f, up * -1.284f, .441f, .448f, 0x5b3920, WOOD);
    rod(V{-.44f, -.953f, 0}, V{.44f, -.953f, 0}, .021f, bamboo, WOOD);
    // The courtyard sparrow anticipates the bird that leaves with the windows.
    push(V{.031f, -.886f, 0}, V{0, .09f * sinf(wind), .12f * sinf(wind)});
    ball(V{-.018f, .028f, 0}, V{.144f, .109f, .079f}, bone, FEATHER);
    ball(V{-.113f, .113f, 0}, V{.086f, .088f, .081f}, bone, FEATHER);
    cone(V{-.153f, .117f, 0}, V{-.254f, .11f, 0}, .042f, 0, red);
    for (float s : {1.f, -1.f}) {
        ball(V{-.134f, .129f, s * .071f}, V{.017f, .017f, .012f}, blue);
        cone(V{.014f, .034f, s * .066f}, V{.256f, -.038f, s * .042f}, .055f, .009f, 0xc3b59c, FEATHER);
    }
    pop();
    pop();
}
inline void chair(V p, float turn) {
    push(p, V{0, turn, 0}, V{1.4f, 1.4f, 1.4f});
    for (float s : {-1.f, 1.f}) {
        rod(V{s * .283f, 0, .27f}, V{s * .283f, .48f, .28f}, .029f, 0x8c5635, WOOD);
        rod(V{s * .283f, 0, -.23f}, V{s * .283f, 1.04f, -.33f}, .035f, 0xad7249, WOOD);
        rod(V{s * .283f, .21f, -.25f}, V{s * .283f, .21f, .279f}, .018f, 0x88583b, WOOD);
    }
    for (int i = -3; i <= 3; i++) {
        box(V{i * .084f, .475f, .027f}, V{.08f, .054f, .59f}, 0xb78351, WOOD);
        rod(V{i * .084f, .47f, -.27f}, V{i * .084f, 1.f, -.334f}, .015f, 0xb78351, WOOD);
    }
    box(V{0, 1.f, -.33f}, V{.69f, .117f, .066f}, 0x9d5631, WOOD);
    pop();
}
inline void courtyard(float wind, float rise) {
    // A clear central axis, framed by two ranks of clothes lines.
    box(V{0, -.32f, 0}, V{90, .62f, 80}, 0x9c8c72, PAPER);
    for (int i = -11; i < 12; i++)
        for (int j = -14; j < 13; j++) {
            box(V{.866f * i, 0, 1.084f * j}, V{.852f, .042f, 1.065f}, (j + i) % 3 ? 0x9b896e : 0x87745e,
                CONCRETE);
            if (!((i + j) % 5))
                rod(V{i * .86f, .024f, j * 1.09f}, V{i * .86f + .4f, .026f, j * 1.09f - .318f}, .008f,
                    quill);
        }
    for (int j = -1; j <= 1; j++) {
        push(V{j * 16.1f, 0, -21});
        Block::tower(21 + j, j ? 2 : 1);
        pop();
        for (float s : {-1.f, 1.f}) {
            push(V{s * 15, 0, 16 * j + .5f}, V{0, -s * PI / 2, 0});
            Block::tower(j + 26, j ? 2 : 1);
            pop();
        }
    }
    // Gold transverse crossbars on the pole lines.
    for (float s : {-1.f, 1.f}) {
        for (int j = -2; j <= 2; j++) {
            V base = {s * 4.93f, 0, 3.8f * j};
            rod(base, base + V{-.15f * s, 3.54f, 0}, .064f, 0xd6ad77, WOOD);
            for (int k = 0; k < 8; k++) {
                float y = .41f * k + .2f;
                ring(base + V{-.042f * s * y, y, 0}, V{0, 1, 0}, .069f, .012f, 0x8e6849, WOOD);
            }
            V a = base + V{-.21f * s, 3.05f, 0};
            rod(a - V{1.36f, 0, 0}, a + V{1.47f, 0, 0}, .044f, 0xe0c396, WOOD);
            for (int k = -3; k < 4; k++)
                ring(a + V{0, .028f * k, 0}, V{0, 1, 0}, .094f, .014f, red, CLOTH);
            if (j == 0)
                continue;
            Block::pot(base + V{s * .81f, 0, -.5f}, 61 + j, 1.8f);
            push(base + V{s * 1.88f, 0, 0}, V{0, .81f * s, 0});
            Block::cycle(V{}, 1.21f, 2);
            pop();
            chair(base + V{-.75f * s, 0, .36f}, -.88f * s);
        }
        for (int j = -2; j < 2; j++) {
            for (int line = 0; line < 2; line++) {
                V base = {s * (4.72f + 1.03f * line), 3.055f, j * 3.8f};
                auto top = [&](float u) { return base + V{0, -.158f * sinf(PI * u), 3.8f * u}; };
                Block::cable(base, base + V{0, 0, 3.8f}, .16f, .019f, 0xe9d2b1);
                if ((j == -1 || !j) && s > 0 && !line)
                    continue;
                for (int i = 0; i < 3; i++) {
                    if (i == 1 && (j + line) % 2 == 0)
                        continue;
                    int k = j * 71 + i * 18 + line;
                    C color = (k % 3 == 1 || k % 4 == -1) ? 0xe32f12 : bone;
                    auto point = [&](float u, float v) {
                        return top((i + .046f + .905f * u) / 3) +
                               V{v * (.26f * sinf(4 * u + wind + 3 * v + k) +
                                      .067f * sinf(27 * u - v * 2 + wind)) +
                                     .04f * sinf(22 * u),
                                 -v * (1.61f + .57f * rnd(k)) + .034f * sinf(13 * u + v * 4) +
                                     .31f * rise,
                                 0};
                    };
                    for (int h = 0; h < 10; h++)
                        for (int l = 0; l < 8; l++) {
                            float u = h * .1f, v = l * .125f;
                            quad(point(u, v), point(u + .1f, v), point(u + .1f, v + .125f),
                                 point(u, v + .125f), color, CLOTH);
                            if (!l || l == 7)
                                rod(point(u, v), point(u + .1f, v), .014f, l ? 0x946146 : bone, CLOTH);
                        }
                    for (float u : {.031f, .953f}) {
                        push(point(u, 0), V{0, 0, -1.58f}, V{.235f, .235f, .235f});
                        peg(.032f, 0, false);
                        pop();
                    }
                }
            }
        }
    }
    push(V{3.78f, 1.69f, 0});
    cage(wind);
    pop();
    Block::pot(V{4.65f, 0, -.5f}, 239, 2.2f);
    for (int j = -3; j <= 3; j++) {
        V p = {4.63f + .23f * sinf(j * 2.51f), 1.16f + .22f * cosf(2.81f * j), -.49f + .17f * j};
        rod(V{4.65f, .42f, -.5f}, p, .009f, 0x6b7730, LEAF);
        for (int k = 0; k < 5; k++)
            ball(p + V{.051f * cosf(k * 1.257f), .039f * sinf(k * 1.257f), .021f * sinf(k * 1.f)},
                 V{.052f, .045f, .04f}, red, CLOTH);
    }
}
inline void zipper(float q, float wind) {
    // A red seam splits into two curved paths. Its teeth move with the padding.
    push(V{0, 3, 0}, V{0, 0, .62f});
    float slide = mix(-1.13f, 1.38f, q);
    for (float s : {-1.f, 1.f}) {
        auto at = [&](float u, float v) {
            float gap = .021f + .32f * powf(std::max(0.f, slide - u), 1.17f);
            float relief = .095f * fabsf(sinf(5 * u + 2 * v) * sinf(v * 7));
            return V{u, s * (gap + v), .13f * sinf(v * 2 + u + wind * .46f) + relief + .089f * v};
        };
        for (int j = 0; j < 8; j++) {
            float v = j * .449f;
            for (int i = -46; i < 47; i++) {
                float u = i * .067f;
                rod(at(u, v) + V{0, 0, .011f}, at(u + .064f, v) + V{0, 0, .011f}, .012f, 0x811b0c,
                    CLOTH);
                rod(at(u, v) + V{0, 0, .019f}, at(u + .034f, v) + V{0, 0, .019f}, .0046f, 0xf79663,
                    CLOTH);
            }
        }
        for (int i = -54; i < 55; i++) {
            float u = i * .06f;
            for (int j = 0; j < 48; j++) {
                float v = j * .045f;
                quad(at(u, v), at(u + .06f, v), at(u + .06f, v + .045f), at(u, v + .045f),
                     j % 10 ? 0xc22610 : 0x721a09, CLOTH);
            }
            V p = at(u, 0), n = at(u + .06f, 0);
            rod(p, n, .022f, 0x873728, WOOD);
            rod(at(u, .082f) + V{0, 0, .006f}, at(u + .031f, .082f) + V{0, 0, .006f}, .0058f, ivory,
                CLOTH);
            push(p + V{s * .011f, -.029f * s, .02f}, V{0, 0, atan2f(n.y - p.y, n.x - p.x)});
            box(V{}, V{.036f, .067f, .029f}, 0x8f6f44, METAL);
            box(V{0, -.003f * s, .014f}, V{.028f, .061f, .01f}, ivory, METAL);
            pop();
        }
    }
    push(V{slide, 0, .13f * sinf(slide + wind * .46f) + .051f});
    box(V{}, V{.285f, .208f, .07f}, 0x8b7a55, METAL);
    box(V{.012f, 0, .052f}, V{.162f, .067f, .078f}, 0xd3ba84, METAL);
    for (float s : {-1.f, 1.f})
        rod(V{0, s * .044f, .095f}, V{-.303f, .067f * s, .154f}, .018f, 0xe1cd9a, METAL);
    rod(V{-.303f, .067f, .154f}, V{-.303f, -.067f, .154f}, .019f, 0xe1cd9a, METAL);
    pop();
    pop();
    for (int k = 0; k < 8; k++) {
        float x = -2.38f + k * (.33f + .396f * q), y = 3.5f - .53f * q;
        for (float s : {-1.f, 1.f}) {
            V p = {x, y + s * (.42f - q * .218f), -.62f};
            V n = {x + .33f + .396f * q, y - s * (.42f - q * .218f), -.62f};
            rod(p, n, .039f, ivory, METAL);
            pivot((p + n) * .5f, 1, .073f);
        }
        push(V{x, y + .18f + .8f * sinf(q * PI) * (1 + rnd(k)), -.48f}, V{0, 0, 1.f + q * (k + 1)},
             V{.51f, .51f, .51f});
        peg(.05f + .124f * q, 0, false);
        pop();
    }
}
// Cotton puckers into a narrow fold gripped by the teeth. The free end
// lags behind the gust, then the cloth slides out of the jaws into the sun.
inline void sail(float t, float release) {
    float wind = (t - 77.f) * 4.86f, loose = smooth(79.f, 80.3f, t);
    auto cloth = [&](float u, float v) {
        float pinch = smooth(.13f, .72f, u + fabsf(v) * .59f);
        float theta = .8f * wind - 3.3f * u + .47f * v;
        float stripe = sinf(v * 11 + theta) + .38f * sinf(v * 22 + theta * 1.79f);
        float pleat =
            pinch * (.32f * sinf(theta) + .133f * stripe + .028f * sinf(v * 43 + 2.3f * theta));
        return V{.578f + u + .348f * smooth(.027f, .43f, fabsf(v)) + release * 1.48f,
                 (.98f * pinch + .013f) * v +
                     pinch * (.084f * sinf(theta * 1.72f) + .08f * u * sinf(theta * .5f)) -
                     .42f * release * release,
                 -.34f * u + pleat * .71f + .17f * pinch * v -
                     .7f * loose * u * sinf(theta * .49f) * .29f};
    };
    for (int i = 0; i < 86; i++) {
        float u = .057f * i, u2 = .057f * (i + 1);
        V a = cloth(u, -2.475f), b = cloth(u2, -2.475f);
        for (int j = -55; j < 55; j++) {
            float v = (j + 1) * .045f;
            V c = cloth(u, v), d = cloth(u2, v);
            quad(a, b, d, c, j == -1 ? blue : bone, CLOTH);
            // The warp and weft travel with the hem, all the way into the jaws.
            auto uv = [&](int k, float x, float y) {
                auto& point = tris[tris.size() - 6 + k];
                point.p.w = 4 + x;
                point.n.w = y;
            };
            uv(0, u, v - .045f);
            uv(1, u2, v - .045f);
            uv(2, u2, v);
            uv(3, u, v - .045f);
            uv(4, u2, v);
            uv(5, u, v);
            a = c;
            b = d;
        }
    }
    for (int i = 0; i < 329; i++) {
        float a = .0148f * i, b = a + .0148f;
        V n = {0, 0, -.012f};
        V p = cloth(a, 0) + n, q = cloth(b, 0) + n;
        float r = .008f + .0067f * smooth(0, .52f, a);
        rod(p, q, r, blue, CLOTH);
        if ((i % 2) == 0) {
            rod(p + V{0, r * .94f, -r * .66f}, q + V{.006f, -r * .98f, -r * .78f}, .0036f, 0xf7e5c9,
                CLOTH);
            rod(cloth(a, .064f) + n, cloth(b, .064f) + n, .0036f, red, CLOTH);
        }
    }
}
#include "Peg.hpp"
#include "WingLoom.hpp"
inline void metamorphosis(float t) {

    float swell = smooth(82.36f, 83.48f, t), retreat = smooth(82.1f, 83.87f, t);
    float r = smooth(80.625f, 81.74f, t);
    V hingePoint = {2.162f, .274f, 0};
    push(hingePoint, V{0, 0, mix(-.05f * (1 - r), -.248f, retreat)});
    if (t < 81.71f)
        sail(t, smooth(80.733f, 81.6f, t));
    clasp(t, swell);
    if (swell > .0001f) {
        push(V{}, V{0, 0, neckTurn(swell)}, V{swell, swell, swell});
        push(-hingePoint);
        mantleShell(true, 0, true);
        if (swell > .482f)
            for (float s : {-1.f, 1.f})
                orbit(s, true);
        mantleShell(false, 0, true);
        pop();
        pop();
    }
    pop();
    V aim = lerp(V{.355f, .005f, -.097f}, V{.484f, .002f, -.098f}, r);
    V eye = lerp(V{.618f, -.093f, -1.59f}, V{.845f, .015f, -1.243f}, r);
    aim = lerp(aim, V{.185f, -.049f, -.117f}, retreat);
    eye = lerp(eye, V{.351f, -.028f, -1.721f}, retreat);
    // Let the lens keep settling through the blink.
    aim.x += .142f * retreat * (1 - retreat);
    float easeOut = smooth(83.45f, 84.56f, t);
    eye += V{-.042f, .06f, -.065f} * easeOut;
    aim += V{-.029f, -.02f, 0} * easeOut;
    // Resolve the gaze from the animated eye itself, after the neck turn.
    float dive = smooth(83.37f, 84.14f, t);
    V pupil = frame.shafts[8].xyz;
    float advance = 1 - powf(1 - smooth(83.67f, 84.375f, t), 2.07f);
    V near = pupil + V{.008f, 0, -.023f};
    camera(lerp(hingePoint + eye, near, advance), lerp(hingePoint + aim, pupil, dive),
           29.6f - 4.1f * r + 2.55f * retreat, -.022f + .019f * r);
    style = 4;
    V spark = hingePoint + V{.789f, .007f, -.038f};
    V upper = frame.fwd.xyz + frame.eye.w * (-1.38f * frame.right.xyz + 0.74f * frame.up.xyz);
    V sun = unitV(lerp(unitV(spark - frame.eye.xyz), unitV(upper), smooth(82.33f, 83.66f, t)));
    light(V{.24f, .53f, .74f}, 0xfff1cd, 0x0a318e, 0x3761b2, .009f, .95f, .42f);
    relight(smooth(80.625f, 81.31f, t), sun, 0xffe2b3, 0x244eaa, 0x98c2ee, .003f, .98f, .51f);
}
inline void sheet(float t, float wind) {
    float u = smooth(77.98f, 79.13f, t), gust = smooth(78.56f, 80.25f, t), jitter = sinf(t * 3.9f);
    float settle = smooth(79.11f, 80.625f, t);
    V at = {2.162f + .04f * jitter * (1 - settle) * u, .274f + .044f * jitter * (1 - settle) * u,
            (gust - 1) * .5f * u};
    push(at, V{.21f * gust * jitter * (1 - settle), .036f * sinf(wind) * (1 - settle),
               mix(.064f + .238f * sinf(wind) * gust, -.05f, settle)});
    sail(t, 0);
    clasp(t, 0);
    pop();
    V h = {1.912f, .443f - smooth(78.65f, 80.24f, t) * 3.2f, 0};
    rod(h - V{0, 0, 8}, h + V{0, 0, 8}, .011f, 0x853d18, CLOTH);
    for (int k : {-1, 1}) {
        V p = h + V{0, 0, 2.f * k};
        rod(p, p + V{-1.78f, -.17f, 0}, .022f, 0x443021, METAL);
    }
    for (int i = -3; i <= 4; i++) {
        push(V{4.46f * i, -5.14f, 8.34f + gust * 1.76f});
        Block::balcony(41 + i, 1);
        pop();
    }
    V eye = lerp(V{2.27f, -.45f, -1.72f}, V{1.526f, -.301f, -1.523f}, u);
    V aim = lerp(V{.68f, 0, -.11f}, V{.493f, .041f, -.071f}, u);
    eye = lerp(eye, V{.877f, -.824f, -1.866f}, gust);
    aim = lerp(aim, V{.681f, .021f, -.087f}, gust);
    camera(at + lerp(eye, V{.618f, -.093f, -1.59f}, settle),
           at + lerp(aim, V{.355f, .005f, -.097f}, settle), mix(35 + gust * 4, 29.6f, settle),
           mix(-.23f + .38f * gust, -.022f, settle));
}
