// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// Unit system: metres. A landing is the origin of all the repeatable facades.
// +Z always faces the courtyard, even when the landings come apart.
namespace Puppet {
inline void cat(float, float);
inline void basin(float);
} // namespace Puppet
namespace Stork {
inline void bird(float, int);
inline void flock(V, float, int);
} // namespace Stork
namespace Stork {
inline void freeBird(float, int);
inline V tiePoint(float);
inline V tether(V, float);
inline void wader(float, int, float);
inline V toe(float, float);
inline V lowTie(float, float);
} // namespace Stork
namespace Block {
constexpr C mortar = 0xb5a38a, chalk = 0xdfd2b4, ash = 0x847b6c, white = 0xeee8db, frame = 0xbbc5c8,
            zinc = 0x899798, rust = 0x875138, iron = 0x403f39, wire = 0x292831, rubber = 0x252837,
            vermilion = 0xcb2b1e, cobalt = 0x184a8e;
constexpr C panes[] = {0x344966, 0x1f3344, 0x335e7e, 0x273144, 0x08235a, 0x172d51};
inline float now = 0;
inline void pot(V p, int seed, float s = 1) {
    push(p, V{0, 0, 0}, V{s, s, s});
    C earthen = (seed & 2) ? 0x945334 : 0xc57548;
    cone(V{0, 0, 0}, V{0, .19f, 0}, .096f, .135f, earthen, CERAMIC);
    cone(V{0, .16f, 0}, V{0, .2f, 0}, .147f, .146f, earthen, CERAMIC);
    rod(V{0, .2f, 0}, V{0, .205f, 0}, .131f, 0x4e3126);
    for (int i = 0; i < 23; i++) {
        float a = i * 2.4f, h = .15f + .35f * rnd(i * 9 + 3 + seed), r = .04f + .15f * rnd(i + seed);
        V w = {.016f * sinf(a), 0, -.016f * cosf(a)}, base = {.058f * cosf(a), .196f, .058f * sinf(a)};
        V tip = {r * cosf(a) + .03f * sinf(now * 4 + i * .2f), .19f + h, r * sinf(a)};
        V mid = lerp(base, tip, .57f) + V{0, .062f, 0};
        C hue = (i % 3 == 0) ? 0x9cb049 : ((i % 3 == 1) ? 0x527c36 : 0x728827);
        quad(base - w, base + w, mid + w, mid - w, hue, LEAF);
        tri(mid - w, mid + w, tip, hue, LEAF);
    }
    pop();
}
inline void cycle(V p, float s, int age) {
    push(p, V{0, -.01f, 0}, V{s, s, s});
    C paint = age == 1 ? 0xb2341c : 0x157c80;
    V axle = {-.5f, .28f, 0}, fork = {.5f, .28f, 0}, seat = {-.2f, .77f, 0}, chain = {-.04f, .26f, 0},
      head = {.36f, .72f, 0};
    for (int j = 0; j < (age == 3 ? 1 : 2); j++) {
        V c = j ? fork : axle;
        ring(c, V{0, 0, 1}, .26f, .025f, rubber);
        ring(c, V{0, 0, 1}, .235f, .011f, frame, METAL);
        for (int i = 0; i < 26; i++)
            rod(c, c + V{.24f * cosf(i * TAU / 26), .24f * sinf(i * TAU / 26), .001f}, .0027f, zinc,
                METAL);
        rod(c - V{0, 0, .082f}, c + V{0, 0, .082f}, .022f, iron, METAL);
        for (int i = 0; i < 14; i++) {
            float a = i * PI / 14.f;
            V f = c + V{.297f * cosf(a), .302f * sinf(a), .014f};
            V g = c + V{.297f * cosf(a + .224f), .302f * sinf(a + .224f), .014f};
            quad(f, g, g - V{0, 0, .054f}, f - V{0, 0, .054f}, paint, METAL);
        }
    }
    rod(axle, seat, .019f, paint);
    rod(axle, chain, .024f, paint);
    rod(seat, chain, .02f, paint);
    rod(chain, head, .024f, paint);
    rod(seat, head, .019f, paint);
    rod(fork, V{.29f, .92f, 0}, .021f, paint);
    rod(V{.29f, .92f, -.22f}, V{.29f, .92f, .22f}, .016f, zinc, METAL);
    rod(seat, V{-.22f, .85f, 0}, .015f, frame, METAL);
    ball(V{-.21f, .86f, 0}, V{.115f, .045f, .074f}, rubber);
    ring(chain, V{0, 0, 1}, .092f, .014f, zinc, METAL);
    for (int e : {-1, 1}) {
        V crank = chain + V{.049f * e, .088f * e, .069f * e};
        rod(crank, chain, .012f, frame, METAL);
        box(crank, V{.069f, .028f, .117f}, iron);
        rod(axle + V{0, .038f * e, .049f}, chain + V{0, .082f * e, .049f}, .005f, wire, METAL);
        rod(V{.29f, .92f, .164f * e}, V{.282f, .92f, .248f * e}, .019f, 0x482a13);
    }
    box(V{-.539f, .621f, 0}, V{.366f, .015f, .144f}, iron, METAL);
    rod(axle, V{-.621f, .621f, 0}, .01f, iron, METAL);
    ball(V{.317f, .921f, .097f}, V{.042f, .028f, .042f}, zinc, METAL);
    pop();
}
// Telescoping laundry frame attached to the structural mullions.
inline void rack(float out, int lod) {
    for (int e : {-1, 1}) {
        float x = e * 1.56f;
        box(V{x, 1.26f, .982f}, V{.045f, .62f, .058f}, rust, METAL);
        for (int j = 0; j < 3; j++) {
            float z0 = 1 + j * .33333f * out, z1 = 1 + (j + 1) * .33333f * out;
            for (int k : {-1, 1})
                rod(V{x, 1.28f + .165f * k, z0}, V{x, 1.28f - .165f * k, z1}, .021f,
                    j == 2 ? rust : 0x784d36, METAL);
            if (!lod)
                rod(V{x - .044f, 1.28f, (z0 + z1) * .5f}, V{x + .044f, 1.28f, (z0 + z1) * .5f}, .036f,
                    0x62412d, METAL);
        }
    }
    for (int j = 1; j <= 3; j++) {
        float z = 1 + out * j / 3;
        rod(V{-1.67f, 1.44f, z}, V{1.67f, 1.44f, z}, .019f, 0x826655, METAL);
        if (!lod)
            for (int k = 0; k < 3; k++)
                box(V{k * .11f - .8f, 1.42f, z}, V{.024f, .09f, .029f}, k ? 0xafc2ae : vermilion);
    }
}
inline void condenser(int lod);
#include "BlockDetail.hpp"
inline void balcony(int seed, int lod) {
    balconyTrim(seed, lod);
    // Upper and lower concrete lips cast real shadows on the glazing.
    C glass = panes[(unsigned)seed % 6];
    if (lod >= 3) {
        box(V{0, 1.51f, 0}, V{3.44f, 2.9f, 1.8f}, mortar, CONCRETE);
        box(V{0, 1.86f, .907f}, V{3.34f, 1.8f, .027f}, glass, GLASS);
        return;
    }
    box(V{0, .455f, 0}, V{3.4f, .91f, 1.8f}, (seed & 2) ? mortar : chalk, CONCRETE);
    box(V{0, 2.905f, .018f}, V{3.52f, .19f, 1.89f}, chalk, CONCRETE);
    box(V{0, 1.843f, -.02f}, V{3.385f, 1.884f, 1.735f}, glass, GLASS);
    box(V{0, .91f, .892f}, V{3.41f, .12f, .135f}, ash, CONCRETE);
    for (int j = 0; j <= (lod == 2 ? 2 : 6); j++) {
        float x = (j / (lod == 2 ? 2.f : 6.f) - .5f) * 3.33f;
        box(V{x, 1.846f, .88f}, V{j == 3 ? .068f : .047f, 1.922f, .103f}, j == 3 ? white : frame,
            METAL);
    }
    if (lod >= 2)
        return;
    box(V{0, .084f, .772f}, V{3.53f, .168f, .406f}, mortar, CONCRETE);
    box(V{0, .182f, .904f}, V{3.45f, .031f, .035f}, ash);
    box(V{0, 2.738f, .86f}, V{3.4f, .1f, .153f}, iron, METAL);
    box(V{0, 1.162f, .86f}, V{3.4f, .048f, .156f}, frame, METAL);
    for (int i = 0; i < 6; i++) {
        float x = (i - 2.5f) * .554f;
        C tint = panes[(unsigned)(seed * 17 + i * 11) % 6];
        if ((i == 2 || i == 3) && (seed & 1))
            tint = 0x304652;
        box(V{x, 1.94f, .853f}, V{.539f, 1.537f, .017f}, tint, GLASS);
    }
    // Cobalt drapes, one panel cracked open.
    if (seed % 5 != 1) {
        float sway = .024f * sinf(now * 2.5f + seed * .7f) + .016f * beat(4);
        C curtain = (seed & 2) ? 0x0d3568 : 0x225183;
        if (lod)
            box(V{-1.368f + sway, 1.945f, .867f}, V{.45f, 1.5f, .006f}, 0x235180, CLOTH);
        else {
            // A wave travelling down the fabric keeps the top rail anchored.
            float wave = now * 3.5f + seed * .8f, pull = .272f + .16f * beat(4, .43f);
            auto fold = [&](int x, int y) {
                float h = y / 7.f, k = x / 12.f;
                float arc = wave - 4.177f * h + 1.39f * k;
                return V{-1.63f + .498f * k + sway * h, 2.705f - 1.49f * h + .037f * sinf(arc) * h,
                         .893f + .017f * cosf(x * 2.24f) + pull * (.33f + .32f * sinf(arc)) * h};
            };
            for (int x = 0; x < 12; x++)
                for (int y = 0; y < 7; y++)
                    quad(fold(x, y), fold(x + 1, y), fold(x + 1, y + 1), fold(x, y + 1),
                         x % 3 ? curtain : 0x153d74, CLOTH);
        }
    }
    for (int e : {-1, 1}) {
        float x = e * 1.7f;
        for (float z : {-.53f, .265f, .843f})
            box(V{x, 1.85f, z}, V{.049f, 1.87f, .06f}, frame, METAL);
        box(V{x, .924f, 0}, V{.079f, .109f, 1.842f}, ash, CONCRETE);
        box(V{x, 1.207f, 0}, V{.06f, .05f, 1.8f}, zinc, METAL);
        if (!lod)
            for (int k = 0; k <= 3; k++)
                box(V{x, 1.21f + k * .098f, .144f}, V{.033f, .017f, 1.4f}, iron, METAL);
    }
    for (int i = -11; i <= 11; i++)
        box(V{i * .139f, .516f, .922f}, V{.064f, .564f, .09f}, chalk, CONCRETE);
    for (int i = 0; i < (lod ? 1 : 4); i++)
        box(V{0, 1.253f + .086f * i, 1.027f}, V{3.56f, i ? .014f : .026f, .036f}, i == 3 ? zinc : iron,
            METAL);
    for (int i = -2; i <= 2; i++)
        box(V{.815f * i, 1.205f, 1.006f}, V{.024f, .63f, .047f}, iron, METAL);
    if (seed % 4 != 0)
        rack(.45f + .55f * rnd(seed), lod);
    if (!lod) {
        box(V{1.037f, .943f, 1.197f}, V{.871f, .05f, .49f}, rust, METAL);
        for (int q : {-1, 1})
            rod(V{1.037f + .31f * q, .595f, .931f}, V{1.037f + .31f * q, .939f, 1.4f}, .017f, iron,
                METAL);
        pot(V{1.18f, .974f, 1.198f}, seed);
        if (seed & 1)
            pot(V{.837f, .974f, 1.19f}, seed + 11, .77f);
    }
}
inline void condenser(int lod) {
    box(V{0, 0, .313f}, V{1.113f, .89f, .609f}, 0xd1cfb4, METAL);
    box(V{0, -.034f, .627f}, V{1.02f, .699f, .021f}, 0x736f5e, METAL);
    box(V{0, .391f, .608f}, V{1.159f, .116f, .147f}, 0xf0ead9, METAL);
    box(V{0, -.421f, .59f}, V{1.14f, .049f, .142f}, 0x807d69, METAL);
    if (!lod) {
        // Real depth for the punched front, even when viewed from underneath.
        box(V{0, -.031f, .659f}, V{1.16f, .711f, .018f}, 0xd0c4a7, CONCRETE);
        for (int row = 0; row < 9; row++)
            for (int col = 0; col < 14; col++) {
                V x = {-.519f + .0797f * col, -.341f + row * .077f, .6681f};
                rod(x, x + V{0, 0, .003f}, .0228f, 0x302f2a);
            }
        patina(V{0, .348f, .676f}, 1.1f, .69f, 98, 50, 0xc2b291, 0x947863);
        for (int e : {-1, 1}) {
            for (int j = 0; j < 3; j++) {
                float y = .318f - j * .326f;
                rod(V{e * .564f, y, .666f}, V{e * .564f, y, .677f}, .011f, iron);
            }
        }
    } else
        for (int i = -11; i <= 11; i++)
            box(V{i * .047f, -.031f, .649f}, V{.032f, .708f, .029f}, 0xd6d5c4, METAL);
    if (!lod) {

        for (int e : {-1, 1}) {
            float x = .567f * e;
            for (int i = 0; i < 16; i++)
                box(V{x, .308f - i * .04f, .3f}, V{.02f, .027f, .56f}, 0xaaad95, METAL);
            box(V{x, -.471f, .31f}, V{.051f, .041f, .74f}, rust, METAL);
            rod(V{x, -.453f, .613f}, V{x, -.846f, .016f}, .021f, rust, METAL);
        }
    }
}
inline void storey(int seed, int lod, bool roof = false, bool antenna = true) {
    C wash = (seed % 3) ? 0xcab9a1 : 0xbca68f;
    seams(seed, lod);
    box(V{0, 1.5f, 0}, V{16, 2.985f, 10}, wash, CONCRETE);
    box(V{0, .085f, 0}, V{16.095f, .167f, 10.089f}, ash, CONCRETE);
    for (int e : {-1, 1}) {
        push(V{e * 3.185f, 0, 5.9f});
        balcony(seed + (e + 1) * 2, lod);
        pop();
        if (lod < 3) {
            float x = e * 6.45f;
            box(V{x, 1.718f, 5.041f}, V{2.104f, 1.676f, .112f}, ash, CONCRETE);
            box(V{x, 1.739f, 5.1f}, V{1.902f, 1.487f, .043f}, seed % 4 ? 0x284b83 : 0x325b72, GLASS);
            box(V{e * 8.011f, 1.85f, .19f}, V{.05f, 1.45f, 2.2f}, panes[(unsigned)seed % 6], GLASS);
            if (lod < 2) {
                for (int i = -1; i <= 1; i++)
                    box(V{x + i * .91f, 1.737f, 5.15f}, V{.051f, 1.53f, .068f}, white, METAL);
                box(V{x, .96f, 5.23f}, V{2.082f, .132f, .52f}, chalk, CONCRETE);
                box(V{x, 2.594f, 5.166f}, V{2.28f, .16f, .483f}, mortar, CONCRETE);
                box(V{e * 7.787f, 1.5f, 5.096f}, V{.214f, 2.984f, .197f}, chalk, CONCRETE);
                for (int j = 0; j < 2; j++) {
                    box(V{e * 8.044f, 1.82f, -3.51f + j * 6.97f}, V{.088f, 1.72f, 1.97f}, 0x485771,
                        GLASS);
                    box(V{e * 8.124f, 1.022f, -3.51f + j * 6.97f}, V{.367f, .135f, 2.311f}, chalk,
                        CONCRETE);
                }
            }
        }
    }
    if (lod < 3)
        box(V{0, 1.931f, 5.021f}, V{1.375f, 1.22f, .118f}, panes[(unsigned)seed % 6], GLASS);
    if (lod < 2) {
        // Service core: uprights, gutter clips, a rain-stained cage and reveal.
        box(V{0, 1.935f, 5.106f}, V{.042f, 1.299f, .081f}, frame, METAL);
        for (int e : {-1, 1}) {
            box(V{e * 1.278f, 1.5f, 5.088f}, V{.363f, 2.99f, .272f}, chalk, CONCRETE);
            box(V{e * .89f, 1.5f, 5.206f}, V{.045f, 2.99f, .098f}, ash);
            rod(V{e * 1.028f, 0, 5.22f}, V{e * 1.028f, 3, 5.22f}, .057f, ash, METAL);
            rod(V{e * 1.028f, .24f, 5.22f}, V{e * 1.028f, .337f, 5.22f}, .075f, rust, METAL);
        }
        push(V{0, 1.024f, 5.12f});
        condenser(lod);
        pop();
        push(V{-6.45f, .63f, 5.248f}, V{0, 0, 0}, V{1.2f, .946f, 1.25f});
        condenser(lod);
        pop();
        if (!lod) {
            for (int i = 0; i < 4; i++)
                box(V{0, .658f + .574f * i, 5.004f}, V{15.96f, .012f, .022f}, 0xb1a58d, CONCRETE);
            for (int i = 0; i < 24; i++) {
                float x = -7.45f + 14.9f * rnd(seed * 135 + i * 53),
                      h = .129f + .36f * rnd(seed * 161 + i * 2);
                box(V{x, 2.987f - h * .5f, 5.018f}, V{.016f + .032f * rnd(i + seed), h, .008f},
                    0xbfb49f, CONCRETE);
            }
        }
        // The red thread reappears when the storks unlace the city.
        rod(V{-8, .117f, 5.067f}, V{8, .117f, 5.067f}, .022f, vermilion, CLOTH);
    }
    if (roof) {
        box(V{0, 3.042f, .75f}, V{16.977f, .226f, 12.31f}, mortar, CONCRETE);
        box(V{0, 3.16f, .75f}, V{17.071f, .099f, 12.437f}, chalk, CONCRETE);
        if (lod < 2 && antenna) {
            for (int i = -8; i <= 8; i += 2)
                rod(V{float(i), 3.2f, 5.883f}, V{float(i), 3.987f, 5.883f}, .019f, iron, METAL);
            rod(V{-8, 3.95f, 5.883f}, V{8, 3.95f, 5.883f}, .017f, iron, METAL);
            rod(V{-5.1f, 3, 5.483f}, V{-5.1f, 5.8f, 5.483f}, .041f, iron, METAL);
            for (int j = 0; j < 5; j++) {
                float x = -5.67f + j * .27f;
                rod(V{x, 5.687f, 5.5f - j * .077f}, V{x, 5.687f, 6.3f + j * .077f}, .019f, iron, METAL);
            }
            rod(V{-5.67f, 5.687f, 5.9f}, V{-4.55f, 5.687f, 5.9f}, .021f, zinc, METAL);
        }
    }
}
inline void tower(int seed, int lod) {
    for (int j = 0; j < 6; j++) {
        push(V{0, 3.f * j, 0});
        storey(seed + j, lod, j == 5);
        pop();
    }
}
inline void field(float t) {
    now = t;
    box(V{0, -.095f, 0}, V{2200, .17f, 2200}, 0x417881, WATER);

    constexpr C rice[] = {0x7d8528, 0x496122, 0x909a34, 0x56731f, 0x9a9a43, 0x8c8a2c};
    for (int i = -18; i <= 18; i++)
        for (int j = -12; j <= 12; j++) {
            int seed = (i + 18) * 771 + (j + 12) * 291;
            float x = i * 55.f, z = j * 78.f;
            if ((j == 0 || j == -1) && i >= -6 && i < 8)
                continue;
            float w = 40 + rnd(seed) * 13, l = 54 + 20 * rnd(seed + 1);
            box(V{x, -.04f, z}, V{w, .26f, l}, 0x777133, CONCRETE);
            if (rnd(seed + 5) > .295f) {
                C s = rice[(unsigned)(seed / 7) % 6];
                box(V{x, .18f, z}, V{w - 1.55f, .22f, l - 1.77f}, s, PADDY);
                if (abs(i) < 6 && abs(j) < 4)
                    for (int k = -5; k <= 5; k++)
                        box(V{x + k * 4.23f, .28f, z}, V{.137f, .061f, l - 1.79f}, 0x6e7625, LEAF);
            } else
                box(V{x, .102f, z}, V{w - 1.57f, .062f, l - 1.71f}, 0x3b717c, WATER);
        }
    for (int i = 0; i < 4; i++) {

        push(V{0, 0, 0}, V{0, i * PI * .5f, 0});
        forestWall(658, -506, 86, i * 163);
        pop();
    }
    riverVillage(t);
}
inline void cable(V a, V b, float sag, float radius, C color = wire) {
    V prev = a;
    for (int i = 1; i <= 18; i++) {
        float u = i / 18.f;
        V p = lerp(a, b, u) + V{0, -4 * sag * u * (1 - u), 0};
        rod(prev, p, radius, color);
        prev = p;
    }
}
// The opening dolly and the fall use the basin as their common origin.
// The hose is on the fourth landing. Below it the shaft continues past
// street level, with the second rank of windows visible in the drop.
constexpr V outlet = {0, 34.35f, 0};
constexpr V blockBase = outlet - V{1.946f, 12, 7.86f};
inline void street() {
    for (int i = 1; i <= 28; i++) {
        int lod = i < 4 ? 1 : (i < 9 ? 2 : 3);
        push(V{i * 22.8f, 0, 0});
        tower(64, lod);
        pop();
        {
            push(V{i * 22.8f - 8.3f, 0, 26.4f}, V{0, PI, 0});
            tower(64, i < 3 ? 1 : (i < 7 ? 2 : 3));
            pop();
            if (i < 20) {
                float x = i * 22.8f - 11.4f;
                rod(V{x, 0, 7.81f}, V{x, 15.6f, 7.81f}, .126f, ash, CONCRETE);
                rod(V{x, 15.1f, 7.2f}, V{x, 15.1f, 8.45f}, .046f, iron, METAL);
                for (int j = 0; j < 3; j++)
                    cable(V{x, 15.1f, 7.4f + j * .4f}, V{x + 22.8f, 15.1f, 7.4f + j * .4f}, .972f,
                          .021f);
            }
        }
    }
    for (int i = 0; i < 3; i++)
        cable(V{-12, 19.1f - i * .21f, 8.109f + i * .49f}, V{47, 13.15f - i * .27f, 10.41f + i * .56f},
              1.7f, .017f);
    cable(V{-6, 16.25f, 10}, V{48, 15.73f, 4}, 1.8f, .019f);
    push(V{}, V{0, -PI * .5f, 0});
    forestWall(516, -628, 142, 46, false);
    pop();
    box(V{243, -.2f, 0}, V{777, .4f, 76}, 0x928976, CONCRETE);
    {
        // Pavers and drain joints keep the street legible beyond the nearest trees.
        for (int e : {-1, 1}) {
            float sz = e < 0 ? 8.865f : 17.86f;
            box(V{202, .071f, sz}, V{444, .166f, 3.39f}, 0xaf9e82, CONCRETE);
            box(V{202, .165f, sz - e * 1.727f}, V{444, .032f, .162f}, 0xc8bcaa, CONCRETE);
            for (int j = 0; j < 100; j++)
                box(V{j * 2.79f, .155f, sz}, V{.033f, .029f, 3.38f}, ash);
        }
        for (int i = 0; i < 28; i++) {
            float x = 12.7f + i * 13.26f;
            float tz = i % 2 == 0 ? 9.92f : 17.124f;
            groveTree(V{x, 0, tz}, 4.68f + 2.1f * rnd(i + 117), 433 + i, i < 7 ? 0 : (i < 14 ? 1 : 2));
            groveTree(V{x + 7.68f, 0, 26.4f - tz}, 4.12f + 2.71f * rnd(i + 66), 170 + i,
                      i < 12 ? 1 : 2);
            if (i < 11) {
                // Raised kerbs at the limits of the flooded street.
                box(V{x, .13f, tz}, V{2.63f, .27f, 1.65f}, 0x897d66, CONCRETE);
                for (int k = 0; k < 10; k++)
                    box(V{x + (k - 4.5f) * .25f, .293f, tz}, V{.055f, .064f, 1.51f}, 0x665d52, METAL);
            }
        }
    }
}
inline void droplet(V p, float r, float stretch = 1) {
    V side = V{r, r * stretch, r};
    ball(p, side, 0xcceaff, DROP);
    ball(p + side * V{-.413f, .563f, .68f}, V{.123f, .107f, .148f} * r, 0xfffbee, GLOW);
}
inline void shaft(float y) {
    // Keep seed and detail tied to an absolute storey, including the one
    // currently passing behind the water. Cull only beyond the visible run.
    int j = int(floorf(y / 3));
    box(V{0, -110, 0}, V{290, 1, 240}, 0x8e7c61, CONCRETE);
    if (timeSec > 8.55f)
        for (int k = 0; k < 5; k++) {
            for (int i = -5; i <= 6; i++) {
                push(V{19.02f + 17.4f * k, (j + i) * 3.f, -2.72f});
                storey(74 + j + i + k, k < 2 ? 1 : 2);
                pop();
            }
        }
    for (int floor = std::min(1, j + 4); floor >= -37; --floor) {
        int i = floor - j;
        int lod = i >= -2 ? 0 : (i > -6 ? 1 : (i > -13 ? 2 : 3));
        float h = 3.f * floor;
        push(V{0, h, 0});
        storey(68 + floor, lod, floor == 1);
        if (lod < 2 && floor < -1 && floor > -12) {
            for (int m = 0; m < 12; m++) {
                float x = 1.53f + m * .191f;
                box(V{x, .55f, 7.27f}, V{.068f, .04f, .771f}, m % 3 == 0 ? rust : iron, METAL);
            }
            for (int m = 0; m < 4; m++)
                box(V{2.57f, .55f, 6.89f + m * .244f}, V{2.172f, .038f, .041f}, m % 2 ? rust : iron,
                    METAL);
            for (int k : {-1, 1}) {
                float x = 2.57f + .84f * k;
                rod(V{x, .192f, 6.75f}, V{x, .525f, 7.586f}, .022f, iron, METAL);
                box(V{x, .366f, 6.84f}, V{.071f, .411f, .061f}, rust, METAL);
            }
            int age = (j + i + 60) % 4;
            pot(V{1.774f, .58f, 7.25f}, 200 + j + i, age == 2 ? 1.42f : 1);
            cycle(V{2.71f, .58f, 7.29f}, age == 1 ? .773f : 1, age);
            for (int k = 0; k < 6; k++)
                box(V{1.64f + k * .357f, .675f, 7.628f}, V{.017f, .466f, .017f}, rust, METAL);
            box(V{2.52f, .901f, 7.628f}, V{2.028f, .023f, .018f}, rust, METAL);
        }
        pop();
        push(V{0, h, floor >= -4 ? 26.4f : 18.19f}, V{0, PI, 0});
        storey(91 + floor, i > -5 ? 1 : (i < -17 ? 3 : 2), floor == 1);
        pop();
    }
}
inline void stand() {
    pot(V{-.469f, .02f, -.341f}, 29, 1.18f);
    box(V{-.462f, .002f, -.429f}, V{.46f, .045f, .425f}, rust, METAL);
    for (int k : {-1, 1}) {
        rod(V{k * .353f, -.025f, -1.808f}, V{k * .353f, -.025f, .37f}, .022f, rust, METAL);
        rod(V{k * .353f, -.021f, .344f}, V{k * .353f, -.883f, -1.751f}, .017f, zinc, METAL);
    }
    for (int i = -4; i <= 4; i++)
        rod(V{-.352f, -.012f, i * .071f}, V{.352f, -.012f, i * .071f}, .012f, iron, METAL);
}
inline void enamelSet() {
    push(blockBase + V{0, 12, 0});
    shaft(-34);
    pop();
    stand();
}
inline void descent(float t) {
    light(V{.46f, .85f, .56f}, 0xffedcd, 0x2167af, 0xb1d0eb, .00135f, .77f, .253f);
    relight(smooth(4, 6, t), V{.46f, .85f, .56f}, 0xffedcd, 0x3d74a8, 0x81b4de, .00327f, .739f, .302f);
    relight(smooth(6.65f, 8.5f, t), V{-.451f, .85f, .56f}, 0xffedcd, 0x507eaa, 0xc6d8e9, .006f, .81f,
            .343f);
    relight(smooth(10.92f, 13.3f, t), V{.38f, .79f, .57f}, 0xffebd4, 0x4874a5, 0xaccadb, .017f, .798f,
            .329f);
    relight(smooth(17.4f, 20, t), V{.5f, .95f, .39f}, 0xfff0d9, 0x568cd7, 0xb7d6ed, .015f, .84f, .43f);

    // Hold the vanishing point down the street before banking in under the pipe.
    static constexpr Mark approach[] = {
        {0, {-8.93f, 7.81f, 12.59f}, {2.17f, 13.8f, 5.64f}, 50.3f, -.037f},
        {3.9f, {-5, 8.24f, 13.49f}, {4.3f, 14, 5.62f}, 45, -.037f},
        {5.85f, {-.55f, 10.43f, 12.45f}, {16, 10.25f, 9.45f}, 25, .004f},
        {6.58f, {.54f, 11.03f, 12.18f}, {11, 10.75f, 10.52f}, 23, .028f},
        {7.16f, {1.53f, 11.48f, 10.35f}, {2.68f, 12.13f, 7.88f}, 36, .123f},
        {7.84f, {2.076f, 11.902f, 8.28f}, {1.89f, 12.013f, 7.86f}, 32, .11f},
        {8.38f, {2.051f, 11.911f, 8.194f}, {1.905f, 12.01f, 7.86f}, 30, .093f},
        {11.25f, {1.987f, 11.951f, 8.112f}, {1.929f, 11.993f, 7.86f}, 26, .034f}};
    float u = smooth(7.5f, 11.14f, t);
    float h = .58f + .58f * u + .08f * beat(4, .22f);
    float radius = .009f + .01f * smooth(.27f, 1, u) + .001f * beat(4);
    float a = sat((t - 11.25f) / 1.875f), b = sat((t - 13.125f) / 5.625f);
    float drift = .21f * b + .34f * smooth(0, .242f, b) + .055f * smooth(.242f, .684f, b) +
                  .395f * smooth(.655f, 1, b);
    float gap = 22.5f - t;
    float arrive = smooth(18.08f, 19.36f, t);
    V drop = outlet + V{.047f * sinf(t * 2) * smooth(11.25f, 12.5f, t),
                        -radius * h - 4.44f * a * a - 23.87f * drift, 0};
    drop = lerp(drop, V{.074f * gap, .092f + .421f * gap * gap, 0}, arrive);
    if (t < 11.25f)
        travel(approach, t, blockBase);
    else {
        // Rotate about the drop, then overtake it. Avoid the straight-down
        // singularity by keeping a small horizontal lead through the dive.
        static constexpr Mark pursuit[] = {
            {11.25f, {.041f, -.027f, .252f}, {-.017f, .015f, 0}, 26, .034f},
            {11.92f, {.151f, .197f, .359f}, {-.031f, 0, 0}, 48, -.16f},
            {12.41f, {.073f, .426f, .183f}, {-.023f, -.035f, .005f}, 65, -.404f},
            {13.84f, {-.409f, .104f, .804f}, {-.117f, -.047f, .017f}, 52, .1f},
            {16.5f, {-1.13f, -.075f, .65f}, {-.117f, -.047f, .017f}, 44, -.062f},
            {17.74f, {-.82f, .15f, .838f}, {-.078f, -.16f, .01f}, 47, -.21f},
            {18.93f, {.23f, .74f, .54f}, {-.058f, -.37f, .015f}, 51, -.51f},
            {19.7f, {.59f, 1.1f, .41f}, {0, .07f, 0}, 45, -.47f},
            {20.61f, {.45f, 1.01f, .35f}, {0, .07f, 0}, 43, -.32f},
            {22.5f, {0, .78f, .18f}, {0, .07f, 0}, 36, 0}};
        travel(pursuit, t, drop * (1 - smooth(18.45f, 19.7f, t)));
    }
    if (t < 8.55f) {
        push(blockBase);
        street();
        pop();
    }
    push(blockBase + V{0, 12, 0});
    shaft(drop.y - outlet.y);
    pop();
    if (t < 13.25f) {
        tubeTip(outlet, 1, true);
        rod(outlet + V{-.17f, .1f, 0}, outlet + V{-.17f, .1f, -1.7f}, .024f, iron, METAL);
        float neck = 1 - smooth(11.25f, 11.54f, t);
        if (neck > 0)
            cone(outlet - V{0, .001f, 0}, drop, (.008f - .005f * u) * neck, radius * .97f * neck,
                 0x9ed6f3, DROP);
    }
    if (t > 10) {
        stand();
        Puppet::basin(22.49f);
    }
    droplet(drop, mix(mix(radius, .04f, smooth(11.25f, 12.56f, t)), .019f, arrive),
            mix(h, 1.12f + .102f * sinf(11 * t), smooth(11.25f, 12.56f, t)));
}
inline V floorPosition(int level, float t) {
    float j = float(level);
    float open = smooth(127.5f + j * .051f, 130.59f + j * .051f, t);
    float k = 15 - j;
    float release = smooth(131.28f + .012f * j, 134.49f + .016f * j, t);
    float falling = smooth(134.463f + .144f * k, 136.04f + .158f * k, t);
    float y = (3.008f + 2.25f * open) * j * (1.f - falling);
    return V{release * 17.25f * k, y, 0};
}
// Filmed from outside the stack. The escorts carry the loose end of the
// thread, so they have no additional sunroom hanging through a storey.
inline V escort(V p, int j, float t, int lod, float scale, float yaw = 0) {
    float phase = ScoreMotion::flightPhase(sampleTime) + j * 1.371f;
    push(p, V{.031f * sinf(t * .733f + j * .73f), yaw + .031f * sinf(t * 2 + j), 0},
         V{scale, scale, scale});
    Stork::freeBird(phase, lod);
    V attach = xf[level].pt(Stork::tiePoint(phase));
    pop();
    return attach;
}
// A scout skips twice across the flooded field. Its lowest claw owns the
// trajectory. Both the leg pose and each old droplet use this same constraint,
// so stopping, seeking, or changing frame rate leaves the wakes in place.
struct Skim {
    float a = ScoreMotion::localTime(ScoreMotion::flight.x[23]);
    float b = ScoreMotion::localTime(ScoreMotion::flight.x[24]);
    V claw(float t) const {
        float u = (t - 120.f) / 3.75f;
        float up = 3.54f * (1 - smooth(119.81f, a + .047f, t)) +
                   .373f * smooth(a + .494f, a + .903f, t) * (1 - smooth(a + .94f, b + .018f, t)) +
                   2.29f * smooth(b + .277f, 123.867f, t);
        return {37.42f + 13.f * (t - 120) + .983f * smooth(.05f, .77f, u), up - .047f,
                11.87f - 1.09f * smooth(120, 122.8f, t) + .85f * smooth(b, 123.89f, t)};
    }
    void spray(float t) const {
        // Deterministic ballistic droplets. Slower scatter hangs over the
        // old point of impact, faster droplets follow the moving toes.
        for (int i = 0; i < 624; i++) {
            float age = fmodf(t + .871f * rnd(i + 112), .871f);
            V pos = claw(t - age);
            if (pos.y > -.009f)
                continue;
            float hit = 1 - smooth(0, .23f, std::min(fabsf(t - age - a), fabsf(t - age - b)));
            float side = (i & 1) ? 1.f : -1.f;
            float r = .007f + .033f * rnd(i + 62) * rnd(i + 651);
            V v = {4.27f + 8.31f * rnd(i + 213), .61f + (.98f + .18f * hit) * 3.51f * rnd(i + 4),
                   side * (.42f + 2.79f * rnd(i * 7))};
            pos.y = .009f;
            pos += age * v;
            pos.y -= 5.56f * age * age;
            if (pos.y < 0)
                continue;
            V streak = V{v.x - 13.f, v.y - 11.12f * age, v.z} * .0053f;
            if (i % 4 == 1)
                cone(pos, pos + streak, .73f * r, .17f * r, 0xfff6d4, GLOW);
            else
                ball(pos, V{1.08f, .77f + fabsf(streak.y) * 35, 1} * r, i % 3 ? 0xebfcff : 0xfff7e1,
                     i % 3 ? WAKE : GLOW);
        }
        // The sheet of water splits to either side of the toe. The scalloped
        // lip sheds flecks into two long, diverging ripples.
        for (float side : {-1.f, 1.f}) {
            V p0 = {}, p1 = {};
            for (int j = 0; j <= 100; j++) {
                float age = j * .00832f, u = age / .832f;
                V x = claw(t - age);
                float strength = 1 - smooth(-.04f, -.009f, x.y);
                float crest = age * 8.f * expf(-age * 10.f) * strength;
                float tooth =
                    .51f + .19f * sinf(93.f * age - t * 44.f) + .12f * sinf(age * 155.f + t * 8.f);
                V a = x + V{age * 4.59f, 0, side * (.026f + 1.81f * age)};
                a.y = -.01f + strength * .012f;
                V b = a + V{age * .96f, crest * tooth, side * (crest * .36f + .052f * (1 - u))};
                if (j && strength > 0) {
                    quad(p0, p1, b, a, 0x86bbce, WAKE);
                    rod(p1, b, (1 - u) * .009f, 0xffefb5, j % 7 ? WAKE : GLOW);
                }
                p0 = a;
                p1 = b;
            }
        }
        for (float impact : {a, b})
            for (int i = 0; i < 4; i++) {
                float age = t - impact - .077f * i;
                if (age < 0 || age > 1.07f)
                    continue;
                V p = claw(impact);
                p.y = -.012f;
                ring(p, V{0, 1, 0}, .09f + age * 1.82f, .024f * (1 - age * .85f), 0xfbfcd3, WAKE);
            }
    }
};
inline void scout(float t, float phase) {
    Skim path;
    V toe = path.claw(t);
    float dip = .46f + .54f * smooth(120, path.a, t) - .48f * smooth(path.b + .25f, 123.88f, t);
    constexpr float scale = .84f;
    V scout = toe - Stork::toe(phase, dip) * scale;
    push(scout, V{}, V{scale, scale, scale});
    Stork::wader(phase, 0, dip);
    V knot = Stork::lowTie(phase, dip);
    pop();
    path.spray(t);
    // Follow the near ankle back into the wake, across the claw's dry
    // interval and out to the thread which unbuttons the facade.
    V first = path.claw(t - .156f);
    first.y = .023f;
    first.z += .37f;
    cable(knot, first, .028f, .026f, vermilion);
    for (int i = 1; i <= 32; i++) {
        V next = path.claw(t - .156f - .052f * i);
        next.y = .013f;
        next.z += .37f;
        rod(first, next, .019f, vermilion, CLOTH);
        first = next;
    }
}
// Keep the changing floor, the window, the sill and the basin in one space.
// The aerial pullback has to clear the houses and trees at z=110 in both
// directions before it can settle at the level of a paw.
inline void homeward(float t) {
    static constexpr Mark path[] = {
        {123.75f, {85, 8.88f, 21}, {74, .2f, 11.2f}, 46, .017f},
        {124.96f, {53, 11.21f, 18.62f}, {2, 9.34f, 7.92f}, 34, .067f},
        {126.26f, {6.07f, 13.75f, 25.7f}, {-.36f, 11.1f, 5.78f}, 47, -.013f},
        {127.5f, {-10, 9.83f, 24.12f}, {-.7f, 12.8f, 4.98f}, 53, -.065f},
        {128.59f, {-9.61f, 5.41f, 16.68f}, {1, 12.6f, 3}, 46, .016f},
        {130.02f, {-6.24f, 11.11f, 19.8f}, {1, 19.31f, 3}, 41, -.10f},
        {131.52f, {12.9f, 38.6f, 98.61f}, {15, 35.6f, 0}, 53, -.061f},
        {133.11f, {56.46f, 56.3f, 213}, {85, 39.8f, 0}, 44, -.011f},
        {134.61f, {62.7f, 55.9f, 222}, {104, 39.8f, 0}, 41},
        {135.51f, {15, 41.9f, 133}, {56, 32, 0}, 47, .047f},
        {136.34f, {-19.2f, 6.39f, 23.9f}, {13, 5.83f, 5.5f}, 35, .011f},
        {137.29f, {-15.73f, .77f, 14.16f}, {11, 1.18f, 5.95f}, 25},
        {138.78f, {-11.13f, .69f, 12.13f}, {9.68f, 1.15f, 5.95f}, 26},
        {140.33f, {-3.75f, .8f, 10.57f}, {1.32f, 1.31f, 6.62f}, 38, -.018f},
        {142.05f, {.125f, .599f, 8.32f}, {.392f, .322f, 6.84f}, 46, -.007f},
        {143.39f, {.47f, .331f, 7.447f}, {.392f, .225f, 6.876f}, 34, .006f},
        {144.66f, {.423f, .461f, 7.473f}, {.392f, .163f, 6.876f}, 35, .006f},
        {145.52f, {-.34f, .54f, 8.25f}, {.19f, .249f, 7.19f}, 42, -.02f},
        {146.87f, {-1.93f, .331f, 8.267f}, {-.146f, .382f, 7.309f}, 33},
        {150, {-2.202f, .264f, 8.339f}, {.43f, .304f, 7.561f}, 34.38f}};
    travel(path, t);
}
inline void evening(float t) {
    style = 4;
    light(V{-.55f, .48f, -.71f}, 0xffe5aa, 0x105aa7, 0xb2d9ed, .0025f, .94f, .41f);
    relight(smooth(123, 125, t), V{-.671f, .74f, .08f}, 0xffedc6, 0x275a99, 0xb9d8ef, .0024f, .889f,
            .41f);
    relight(smooth(126.33f, 128.84f, t), V{.72f, .281f, .68f}, 0xffdb9d, 0x12579c, 0xbee2e6, .0021f,
            .826f, .387f);
    relight(smooth(129.87f, 132.66f, t), V{.848f, .147f, -1}, 0xffbb68, 0x163967, 0xe78553, .00134f,
            .682f, .29f);
    relight(smooth(134.16f, 136.72f, t), V{.93f, .51f, .38f}, 0xffddac, 0x1859a1, 0xd4dcc4, .00241f,
            .751f, .34f);
    relight(smooth(137, 140.92f, t), V{.777f, .784f, .577f}, 0xffedcd, 0x2167af, 0xb1d0eb, .00155f,
            .793f, .295f);
}
inline void gable(float t) {
    float w = (t - 123.75f) / 3.75f;
    for (int j = 0; j < 16; j++) {
        push(V{0, 3.f * j, 0});
        storey(79 - j, j < 4 ? 0 : j < 9 ? 1 : 2, true, j == 15);
        pop();
    }
    {
        float release = 15.56f * smooth(.05f, .945f, w);
        V end = {7.82f - release, 9.108f, 8.17f};
        V wake = Skim{}.claw(std::min(t, 123.75f) - 1.81f);
        wake.y = .013f;
        wake.z += .37f;
        float retract = smooth(.46f, 1, w);
        cable(end, lerp(wake, end, retract), (.37f + .31f * beat(1)) * (1 - retract), .041f, vermilion);
        V tip = V{-35.f + 14.f * w, 12.15f + 1.72f * w, 11.f + 4.88f * w};
        cable(end, lerp(tip, end, retract), (.61f + .25f * beat(1)) * (1 - retract), .048f, vermilion);
        for (int j = 0; j < 23; j++) {
            float out = smooth(-.12f, .76f, release - j * .696f);
            float x = 7.75f - j * .693f;
            V a = {x, 9.108f, 8.16f};
            if (out >= 1)
                continue;
            V b = {x + .324f, 9.108f + .26f * (1 - out), 7.078f + 1.079f * out};
            rod(a, b, .029f * (1 - out) + .0001f, vermilion, CLOTH);
            rod(b, a + V{.693f, 0, 0}, .027f * (1 - out) + .0001f, vermilion, CLOTH);
        }
    }
}
inline void escorts(float t) {
    float w = (t - 123.75f) / 3.75f, lift = smooth(126.3f, 129.f, t);
    // Keep the entire camera orbit clear, including the close, fast pan.
    for (int j = 0; j < 54; j++) {
        int row = j / 18, slot = j % 18;
        float x = -127.f + 15.f * slot + 4.f * rnd(j + 69) + 21.f * w;
        float z = -19.f - 19.f * row - 3.4f * rnd(j * 51);
        float y = 18.7f + 6.f * row + 6.f * rnd(834 + j);
        escort(V{x, y + lift * 90, z}, j, t, j < 18 ? 1 : 2, .94f);
    }
    // A pair feeds the unwinding thread from beyond the gable.
    escort(V{-35.f + 14.f * w, 12.15f + 1.72f * w + 90 * lift, 11.f + 4.88f * w}, 23, t, 1, .91f, PI);
    escort(V{-53.f + 17.f * w, 16.34f - w + 90 * lift, 6.f + 3.f * w}, 31, t, 1, .97f, PI);
}
inline void runway(float t, bool lensOnly = false) {
    float u = (t - 120.f) / 3.75f;
    if (t < 123.75f) {
        float phase = ScoreMotion::flightPhase(sampleTime);
        V lead = {47 + u * 48.75f, 6.69f + .69f * u + .36f * sinf(phase), 3.9f};
        Skim path;
        V toe = path.claw(t);
        float fall = smooth(.012f, .363f, u), sweep = smooth(.28f, .72f, u),
              rise = smooth(.736f, 1.f, u);
        V close = {-2.97f + 4.05f * sweep, .286f + .186f * sweep, 3.36f - 1.19f * sweep};
        V eye = lerp(lerp(lead + V{-13.29f, -.82f, 13.27f}, toe + close, fall),
                     toe + V{2.68f, .74f, 8.41f}, rise);
        V aim = lerp(lerp(lead + V{-5.17f, -2.48f, 3.35f},
                          toe + V{.86f - 1.17f * sweep, 1.08f - .66f * sweep, .04f}, fall),
                     toe + V{1.79f, .97f, -.51f}, rise);
        float bank = smooth(122.91f, 123.75f, t);
        camera(lerp(eye, V{85, 8.88f, 21}, bank), lerp(aim, V{74, .2f, 11.2f}, bank),
               53 + 13 * sinf(PI * fall) - 9.f * fall + 8 * rise - 6 * bank,
               -.228f + .306f * fall - .145f * sweep + .227f * rise - .143f * bank);
        if (lensOnly)
            return;
        evening(t);
        field(t);
        push(lead, V{.045f * cosf(phase), .005f, .047f * sinf(phase * .5f)});
        Stork::bird(phase, 0);
        pop();
        Stork::flock(lead, t, 1252);
        if (t > 122.38f)
            gable(t);
        scout(t, phase);
    } else {
        homeward(t);
        if (lensOnly)
            return;
        evening(t);
        field(t);
        escorts(t);
        gable(t);
    }
}
inline void sill(float t) {
    V p = {.392f, .04f, 6.876f};
    landing();
    tubeTip(p + V{0, .315f, 0}, 1.1f, false);
    box(p + V{0, -.024f, 0}, V{.74f, .051f, .59f}, 0x847967, CONCRETE);
    push(p);
    Puppet::basin(t);
    pop();
    float dtime = t - ScoreMotion::splash + .2f;
    float gap = std::max(.0f, dtime);
    if (t < ScoreMotion::splash) {
        float dist = .301f - 4.904f * gap * gap;
        droplet(p + V{0, dist, 0}, .013f + .008f * smooth(142.5f, 144.08f, t), 1.15f);
    } else if (t < ScoreMotion::splash + .87f) {
        float phase = t - ScoreMotion::splash;
        ring(p + V{0, .103f, 0}, V{0, 1, 0}, .018f + .235f * phase, .0031f, 0xf4f7ed, CERAMIC);
        if (phase < .2f)
            for (int i = 0; i < 13; i++)
                ball(p + V{phase * .64f * cosf(2.4f * i),
                           .103f + phase * (.2f - phase) * (6 + 6 * rnd(i)),
                           phase * .64f * sinf(2.4f * i)},
                     V{.004f, .009f, .004f}, 0xcbe9ee, DROP);
    }
    {
        float step = std::max(-1.59f, t - ScoreMotion::footfall);
        V cat = Landing::world(Landing::root(step));
        push(cat, V{0, Landing::yaw, 0});
        Puppet::cat(t, step);
        pop();
    }
}
inline void unfold(float t) {
    evening(t);
    homeward(t);
    float a = (t - 127.5f) / 3.75f;
    int count = 16;
    if (t < 129)
        escorts(t);
    field(t);
    if (t >= 131.f) {
        meadow(t);
        for (int j = 0; j < 50; j++) {
            int n = 6631 + j;
            float x = 270 + 27.f * rnd(n), z = -136 + 5.6f * j;
            groveTree(V{x, 0, z}, 7.6f + 12.4f * rnd(n + 81), n, 2);
        }
    }
    if (t >= 128.25f && t < 136.f) {
        for (int j = 0; j < 27; j++) {
            push(V{-13.f, 3.f * j - 81 * (1 - smooth(128.25f, 131, t)), -11.f});
            storey(33 + j, j % 3 == 1 ? 1 : 2, j == 26);
            pop();
        }
        for (int j = 0; j < 27; j++) {
            float x = 11.f + 8.13f * j;
            farmhouse(V{x, 0, 98.f + 11 * rnd(j)}, 1.78f + rnd(j + 31), 134 + j);
            groveTree(V{x + 4.f, 0, 108.4f + 19.f * rnd(j + 5)}, 11.4f + 10.7f * rnd(j + 81), j + 838,
                      1);
        }
    }
    for (int j = 0; j < count; j++) {
        V p = floorPosition(j, t);
        push(p);
        int lod = j < 4 || j > 12 ? 0 : 1;
        storey(79 - j, lod, true, j == count - 1 || t >= 131.25f);
        if (j == 15 && t > 135)
            sill(t);
        if (t < 131.25f) {
            for (int x = -7; x <= 7; x += 2)
                box(V{float(x), -.042f, 0}, V{.21f, .168f, 9.94f}, 0x98775e, CONCRETE);
            for (int i : {-7, -5, 1, 5, 7})
                rod(V{float(i), 0, 4.94f}, V{float(i) + .106f, -2.32f, 4.94f}, .015f, iron);
        }
        if (t > 127.5f && t < 131.25f && j > 0) {
            // Pull the last few stitches free from each opening in succession.
            float peel = smooth(.029f * j, .47f + .029f * j, a);
            float draw = smooth(0, .22f, a);
            if (peel < 1) {
                V peg = {-7.874f + 15.748f * peel, .17f, 6.99f};
                float jump = .12f * beat(2, .12f);
                cable(peg, peg + V{-11.3f, 1.75f * peel, -.27f}, .21f + jump, .028f * draw, vermilion);
                for (int k = 0; k < 11; k++) {
                    float xk = -7.874f + 1.43f * k;
                    if (xk < peg.x)
                        continue;
                    V prev = {xk, .155f, 6.895f};
                    for (int arc = 1; arc <= 7; arc++) {
                        float u = arc / 7.f;
                        V next = {xk + 1.43f * u, .145f + .145f * sinf(PI * u),
                                  6.895f + .168f * sinf(PI * u)};
                        rod(prev, next, .023f * draw, vermilion, CLOTH);
                        prev = next;
                    }
                }
            }
            float x = .18f + 1.3f * sinf(j * 3.45f);
            rod(V{x, 0, 4.17f}, V{x, -.53f, 4.17f}, .016f, rubber);
            ball(V{x, -.56f, 4.17f}, V{.128f, .27f, .128f}, 0xffffc0, GLOW);
            cone(V{x, -.56f, 4.17f}, V{x, -.38f, 4.17f}, .451f, .114f, 0x3f614b, METAL);
        }
        pop();
        if (t >= 129.f) {
            // Each level has a team. Shift forward of the facade by more
            // than a full wingspan; vertical clearance turns into horizontal
            // spacing before descent. Their flight continues after release.
            float fly = std::max(.0f, t - 134.56f);
            float rise = smooth(134.52f, 136.44f, t);
            V wing = {p.x + 9.8f + 4.f * fly + 51.f * (1 - smooth(129, 131.25f, t)),
                      8.f + 5.258f * j + 8.f * fly + 16.f * smooth(133.39f, 135.f, t),
                      17.4f + rise * 4};
            V anchor = escort(wing, j, t, 2, .62f);
            V bridle = p + V{8.09f, 2.08f, 6.24f};
            if (fly < .37f && t > 130.f) {
                float out = 1 - smooth(130, 131.25f, t) + smooth(0, .37f, fly);
                cable(bridle, lerp(anchor, bridle, out), .39f * (1 - out), .053f, vermilion);
            }
            for (int i = 1; i < 4; i++) {
                V off = {4.7f * i + .72f * sinf(j + i + fly), .52f + .72f * i, 13.f * i};
                escort(wing + off, j + i * 9, t, 2, .59f);
            }
        }
        if (t >= 135.f) {
            float hit = t - (136.04f + .158f * (15 - j));
            if (hit > 0 && hit < .67f) {
                for (int i = 0; i < 136; i++) {
                    V m = p + V{(rnd(i + j * 4) - .5f) * 15.6f,
                                hit * (.67f - hit) * (2.14f + 8.1f * rnd(i + j)),
                                6.91f + 4.47f * hit * rnd(i - j)};
                    ball(m, V{.045f, .051f, .049f}, i % 7 ? 0xd8e9df : 0xceaa67, i % 5 ? DROP : GLOW);
                    if (i % 7 == 0)
                        ring(V{m.x, .003f, m.z}, V{0, 1, 0}, .71f * hit, .015f, 0xceecd7, CERAMIC);
                }
            }
        }
    }
}
inline void finale(float t) {
    evening(t);
    homeward(t);

    field(t);
    bool close = t >= 142.45f && t < 144.67f;
    if (!close)
        meadow(t);
    sill(t);
    // Reflected line of trees beyond the end of the row of houses.
    if (!close)
        for (int j = 0; j < 50; j++) {
            int n = 6631 + j;
            float x = 270.f + 27.f * rnd(n), z = -136 + 5.6f * j;
            groveTree(V{x, 0, z}, 7.6f + 12.4f * rnd(n + 81), n, 2);
        }
    for (int i = 0; i < (close ? 1 : 16); i++) {
        push(V{i * 17.25f, 0, 0});
        storey(64 + i, i < 3 ? 0 : 1, true);
        pop();
    }
    float step = t - ScoreMotion::footfall;
    {
        int j = 0;
        for (const auto& contact : Landing::steps) {
            if (contact.h > 0)
                continue;
            j++;
            float age = step - contact.land;
            if (age < 0 || age > 1.72f)
                continue;
            V target = Landing::world(Landing::foot(contact.land, contact.limb));
            target.y = -.0097f;
            for (int k = 0; k < 3; k++) {
                float q = age - k * .079f;
                if (q >= 0)
                    ring(target, V{0, 1, 0}, .19f * q + .024f,
                         .0024f * (1 - smooth(.13f, 1.72f, age)) / (1 + k * .35f),
                         k % 2 ? 0x6f7f75 : 0xcad6c7, CERAMIC);
            }
            for (int k = 0; k < 11; k++) {
                float life = .096f + .128f * rnd(71 * j + k);
                if (age >= life)
                    continue;
                V q = target + V{cosf(2.4f * k) * (.02f + .39f * age), age * (life - age) * 4.9f,
                                 sinf(2.4f * k) * (.02f + .39f * age)};
                ball(q, V{.0027f, .005f, .0027f}, 0xe3f3e9, DROP);
            }
        }
    }
}
inline void scene(float t) {
    now = t;
    style = 0;
    if (t < 22.5f)
        descent(t);
    else if (t < 127.5f)
        runway(t);
    else if (t < 138.75f)
        unfold(t);
    else
        finale(t);
}
} // namespace Block
