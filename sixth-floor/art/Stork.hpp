// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
namespace Stork {
constexpr C bone = 0xfff6e4, ivory = 0xeeeade, quill = 0x201f2c, red = 0xe9310b, blue = 0x152c60;
inline float phaseAt(float t) {
    return ScoreMotion::flightPhase(sampleTime);
}
inline float flight = 1, hinge = 0;
#include "StorkDetail.hpp"
inline void sun(float t) {
    style = 4;
    Block::now = t;
    light(V{.86f, .295f, -.54f}, 0xffe5b1, 0x165caf, 0x91cef2, .0038f, .95f, .42f);
}
// Longitudinal spacing is shared by each column, transverse drift by each row.
// A 17 m by 20 m cell leaves room for the full wingspan during banking.
inline void flock(V anchor, float t, int count) {
    const float phase = phaseAt(t);
    for (int k = 0; k < count; k += 4) {
        F4 dx, dy, dz, rate;
        for (int j = 0; j < 4; j++) {
            int i = k + j, lane = i / 64, slot = i % 64;
            int column = (slot + 1) / 2 * (slot % 2 ? -1 : 1);
            float drift = (rnd(512 + lane) - .5f) * .7f * (t - 110.f);
            dx[j] =
                17.f * column + drift + (rnd(177 + lane) - .5f) * 23.f + 6.5f * (rnd(i + 713) - .5f);
            dy[j] = 6.5f * sinf(.31f * column + lane * .85f) + 13.f * (rnd(i + 441) - .42f);
            dz[j] = -21.f - 20.f * lane - 4.8f * rnd(i + 291);
            rate[j] = rnd(i + 21) * .22f + .87f;
        }
        F4 xs = dx + anchor.x, zs = dz + anchor.z;
        F4 forward = dx * frame.fwd.x + dy * frame.fwd.y + dz * frame.fwd.z +
                     simd_dot(anchor - frame.eye.xyz, frame.fwd.xyz);
        F4 right = dx * frame.right.x + dy * frame.right.y + dz * frame.right.z +
                   simd_dot(anchor - frame.eye.xyz, frame.right.xyz);
        for (int j = 0; j < 4 && k + j < count; j++) {
            if (forward[j] < -10 || fabsf(right[j]) > 24 + forward[j] * frame.eye.w * 1.78f)
                continue;
            float p = phase * rate[j] + float(k + j) * 1.731f;
            // Clear the apartment blocks, tree line and the high backdrop without popping.
            float ridge = smooth(332, 412, std::max(fabsf(xs[j]), fabsf(zs[j])));
            float lower = 27.f + 7.f * rnd(k + j) + 78.f * ridge;
            V v = {xs[j], std::max(lower, anchor.y + dy[j]) + .39f * sinf(p), zs[j]};
            int lod = k < 4 ? 1 : (k < 96 ? 2 : 3);
            push(v, V{.06f * sinf(p * .5f), .085f * sinf(.5f * p), .044f * cosf(.6f * p)});
            bird(p, lod);
            pop();
        }
    }
}
// One foot attachment for both shots at the waterline. Draw the tie in
// leg-local coordinates before converting it to world space for the cable.
inline V tassel(float p) {
    V tie = tiePoint(p), axis = unitV(ankle(1, p) - heel(1, p));
    for (int j = -3; j <= 3; j++)
        ring(tie + axis * (.022f * j), axis, .046f + .004f * cosf(j), .019f, red, CLOTH);
    return xf[level].pt(tie);
}
inline V lowTie(float phase, float dip) {
    push(hipPoint, V{0, 0, dipAngle(1, dip)});
    push(-hipPoint);
    V p = tassel(phase);
    pop();
    pop();
    return p;
}
inline V tether(V at, float p) {
    push(at, V{.045f * cosf(p), .005f, .047f * sinf(p * .5f)});
    bird(p, 0);
    V result = tassel(p);
    pop();
    return result;
}
// The launch courtyard lies west of the water tank on the paddy map.
// Draw that map in balcony coordinates until the aircraft reaches cruise.
constexpr V west = {-238.125f, 0, 0};
inline void roofs() {
    for (int i = -3; i < 2; i++)
        for (int j = -4; j < 3; j++) {
            if (j > 0 && i < 0)
                continue;
            push(V{-223.f + i * 20, 0, j * 26.f - 9});
            Block::tower(i + j + 17, 2);
            pop();
        }
    push(V{-218.2f, 18.16f, 15.87f});
    rod(V{0, 1, 0}, V{0, 6.67f, 0}, 1.37f, 0xa6aaac, METAL);
    for (int i = 0; i < 8; i++)
        ring(V{0, 1.1f + .73f * i, 0}, V{0, 1, 0}, 1.39f, .045f, 0x665b47, METAL);
    for (int i = -1; i <= 1; i++)
        for (int j : {-1, 1})
            rod(V{i * .71f, 0, j * .9f}, V{i * .71f, 1.3f, j * .9f}, .04f, 0x79391a, METAL);
    cone(V{0, 6.67f, 0}, V{0, 7.13f, 0}, 1.47f, .21f, 0xe2d1b0, METAL);
    pop();
}
inline void takeoff(float t) {
    float ph = phaseAt(t);
    sun(t);
    flight = 1;
    hinge = .008f + .047f * beat(1);
    if (t < 84.375f) {
        metamorphosis(t);
        return;
    }
    float v = smooth(90, 93.75f, t);
    // The secondary feathers must clear even the neighbours' drying racks.
    // Leave the mounting sled straight ahead before the bird turns and banks.
    float pull = smooth(90, 92.68f, t);
    V where = Unfurl::perch + V{-v * 3.1f, 7 * v + .07f * sinf(ph) * v, 7.31f * pull + 2.1f * v};
    if (t >= 90.f) {
        // Chipped plaster follows the sunroom out of the wall.
        for (int i = 0; i < 152; i++) {
            float age = t - 90.08f - .43f * rnd(i * 5), x = rnd(i) * 3.48f - 1.74f;
            if (age <= 0 || age > 1.87f)
                continue;
            V q = {x + .5f * age * (rnd(i * 3) - .5f), 11.45f - 4.7f * age * age + age * rnd(i + 2),
                   -.63f + age * (.2f + 2 * rnd(i + 23))};
            float h = .008f + .046f * rnd(i + 8);
            push(q, V{age * i, age * 7, 0});
            box(V{}, V{h, h * .55f, h * .81f}, 0xbdaa85, CONCRETE);
            pop();
        }
    }
    if (t < 93.75f) {
        float seconds = Unfurl::clock();
        Unfurl::track(where, seconds);
        if (t < 90)
            Unfurl::bindings(seconds, ph);
    } else {
        // Hold the exposed brackets just long enough for the bird's shadow
        // to traverse the plaster. Reverse out above the roof in its wake.
        static constexpr Mark depart[] = {
            {93.75f, {2.85f, 17.27f, 28.60f}, {-3.1f, 22.89f, 15.47f}, 45.94f, .103f},
            {94.61f, {3.71f, 14.06f, 17.2f}, {-.4f, 14.14f, 1.6f}, 39, .06f},
            {95.39f, {.46f, 11.7f, 6.47f}, {0, 12.87f, -1.3f}, 35, -.017f},
            {95.87f, {-.85f, 11.92f, 7.14f}, {.17f, 13.15f, -1.3f}, 36, -.042f},
            {97.11f, {-5.26f, 22.85f, 22.34f}, {10.5f, 22.64f, -7}, 53, -.117f},
            {98.34f, {-.67f, 27.55f, 23.69f}, {12.47f, 26.63f, 3.7f}, 49, .021f},
            {99.375f, {10.3f, 23.81f, 19.68f}, {17.28f, 26.71f, 7.13f}, 42, -.183f}};
        travel(depart, t, V{0, (.07f + .29f * smooth(98, 99.375f, t)) * sinf(ph), 0});
        light(V{.18f, .335f, .57f}, 0xffd49b, 0x1746ac, 0xa0c2f4, .005f, .96f, .37f);
        relight(smooth(95.75f, 98.1f, t), V{.64f, .39f, -.82f}, 0xffd490, 0x204aae, 0xaad7fa, .0047f,
                .96f, .40f);
        // The key crosses the wall with the carrier, projecting its wings
        // onto the rectangle of clean plaster left by the sunroom.
        relight(smooth(93.75f, 94.99f, t) * (1 - smooth(95.62f, 96.87f, t)), V{-.12f, .66f, 1},
                0xffd49b, 0x1746ac, 0xa0c2f4, .005f, .96f, .37f);
        float f = sat((t - 93.75f) / 5.625f), rise = smooth(94.2f, 97.5f, t);
        float forward = 5 * f + 15.1f * powf(f, 4.51f);
        where += V{forward, 4.92f * rise + .29f * sinf(ph) * rise, -8.34f * smooth(95.85f, 99.375f, t)};
    }
    push(Unfurl::wall);
    Unfurl::rackWindow();
    Unfurl::fixture(Unfurl::clock());
    pop();
    {
        // Negative space of the departed extension and four exposed mounting bolts.
        box(V{0, 9, -6.01f}, V{15, 18, 9.94f}, 0xb99f87, CONCRETE);
        for (int k = 0; k < 16; k++)
            box(V{0, 1.13f * k, -1.03f}, V{15, .013f, .028f}, 0x59423b);
        box(V{0, 12.9f, -1.015f}, V{3.4f, 3, .086f}, 0xe9d8ac, CONCRETE);
        for (float x : {-1.55f, 1.55f})
            for (float y : {11.6f, 14.21f}) {
                ball(V{x, y, -.966f}, V{.059f, .059f, .017f}, 0x322521);
                ring(V{x, y, -.955f}, V{0, 0, 1}, .061f, .011f, 0x907453, METAL);
                for (int j = 0; j < 7; j++) {
                    V p = {x + .093f * (rnd(j) - .5f), y - .046f, -.96f};
                    cone(p, p - V{0, .065f + .145f * rnd(j * 7), 0}, .0085f, .001f, 0x926238, WOOD);
                }
            }
        for (int i = -1; i <= 1; i++)
            for (int j = 0; j < 6; j++)
                if (i || j < 4) {
                    push(V{5.15f * i, 3.f * j - .6f, 0});
                    Block::balcony(6 + j + i, 1);
                    pop();
                }
        for (int i : {-1, 1}) {
            push(V{17.f * i, 0, -6});
            Block::tower(21 + i, 1);
            pop();
        }
        if (t < 93.75f) {
            // The load detaches from two cantilevered, telescopic brackets.
            float strut = 1 - smooth(90.03f, 91.79f, t);
            if (strut > 0)
                for (float side : {-1.f, 1.f}) {
                    V lo = {1.55f * side, 11.6f, -.935f}, hi = {lo.x, 14.21f, lo.z};
                    V arm = lo + V{0, 0, 6.093f * strut};
                    rod(lo, arm, .067f, 0x895439, METAL);
                    rod(hi, arm, .046f, 0x764537, METAL);
                    for (int i = 1; i < 7; i++)
                        ring(lerp(lo, arm, i / 7.f), V{0, 0, 1}, .076f, .014f, 0xbb8254, METAL);
                    box(arm, V{.32f, .45f, .104f}, 0x564738, METAL);
                }
        }
        float bank = smooth(98.3f, 99.375f, t);
        push(where, V{.045f * cosf(ph), .005f, .047f * sinf(ph * .5f)} * bank);
        bird(ph, 0);
        pop();
        for (float side : {-1.f, 1.f}) {
            V x = {side * 2.48f, 0, -.88f};
            rod(x, x + V{0, 18, 0}, .092f, 0x8c704a, METAL);
            for (int k = 0; k < 9; k++)
                ring(x + V{0, k * 2.f + .52f, 0}, V{0, 1, 0}, .097f, .019f, 0x644a35, METAL);
            push(V{side * 2.62f, 14.58f, -.88f}, V{0, 0, 0}, V{.82f, .84f, .78f});
            Block::condenser(1);
            pop();
        }
    }
    if (t >= 95.625f) {
        push(-west);
        roofs();
        Block::field(t);
        pop();
        flock(where, t, 1252);
    } else {
        for (float i : {-1.f, 1.f}) {
            push(V{21 * i, 0, 12}, V{0, -i * PI * .5f, 0});
            Block::tower(331 + int(i), 2);
            pop();
        }
    }
}
inline void reflection(float t) {
    // Sunrooms fly on both sides of the camera. Only reflected flock members are
    // submitted here, behind the leading pane in reflected camera coordinates.
    float w = sat((t - 110.625f) / 5.625f);
    V at = {47.f + (t - 120) * 13, 34.f + .36f * sinf(phaseAt(t)), 7.13f};
    for (int j = 0; j < 57; j++) {
        // A reflected lane is spaced exactly as a real lane, independent of view.
        float z = -17.f - 18.f * (j / 7);
        V x = {((j + 3) % 7 - 3) * 18.f + (rnd(j + 113) - .5f) * 3.f + w * 6, 6 - 12 * rnd(j + 93), z};
        push(at + x, V{0, .22f, 0}, V{1, 1, -1});
        bird(phaseAt(t) * .97f + j * 1.17f, j < 6 ? 1 : 2);
        pop();
    }
}
inline void fly(float t, bool lensOnly = false) {
    float p = phaseAt(t);
    float u = sat((t - 99.375f) / 3.75f), v = sat((t - 103.125f) / 7.5f),
          w = sat((t - 110.625f) / 5.625f), d = sat((t - 116.25f) / 3.75f);
    float sink = smooth(0, 1, d);
    V at = {47.f + (t - 120) * 13, 27.9f + 6.1f * u + 3 * sinf(v * PI) - 27.31f * sink + .36f * sinf(p),
            7.13f - 3.23f * sink};
    // Track in the lead bird's translating frame. The low point of the orbit
    // faces the windows. Stay outside the feather tips when crossing the wing.
    static constexpr Mark chase[] = {
        {99.375f, {-6.7f, -4.09f, 12.55f}, {.28f, -1.19f, 0}, 42, -.183f},
        {100.43f, {-3.4f, -2.8f, 10.97f}, {.89f, -1.09f, 0}, 47.6f, -.014f},
        {101.31f, {-1.09f, -1.7f, 12.55f}, {.28f, -1, 0}, 42, .143f},
        {103.63f, {-6.12f, -.52f, 13.56f}, {1.4f, -1.69f, 0}, 45, -.07f},
        {106.92f, {-.42f, 1.24f, 23}, {2.5f, -3.35f, 0}, 45, -.015f},
        {109.7f, {6.92f, -.45f, 13.1f}, {3.3f, -1.87f, 0}, 44, .04f},
        {111.64f, {4.04f, -4.08f, 4.81f}, {.53f, -2.66f, 0}, 32, -.061f},
        {114.99f, {-1.2f, -3.6f, 4.94f}, {.53f, -2.66f, 0}, 34, .063f},
        {116.02f, {-3.23f, -2.17f, 6.24f}, {.05f, -2.44f, 0}, 38, .107f},
        {117.36f, {-6.24f, 3.85f, 5.44f}, {-2.19f, -.82f, 0}, 51, .181f},
        {118.52f, {-5.8f, 2.51f, 4.8f}, {-2.7f, -1, 0}, 59, -.059f},
        {120, {-13.29f, -.82f, 13.27f}, {-5.17f, -2.48f, 3.35f}, 53, -.228f}};
    float slide = .082f * sinf(PI * v) * ScoreMotion::melody(sampleTime);
    travel(chase, t + slide, at);
    if (lensOnly)
        return;
    sun(t);
    flight = 1;
    hinge = .009f + .034f * beat(1);
    light(V{.64f, .39f, -.82f}, 0xffd490, 0x204aae, 0xaad7fa, .0047f, .96f, .40f);
    relight(smooth(102, 104.25f, t), V{.38f, .46f, -.93f}, 0xffdaa1, 0x2449ab, 0xbcdded, .0041f, .98f,
            .40f);
    relight(smooth(109, 111.65f, t), V{.86f, .295f, -.54f}, 0xffe5b1, 0x165caf, 0x91cef2, .0038f, .95f,
            .42f);
    relight(smooth(115.37f, 117.35f, t), V{.24f, .92f, -.31f}, 0xffda93, 0x3567bf, 0xffdfa6, .005f,
            .99f, .42f);
    relight(smooth(118.1f, 120, t), V{-.55f, .48f, -.71f}, 0xffe5aa, 0x105aa7, 0xb2d9ed, .0025f, .94f,
            .41f);
    if (t < 105)
        roofs();
    Block::field(t);
    flock(at, t, 1252);
    if (t < 116.25f) {
        push(at, V{.045f * cosf(p), .005f, .047f * sinf(p * .5f)});
        bird(p, 0);
        pop();
    } else {
        if (t > 117.9f)
            Block::scout(t, p);
        V start = tether(at, p);
        V end = at + V{-7, -at.y + .045f, 0};
        Block::cable(start, end, .65f, .037f, red);
        for (int j = 0; j < 14; j++) {
            float q = fmodf(t * 2.17f + j * .38f, 1.f);
            V v = end + V{-1.8f * q, .46f * (1 - q) * q, .27f * sinf(j * 3.f) * q};
            ball(v, V{.038f, .025f, .018f} * (1 - q), bone, DROP);
        }
    }
}
inline void textile(float t) {
    style = 3;
    Block::now = t;
    float c = smooth(69.375f, 71.25f, t), d = smooth(71.25f, 76.875f, t);
    float wind = (t - 60) * 2.3f + .066f * beat(3, .34f);
    auto cloth = [&](float x, float z) {
        float edge = -25.2f + 34 * smooth(.27f, 1, d) + 1.16f * sinf(.38f * x) * d;
        z = mix(edge, 32.4f, (z + 25.2f) / 57.6f);
        float w = 2.3f * sinf(x * .32f + wind * .42f) + 1.73f * cosf(z * .34f - wind * .38f) +
                  .7f * sinf(z * .76f + x * .49f + wind * .8f);
        float lift = 9 * sinf(d * PI);
        w -= .69f * fabsf(sinf(.56f * x) * sinf(.61f * z));
        w -= d * (3.4f * expf(-.22f * (z - edge - 1.8f) * (z - edge - 1.8f)) + .19f * sinf(x * 3.11f));
        return V{x, 21.f + w - lift + 20.f * d * d * d, z};
    };
    V base = {2.162f, -21.726f, -4};
    if (t < 78.7f) {
        push(base, V{0, PI, 0});
        for (int k = 0; k < 9; k++) {
            float x = (k % 3 - 1) * 5.f - 1.73f + .64f * sinf(wind * .43f + k),
                  z = (k / 3 - 1) * 6.f - 4.1f;
            V o = cloth(x, z) - V{0, .08f, 0};
            float radius = (k == 4 ? .47f + 1.5f * d * d : .15f + .25f * rnd(k + 43)) *
                           (1.f + .17f * beat(5, .4f));
            if (d > .58f && k != 4)
                radius *= 1 - smooth(.58f, .91f, d);
            if (radius < .008f)
                continue;
            frame.shafts[k] = f4(xf[level].pt(o), radius);
            ball(o, V{radius, .26f, radius}, bone, GLOW);
            ring(o - V{0, .13f, 0}, V{0, 1, 0}, radius * 1.14f, .043f, red, CLOTH);
        }
        if (d > .42f && d < .99f) {
            // A low sun appears through the advancing hem.
            V sunCenter = {-4.f, 44.f, -8.f};
            float reach = smooth(.42f, .56f, d) * (1 - smooth(.84f, .99f, d));
            ball(sunCenter, V{2.4f, 2.4f, 2.4f} * reach, bone, GLOW);
            for (int i = 0; i < 72; i++) {
                float r = i * 2.4f;
                V tip = sunCenter + V{cosf(r), 0, sinf(r)} * (reach * (2.49f + 6 * rnd(i)));
                cone(sunCenter, tip, .051f, 0, ivory, GLOW);
            }
        }
        // Bring the zip down on the line to the left of the cage. It stays
        // attached while the camera rounds the brass slider and follows it up.
        if (t > 64 && t < 74) {
            float lift = 9 * (1 - smooth(65.7f, 69.25f, t)) + 14 * smooth(71, 74, t);
            push(V{0, lift, 0});
            zipper(c, wind);
            pop();
        }
        courtyard(wind, d);
        float redInk = smooth(.04f, .23f, d);
        C dye = (C(41 + 150 * redInk) << 16) | (C(55 - 16 * redInk) << 8) | C(98 - 79 * redInk);
        for (int i = -45; i < 45; i++)
            for (int j = -45; j < 45; j++) {
                float x = i * .72f, z = j * .72f;
                // A smooth rolling hem rather than clipped rows of triangles.
                if (z < -25.2f)
                    continue;
                bool hole = false;
                V q = cloth(x, z);
                for (auto o : frame.shafts)
                    if (o.w > .75f && simd_distance(q.xz + simd_float2{.36f, .36f}, o.xz) < o.w * .65f)
                        hole = true;
                quad(q, cloth(x + .72f, z), cloth(x + .72f, z + .72f), cloth(x, z + .72f),
                     hole ? bone : dye, hole ? GLOW : CLOTH);
                if ((i % 7) == 0)
                    rod(q, cloth(x, z + .72f), .046f, d > .18f ? 0x4a2222 : red, CLOTH);
                if ((j % 7) == 0)
                    rod(q, cloth(x + .72f, z), .046f, d > .18f ? 0x4a2222 : red, CLOTH);
                if ((i % 7) == 0)
                    rod(q + V{0, -.031f, 0}, cloth(x, z + .38f) + V{0, -.031f, 0}, .023f, bone, CLOTH);
            }
        pop();
    }
    if (t > 72)
        sheet(t, wind);
    if (t < 77.98f) {
        static constexpr Mark climb[] = {
            {60, {.68f, 1.11f, 11}, {0, 9, -12}, 76, -.016f},
            {64.17f, {-.93f, 1.16f, 5.64f}, {.13f, 11.83f, -12}, 73, .024f},
            {66.36f, {-1.02f, 1.3f, 4.62f}, {3.51f, 2.6f, -.24f}, 54, .078f},
            {68.11f, {1.97f, 1.59f, 2.81f}, {3.73f, 2.49f, -.24f}, 51, -.047f},
            {69.31f, {-.776f, 2.23f, 1.83f}, {-.89f, 2.35f, 0}, 44, -.03f},
            {71.08f, {.846f, 3.29f, 2.19f}, {.84f, 3.57f, 0}, 44, -.03f},
            {72.62f, {.44f, 2.49f, 5.35f}, {-.65f, 11, -3.4f}, 67, .128f},
            {74.56f, {-.14f, 6.83f, 1.87f}, {-2.04f, 22, -3.4f}, 68, .23f},
            {75.91f, {-1.23f, 14.53f, -.29f}, {-1.55f, 22, -4}, 58, .08f},
            {77.12f, {-2.67f, 21.19f, -2.05f}, {-.82f, 22, -3.86f}, 38, -.16f},
            {77.98f, {-2.27f, 21.55f, -2.28f}, {-.68f, 22, -3.89f}, 35, -.23f}};
        travel(climb, t);
        V flip = {-1, 1, -1};
        frame.eye.xyz = base + frame.eye.xyz * flip;
        focus = base + focus * flip;
        frame.right.xyz *= flip;
        frame.up.xyz *= flip;
        frame.fwd.xyz *= flip;
    }
    light(V{-.29f, .91f, -.22f}, 0xffdfa2, 0x11214a, 0xb4c5e6, .0066f, .96f, .435f);
    relight(smooth(74, 77.2f, t), V{.24f, .53f, .74f}, 0xfff1cd, 0x0a318e, 0x3761b2, .009f, .95f, .42f);
}
inline void scene(float t) {
    flight = 1;
    hinge = 0;
    if (t < 80.625f)
        textile(t);
    else if (t < 99.375f)
        takeoff(t);
    else
        fly(t);
}
} // namespace Stork
