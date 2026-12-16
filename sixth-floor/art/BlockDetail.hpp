// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// Detail layer used by the camera-facing facade only. Local X/Y coordinates on
// weathered trim keep flakes, efflorescence and screw marks fixed in a moving shot.
inline void patina(V top, float width, float run, int seed, int n, C ochre = 0x877057,
                   C spot = 0x584c3c) {
    for (int j = 0; j < n; j++) {
        int k = seed * 431 + j * 113;
        float a = rnd(k + 3), l = (.032f + .98f * a * a * a) * run,
              w = width / n * (.12f + 1.23f * rnd(k + 2));
        V p = top + V{width * (rnd(k + 1) - .5f), -.018f * run * rnd(k), .00012f * rnd(k + 8)};
        V low = p + V{w * (rnd(k + 7) - .5f), -l, 0}, mid = lerp(p, low, .34f);
        V side = {w, 0, 0};
        C stain = j % 5 ? ochre : spot;
        quad(p - side * .42f, p + side * .54f, mid + side * .19f, mid - side * .22f, stain, CONCRETE);
        tri(mid - side * .22f, mid + side * .19f, low, stain, CONCRETE);
    }
}
inline void vine(V p, float len, int seed) {
    V prev = p;
    for (int j = 0; j < 12; j++) {
        float a = j * .43f + seed, u = (j + 1) / 12.f;
        V base = p + V{.062f * sinf(a) + .026f * sinf(now * 2 + seed) * u, -u * len, .023f * cosf(a)};
        rod(prev, base, .0033f, 0x524b21, LEAF);
        for (int k = 0; k < 3; k++) {
            float ang = a + k * 2.09f, s = (.055f + .077f * rnd(seed + j * 13 + k)) * (1.1f - .37f * u);
            V stem = V{cosf(ang), -.51f, sinf(ang)} * s, b = base + stem * .56f;
            V edge = V{-.29f * sinf(ang), .31f, .33f * cosf(ang)} * s;
            V end = base + stem + V{0, -.047f, 0};
            C c = k == 0 ? 0xa0aa22 : ((j + k) % 3 ? 0x547422 : 0x33451d);
            quad(base, b + edge, end, b - edge, c, LEAF);
            tri(b + edge, b - edge, base + stem * .4f + V{0, .014f, .018f}, 0x657b24, LEAF);
        }
        prev = base;
    }
}
inline void drapedTowel(V p, int seed, float len) {
    C palette[] = {0x987160, 0xeadebf, 0x869eaa, 0xa4a493, 0xc2b99d, 0x925e52};
    C dye = palette[(unsigned)seed % 6];
    auto point = [&](int i, int j) {
        float x = (i / 10.f - .5f) * .561f, u = j / 10.f;
        float wind = now * 2.7f - .75f * i + seed * .347f - u * 1.7f;
        return p + V{x + .041f * u * sinf(wind * .42f), -len * u + .013f * sinf(wind) * u,
                     .022f + .024f * sinf(i * 1.71f) + .016f * sinf(wind) +
                         (.127f + .096f * sinf(wind * .6f)) * u * u};
    };
    for (int i = 0; i < 10; i++)
        for (int j = 0; j < 10; j++)
            quad(point(i, j), point(i + 1, j), point(i + 1, j + 1), point(i, j + 1),
                 j == 8 ? 0xc4bb93 : dye, CLOTH);
    for (int k : {-1, 1})
        box(p + V{.235f * k, .015f, .025f}, V{.023f, .11f, .041f}, k < 0 ? 0xa62418 : 0x464e84);
}
inline void balconyTrim(int seed, int lod) {
    // Recessed gaskets, exposed drainage slots, fretted undersides.
    if (lod >= 2)
        return;
    box(V{0, .819f, .948f}, V{3.47f, .061f, .075f}, 0x736552, CONCRETE);
    box(V{0, 2.805f, .954f}, V{3.5f, .036f, .046f}, 0x564639, METAL);
    box(V{0, .014f, .766f}, V{3.4f, .073f, .127f}, 0x5c4738, CONCRETE);
    for (int i = -3; i <= 3; i++)
        box(V{i * .544f, -.037f, .04f}, V{.094f, .114f, 1.72f}, 0x998164, CONCRETE);
    for (int e : {-1, 1}) {
        float x = 1.756f * e;
        box(V{x, .537f, .93f}, V{.045f, .927f, .05f}, iron, METAL);
        box(V{x, 1.915f, .916f}, V{.044f, 1.824f, .041f}, 0x78614d, METAL);
    }
    if (lod)
        return;
    for (int i = -3; i <= 3; i++) {
        float x = i * .555f;
        box(V{x, 1.884f, .893f}, V{.081f, 1.679f, .055f}, 0x3f3d38, METAL);
        box(V{x + .016f, 1.827f, .944f}, V{.006f, 1.675f, .006f}, 0x8a745c, METAL);
        for (float y : {1.244f, 2.637f})
            box(V{x, y, .948f}, V{.017f, .023f, .012f}, 0x584733, METAL);
        if (abs(i) == 1)
            box(V{x, 1.977f, .958f}, V{.023f, .18f, .05f}, 0x747267, METAL);
    }
    for (int e : {-1, 1}) {
        float x = e * 1.624f;
        for (float y : {.263f, .53f, .813f, 1.38f, 2.016f})
            box(V{x, y, .984f}, V{.154f, .048f, .091f}, 0x8b7666, METAL);
        rod(V{x, .14f, .991f}, V{x, 2.536f, .991f}, .024f, 0x877360, METAL);
        for (int j = 0; j < 5; j++)
            box(V{e * 1.708f, .51f, j * .329f - .62f}, V{.052f, .69f, .13f}, 0xc3ad92, CONCRETE);
    }
    patina(V{0, 2.984f, .964f}, 3.48f, .179f, seed, 72, 0xb49f7b, 0x8c7862);
    patina(V{0, .911f, .962f}, 3.38f, .055f, seed + 1, 64, 0x655846, 0x595041);
    patina(V{0, .152f, .977f}, 3.48f, .141f, seed - 1, 61, 0x998064, 0x736552);
    patina(V{0, .779f, .907f}, 3.39f, .548f, seed + 3, 83, 0xac977b, 0x95846d);
    // Coiled power cable under the planter.
    V prev = {1.4f, .957f, 1.224f};
    for (int i = 1; i <= 24; i++) {
        float u = i / 24.f;
        V q = {1.39f - .578f * u, .946f - .224f * sinf(u * PI), 1.112f + .063f * cosf(4 * u)};
        rod(prev, q, .005f, 0x302a28);
        prev = q;
    }
    if (seed % 3 == 0)
        vine(V{1.34f, 1.17f, 1.399f}, .65f, seed);
    if (seed % 4 && seed % 3)
        drapedTowel(V{.226f, 1.433f, 1.024f + .45f + .55f * rnd(seed)}, seed,
                    .671f + .28f * rnd(44 + seed));
}
inline void seams(int seed, int lod) {
    if (lod > 1)
        return;
    for (int e : {-1, 1}) {
        float x = 1.16f * e;
        // Service gable with a clipped waste stack, lintels and inset sliders.
        box(V{e * 8.042f, 1.49f, -1.638f}, V{.132f, 2.991f, .171f}, 0xb8aa90, CONCRETE);
        rod(V{e * 8.124f, 0, 1.857f}, V{e * 8.124f, 3, 1.857f}, .065f, 0xc4b291, METAL);
        rod(V{e * 8.124f, .121f, 1.857f}, V{e * 8.124f, .229f, 1.857f}, .079f, 0x875f42, METAL);
        for (int k = -1; k <= 1; k++) {
            float z = k ? (-.025f + k * 3.485f) : .19f;
            float h = k ? 1.739f : 1.481f, w = k ? 1.997f : 2.263f;
            for (int m = -1; m <= 1; m++)
                box(V{e * 8.098f, 1.83f, z + m * .5f * w}, V{.087f, h, .054f}, 0xc0bbb2, METAL);
            for (int m : {-1, 1})
                box(V{e * 8.121f, 1.83f + m * h * .492f, z}, V{.183f, .053f, w + .124f}, ash, CONCRETE);
            if (seed % 3 == k + 1) {
                box(V{e * 8.222f, .643f, z + .334f}, V{.482f, .516f, .859f}, 0xaca18e, METAL);
                for (int m = -3; m <= 3; m++)
                    box(V{e * 8.472f, .643f + m * .057f, z + .334f}, V{.049f, .019f, .768f}, 0x4e493d);
                rod(V{e * 8.391f, .557f, z + .754f}, V{e * 8.046f, .092f, z + .927f}, .021f, 0x88653b,
                    CERAMIC);
            }
        }
        for (int i = -1; i <= 1; i++)
            box(V{x + i * .092f, 1.5f, 5.234f}, V{.06f, 2.996f, .112f}, 0xcbb89b, CONCRETE);
        box(V{e * 5.197f, 1.5f, 5.063f}, V{.176f, 2.996f, .163f}, 0xb3a18b, CONCRETE);
        rod(V{e * 5.044f, 0, 5.283f}, V{e * 5.044f, 3.f, 5.283f}, .057f, 0xb39c78, METAL);
        for (float y : {.182f, 1.468f, 2.76f})
            rod(V{e * 5.044f, y, 5.283f}, V{e * 5.044f, y + .094f, 5.283f}, .068f, 0x725944, METAL);
        if (lod)
            continue;
        for (int i = 0; i < 3; i++) {
            float dx = .64f * e + .042f * i;
            rod(V{dx, 0, 5.31f}, V{dx, 3.f, 5.31f}, .011f, i == 2 ? 0x876c58 : 0x564c41, METAL);
        }
        for (int i = 0; i < 11; i++)
            box(V{e * 6.45f + .176f * (i - 5), 1.21f, 5.573f}, V{.012f, .49f, .018f}, iron, METAL);
        for (int j : {0, 1})
            box(V{e * 6.45f, .947f + j * .521f, 5.575f}, V{2.06f, .035f, .032f}, rust, METAL);
        // Folded cloth in the previously blank narrow windows.
        for (int i = 0; i < 40; i++) {
            float px = e * 6.45f - .911f + .046f * i, dz = .028f * sinf(i * 1.15f + seed);
            box(V{px, 1.74f, 5.127f + dz * .49f}, V{.046f, 1.455f, .025f}, i % 4 ? 0x0d326c : 0x0c2859,
                CLOTH);
        }
        patina(V{6.45f * e, .85f, 5.009f}, 2.34f, .652f, seed + e, 48, 0xa48262, 0x725c42);
        patina(V{6.45f * e, 2.996f, 5.009f}, 2.34f, .348f, seed - e, 36, 0x957b60, 0x726252);
    }
    if (lod)
        return;
    for (int j = 0; j < 2; j++) {
        V prev = {-.693f, 1.423f, 5.315f};
        for (int i = 1; i <= 19; i++) {
            float a = i * PI / 19.f;
            V p = {-.564f - .327f * sinf(a), .892f + .5f * cosf(a),
                   5.232f + .257f * j + .03f * sinf(5 * a)};
            rod(prev, p, j ? .017f : .035f, j ? wire : 0xcda365, j ? MATTE : CERAMIC);
            prev = p;
        }
    }
    patina(V{0, .518f, 5.009f}, 1.54f, .38f, seed, 48, 0xa98261, 0x7e683e);
}
inline void tubeTip(V origin, float s, bool macro) {
    // Quarter-circle elbow with worn, corrugated PVC and a dark open interior.
    push(origin, V{0, 0, 0}, V{s, s, s});
    V prev = {};
    for (int i = 1; i <= 32; i++) {
        float q = i / 32.f;
        float a = q * 1.39f;
        V p = {-.112f * (1 - cosf(a)), .102f * sinf(a), -.008f * q * q};
        V n = unitV(p - prev);
        C color = (i % 3 == 1) ? 0xa17b49 : (i % 3 == 2 ? 0xc59c61 : 0xe4bb79);
        cone(prev, p, .021f + .0004f * rnd(17 * i), .0217f, color, CERAMIC);
        if (i % 3 == 1)
            ring(p, n, .021f, .00236f, 0xc29b65, CERAMIC);
        if (macro)
            for (int j = 0; j < 40; j++) {
                float angle = j * .837f + 117.f * rnd(i * 17 + j), r = .02177f;
                V side = V{cosf(a), sinf(a), 0} * cosf(angle) + V{0, 0, sinf(angle)};
                V center = lerp(prev, p, rnd(j * 17 + i)) + side * r;
                float d = .00031f + .00168f * rnd(i * 31 + j);
                V v = simd_cross(n, side) * d;
                tri(center - v, center + v * .61f, center + .63f * n * d, j % 5 ? 0x927044 : 0x483926,
                    CONCRETE);
            }
        prev = p;
    }
    rod(prev, V{-.172f, .103f, -.013f}, .023f, 0x9c7239, CERAMIC);
    for (int j = 0; j < 3; j++) {
        float x = -.127f - .014f * j;
        rod(V{x, .102f, -.011f}, V{x + .008f, .102f, -.011f}, .025f, j == 1 ? 0x6b4834 : 0x6e6457,
            METAL);
    }
    for (float h : {.001f, .004f, .007f})
        ring(V{0, h, 0}, V{.06f, 1, 0}, .021f, .0028f, 0xd0a162, CERAMIC);
    rod(V{0, -.00017f, 0}, V{0, -.0012f, 0}, .0198f, 0x372716);
    ring(V{0, -.0005f, 0}, V{0, 1, 0}, .019f, .0018f, 0xe0bc8f, CERAMIC);
    if (macro) {
        // Punched sheet, flange, rivets and corroded bracket.
        box(V{-.293f, .365f, -.08f}, V{.384f, .655f, .257f}, 0xcaba9c, CONCRETE);
        for (int j = 0; j < 9; j++)
            for (int i = 0; i < 7; i++) {
                float x = -.12f - .036f * i, y = .069f + .034f * j;
                rod(V{x, y, .048f}, V{x, y, .0489f}, .0095f, 0x443b2e, METAL);
            }
        box(V{-.116f, .192f, .004f}, V{.019f, .273f, .067f}, 0x875b42, METAL);
        box(V{-.169f, .026f, .01f}, V{.173f, .017f, .089f}, 0x734828, METAL);
        patina(V{-.189f, .139f, .0494f}, .161f, .103f, 938, 155, 0x997b59, 0x7e5c3b);
        for (int i = 0; i < 4; i++) {
            float y = .058f + i * .047f;
            rod(V{-.119f, y, .038f}, V{-.119f, y, .048f}, .0053f, 0x453928, METAL);
        }
    } else {
        rod(V{-.168f, .103f, -.01f}, V{-.168f, .103f, -1.214f}, .022f, 0xe2c399, CERAMIC);
        rod(V{-.168f, .103f, -1.211f}, V{-.168f, 1.56f, -1.211f}, .031f, 0xb79a72, CERAMIC);
    }
    pop();
}

