// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
namespace Block {
inline void enamelSet();
}
namespace Puppet {
inline V v(float a, float b, float c) {
    return V{a, b, c};
}
inline V all(float q) {
    return v(q, q, q);
}
constexpr C vermilion = 0xf32616, brass = 0xe0a855, steel = 0xa39986, iron = 0x231c1f,
            midnight = 0x152444, ivory = 0xffe7bb;
inline void path(V a, V b, V c, float r, C col, int mat, int n = 12, float r2 = -1) {
    if (r2 < 0)
        r2 = r;
    for (int i = 1; i <= n; i++) {
        float u = float(i) / n, f = u - 1.f / n;
        auto p = [&](float w) { return a * ((1 - w) * (1 - w)) + b * (2 * w * (1 - w)) + c * (w * w); };
        cone(p(f), p(u), mix(r, r2, f), mix(r, r2, u), col, mat);
    }
}
inline V disc(float r, float a, float z = 0) {
    return v(cosf(a) * r, sinf(a) * r, z);
}
#include "PuppetDetail.hpp"

// The same cast hub and six spokes are used for the heart and the handwheel.
inline void wheel(float angle, bool ghost) {
    const C body = ghost ? 0x2d2d30 : 0x262324, rim = ghost ? 0x41362e : 0xae8752;
    const V z = v(0, 0, 1);
    push(v(0, 0, 0), v(0, 0, angle));
    ring(v(0, 0, 0), z, .925, .086, body, METAL);
    for (int i : {-1, 1}) {
        ring(v(0, 0, .064 * i), z, .962, .038, steel, METAL);
        ring(v(0, 0, .072 * i), z, .884, .018, rim, METAL);
        ring(v(0, 0, .125 * i), z, .212, .021, rim, METAL);
    }
    for (int i = 0; i < 6; i++) {
        float a = TAU * i / 6;
        V foot = disc(.15, a), tip = disc(.92, a);
        cone(foot, tip, .107, .058, body, METAL);
        V side = disc(1, a + PI * .5);
        for (int k : {-1, 1}) {
            path(foot + side * (k * .126f), disc(.307, a) + side * (k * .079f) + z * .06f,
                 disc(.813, a) + side * (k * .051f) + z * .037f, .012, 0x62524a, METAL, 9, .005);
            for (int m = 0; m < 27; m++) {
                float off = rnd(7 * m + 113) * .6f + .213f;
                V q = disc(off, a, .098 - .059 * (off - .22)) + side * (.047f * k * rnd(m + 75));
                cone(q, q + disc(rnd(m * 7) * .067f, a), .0013, .00035, m % 4 ? 0x746657 : 0x242023,
                     METAL);
            }
        }
        cone(disc(.72, a), tip, .065, .138, body, METAL);
        rod(foot + z * .106f, tip + z * .058f, .005, rim, METAL);
        ball(disc(.912, a, .088), all(.025), brass, METAL);
    }
    rod(z * -.12f, z * .12f, .242, body, METAL);
    cone(z * .116f, z * .195f, .219, .183, 0x3d3934, METAL);
    rod(z * .15f, z * .292f, .124, body, METAL);
    rod(z * .267f, z * .295f, .138, rim, METAL);
    rod(z * .290f, z * .314f, .07, 0x756a54, METAL);
    box(z * .315f, v(.117, .017, .006), 0x222020);
    for (int i = 0; i < 5; i++)
        ring(z * (.18f + .018f * i), z, .128, .009, vermilion, CLOTH);
    for (int j = 0; j < 9; j++)
        ring(z * (.291f + .0002f * j), z, .078f + .007 * j, .0037, j % 3 ? 0x49362a : 0xa8804e, METAL);
    for (float r : {.083f, .103f, .127f})
        ring(z * .296f, z, r, .0018, 0xd0a863, METAL);
    for (int i = 0; i < 60; i++) {
        float a = i * TAU / 60;
        rod(disc(.139, a, .272), disc(.139, a, .292), .0032, i % 4 ? 0x65533a : 0xa08058, METAL);
    }
    if (ghost)
        for (int i = 0; i < 96; i++) {
            float a = i * TAU / 96;
            rod(disc(.935, a, .087), disc(.96, a, .091), .0021, 0x71645b, METAL);
        }
    pop();
}
inline void radiograph(float t) {
    style = 1;
    Carp::Body body(t, 1, true);
    float w = smooth(24.375, 26.48, t), orbit = smooth(30.35, 33.75, t), macro = smooth(33.9, 37.24, t);
    float kick = beat(0, .2f), swim = body.phase;
    light(v(-.25, .5, .45), 0xc9d5e4, 0x01060b, 0x03090f, .019, .91, .37);
    auto axis = [&](float x) {
        auto a = Carp::station(x);
        return body.pixel(x, mix(a.back, a.belly, .42f), 0);
    };
    const C bone = 0xa3bfce, fin = 0x455d6c;
    V center = axis(1115) + v(0, -.042, .024);
    float radius = .19 + .008 * kick;
    body.surface();
    if (t > 26.75f) {
        // Vertebrae follow the same centreline as the skin and narrow toward the tail.
        for (int i = 0; i < 43; i++) {
            float x = 349 + i * 28.3f;
            float weight = .4 + .58 * smooth(312, 1100, x);
            V a = axis(x), b = axis(x + 26);
            cone(a, b, .012 * weight, .014 * weight, bone, XRAY);
            ball(a, v(.006, .018, .018) * weight, 0x7198ac, XRAY);
            for (int j : {-1, 1}) {
                float sign = j;
                V tip = body.at(x - 47, 1.45f * sign);
                path(a, lerp(a, tip, .63) + v(.036, 0, .008), tip, .0031 * weight, 0x537f96, XRAY, 7,
                     .00064);
            }
            if (x > 615 && x < 1470)
                for (float side : {-1.f, 1.f}) {
                    float peel = (side > 0 ? smooth(29.6f, 33.6f, t) : 0) *
                                 (1 - smooth(66, 226, fabsf(x - 1115)));
                    V last = lerp(a, body.at(x, 1.21), peel);
                    for (int k = 1; k <= 14; k++) {
                        float q = k / 14.f;
                        float theta = .25f - 1.68f * q;
                        float atX = x - 77 * sinf(q * 2.35);
                        auto station = Carp::station(atX);
                        float r = (station.belly - station.back) * .5;
                        V p = body.pixel(atX, station.back + r - r * .916f * sinf(theta),
                                         .86f * side * station.thick * cosf(theta) * smooth(0, .46, q));
                        p = lerp(p, body.at(x - 64 * q, 1.23f - .31f * q), peel);
                        cone(last, p, .0043 - .0026 * q, .0041 - .0026 * q,
                             side < 0 ? 0x476779 : 0x88afc5, XRAY);
                        last = p;
                    }
                }
        }
        // Oral arch, branchiostegal rays and skull plates remain visible in the scan.
        for (float s : {-1, 1}) {
            V eye = body.pixel(1739, 384, s * 47);
            ball(eye, v(.041, .041, .034), 0x07111b, MATTE);
            ring(eye + v(0, 0, s * .019), v(0, 0, 1), .047, .0036, 0xadcdd8, XRAY);
            ball(eye + v(.011, .009, s * .033), all(.004), 0xd8efff, GLOW);
            for (int j = 0; j < 6; j++) {
                float d = j * 12;
                path(body.pixel(1570 + d, 295 + d * .33, s * 28), body.pixel(1428 + d, 400, s * 119),
                     body.pixel(1640 + d, 496 - d * .08, s * 27), .0033, 0x76a3b7, XRAY, 22, .001);
            }
            path(body.pixel(1557, 277, 0), body.pixel(1762, 317, s * 26), body.pixel(1856, 417, s * 9),
                 .006, 0x89a3ba, XRAY);
            path(body.pixel(1599, 471, s * 34), body.pixel(1668, 531, s * 30),
                 body.pixel(1863, 428, s * 8), .005, bone, XRAY);
        }
        push(center, v(0, -.12 + .075 * sinf(swim), 0), all(radius));
        wheel(ScoreMotion::wheelPhase(sampleTime), true);
        pop();
        V hub = center + v(-.011, 0, .045);
        if (t > 27.75f)
            path(hub, hub + v(-.31, .146, .19), v(-.82, -.038, .23 + .05 * cosf(swim)), .0038, 0xff3518,
                 GLOW, 38);
        if (t > 27.75f)
            path(v(-.82, -.038, .23 + .05 * cosf(swim)), v(-1.4, -.26, .54), v(-4, .16, .78), .0034,
                 0xe31f0e, CLOTH, 32);
    }
    for (int i = 0; i < 730; i++) {
        float q = .00065 + .0032 * powf(rnd(i + 351), 4);
        ball(v(5 * rnd(i * 5) - 2.65, 2.85 * fmodf(rnd(i * 5 + 3) + .04 * t, 1) - 1.46,
               3.5 * rnd(i * 5 + 1) - 2.38),
             all(q), i % 9 ? fin : bone, XRAY);
    }
    V e = lerp(v(1.32, .115, 1.52), v(.041, .066, 3.46), w);
    V look = lerp(v(.802, .003, 0), v(-.018, 0, 0), w);
    float drift = sin(PI * smooth(27.1f, 33.75f, t));
    e += v(.85, .32, -.048) * drift;
    e = lerp(e, center + v(.57, .072, .628), orbit);
    look = lerp(look, center, orbit);
    e = lerp(e, center + v(.15, .034, .281), macro);
    look = lerp(look, center, macro);
    // Both sets share the same hub, spindle angle and optical axis. Approach
    // in wheel units so the screw fills the same pixels at either scale.
    float join = smooth(35.15f, 37.5f, t);
    float yaw = -.12f + .075f * sinf(swim);
    V normal = v(sinf(yaw), 0, cosf(yaw));
    camera(lerp(e, center + normal * (.47f * radius), join),
           lerp(look, center + normal * (.31f * radius), join), mix(34 + .43f * kick, 32, join),
           mix(-.043 + .11 * w - .17 * orbit + .035 * macro, 0, join));
}

constexpr float Bed = .774f, Needle = -.179f;
inline V axle() {
    return v(.262, .972, 0);
}
inline void spool(V p, C c, float s = 1) {
    push(p, v(0, 0, 0), all(s));
    rod(v(0, .002, 0), v(0, .084, 0), .019, c, CLOTH);
    for (int i = 0; i < 47; i++)
        ring(v(0, .005 + i * .0016, 0), v(.061 * sinf(i * 2.f), 1, .044 * cosf(float(i))),
             .019 + .001 * rnd(i), .00121, c == vermilion && i % 5 == 1 ? 0xa51813 : c, CLOTH);
    for (int i : {0, 1})
        ring(v(0, .002 + .081 * i, 0), v(0, 1, 0), .0246, .00147, brass, METAL);
    for (float j : {.003f, .082f})
        rod(v(0, j - .003, 0), v(0, j + .003, 0), .025, ivory, WOOD);
    rod(v(0, .085, 0), v(0, .086, 0), .006, 0x351b12, METAL);
    pop();
}
inline void room(float t) {
    // Timber floor, jade wainscot and high plaster. Light through open shutters.
    for (int i = -9; i < 11; i++)
        box(v(0, -.024, i * .173), v(4.2, .048, .171), i % 3 ? 0xb17a53 : 0xa66c41, WOOD);
    box(v(0, 1.36, -1.13), v(3.8, 2.8, .05), 0x536e61, CONCRETE);
    box(v(1.46, 1.36, 0), v(.05, 2.8, 3), 0x597966, CONCRETE);
    box(v(0, .341, -1.086), v(3.31, .682, .047), 0x37574b, WOOD);
    box(v(0, .686, -1.05), v(3.37, .048, .091), 0xab855a, WOOD);
    for (int i = -11; i < 11; i++)
        box(v(.14 * i, .35, -1.059), v(.009, .67, .009), 0x5d7959, WOOD);
    box(v(-1.04, .075, 0), v(.065, .15, 3), 0x527561, WOOD);
    box(v(-1.04, 1.3, -.994), v(.065, 1.2, .27), 0x7a8561, CONCRETE);
    box(v(-1.01, .707, 0), v(.19, .051, 2.29), 0xe9c691, WOOD);
    for (int j = -2; j <= 3; j++)
        box(v(-1.04, 1.44, .42 * j), v(.045, 1.47, .028), 0xf4d7ae, WOOD);
    for (int j = 0; j < 13; j++) {
        push(v(-1.022, 1.796 - .065 * j, .1), v(0, 0, -.39));
        box(v(0, 0, 0), v(.062, .013, 2.06), 0xd3b890, WOOD);
        pop();
    }
    for (float z : {-.609f, -.214f, .205f, .63f})
        rod(v(-.99, .993, z), v(-.99, 2, z), .00195, 0x784832, CLOTH);
    // A hand-torn peony calendar hangs between window and china shelf.
    box(v(-.595, 1.157, -1.09), v(.315, .488, .009), 0xffdfac, PAPER);
    rod(v(-.772, 1.399, -1.08), v(-.417, 1.399, -1.08), .009, 0x784832, WOOD);
    for (int y = 0; y < 5; y++)
        for (int j = 0; j < 7; j++) {
            V p = v(-.716 + .04 * j, 1.054 - .027 * y, -1.083);
            C c = j == 0 || j == 6 ? 0xb32416 : 0x544636;
            box(p, v(.006, .012, .002), c, PAPER);
            box(p + v(.008, 0, 0), v(.004, .011, .002), c, PAPER);
        }
    for (int i = 0; i < 13; i++) {
        V p = v(-.681 + .164 * rnd(5 * i), 1.119 + .21 * rnd(5 * i + 1), -1.082 + .00034 * i);
        rod(v(-.589, 1.078, -1.084), p, .0025, 0x395135);
        for (int j = 0; j < 7; j++)
            ball(p + disc(.021, j * TAU / 7), v(.017, .018, .002), i % 3 ? 0x526746 : 0xb73026, PAPER);
        ball(p + v(0, 0, .002), v(.015, .015, .002), i % 3 ? 0x304c37 : brass, PAPER);
    }
    for (int i = 0; i < 4; i++) {
        float a = .3 * i - .84;
        box(v(-2.85, 1, a), v(.048, 1.5, .25), 0xd9d6c0, CONCRETE);
        for (int j = 1; j < 6; j++)
            box(v(-2.819, j * .282, a), v(.02, .169, .191), 0x9fbcd5, GLASS);
    }
    // Shelf and spines.
    for (int row = 0; row < 2; row++) {
        float y = .928 + .396 * row;
        box(v(.26, y, -.96), v(1.4, .038, .265), 0x8e643b, WOOD);
        for (int i = 5; i < 18; i++) {
            float h = .14 + .168 * rnd(i + row * 100), x = -.39 + i * .068;
            C book[] = {0x934834, 0xc4a77e, 0x315047, 0xba6a42, 0x704236, 0x35516c};
            box(v(x, y + .019 + h / 2, -.957), v(.065, h, .219), book[(i + row) % 6], PAPER);
            for (float k : {.18, .25, .76})
                box(v(x, y + .019 + h * k, -.846), v(.051, .006, .004), 0xe6c18b);
        }
    }
    // Old radio and a vase.
    box(v(.749, .352, -.741), v(.664, .704, .463), 0x915b34, WOOD);
    for (int j = 0; j < 3; j++) {
        box(v(.749, .16 + .207 * j, -.498), v(.629, .19, .031), 0x9f7144, WOOD);
        ball(v(.749, .16 + .207 * j, -.462), all(.025), brass, METAL);
    }
    box(v(.843, .809, -.679), v(.364, .217, .239), 0x5a3125, WOOD);
    box(v(.803, .809, -.553), v(.226, .166, .025), 0xdcb687, CLOTH);
    for (int j = 0; j < 10; j++)
        box(v(.7 + .023 * j, .81, -.536), v(.007, .17, .01), 0x723a1d, WOOD);
    for (float h : {.766, .857})
        rod(v(.967, h, -.542), v(.967, h, -.517), .031, iron, METAL);
    rod(v(.711, .908, -.707), v(.487, 1.352, -.707), .004, steel, METAL);
    ball(v(-.949, .826, -.42), v(.087, .113, .087), 0xf2d8a1, CERAMIC);
    for (int i = 0; i < 14; i++) {
        V p = v(-.954 + .21 * rnd(i), 1.14 + .22 * rnd(i + 16), -.55 + .26 * rnd(i + 32));
        rod(v(-.948, .9, -.42), p, .002, 0x405835);
        for (int k = 0; k < 6; k++) {
            push(p, v(0, .16 * i, k * TAU / 6));
            ball(v(0, .022, 0), v(.017, .023, .009), i % 3 ? 0xffe299 : 0xcb422e, CLAY);
            pop();
        }
        ball(p, all(.012), 0xc56c31, CLAY);
        for (int j : {-1, 1}) {
            push(lerp(v(-.948, .9, -.42), p, .55f), v(.02, i * .7, j * .9));
            ball(v(0, .041, 0), v(.017, .052, .005), 0x46682f, LEAF);
            pop();
        }
    }
    for (int i = 0; i < 445; i++) {
        float r = .0006 + .0013 * rnd(4 * i);
        ball(v(rnd(i * 4 + 1) * 1.65 - .96 + .03 * sinf(t + i),
               rnd(i * 4 + 2) * 1.53 + .045 * cosf(i + t), rnd(4 * i + 3) * 1.23 - .84),
             all(r), 0xf4d29a, i % 5 ? MATTE : GLOW);
    }
}
inline void table(float t, float a) {
    const V x = v(1, 0, 0);
    C frame = 0x3c322c;
    // Oak top is cut into three pieces around the drive slot.
    box(v(-.169, .718, 0), v(.81, .064, .586), 0x88522d, WOOD);
    box(v(.431, .718, 0), v(.285, .064, .586), 0x905932, WOOD);
    for (int s : {-1, 1}) {
        box(v(.262, .718, s * .233), v(.055, .064, .12), 0xaa7346, WOOD);
        box(v(-.176, .712, s * .291), v(.797, .018, .012), 0xd09a63, WOOD);
        float l = s * .372f;
        for (int k : {-1, 1}) {
            rod(v(l, .046, k * .201), v(l, .664, k * .113), .021, frame, METAL);
            ball(v(l, .042, k * .201), all(.042), frame, METAL);
            box(v(l, .671, k * .134), v(.104, .035, .145), frame, METAL);
            rod(v(l, .235, 0), v(l, .449, k * .135), .014, frame, METAL);
            for (int j = 0; j < 2; j++)
                ring(v(l, .565 - .334 * j, k * .079), x, .061 + j * .013, .012, frame, METAL);
        }
        rod(v(l, .066, -.222), v(l, .066, .222), .022, frame, METAL);
        ring(v(l, .391, 0), x, .129, .013, frame, METAL);
    }
    rod(v(-.378, .136, 0), v(.378, .136, 0), .018, frame, METAL);
    rod(v(-.372, .546, -.271), v(.372, .546, -.271), .017, frame, METAL);
    for (int s : {-1, 1})
        rod(v(0, .136, -.269), v(.372 * s, .546, -.271), .012, frame, METAL);
    push(v(.262, .39, 0), v(0, PI * .5, 0), all(.211));
    wheel(a * .44, false);
    pop();
    for (int s : {-1, 1}) {
        rod(v(.262, .439, s * .201), v(.262, .988, s * .089), .0055, 0x9f4321, WOOD);
        ball(v(.262, .738, s * .14), all(.009), brass, METAL);
    }
    float phase = ScoreMotion::pedalPhase(sampleTime);
    float pitch = -.175 * sinf(phase);
    push(v(0, .129, 0), v(pitch, 0, 0));
    box(v(0, -.012, -.045), v(.424, .024, .397), frame, METAL);
    for (int i = 0; i < 7; i++) {
        float x = -.184 + i * .06;
        ring(v(x, .002, .053), v(0, 1, 0), .028, .0031, brass, METAL);
        for (int k = 0; k < 5; k++) {
            float a = k * TAU / 5;
            rod(v(x, .004, .053), v(x + .027 * cosf(a), .004, .053 + .027 * sinf(a)), .0024, brass,
                METAL);
        }
    }
    for (int i = -10; i <= 10; i++)
        rod(v(.019 * i, .002, -.143), v(.019 * i, .002, .016), .0046, 0x76634d, METAL);
    for (int i = -5; i < 5; i++) {
        float x = i * .039;
        path(v(x, .004, .093), v(x + .027, .011, .137), v(x + .042, .004, .093), .004, 0x847054, METAL,
             9);
        ball(v(x + .021, .006, .128), all(.0058), brass, METAL);
    }
    for (int s : {-1, 1})
        rod(v(-.209, .001, s * .14), v(.209, .001, s * .14), .009, brass, METAL);
    pop();
    rod(v(.202, .131 - .13 * sinf(pitch), .133 * cosf(pitch)),
        v(.212, .391 + .084 * sinf(a * .44), .084 * cosf(a * .44)), .0087, steel, METAL);
    push(v(-.043, .129, -.046), v(0, -1.21, 0), all(.91));
    cat(timeSec, 0);
    pop();
    // Thread and accessories.
    spool(v(-.457, .75, -.082), vermilion, 1.55);
    spool(v(-.374, .75, -.108), 0xecc896, 1.12);
    spool(v(.493, .75, -.153), 0x3f6760, 1.4);
    push(v(-.747, 0, -.067));
    ball(v(.376, .785, .139), v(.064, .036, .046), 0x91252a, CLOTH);
    for (int i = 0; i < 11; i++) {
        V q = v(.339 + .072 * rnd(i + 103), .83 + .037 * rnd(i * 13), .115 + .048 * rnd(i * 7 + 39));
        rod(v(.376, .779, .139), q, .0008, steel, METAL);
        ball(q, all(.0039), i % 3 ? ivory : vermilion, CERAMIC);
    }
    for (int i = 0; i < 12; i++) {
        float phi = i * TAU / 12;
        auto p = [&](float f) {
            return v(.376 + .064 * cosf(f) * cosf(phi), .781 + .038 * sinf(f),
                     .139 + .047 * cosf(f) * sinf(phi));
        };
        for (int m = 0; m < 12; m++)
            rod(p(m * .14), p((m + 1) * .14), .0013, 0xe7b765, CLOTH);
    }
    pop();
    for (int i = 0; i < 184; i++) {
        float x = rnd(5 * i + 90) * 1.06 - .54f, y = rnd(i * 13) * .58 - .29;
        if (fabsf(x - .262f) > .034f)
            cone(v(x, .75024, y), v(x + .025 * rnd(i), .7502, y + .00091), .00052, .0002,
                 i % 3 ? 0x64381c : 0xd2a46a, WOOD);
    }
    for (float j : {.693f, .733f, .747f}) {
        rod(v(-.572, j, .292), v(.572, j, .292), .0037, 0xdba270, WOOD);
        rod(v(.572, j, .292), v(.572, j, -.292), .0037, 0xdba270, WOOD);
    }
    // Tailor's scissors.
    for (int s : {-1, 1}) {
        V a = v(.226, .756, .226 + s * .018), b = v(.063, .756, .226 - s * .014);
        ring(a, v(0, 1, 0), .019, .004, brass, METAL);
        cone(a, b, .0054, .0005, steel, METAL);
    }
}
// The lacquerwork follows the curvature of the cast arm. Gold thread is
// laid around the peonies, with an alternating chain of fan leaves.
inline void gilded(V p, float r, float turn) {
    push(p, v(0, 0, turn), all(r));
    for (int row = 0; row < 2; row++) {
        int petals = row ? 6 : 9;
        float reach = row ? .51 : 1;
        for (int i = 0; i < petals; i++) {
            float a = TAU * i / petals + row * .49;
            V axis = disc(reach, a), side = disc(.34 * reach, a + PI * .5);
            grid(7, 6, [&](float t, float u, int k) {
                float q = t * 2 - 1;
                V pos = axis * (.18f + .83f * u - .07f * u * q * q) + side * (q * sinf(2.26f * u));
                pos.z = .061f * row + .049f * u + .019f * q * q;
                V c = paint(row ? 0xb74d20 : 0xb46623, row ? 0xffc33f : 0xffdf8b,
                            .15 + u * .82 + .19 * q);
                return point(pos, v(.26 * q, .23 * u, 1), c, METAL);
            });
            path(axis * .23f + v(0, 0, .062 * row + .016),
                 axis * .73f + side * .17f + v(0, 0, .067 * row + .049),
                 axis * .93f + v(0, 0, .069 * row + .058), .024, 0xffebae, METAL, 5, .005);
        }
    }
    for (int i = -1; i < 10; i++)
        ball(disc(i < 0 ? 0 : .105, i * TAU / 10, .126), all(.053), i % 2 ? 0xf9c343 : 0x952d0d, METAL);
    pop();
}
inline void arabesque() {
    auto vine = [&](bool base, float h) {
        auto mark = [&](float k, float dy = 0) {
            float wav = .009 * sinf(23 * k) + .003 * sinf(51 * k) + h + dy;
            if (!base)
                return v(.118 - .225 * k, .966 + .004 * k + wav,
                         .0655 - .0172 * k - .52 * wav * wav / .058);
            float y = .803 + .143 * k;
            return v(.15 + wav, y, .050 + .012 * powf(fabsf(2 * k - 1), 2.35f) - .5 * wav * wav / .054);
        };
        for (int i = 0; i < 95; i++) {
            float k = i / 95.f;
            rod(mark(k), mark(k + 1 / 95.f), .00088, 0xd58d34, METAL);
            if (i % 4 == 0)
                ball(mark(k, -.003), all(.0011), 0xffdb80, METAL);
            if (i % 6)
                continue;
            float sign = i % 12 ? 1 : -1;
            V root = mark(k), tip = mark(k + .041, .009 * sign), mid = lerp(root, tip, .57f);
            V side = base ? v(.003, 0, 0) : v(0, .003, 0);
            for (int j : {-1, 1})
                tri(root, mid + side * (j * 1.05f) + v(0, 0, .0009), tip, j == 1 ? 0xfed274 : 0xc48535,
                    METAL);
        }
    };
    vine(false, -.013);
    vine(false, .014);
    vine(true, -.011);
    vine(true, .013);
    gilded(v(.132, .968, .068), .023, .2);
    gilded(v(.156, .833, .056), .018, .46);
    for (int i = 0; i < 5; i++)
        gilded(v(.089 - .042 * i, .969 + .003 * sin(i * 1.4), .0635 - .0032 * i), .008 + .003 * rnd(i),
               i);
    for (int j = 0; j < 3; j++)
        gilded(v(.155, .871 + .023 * j, .05 + .004 * j), .007, j * .86);
    for (int j : {-1, 1}) {
        for (int i = 0; i < 42; i++) {
            V p = v(-.227 + i * .0108, .7749, .092 * j);
            ball(p, v(.0045, .0004, .0029), i % 2 ? 0xc18d43 : 0xf7d37c, METAL);
        }
        for (int k = 0; k < 2; k++) {
            V p = v(.148 + j * .053, .97, 0);
            ring(p + v(.004 * k, 0, 0), v(1, 0, 0), .069 - .005 * k, .0016, brass, METAL);
        }
    }
}

inline void machine(float t, float a) {
    const C coat = 0x10151a;
    // Baseplate, two very fine bands of brass and the turned upright.
    box(v(.004, .762, 0), v(.497, .024, .218), coat, METAL);
    for (int s : {-1, 1}) {
        for (int j : {0, 1})
            box(v(0, .774, s * (.101 - .004 * j)), v(.476, .001, .0015), brass, METAL);
        box(v(.24 * s, .774, 0), v(.0015, .0015, .203), brass, METAL);
    }
    constexpr float lathe[][2] = {{0, .082},    {.008, .082}, {.01, .077},  {.014, .078}, {.021, .068},
                                  {.035, .059}, {.078, .048}, {.114, .048}, {.146, .055}, {.162, .064},
                                  {.193, .064}, {.206, .058}, {.211, .05},  {.212, .045}};
    for (int j = 1; j < 14; j++)
        cone(v(.15, Bed + lathe[j - 1][0], 0), v(.15, Bed + lathe[j][0], 0), lathe[j - 1][1],
             lathe[j][1], j == 2 || j == 4 || j == 12 ? brass : coat, METAL);
    // Cast arch.
    ball(v(.15, .966, 0), v(.072, .068, .067), coat, METAL);
    cone(v(.15, .966, 0), v(-.153, .972, 0), .064, .041, coat, METAL);
    cone(v(-.091, .97, 0), v(-.178, .972, 0), .043, .055, coat, METAL);
    arabesque();

    cone(v(-.177, .87, 0), v(-.177, 1.009, 0), .038, .056, coat, METAL);
    for (float yy : {.874f, .883f, 1.009f, 1.013f})
        ring(v(-.177, yy, 0), v(0, 1, 0), yy > .9 ? .052 : .038, .0024, brass, METAL);
    ball(v(-.177, 1.01, 0), v(.055, .017, .055), coat, METAL);
    // Polished nickel face plate and take-up arm.
    for (int i = 0; i < 17; i++) {
        float a = -.44 + .074 * i;
        V n = v(-cosf(a), 0, sinf(a));
        rod(v(-.177, .888, 0) + n * .041f, v(-.177, 1.004, 0) + n * .0553f, .0016,
            i % 2 ? 0x9a733b : 0x746453, METAL);
    }
    for (float y : {.905f, .96f, .991f}) {
        V p = v(-.18, y, .049);
        rod(p, p + v(0, 0, .009), .008, steel, METAL);
        ring(p + v(0, 0, .008), v(0, 0, 1), .007, .0013, brass, METAL);
        box(p + v(0, 0, .01), v(.008, .0019, .001), iron, METAL);
    }
    V arm = v(-.159, .995 + .018 * cosf(a), .072);
    rod(v(-.15, .975, .002), arm, .003, brass, METAL);
    ring(arm, v(0, 0, 1), .005, .0013, steel, METAL);
    for (float y : {1.031f, 1.039f, 1.044f}) {
        rod(v(-.177, .995, 0), v(-.177, y, 0), .005, steel, METAL);
        ring(v(-.177, y, 0), v(0, 1, 0), .011, .002, brass, METAL);
    }
    // The tensioner, knurled dials, drive shaft and rotating crank.
    rod(v(-.17, .946, .03), v(-.17, .946, .081), .009, brass, METAL);
    for (int i = 0; i < 3; i++)
        rod(v(-.17, .946, .059 + .007 * i), v(-.17, .946, .063 + .007 * i), .02 - .003 * i, steel,
            METAL);
    for (int i = 0; i < 16; i++) {
        V q = v(-.17, .946, .071) + disc(.015, i * TAU / 16);
        rod(q, q + v(0, 0, .008), .0013, brass, METAL);
    }
    rod(v(.174, .972, 0), axle(), .031, iron, METAL);
    push(axle(), v(0, PI * .5, 0), all(.096));
    wheel(a, false);
    pop();
    V crank = v(.313, .972 + .068 * sinf(a), -.068 * cosf(a));
    rod(crank - v(.052, 0, 0), crank, .008, brass, METAL);
    ball(crank, all(.010), 0x431e14, WOOD);
    rod(v(.119, 1.009, 0), v(.119, 1.124, 0), .0038, steel, METAL);
    spool(v(.119, 1.03, 0), vermilion);
    V guide = v(-.09, 1.025, .034);
    rod(v(-.091, .973, .021), guide, .0019, brass, METAL);
    ring(guide, v(0, 0, 1), .005, .0015, brass, METAL);
    path(v(.119, 1.078, .022), v(-.028, 1.039, .027), guide, .00143, vermilion, CLOTH);
    rod(guide, arm, .0013, vermilion, CLOTH);
    rod(arm, v(-.17, .952, .075), .0013, vermilion, CLOTH);
}

// Tripled yarn. Each strand is wound around the same curved core, with
// dark fibre valleys and a thin discontinuous catchlight on the crown.
template <class F> inline void yarn(F center, float width, int steps, float turns) {
    V ref = v(0, 0, 1);
    for (int strand = 0; strand < 3; strand++) {
        grid(7, steps, [&](float u, float t, int k) {
            V p = center(t);
            V axis = unitV(center(t + .0001f) - center(t - .0001f));
            V across = unitV(simd_cross(ref, axis));
            V up = simd_cross(axis, across);
            float a = TAU * (turns * t + strand / 3.f);
            V off = across * cosf(a) + up * sinf(a);
            V n = across * cosf(a + u * TAU) + up * sinf(a + u * TAU);
            V c = paint(0x870a06, 0xfe381b, .25 + .49 * cosf(u * TAU) + .28 * rnd(k + 127));
            if (u < .06)
                c = rgb(strand == 1 ? 0xee3019 : 0xff6639);
            return point(p + (off * .53f + n * .625f) * width, n, c, CLOTH);
        });
    }
}
// All fabric marks and rails share the same height field as the cloth. The seam
// advances one tooth at a time during each upstroke, never under a lowered needle.
inline void embroidery(float t, float a) {
    float q = ScoreMotion::needlePosition(sampleTime);
    float feed = (floorf(q) + smooth(.21f, .49f, q - floorf(q))) * .0035f;
    float color = smooth(49, 51, t);
    bool close = t >= 47.35, macro = t >= 48.16;
    float accent = beat(0, .17) * .5f + beat(2, .082) * .5f;
    auto loc = [&](float x, float z, float h = 0) {
        float y = .006 * smooth(.02, .18, fabsf(x)) * (.55 + .45 * cosf(x * 150 + z * 21)) +
                  .00041 * sinf(119 * x + 18 * z);
        y += .00048 * sinf(182 * x + 107 * z) * sinf(13 * x + 12 * z) +
             .00069 * sinf(149 * z + feed * 40) * smooth(.01, .064, fabsf(z));
        float d2 = x * x + z * z;
        if (d2 < .0018f)
            y += .0018f * std::max(0.f, -cosf(a)) * expf(-4200 * d2) * cosf(114 * x + 90 * z);
        y -= .009 * smooth(.099, .167, fabsf(z)) + .085 * smooth(.273, .376, fabsf(z));
        return v(x, y + h, z);
    };
    push(v(Needle, Bed + .001, 0));
    int NX = close ? 138 : 86, NZ = close ? 128 : 78;
    grid(NX, NZ, [&](float u, float w, int idx) {
        float x = (u - .5f) * .273f, z = (w - .5f) * .72f;
        V p = loc(x, z);
        V n = unitV(simd_cross(loc(x, z + .00035) - p, loc(x + .00035, z) - p));
        return point(
            p, n, paint(0x0a1120, 0x28355c, .17 + .54 * rnd(idx + 175) + .12 * sinf(390 * x + 138 * z)),
            CLOTH);
    });

    auto stitch = [&](float x, float z, float xx, float zz, float r, C col, float h = .00088f,
                      int mat = CLOTH) {
        V p = loc(x, z, h), q = loc(xx, zz, h);
        float wav = (sinf(7.733e4f * x + 1.76e4f * z) + cosf(1.28e4 * xx + 3.17e4 * zz));
        p.x += wav * r * .23f;
        q.z += wav * r * .25f;
        float amp = .92f + .108f * wav;
        rod(p, q, r * amp, col, mat);
        // Each twisted silk ply has an interrupted highlight and a darker trough.
        if (!close || r < .00033 || fabsf(x) > (macro ? .067 : .118) ||
            fabsf(z) > (macro ? .074 : .113))
            return;
        float len = simd_distance(p, q);
        V axis = unitV(q - p);
        V side = unitV(simd_cross(axis, v(0, 1, 0))) * r * amp;
        int steps = std::min(22, std::max(2, int(len / .00155f)));
        for (int i = 0; i < steps; i++) {
            float k = i / float(steps);
            V a = lerp(p, q, k), b = lerp(p, q, (i + .75f) / steps);
            V tilt = v(0, .906 * r * amp, 0);
            V mid = lerp(a, b, .5f) + tilt;
            C edge = col == vermilion  ? 0xff6542
                     : col == 0xb71417 ? 0xee341b
                     : col == 0x41658b ? 0x89a1c2
                                       : 0xffe7ba;
            rod(a - side * .83f + tilt * .47f, mid, r * .196, edge, CLOTH);
            rod(mid, b + side * .82f + tilt * .42f, r * .19, col, CLOTH);
        }
    };
    // Four alternating sets of glazed balconies, mullions and exterior AC louvers.
    for (int j = -4; j <= 4; j++) {
        float z = j * .043 - fmodf(feed, .043f);
        if (macro && fabsf(z) < .08f)
            yarn(
                [&](float k) {
                    return loc((k - .5f) * .239f, z + .019f, .0013 + .00014 * sinf(159 * k));
                },
                .00112, 406, 42);
        for (int i = -3; i <= 3; i++) {
            float x = i * .037;
            C cotton = 0xeabf87;
            stitch(x - .0184, z - .015, x + .0188, z - .015, .00074, cotton);
            if (i % 2) {
                quad(loc(x - .016, z - .012, .0006), loc(x - .016, z + .012, .0006),
                     loc(x + .016, z + .012, .0006), loc(x + .016, z - .012, .0006), 0x41658b, CLOTH);
                if (close) {
                    // Balconies are padded above the dark window recess and hand bound.
                    for (int n = 0; n < 22; n++) {
                        float xx = x - .016 + .00149 * n, z0 = z - .012;
                        rod(loc(xx, z0, .00079), loc(xx + .00042, z + .009, .00082), .00063,
                            n % 4 == 1 ? 0x354a69 : 0x233d5b, CLOTH);
                    }
                    for (float y : {-.00069f, .0118f}) {
                        stitch(x - .017, z + y, x + .017, z + y, .00125, 0x41658b, .00211);
                        stitch(x - .017, z + y + .00029, x + .017, z + y + .00029, .00056, cotton,
                               .00316);
                    }
                    for (int sign : {-1, 1}) {
                        float px = x + .0168 * sign;
                        stitch(px, z - .012, px, z + .012, .00078, 0xe2bd91, .0019);
                    }
                }
                for (int n = 0; n <= 9; n++) {
                    float xx = x - .016 + .00355 * n;
                    stitch(xx, z, xx, z + .012, .00057, n % 2 ? 0x9eb8d7 : 0x94bbd1, .00197);
                    if (!(n % 3))
                        stitch(xx, z - .012, xx, z, .00057, cotton, .00112);
                }
                for (float m : {-.012f, 0.f, .012f})
                    stitch(x - .017, z + m, x + .017, z + m, .00093, cotton, .00124);
            } else {
                if (close)
                    for (int n = 0; n < 19; n++) {
                        float xx = x - .0105 + .00114 * n;
                        rod(loc(xx, z - .009, .00031), loc(xx + .00021, z + .009, .00021), .00054,
                            n % 7 == 1 ? 0x182033 : 0x0a1729, CLOTH);
                    }
                for (float m : {-.011f, 0.f, .011f})
                    stitch(x + m, z - .009, x + m, z + .009, .00067, cotton);
                for (float m : {-.009f, -.002f, .009f})
                    stitch(x - .011, z + m, x + .011, z + m, .00062, cotton);
            }
            stitch(x - .018, z - .015, x - .018, z + .02, .00054, 0xf0c490);
            if (close)
                for (int n = 0; n < 13; n++) {
                    float xx = x - .0185 + n * .00284;
                    V p = loc(xx, z + .019, .00125);
                    V q = loc(xx + .00284, z + .019, .0011);
                    rod(p + v(0, .00048, .00065), q + v(0, .00011, -.00073), .0004,
                        n % 3 ? 0xf84121 : 0xa12a13, CLOTH);
                }
            for (int n = 0; n < 10; n++) {
                float xx = x - .0185 + n * .0037;
                stitch(xx, z + .019, xx + .0037, z + .019, .00096, vermilion, .0011);
                stitch(xx, z + .0194, xx + .0018, z + .0186, .00038, 0xff5339, .00195);
            }
        }
    }
    // Visible woven filaments catch the light at grazing incidence.
    if (close) {
        for (int k = -140; k <= 140; k++) {
            float x = k * .00072;
            for (int j = -10; j < 10; j++)
                stitch(x, j * .009, x, (j + 1) * .009, .000124, k % 3 ? 0x334268 : 0x526087, .0001);
        }
        for (int k = -132; k < 132; k++) {
            float z = k * .00067;
            for (int j = -8; j < 8; j++) {
                float x = j * .0117;
                V a = loc(x, z, .00022), b = loc(x + .0117, z + .000046, .00023);
                rod(a, b, .000112, k % 3 ? 0x263752 : 0x324665, CLOTH);
            }
        }
        for (int i = 0; i < 2000; i++) {
            float x = .18 * rnd(i + 3471) - .09, z = .20 * rnd(i + 8783) - .10;
            stitch(x, z, x + .0006, z + .00011, .000066, i % 4 ? 0x64718b : 0xb1ada4, .00042);
        }
    }
    for (int i = 0; i < 48; i++) {
        float z = -i * .0035 - .0035 * smooth(.55, .94, q - floorf(q));
        if (-z > feed + .009)
            break;
        if (i)
            stitch(0, z, 0, z - .0035, .00087, 0xb71417, .00172);
        else
            rod(loc(0, -.006, .001), loc(0, z - .0035, .00172), .00087, 0xb71417, CLOTH);
        if (i > 0 && color > 0) {
            ball(loc(0, z, .00247), all((.00052 + .00021 * sinf(i + t * 7)) * color), 0xffb54c, GLOW);
            path(loc(0, z, .0022), loc(-.00084, z - .0018, .00311), loc(0, z - .0035, .00239), .00032,
                 0xfe543a, CLOTH, 6);
        }
    }
    // Presser foot, split toe, floating guard, retaining screws and needle clamp.
    push(v(.006 * smooth(51.77, 52.49, t), .063 * smooth(51.84, 52.48, t),
           -.022 * smooth(51.81, 52.48, t)));
    rod(v(.012, .014, -.015), v(.012, .122, -.015), .0059, 0x62584d, METAL);
    rod(v(.012, .015, -.015), v(.012, .006, -.015), .0068, brass, METAL);
    box(v(.002, .005, -.012), v(.032, .003, .012), 0x6a625d, METAL);
    for (int j = 0; j < 10; j++) {
        float z = -.022 + .0055 * j;
        for (int k : {-1, 1})
            box(v(.009 * k, .0028, z), v(.0039, .001, .0031), 0x79736a, METAL);
    }
    for (int s : {-1, 1}) {
        box(v(.007 * s, .004, .005), v(.007, .002, .028), 0x746d65, METAL);
        rod(v(.007 * s, .004, .018), v(.007 * s, .007, .022), .0036, 0x756c63, METAL);
        ring(v(.008 * s, .0054, -.003), v(0, 1, 0), .00148, .00034, brass, METAL);
    }
    for (int j = 0; j < 4; j++)
        ring(v(.012, .021 + .0025 * j, -.015), v(0, 1, 0), .0065, .00057, j % 2 ? 0x9d8755 : brass,
             METAL);
    for (int sign : {-1, 1}) {
        for (int j : {-1, 1}) {
            float x = .007 * sign + .0034 * j;
            rod(v(x, .0049, -.007), v(x, .00483, .0167), .00053, 0xaea99c, METAL);
            path(v(x, .00483, .0167), v(x, .00495, .019), v(x, .0082, .021), .00068, steel, METAL, 8);
        }
        V p = v(.007 * sign, .0059, .008);
        rod(p, p + v(0, .00056, 0), .0019, steel, METAL);
        box(p + v(0, .00059, 0), v(.00274, .00012, .00043), iron, METAL);
    }
    pop();
    float h = .008 + .014 * cosf(a);
    rod(v(0, .053 + h, 0), v(0, .243, 0), .0061, steel, METAL);
    rod(v(0, .04 + h, 0), v(0, .056 + h, 0), .0096, 0x906339, METAL);
    rod(v(-.014, .047 + h, 0), v(.014, .047 + h, 0), .004, steel, METAL);
    rod(v(.013, .047 + h, 0), v(.017, .047 + h, 0), .0067, brass, METAL);
    for (int i = 0; i < 15; i++)
        rod(v(.013, .047 + h, 0) + v(0, .0067 * cosf(TAU * i / 15), .0067 * sinf(TAU * i / 15)),
            v(.017, .047 + h, 0) + v(0, .0067 * cosf(TAU * i / 15), .0067 * sinf(TAU * i / 15)), .00056,
            steel, METAL);
    cone(v(0, .04 + h, 0), v(0, .005 + h, 0), .002, .00118, 0x887f73, METAL);
    cone(v(0, .005 + h, 0), v(0, h, 0), .00118, .00006, steel, METAL);
    ball(v(0, h + .005, .001), v(.00047, .001, .00036), 0x281f1c);
    V eye = v(0, h + .005, .0013);
    if (!macro)
        path(v(.009, .171, .075), v(.035, .074, .025), eye, .00069, vermilion, CLOTH, 22);
    else {
        auto filament = [&](float k) {
            return lerp(lerp(eye, v(.063, .045, .015), k),
                        lerp(v(.063, .045, .015), v(.009, .171, .075), k), k);
        };
        yarn(filament, .00079, 290, 24);
    }
    if (macro) {
        float pierce = powf(sat(1 - fabsf(h - .001f) / .006f), 1.6f);
        float spark = .25 * accent + .75 * pierce;
        if (spark > .01) {
            ball(v(0, .0011, 0), v(.0024 * spark, .00126 * spark, .0024 * spark), 0xffc546, GLOW);
            for (int j = 0; j < 26; j++) {
                float a = rnd(j + 375) * TAU;
                V tip = v(cosf(a), rnd(j * 17 + 83) * .53, sinf(a)) * (.012f * rnd(7 * j + 15) * spark);
                cone(v(0, .0015, 0), tip + v(0, .0015, 0), .00024, .000012, 0xffb541, GLOW);
            }
        }
        for (int j = 0; j < 6; j++) {
            float x = .00144 * cosf(PI * j / 6), z = .00143 * sinf(PI * j / 6);
            cone(v(x * 1.26, h + .039, z * 1.26), v(x * .81, h + .005, z * .81), .000133, .000064,
                 j % 2 ? 0xfad39a : 0xa99668, METAL);
        }

        for (int j = 0; j < 780; j++) {
            float u = j * .0181;
            V p = loc(rnd(j * 3 + 42) * .102 - .049, rnd(j * 3 + 40) * .119 - .059, .00021);
            path(p, p + v(.0005 * cosf(u), .00075, .0004 * sinf(u)),
                 p + v(.00092 * cosf(u), .00031, .00091 * sinf(u)), .000048,
                 j % 5 ? 0x607388 : 0x98836e, CLOTH, 4, .00004);
        }
    }
    V loop = v(-.012 - .004 * cosf(a), h + .005, -.005);
    if (macro) {
        yarn([&](float f) { return lerp(lerp(eye, loop, f), lerp(loop, v(0, .001, -.006), f), f); },
             .00072, 125, 8);
    } else
        path(eye, loop, v(0, .001, -.006), .0007, vermilion, CLOTH, 16);
    pop();
}
inline void underside(float t) {
    float s = smooth(58.125, 60, t), turn = smooth(58.22, 59.55, t);
    style = 2;
    light(v(-.1, .99, .025), 0xffe7be, 0xffeccd, 0xffe9b8, .005, 1.22, .39);
    // Woven canopy from below. Radial warp fibers follow the spreading puncture.
    float r = .068 + .162 * s;
    for (int i = 0; i < 192; i++) {
        auto p = [&](int j, float reach) {
            float a = TAU * j / 192, dist = r * (.954 + .121 * rnd(j % 192 + 479));
            return v(cosf(a) * reach * dist, -.051 * powf(reach, -1.35) + .003 * sinf(j * 2),
                     sinf(a) * reach * dist);
        };
        quad(p(i, 1), p(i + 1, 1), p(i + 1, 2.5), p(i, 2.5), i % 7 ? midnight : 0x374166, CLOTH);
        quad(p(i, 2.5), p(i + 1, 2.5), p(i + 1, 30), p(i, 30), i % 9 ? midnight : 0x314867, CLOTH);
        path(p(i, 1.57), p(i, .86) + v(0, -.03, 0), p(i, .8 + rnd(i) * .42), .0016,
             i % 2 ? ivory : 0x7b8ba5, CLOTH, 7, .0003);
        rod(p(i, 1.1), p(i, 1.8 + 5 * rnd(i + 69)), .00071, i % 4 ? 0x617398 : 0x34416a, CLOTH);
    }
    // The stitches have opened into the courtyard. Hand-hatched balconies
    // rise out of the denim in diverging perspective, first as faint marks
    // and then as the pale apertures of the next woodcut scene.
    for (int i = 0; i < 16; i++) {
        float phi = TAU * (i + .043 * sinf(4 * i)) / 16;
        auto at = [&](float x, float z, float depth = .016f) {
            float a = phi + x * .186f;
            return v(cosf(a) * z * r, -.051f * powf(z, -1.35f) - depth, sinf(a) * z * r);
        };
        float first = 1.26f + .49f * rnd(i + 43);
        for (int line = -6; line <= 6; line++) {
            float x = line * .145f + .026f * rnd(i * 13 + line);
            V p = at(x, first + rnd(line + i) * .53);
            V q = at(x + .018f, 5.3f + rnd(line + 91), .019);
            cone(p, q, .00023, .00081, line % 4 == 0 ? 0xc6ad8e : 0x506080, CLOTH);
        }
        for (int j = 0; j < 6; j++) {
            float z = first * powf(1.235f, j);
            for (int col = 0; col < 3; col++) {
                float l = -.785 + .57 * col + .027 * rnd(i * j + col),
                      w = .351 + .055 * rnd(i * j * 9 + col);
                bool lit = rnd(9 * i + col * 13 + 61 * j) > .62;
                for (int k = 0; k < 6; k++) {
                    float x = l + k * w * .171f;
                    float h = z * (1.125f + .022f * rnd(i * 6 + k + 57));
                    cone(at(x, z, .021), at(x, h, .022), .00041 * z, .00048 * z,
                         (lit && k != 3)    ? 0xd7bc91
                         : k == 5 || k == 0 ? 0xb09c7d
                                            : 0x405071,
                         CLOTH);
                }
                for (float f : {.0f, .084f, .139f}) {
                    rod(at(l, z * (1 + f), .022), at(l + w, z * (1 + f), .022), .00041 * z, 0xc2ac83,
                        CLOTH);
                }
            }
            for (int k = 0; k < 2; k++)
                rod(at(-.93, z * (1.17 + .015 * k), .022), at(.93, z * (1.17 + .015 * k), .022),
                    .00032 * z, 0x75829a, CLOTH);
        }
    }
    for (int i = 0; i < 180; i++) {
        float a = i * TAU / 180, off = .06 + .415 * rnd(i * 9);
        auto edge = [&](float q, float turn, float y) {
            return v(cosf(a + turn) * r * q, y, sinf(a + turn) * r * q);
        };
        path(edge(1.19, .0, -.06), edge(1 - off, .06, -.08), edge(1.07, .19, -.06), .00063,
             i % 4 ? 0xead3a7 : 0x8491ae, CLOTH, 6, .00017);
        if (i % 4 == 1)
            path(edge(1.79, .0, -.05), edge(.54, .09, -.08), edge(.87 + off, .57, -.06), .00069,
                 0xefe4c1, CLOTH, 8, .00028);
    }
    float h = -.21 + .74 * turn;
    push(v(.66 * smooth(59.19, 59.83, t), 0, 0));
    cone(v(0, .74, 0), v(0, h + .046, 0), .016, .011, 0x222235, METAL);
    cone(v(0, h + .046, 0), v(0, h, 0), .011, .0001, steel, METAL);
    V eye = v(0, h + .069, 0);
    V rise = v(.91, .29, .057) * smooth(59.05, 59.8, t);
    yarn(
        [&](float k) {
            V a = v(-.37, -.36, .012) + rise, b = v(-.145, -.339, .105) + rise;
            return lerp(lerp(a, b, k), lerp(b, eye, k), k);
        },
        .0059, 235, 21);
    yarn(
        [&](float k) {
            V a = v(.158, -.31, .038) + rise, b = v(.52, -.074, 0) + rise;
            return lerp(lerp(eye, a, k), lerp(a, b, k), k);
        },
        .0052, 206, 18);
    pop();
    box(v(0, .90, 0), v(4, .1, 4), 0xfff1ce, GLOW);
    camera(v(.144 * (1 - s), -.526 + .067 * s + .351 * smooth(59.15, 60, t), .213 - .202 * s),
           v(0, -.048, 0), 42, -.17 - .56 * s);
}
inline void scene(float t) {
    if (t < 24.375) {
        Carp::Leap hop(t);
        float q = hop.q, settle = smooth(.005f, .72f, q);
        V look = lerp(v(0, .07f, 0), v(.004f, .099f, .04f), settle);
        float track = smooth(.38f, 1.16f, q);
        float land = smooth(1.395f, 1.875f, q);
        look = lerp(look,
                    hop.root + v(.009f, .036f * smooth(.547, 1.01, q) * (1 - smooth(1.18, 1.54, q)), 0),
                    track);
        V overhead = lerp(v(0, .71, .18), v(-.032f, .377f, .212f), settle);
        V offset = lerp(overhead, v(.008f, -.044f, .388f), smooth(.515f, 1.431f, q));
        // Keep the caudal fork clear of the picture edge during the acceleration.
        float clearance = smooth(.55f, .886f, q) * (1.f - smooth(.89f, 1.245f, q));
        look.y -= .032f * clearance;
        offset *= 1.f + .169f * clearance;
        // The final shot arrives at precisely the incoming radiograph's eye vector.
        offset = lerp(offset, v(1.32f - .802f, .115f - .003f, 1.52f) * hop.scaleAt, land);
        look = lerp(look, hop.root + v(.802f, .003f, 0) * hop.scaleAt, land);
        float roll = .074f * settle - .195f * smooth(.69, 1.34, q) + .078f * land;
        camera(look + offset, look, 36 + 2.82f * sinf(PI * track) - 2 * land, roll);
        light(v(.5, .95, .39), 0xfff0d9, 0x568cd7, 0xb7d6ed, .015, .84, .43);
        Block::enamelSet();
        basin(t);
        return;
    }
    if (t < 37.5) {
        radiograph(t);
        return;
    }
    if (t >= 58.125) {
        underside(t);
        return;
    }
    style = 2;
    float still = floorf(t * 12) / 12;
    float a = ScoreMotion::wheelPhase(sampleTime);
    light(v(-.93, .47, .193), 0xffda98, 0x738090, 0xf8d4a6, .018, 1.015, .309);
    // Follow the belt below the tabletop, arc around the tabby, and come
    // back up outside the front lip before entering the needle's workspace.
    static constexpr Mark dolly[] = {
        {37.5f, {.30712f, .972f, 0}, {.29176f, .972f, 0}, 32},
        {37.93f, {.393f, .991f, .034f}, {.262f, .972f, .008f}, 32, -.078f},
        {39.43f, {.627f, 1.017f, .816f}, {.036f, .936f, .014f}, 29, -.052f},
        {40.35f, {.477f, .956f, 1.031f}, {-.018f, .917f, .012f}, 27},
        {41.37f, {.065f, .566f, 1.064f}, {.067f, .538f, .121f}, 39, .046f},
        {42.34f, {-.265f, .301f, 1.035f}, {-.038f, .322f, .081f}, 35, -.018f},
        {45.45f, {.076f, .353f, .928f}, {-.038f, .336f, .081f}, 34, .022f},
        {46.97f, {.099f, .353f, .598f}, {.117f, .397f, .105f}, 36, -.079f},
        {47.84f, {.45f, .81f, .68f}, {.167f, .902f, .064f}, 39, .061f},
        {48.68f, {.039f, 1.031f, .498f}, {-.103f, .866f, .029f}, 37, .011f},
        {49.88f, {-.17f, 1.001f, .236f}, {-.184f, .782f, .027f}, 32, -.024f},
        {51.77f, {-.198f, .951f, .148f}, {-.184f, .782f, .014f}, 32, -.078f},
        {53.54f, {-.221f, .849f, .087f}, {-.179f, .781f, 0}, 31, -.18f},
        {55.4f, {-.212f, .843f, .071f}, {-.179f, .781f, 0}, 31, -.13f},
        {57.34f, {-.199f, .816f, .049f}, {-.179f, .781f, 0}, 31, -.09f},
        {58.125f, {-.183f, .794f, .022f}, {-.179f, .776f, 0}, 33, -.17f}};
    travel(dolly, t);
    relight(smooth(40.17f, 42.2f, t) * (1 - smooth(46.45f, 48.58f, t)), v(-.94, .24, .49), 0xffd285,
            0x675649, 0xbb924f, .026, .97, .227);
    room(t);
    table(still, a);
    machine(t, a);
    embroidery(t, a);
}
} // namespace Puppet
