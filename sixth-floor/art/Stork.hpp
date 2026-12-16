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
inline void takeoff(float t) {
    float ph = phaseAt(t);
    sun(t);
    flight = 1;
    hinge = .008f + .047f * beat(1);
    if (t < 84.375f) {
        metamorphosis(t);
        return;
    }
    float v = smooth(90, 93.75f, t), w = smooth(93.75f, 95.625f, t);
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
    if (t < 95.625f) {
        if (t < 93.75f) {
            float seconds = Unfurl::clock();
            Unfurl::track(where, seconds);
            push(Unfurl::wall);
            Unfurl::rackWindow();
            Unfurl::fixture(seconds);
            pop();
            if (t < 90)
                Unfurl::bindings(seconds, ph);
        } else
            camera(V{1.15f - w * 1.64f, 11.43f, 5.02f - w}, V{0, 12.87f, -1.3f}, 35);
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
            push(where);
            bird(ph, 0);
            pop();
        }
        if (t >= 93.75f) {
            push(V{w * 11 - 2.65f, 19.07f, 9.65f});
            freeBird(ph, 1);
            pop();
        }
        if (t >= 93.75f)
            light(V{.18f, .335f, .57f}, 0xffd49b, 0x1746ac, 0xa0c2f4, .005f, .96f, .37f);
        for (float side : {-1.f, 1.f}) {
            V x = {side * 2.48f, 0, -.88f};
            rod(x, x + V{0, 18, 0}, .092f, 0x8c704a, METAL);
            for (int k = 0; k < 9; k++)
                ring(x + V{0, k * 2.f + .52f, 0}, V{0, 1, 0}, .097f, .019f, 0x644a35, METAL);
            push(V{side * 2.62f, 14.58f, -.88f}, V{0, 0, 0}, V{.82f, .84f, .78f});
            Block::condenser(1);
            pop();
        }
        if (t < 93.75f)
            for (float i : {-1.f, 1.f}) {
                push(V{21 * i, 0, 12}, V{0, -i * PI * .5f, 0});
                Block::tower(331 + int(i), 2);
                pop();
            }
    } else {
        float a = smooth(95.625f, 99.375f, t);
        float race = .45f * a + .55f * smooth(.05f, .71f, a);
        camera(V{-14.61f + 22.f * race, 23.76f + 11.89f * a, 24.71f - 3.61f * sinf(PI * race)},
               V{18.61f + 5.4f * a, 21.17f + 8.2f * a, -19}, 46 + 4.7f * sinf(PI * race),
               -.123f + .198f * race);
        light(V{.87f, .43f, -.17f}, 0xffd9a4, 0x2449ac, 0xaacdf8, .005f, .98f, .36f);
        for (int i = -2; i < 11; i++)
            for (int j = 0; j < 5; j++) {
                int k = i + j * 13;
                push(V{18.f * i, 0, -j * 29.f - 8});
                Block::tower(k + 60, i < 3 && j < 2 ? 1 : 3);
                pop();
                float f = smooth(.013f * (i + j * 8), .55f + .013f * (i + j * 8), a);
                V p = {i * 18.f + 16 * f, 29.8f + 11 * f + 6 * rnd(k) + .47f * sinf(ph + k),
                       -j * 29.f - 10.f};
                push(p);
                bird(ph + .34f * k, i < 3 && j < 2 ? 1 : 2);
                pop();
            }
        push(V{-6 + 23 * a, 25.8f + 10 * a, 8.64f});
        bird(ph, 0);
        pop();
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
    V at = {47.f + (t - 120) * 13,
            27.9f + 6.1f * u + 3 * sinf(v * PI) - 26.54f * smooth(0, 1, d) + .36f * sinf(p), 7.13f};
    if (t < 103.125f) {
        // A low counter-bank past the rooftop tank, then catch up to the leader.
        float rush = smooth(.03f, .49f, u), coast = smooth(.49f, 1.f, u);
        float arc = sinf(PI * rush);
        camera(at + V{-6.7f + 5.61f * rush - 4.1f * coast, -4.09f + 2.39f * rush + 1.02f * coast,
                      12.55f - 1.93f * arc + .37f * coast},
               at + V{.28f + .61f * arc, -1.19f + .19f * rush, 0}, 42 + 5.57f * arc,
               -.183f + .326f * rush - .158f * coast);
    } else if (t < 110.625f) {
        float q = smooth(0, 1, v);
        q += .082f * sinf(PI * q) * ScoreMotion::melody(sampleTime);
        camera(at + V{-8.f + 16 * q, -.56f + 1.8f * sinf(v * PI), 11 + 12 * sinf(v * PI)},
               at + V{1.5f + 2 * v, -1.8f - 1.55f * sinf(v * PI), 0}, 45 + 1.32f * beat(5, .45f),
               -.07f + .11f * q);

    } else if (t < 116.25f) {
        camera(at + V{4.33f - 5.99f * smooth(0, 1, w), -4.08f + .61f * w, 4.70f + .36f * sinf(w * PI)},
               at + V{.53f, -2.66f, 0}, 31 + 4 * w,
               -.061f + .13f * w + .022f * ScoreMotion::melody(sampleTime));
    } else {
        float plunge = .16f * d + .84f * smooth(.138f, .794f, d);
        camera(at + V{-6.61f + 1.78f * plunge, 4.73f - 4.26f * plunge, 5.11f - 1.73f * plunge},
               at + V{-2.19f - .62f * plunge, -.78f - .31f * plunge, 0},
               48.f + 11.3f * sinf(plunge * PI), .221f - .437f * plunge);
    }
    if (lensOnly)
        return;
    sun(t);
    flight = 1;
    hinge = .009f + .034f * beat(1);
    if (t < 103.125f) {
        light(V{.64f, .39f, -.82f}, 0xffd490, 0x204aae, 0xaad7fa, .0047f, .96f, .40f);
        for (int i = -3; i < 2; i++)
            for (int j = -2; j < 3; j++) {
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
    } else if (t < 110.625f) {
        light(V{.38f, .46f, -.93f}, 0xffdaa1, 0x2449ab, 0xbcdded, .0041f, .98f, .40f);
    } else if (t >= 116.25f) {
        light(V{.24f, .92f, -.31f}, 0xffda93, 0x3567bf, 0xffdfa6, .005f, .99f, .42f);
    }
    Block::field(t);
    flock(at, t, 1252);
    if (t < 116.25f) {
        push(at, V{.045f * cosf(p), .005f, .047f * sinf(p * .5f)});
        bird(p, 0);
        pop();
    } else {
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
    float a = smooth(60, 65.625f, t), b = smooth(65.625f, 69.375f, t), c = smooth(69.375f, 71.25f, t),
          d = smooth(71.25f, 76.875f, t);
    float wind = (t - 60) * 2.3f + .066f * beat(3, .34f);
    light(V{.29f, .91f, .22f}, 0xffdfa2, 0x11214a, 0xb4c5e6, .0066f, .96f, .435f);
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
    if (t < 76.875f) {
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
            frame.shafts[k] = f4(o, radius);
            ball(o, V{radius, .26f, radius}, bone, GLOW);
            ring(o - V{0, .13f, 0}, V{0, 1, 0}, radius * 1.14f, .043f, red, CLOTH);
        }
        if (d > .42f) {
            // A low sun appears through the advancing hem.
            V sunCenter = {-4.f, 44.f, -8.f};
            ball(sunCenter, V{2.4f, 2.4f, 2.4f}, bone, GLOW);
            for (int i = 0; i < 72; i++) {
                float r = i * 2.4f;
                V tip = sunCenter + V{cosf(r), 0, sinf(r)} * (2.49f + 6 * rnd(i));
                cone(sunCenter, tip, .051f, 0, ivory, GLOW);
            }
        }
        if (t < 65.625f)
            camera(V{.68f - 1.43f * a, 1.11f, 11 - 7 * a}, V{0, 9 + 4 * a, -12}, 76, -.016f + .04f * a);
        else if (t < 69.375f) {
            float move = .41f * b + .59f * smooth(0, .81f, b);
            camera(V{-3.5f + 6.07f * move, 1.27f + .34f * b, 4.75f - 2.6f * b}, V{3.56f, 2.53f, -.24f},
                   53 + beat(0), .078f - .141f * b);
        } else if (t < 71.25f) {
            zipper(c, wind);
            camera(V{-1.04f + 1.73f * c, 2.32f + 1.15f * c, 1.35f + c * 1.05f},
                   V{-.99f + c * 1.74f, 2.31f + 1.16f * c, 0}, 44, -.03f);
            return;
        } else
            camera(V{0, 1.75f + 8 * d * d, 9 - 11 * d}, V{-2, 12 + 20 * d, -4}, 68, .08f + .29f * d);
        courtyard(wind, d);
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
                     hole ? bone : (d > .074f ? 0xbf2713 : 0x293762), hole ? GLOW : CLOTH);
                if ((i % 7) == 0)
                    rod(q, cloth(x, z + .72f), .046f, d > .18f ? 0x4a2222 : red, CLOTH);
                if ((j % 7) == 0)
                    rod(q, cloth(x + .72f, z), .046f, d > .18f ? 0x4a2222 : red, CLOTH);
                if ((i % 7) == 0)
                    rod(q + V{0, -.031f, 0}, cloth(x, z + .38f) + V{0, -.031f, 0}, .023f, bone, CLOTH);
            }
    } else
        sheet(t, wind);
}
inline void scene(float t) {
    flight = 1;
    hinge = 0;
    if (t < 82.5f)
        textile(t);
    else if (t < 99.375f)
        takeoff(t);
    else
        fly(t);
}
} // namespace Stork