inline void scrub(V p, float radius, int seed, int n, C low, C high) {
    // Two crossed leaves per shoot, ground sides darkened by the crown.
    for (int j = 0; j < n; j++) {
        int k = seed + 63 * j;
        float a = j * 2.399963f + seed * .21f, b = rnd(k) * 1.91f - .87f;
        float r = sqrtf(std::max(.01f, 1.f - b * b)) * (.82f + .24f * rnd(k + 4));
        V tip = p + V{r * cosf(a), b * .739f, r * sinf(a)} * radius;
        float w = radius * (.093f + .157f * rnd(k + 3));
        V side = {w * sinf(a), .21f * w, w * cosf(a)};
        V shoot = V{w * cosf(a), w * (.65f + rnd(k + 5)), w * sinf(a)};
        C color = b + rnd(k + 33) * .45f > .362f ? high : low;
        tri(tip - side, tip + .57f * side, tip + shoot, color, LEAF);
        tri(tip - shoot * .31f, tip + shoot * .6f - side * .62f, tip + side * .71f, color, LEAF);
    }
}
inline void groveTree(V p, float h, int seed, int lod) {
    // Boughs fork in families with a golden-angle crown. Leaves are tiny opaque
    // triangles instead of billboard alphas, so the tree casts a broken shadow.
    V fork = p + V{.012f, .33f, .032f} * h;
    cone(p, fork, .029f * h, .018f * h, 0x413b27, WOOD);
    int arms = lod == 0 ? 9 : (lod == 1 ? 6 : 3);
    for (int branch = 0; branch < arms; branch++) {
        float a = seed * .7f + branch * 2.4f;
        float y = .58f + .31f * branch / arms;
        float r = (1.18f - y) * (.35f + .14f * rnd(seed + branch));
        V cr = p + V{cosf(a) * r, y, sinf(a) * r} * h;
        V b = lerp(fork, cr, .45f) + V{0, -.052f * h, 0};
        if (lod == 2) {
            cone(fork, cr, .016f * h, .0061f * h, 0x473c32, WOOD);
            ball(cr, V{.197f, .173f, .21f} * h, branch % 2 ? 0x3d5429 : 0x495627, CROWN);
        }
        if (lod < 2) {
            cone(fork, b, h * .017f, h * .011f, 0x504137, WOOD);
            cone(b, cr, h * .012f, h * .004f, 0x5e4933, WOOD);
        }
        V wind = V{.012f * sinf(now * 1.3f + a), .005f * cosf(now + a), 0} * h;
        for (int k = 0; k < (lod == 0 ? 7 : (lod == 1 ? 4 : 2)); k++) {
            int index = seed * 87 + 104 * k + branch;
            float rad = h * (.076f + .054f * rnd(index)) * (lod == 0 ? 1 : 1.37f);
            V ctr = cr +
                    V{.115f * cosf(k * 2.4f + a), .112f * (rnd(index + 3) - .37f),
                      .113f * sinf(k * 2.4f + a)} *
                        h +
                    wind;
            C dark = (index % 2) ? 0x3a4c14 : 0x354722;
            C bright = (index % 3) ? 0x849335 : 0xb8b64f;
            if (!lod)
                cone(b, ctr, .0053f * h, .0023f * h, 0x4a392b, WOOD);
            ball(ctr, V{.84f, .61f, .83f} * rad, (index % 3) ? 0x425d29 : 0x65702a, CROWN);
            scrub(ctr, rad, index, lod == 0 ? 24 : (lod == 1 ? 12 : 6), dark, bright);
        }
    }
}
inline void forestWall(float span, float z, float h, int seed, bool nearView = false) {
    // Several ridgelines, with a dark undercanopy behind the sunlit tree crowns.
    int count = nearView ? 160 : 121;
    for (int layer = 0; layer < (nearView ? 4 : 3); layer++) {
        V prev = {};
        for (int j = 0; j <= count; j++) {
            int k = seed + 1233 * layer + j;
            float a = j / (float)count, q = 15.f * a + seed * .31f - layer * .96f;
            float y = h * (.61f - .132f * layer + .136f * sinf(q) + .073f * cosf(2.4f * q) +
                           .023f * sinf(q * 7.32f) + .032f * rnd(k));
            V p = {(2 * a - 1) * span, y, z + h * (.31f * layer + .059f * sinf(q * 4.1f))};
            if (j) {
                C hues[] = {0x425c66, 0x36524f, 0x304b34, 0x425c21};
                quad(prev, p, V{p.x, -6, p.z}, V{prev.x, -6, prev.z}, hues[layer], LEAF);
            }
            prev = p;
            for (int cl = 0; cl < (nearView ? 4 : 2); cl++) {
                int v = k * 13 + cl;
                float radius = (nearView ? .64f : .87f) * span / count * (.77f + .81f * rnd(v));
                V ctr = p + V{2 * rnd(v + 11) - 1, -rnd(v + 53) * (nearView ? 8.f : 5.f),
                              .5f + rnd(v + 89) * .38f} *
                                radius;
                C dark = layer > 1 ? 0x39542c : 0x344d47;
                C lit = layer > 1 ? 0x4f6232 : 0x43594f;
                if (nearView) {
                    ctr.z += 2.1f;
                    ctr.y -= .423f;
                    ball(ctr, V{1.26f, 1.08f, 1} * radius, layer > 1 ? 0x3d602b : 0x365848, CROWN);
                    scrub(ctr, radius, v, 6, dark, lit);
                } else {
                    for (int g = 0; g < 5; g++) {
                        V base = ctr + V{g * .48f - 1.f, .54f * rnd(v + g), .22f} * radius;
                        tri(base + V{-.37f, -.21f, 0} * radius, base + V{.46f, -.21f, 0} * radius,
                            base + V{-.13f, .15f, .18f} * radius, (v + g) % 2 ? dark : lit, LEAF);
                    }
                }
            }
        }
    }
}
inline void farmhouse(V p, float size, int seed) {
    push(p, V{0, rnd(seed) * .45f - .21f, 0}, V{size, size, size});
    float h = 2.8f + (seed % 3) * 1.46f;
    box(V{0, h * .5f, 0}, V{6.f, h, 5.f}, (seed & 1) ? 0xd4c1a1 : 0xae9178, CONCRETE);
    for (int j : {-1, 1}) {
        push(V{0, h + .36f, j * 1.44f}, V{j * .338f, 0, 0});
        box(V{}, V{6.9f, .198f, 3.16f}, (seed % 5 == 0) ? 0x8b482b : 0x363c3e, CONCRETE);
        pop();
    }
    for (int x : {-2, 0, 2})
        box(V{float(x), h - .88f, 2.51f}, V{.974f, 1.22f, .082f}, 0x18212a);
    pop();
}
inline void riverVillage(float t) {
    // Dark horizontal belt, small farmhouses and telephone poles establish scale.
    for (int j = t >= 135.f ? 45 : 0; j < 117; j++) {
        int k = 414 + j * 49;
        float x = -334.f + j * 6.3f + 4.18f * rnd(k),
              z = -91.f - 47.f * rnd(k + 40) - 22.f * sinf(j * .116f);
        if ((j % 6) < 2)
            farmhouse(V{x, 0, z}, .85f + .61f * rnd(k + 9), k);
        for (int w = 0; w < 4; w++) {
            V p = {x + 3.f * rnd(k + w), 2.6f + 4.f * rnd(k + 11 + w), z + 3.28f * w};
            float r = 2.71f + 2.51f * rnd(k + w + 62);
            V base = {p.x - .29f, 0, p.z + .47f};
            cone(base, p, .061f * r, .022f * r, 0x3f331a, WOOD);
            for (int g = 0; g < 5; g++) {
                float angle = 2.4f * g + k;
                V tip = p + V{.52f * cosf(angle), ((g == 4) ? .49f : .57f * rnd(k + g + 31) - .22f),
                              .54f * sinf(angle)} *
                                r;
                cone(lerp(base, p, .47f), tip, .031f * r, .012f * r, 0x4b3824, WOOD);
                float d = (.37f + .31f * rnd(k + g * 39 + w + 13)) * r;
                ball(tip, V{1.03f, .98f, 1} * d, g % 2 ? 0x536822 : 0x344e22, CROWN);
                scrub(tip, d, k + 23 * w + g, 8, 0x324622, 0x718333);
            }
        }
    }
    for (int j = -9; j <= 15; j++) {
        float x = 27.f * j;
        rod(V{x, 0, -61.2f}, V{x, 8.89f, -61.2f}, .15f, 0x594034, WOOD);
        box(V{x, 8.4f, -61.2f}, V{.23f, .14f, 3.46f}, 0x382d21, WOOD);
        for (int k : {-1, 1}) {
            V prev = {x, 8.53f, -61.2f + k * 1.48f};
            for (int q = 1; q <= 9; q++) {
                float w = q / 9.f;
                V tip = {x + 27 * w, 8.53f - 3.f * w * (1 - w), prev.z};
                rod(prev, tip, .032f, 0x36362c);
                prev = tip;
            }
        }
    }
    // A winding irrigation channel, irregular banks and ribbons of standing rice.
    auto edge = [&](int j, float z, float w) {
        float x = j * 7.f;
        return V{x, .28f + w * .023f,
                 z + 3.9f * sinf(x * .037f + z * .082f) + 1.34f * sinf(x * .121f - z * .112f) +
                     .62f * rnd(j + 220)};
    };
    for (int l = 0; l < 6; l++) {
        float z = -10.f - l * 16.5f;
        for (int j = t >= 135.f ? 1 : -44; j < 59; j++) {
            V a = edge(j, z, l), b = edge(j + 1, z, l);
            float end = z - 16.5f;
            V c = edge(j + 1, end, l), d = edge(j, end, l);
            c.z += .74f + .55f * sinf(l * 3.f + .63f * (j + 1));
            d.z += .74f + .55f * sinf(l * 3.f + .63f * j);
            quad(a, b, c, d, l % 2 ? 0x697c1e : 0x6f8d2e, PADDY);
            for (int m = 0; m < 12; m++) {
                int seed = j * 47 + m + 561 * l;
                V base = lerp(a, b, rnd(seed + 12));
                float h = .28f + .48f * rnd(seed + 23);
                V top = base + V{-.29f + .14f * sinf(t * 2.97f + j), h, -.28f};
                C leaf = m % 2 ? 0xa2ae3f : 0x72802d;
                tri(base + V{-.5f, -.29f, 0}, base + V{.57f, -.28f, 0}, top, leaf, LEAF);
                tri(top + V{.16f, -.1f, .04f}, top - V{.24f, .09f, .082f}, base, 0x7d932f, LEAF);
            }
        }
    }
}
inline void meadow(float t) {
    // Nearby clumps irregularly follow the bund before fading into the rows.
    for (int j = 0; j < 316; j++) {
        float side = rnd(j + 1728), along = rnd(j * 61 + 79);
        float x = -11.03f + 17.61f * along + .43f * sinf(j * 9.81f),
              z = 8.95f + 4.79f * side + .86f * sinf(1.91f * x);
        if (t >= 138.75f) {
            if (x < .54f || z < 8.224f)
                continue;
        } else if (z > 11.16f - .152f * x || x < -9.3f)
            continue;
        V p = {x, -.01f, z};
        for (int m = 0; m < 7; m++) {
            float a = m * 2.4f, x0 = cosf(a), z0 = sinf(a);
            V dir = {z0 * .012f, 0, -x0 * .013f};
            float height = .144f + .209f * rnd(j + m * 36);
            V top = p + V{x0 * .106f + .047f * sinf(2.17f * t + x), height, z0 * .104f};
            V mid = lerp(p, top, .42f) + V{-.011f, .054f, 0};
            quad(p - dir, p + dir, mid + dir, mid - dir, 0x4e641a, LEAF);
            tri(mid - dir, mid + dir, top, m % 4 ? 0x889b2e : 0xbbc443, LEAF);
        }
    }
    for (int i = 0; i < 146; i++)
        for (int j = 0; j < 7; j++) {
            int k = i * 521 + 23 * j;
            float x = i * .493f + 2.18f * rnd(k) + 11.73f,
                  z = 8.82f + j * .78f + 1.068f * rnd(k + 13) + .632f * sinf(x * .27f);
            if (z < 12.f && x < 20.f)
                continue;
            V p = {x, -.071f, z};
            for (int m = 0; m < 4; m++) {
                float a = m * 2.4f;
                V s = {.228f * cosf(a), 0, .214f * sinf(a)};
                V top = {.267f * sinf(a), .236f + .264f * rnd(k + m), .243f * cosf(a)};
                tri(p - s, p + s, p + top, m % 2 ? 0x758430 : 0x768f28, LEAF);
            }
        }
    for (int i = -15; i < 64; i++)
        for (int j = 0; j < 13; j++) {
            int seed = i * 1717 + j * 29;
            if (rnd(seed) < .124f || (j < 4 && i < 3) || (t >= 138.75f && i < 2 && t < 146.25f))
                continue;
            float x = i * .327f + .147f * rnd(seed + 21),
                  z = 8.26f + j * .303f + .137f * rnd(seed + 67) + .681f * sinf(i * .162f);
            float scale = .42f + .43f * rnd(seed + 33),
                  wind = .119f * sinf(t * 2.24f + x * .81f + z * .99f);
            float w = .009f + .008f * rnd(seed + 184);
            for (int k = 0; k < 8; k++) {
                int q = seed + k;
                float a = 2.39996f * k, c = cosf(a), s = sinf(a),
                      h = .492f * scale * (.78f + .34f * rnd(seed + k));
                V p = {x + .029f * c, -.017f, z + .023f * s};
                V mid = p + V{c * .044f, h * .72f, s * .071f};
                V dir = V{-.71f * s, .019f, .73f * c} * w;
                V tip = p + V{wind + .154f * c, h, .156f * s};
                C hi = (q % 3) ? 0x9dbb2b : 0xb3c742;
                quad(p - dir, p + dir, mid + dir, mid - dir, 0x698222, LEAF);
                tri(mid - dir, mid + dir, tip, hi, LEAF);
                if (q % 8 == 0) {
                    V grain = tip + V{.067f * c, -.105f, .04f * s};
                    tri(tip, grain, tip + V{.014f, 0, .016f}, 0xe3cc56, LEAF);
                }
            }
        }
}

// Final landing: a converted stairwell, glazed at the upper end, a tiled
// threshold in the floodwater. The cat steps through the half-drawn curtain.
inline void landing() {
    box(V{0, 1.411f, 5.72f}, V{2.626f, 2.82f, 1.558f}, 0xb4a48c, CONCRETE);
    box(V{0, 2.908f, 5.989f}, V{2.796f, .218f, 1.517f}, 0x9f9686, CONCRETE);
    box(V{0, .089f, 6.521f}, V{2.644f, .227f, .077f}, 0x595736, CONCRETE);
    for (int k = 0; k < 3; k++) {
        float x = .251f + .346f * k;
        box(V{x, 1.39f, 6.507f}, V{.339f, 2.55f, .021f}, k % 2 ? 0xb6a594 : 0xc2b49b, CONCRETE);
        patina(V{x, 2.781f, 6.52f}, .336f, 1.821f, 631 + k, 61);
        patina(V{x, .403f + .092f * sinf(x * 8.f), 6.521f}, .326f, .381f, 734 + k, 40, 0xb3a48a,
               0x9f8959);
        for (int m = 0; m < 113; m++) {
            int n = k * 137 + m * 51 + 419;
            V c = {x + .321f * (rnd(n + 12) - .5f), .143f + .592f * powf(rnd(n + 119), 2.17f), 6.5213f};
            float r = .0013f + .011f * powf(rnd(n + 86), 4.f);
            V prev = c + V{r, 0, 0};
            for (int j = 1; j <= 7; j++) {
                float a = j * TAU / 7;
                float size = r * (.56f + .81f * rnd(n + 31 * j));
                V q = c + V{size * cosf(a), size * sinf(a) * 1.412f, 0};
                tri(c, prev, q, j % 5 ? 0x9e855f : 0x85734b, CONCRETE);
                prev = q;
            }
        }
    }
    // PVC drainage with collars, metal clips and bolts above the enamel basin.
    V bend = {.207f, .466f, 6.651f};
    rod(bend, V{.207f, 2.86f, 6.651f}, .028f, 0xb69a6c, CERAMIC);
    rod(bend, V{.207f, .466f, 6.861f}, .026f, 0xb79f76, CERAMIC);
    for (int i = 0; i < 6; i++) {
        V p = bend + V{0, i * .432f, 0};
        rod(p, p + V{0, .043f, 0}, .037f, i % 2 ? 0x795430 : 0xb7916d, METAL);
        box(p + V{0, .027f, -.087f}, V{.032f, .033f, .189f}, iron, METAL);
        box(p + V{0, .027f, -.124f}, V{.111f, .051f, .024f}, rust, METAL);
    }
    push(V{.219f, 1.627f, 6.584f});
    condenser(0);
    pop();
    for (int j : {-1, 1}) {
        box(V{-.651f + j * .582f, 1.426f, 6.595f}, V{.082f, 2.461f, .174f}, chalk, CONCRETE);
        box(V{-.651f, 1.416f + j * 1.222f, 6.603f}, V{1.255f, .085f, .138f}, chalk, CONCRETE);
    }
    box(V{-.651f, 1.415f, 6.541f}, V{1.123f, 2.364f, .033f}, 0x12141b);
    box(V{-.948f, 1.45f, 6.59f}, V{.523f, 2.287f, .046f}, 0x28416a, GLASS);
    for (int i = 0; i < 14; i++) {
        float x = -.115f - .031f * i, d = .028f * cosf(i * 1.783f);
        V p = {x, .205f + .018f * sinf(i * .79f), 6.641f + d};
        V n = {x - .032f, .204f + .018f * sinf((i + 1) * .79f),
               6.641f + .028f * cosf((i + 1) * 1.783f)};
        quad(p, n, n + V{-.102f, 2.369f, .008f}, p + V{-.102f, 2.369f, .008f},
             i % 3 ? 0x174887 : 0x1b5793, CLOTH);
    }
    box(V{-.654f, .078f, 6.879f}, V{1.246f, .166f, .929f}, 0x998675, CONCRETE);
    box(V{-.654f, .12f, 6.943f}, V{1.293f, .091f, .947f}, mortar, CONCRETE);
    patina(V{-.666f, .165f, 7.417f}, 1.271f, .11f, 73, 174, 0x85633f, 0x655b36);
    for (int i = -3; i <= 3; i++)
        box(V{-.651f + i * .172f, .161f, 7.009f}, V{.169f, .016f, .786f}, i % 2 ? 0xbda58b : 0xb9a690,
            CONCRETE);
    for (int j = 0; j < 15; j++) {
        float x = -1.27f + j * .182f;
        V point = {x, 3.233f, 6.852f};
        scrub(point, .21f, j + 913, 32, 0x3e521c, 0x8f9722);
        if (j % 2)
            vine(point, .284f + rnd(j + 322) * .812f, 796 + j);
    }
    // Eroded plaster edge, moss and grit in pooled water.
    for (int i = 0; i < 148; i++) {
        float x = .069f + 1.192f * rnd(i * 17 + 151);
        float h = .018f + rnd(i + 751) * .142f;
        V p = {x, h, 6.557f};
        scrub(p, .026f + h * .179f, i + 199, 15, 0x4a4922, 0x81852c);
        if (x > .75f && i % 6 == 0)
            scrub(V{x, .04f, 6.763f}, .087f, i * 17, 36, 0x3a4b1c, 0x687d25);
        float size = .007f + .033f * rnd(i + 61);
        float z = 6.54f + .87f * rnd(i + 308);
        if (x > .71f || z < 6.57f || x < .147f)
            ball(V{x, .001f, z}, V{1, .57f, .71f} * size, i % 3 ? 0x847043 : 0x493e26, CONCRETE);
    }
    for (int i = 0; i < 110; i++) {
        int k = 527 + i;
        float x = -6.3f + 14.13f * rnd(k);
        float z = 6.945f + .463f * rnd(k + 518);
        if (x > -1.68f && x < 1.47f)
            continue;
        V p = {x, 0, z};
        for (int g = 0; g < 8; g++) {
            V top = p + V{.036f * cosf(2.4f * g), .09f + .171f * rnd(k + g), .057f * sinf(2.4f * g)};
            tri(p - V{.013f, 0, .006f}, p + V{.013f, 0, .006f}, top, g % 3 ? 0x666b1e : 0xb1b446, LEAF);
        }
    }
}
