// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
namespace Unfurl {
inline void fixture(float t) {
    // The empty rack retracts behind the departing cloth. Keep the
    // diagonal links at their original length as the joints fold.
    float extension = 1 - .61f * smooth(2.13f, 4.68f, t);
    auto rail = [&](float u) { return bar(u * extension, t); };
    V z = {0, 0, 1};
    auto nearRail = [&](float u) { return rail(u) - z * .044f; };
    for (float side : {-1.f, 1.f}) {
        V a = {-.079f, side * .28f, -.07f}, b = nearRail(0) + V{0, .137f * side, .069f};
        rod(a, b, .026f, 0x734122, METAL);
        rod(b, rail(0), .023f, 0xb08756, METAL);
    }
    for (int i = 0; i < 9; i++) {
        float u = i / 9.f, v = (i + 1) / 9.f;
        V a = nearRail(u), b = nearRail(v);
        V nd = unitV(V{a.y - b.y, b.x - a.x, 0});
        V h = nd * sqrtf(.122f * .122f + .03043f * (1 - extension * extension));
        for (float side : {1.f, -1.f}) {
            V p = a + h * side + z * (.083f + .017f * side),
              q = b - h * side + z * (.083f + .017f * side);
            V r = unitV(V{q.y - p.y, p.x - q.x, 0}) * .021f;
            quad(p - r, q - r, q + r, p + r, 0x894831, METAL);
            rod(p - r, q - r, .008f, 0xcf9864, METAL);
            rod(p + r, q + r, .0078f, 0x594131, METAL);
            for (int k = 0; k < 12; k++) {
                V x = lerp(p, q, rnd(k + 37 * i)) + r * (1.4f * rnd(k + 179) - .7f) + z * .001f;
                tri(x - r * .2f, x + r * .41f, x + (q - p) * .046f, k % 2 ? 0x572e1a : 0xd49869, METAL);
            }
            pivot(p + z * .012f, 1, .029f);
        }
        pivot((a + b) * .5f + z * .109f, 1, .039f);
        rod(rail(u), rail(v), .018f, 0x665344, METAL);
        if (i % 2 == 0 && u < .57f)
            rod(rail(u), a, .018f, 0x865443, METAL);
        rod(a + h, b + h, .013f, 0xa97d51, METAL);
        rod(a - h, b - h, .017f, 0x4a3a24, METAL);
    }
}
inline void bindings(float t, float phase) {
    InFlight moving;
    // The peg's grip is on the top seam. Rotate around the point of contact,
    // leaving the handles free to flutter, then lock it onto the wing spar.
    constexpr float clip = .316f;
    float settle = smooth(3.21f, 4.73f, t);
    float wind = smooth(.08f, 1.41f, t);
    V jaw = headingPoint(clip, t, phase);
    float a = -1.24f - .235f * wind + .177f * sinf(6.4f * t) * wind - .24f * sinf(2.9f * t);
    float size = .44f - .302f * settle;
    jaw += V{0, -.08f, -.13f} * smooth(4.23f, 5.13f, t);
    size *= 1 - smooth(4.37f, 5.42f, t);
    if (size > .001f) {
        push(jaw, V{0, 0, mix(a, -.53f, settle)});
        push(V{}, V{.19f, 0, 0}, V{size, size, size});
        push(V{-.77f, 0, 0});
        clasp(79.04f, 0);
        pop();
        pop();
        pop();
    }
    // Cotton binding connects the two fabrics. Above the crotch the dark
    // band rolls into the cuff of the outermost flight feathers.
    for (int i = 0; i < 85; i++) {
        float x = .069f + i * .917f / 85, y = x + .917f / 85;
        float r = 1 - part(x, 0, t);
        if (r < .002f)
            continue;
        V p = headingPoint(x, t, phase), q = headingPoint(y, t, phase);
        rod(p, q, .017f * r, x > .647f ? 0x2b2a39 : bone, CLOTH);
        if (x < .644f)
            continue;
        float full = 1 - smooth(3.24f, 3.92f, t);
        if (full < .001f)
            continue;

        auto belt = [&](float u, float v) {
            float depth = .067f + .226f * smooth(.769f, .805f, u) * (1 - smooth(.83f, .87f, u));
            return linen(u, depth * full * v, t) + V{0, 0, .013f * full};
        };
        for (int j = 0; j < 4; j++) {
            float v = j / 4.f, w = (j + 1) / 4.f;
            quad(belt(x, v), belt(x, w), belt(y, w), belt(y, v), j ? 0x262635 : 0x161a27, CLOTH);
        }
        rod(belt(x, .18f), belt(y, .18f), .004f * full, 0x816c50, CLOTH);
    }
}
inline void luckyLantern(V top) {
    V y = {0, 1, 0};
    push(top,
         V{.037f * cosf(timeSec * 3.41f), .18f * sinf(timeSec * 1.4f), .06f * sinf(timeSec * 3.41f)});
    V o = -y * .394f;
    rod({}, o, .008f, 0xbd2410, CLOTH);
    ball(o, V{.266f, .198f, .266f}, 0xf8290e, CLOTH);
    for (int j = 0; j < 15; j++) {
        float a = TAU * j / 15;
        auto rib = [&](float t) {
            return o + V{cosf(t) * .268f * cosf(a), .199f * sinf(t), cosf(t) * .268f * sinf(a)};
        };
        for (int k = 0; k < 14; k++)
            rod(rib(-1.18f + .169f * k), rib(-1.18f + .169f * (k + 1)), .004f, 0xffbd45, METAL);
    }
    for (float sign : {1.f, -1.f}) {
        V p = o + y * (.192f * sign);
        ring(p, y, .104f, .014f, 0xfca91c, METAL);
        rod(p, p + y * .026f * sign, .108f, 0xab260a, CLOTH);
        ring(p + y * .018f * sign, y, .106f, .006f, 0xffd769, METAL);
    }
    for (int k = 0; k < 37; k++) {
        V p = o - y * .216f + V{cosf(k * 2.4f), 0, sinf(k * 2.4f)} * .047f;
        rod(p, p - y * (.14f + .064f * rnd(k)) + V{.022f, 0, 0}, .005f, k % 2 ? 0xff9618 : 0xffce25,
            CLOTH);
    }
    rod(o - y * .33f, o - y * .53f + V{.03f, 0, 0}, .009f, 0xd31e10, CLOTH);
    pop();
}
inline void rackWindow() {
    // Plaster reveals, oxidised sash and the remnants of the spring paper.
    box(V{-1.46f, -3.99f, -2.11f}, V{3, 12.2f, 3.58f}, 0xd0b599, CONCRETE);
    box(V{-1.46f, 2.14f, -1.98f}, V{3.19f, .175f, 4.11f}, 0xc9bda6, CONCRETE);
    box(V{-1.46f, 2.24f, -1.98f}, V{3.21f, .041f, 4.14f}, 0x755d4a, METAL);
    Block::patina(V{-1.46f, 2.135f, .079f}, 3.16f, .15f, 871, 92);
    V pipe = {-2.77f, 1.96f, -.198f};
    rod(pipe, pipe - V{0, 11.6f, 0}, .055f, 0x87745c, METAL);
    for (int j = 0; j < 9; j++)
        ring(pipe - V{0, 1.35f * j, 0}, V{0, 1, 0}, .06f, .014f, 0x67422a, METAL);

    for (float y : {-8.82f, -5.88f, -2.94f, 0.f}) {
        push(V{0, y, 0});
        box(V{-1.39f, .71f, -.291f}, V{2.28f, 1.81f, .126f}, 0x35444a, GLASS);
        for (float x : {-.25f, -.84f, -1.43f, -2.02f}) {
            box(V{x, .71f, -.152f}, V{.061f, 1.824f, .153f}, 0x356658, WOOD);
            box(V{x + .02f, .71f, -.079f}, V{.014f, 1.83f, .022f}, 0xb4896d, WOOD);
        }
        for (float h : {-.181f, 1.28f, 1.63f}) {
            box(V{-1.37f, h, -.142f}, V{2.31f, .074f, .159f}, 0x537260, WOOD);
        }
        box(V{-1.411f, -.246f, -.188f}, V{2.49f, .111f, .74f}, 0xdcd2b6, CONCRETE);
        box(V{-1.411f, 1.754f, -.19f}, V{2.55f, .188f, .81f}, 0xc2a88a, CONCRETE);
        Block::patina(V{-1.411f, -.31f, -.315f}, 2.55f, .73f, 43, 88);
        Block::patina(V{-1.411f, 1.834f, .219f}, 2.54f, .14f, 238, 105);
        if (y < 0) {
            box(V{-1.921f, .67f, -.187f}, V{.937f, 1.47f, .033f}, y < -4 ? 0x16345d : 0x826549, CLOTH);
            for (int j = 0; j < 3; j++)
                rod(V{-2.54f, .193f * j, -.029f}, V{-.227f, .193f * j, -.029f}, .012f, 0x554539, METAL);
            pop();
            continue;
        }
        Block::pot(V{-.96f, -.188f, .023f}, 847, 1.31f);
        Block::vine(V{-1.17f, -.183f, .243f}, .831f, 178);
        Block::scrub(V{-.91f, .21f, .018f}, .198f, 2381, 88, 0x497e1d, 0xbad445);
        Block::scrub(V{-.839f, .316f, .008f}, .122f, 181, 54, 0x65822c, 0xc0d845);
        push(V{-.536f, .519f, -.22f}, V{0, 0, .7854f});
        box(V{}, V{.34f, .34f, .01f}, 0xb52d15, PAPER);
        for (float side : {-1.f, 1.f}) {
            box(V{side * .152f, 0, .006f}, V{.01f, .3f, .005f}, 0xfcb84a, PAPER);
            box(V{0, side * .152f, .006f}, V{.3f, .01f, .005f}, 0xfcb84a, PAPER);
        }
        pop();
        // Gilt seal on the vermilion paper, written upright on the diamond.
        push(V{-.536f, .519f, -.212f});
        auto stroke = [](float x, float y, float u, float v) {
            rod(V{x, y, 0} * .01f, V{u, v, 0} * .01f, .0083f, 0xfdb64c, PAPER);
        };
        stroke(-9, 11, -7, 9);
        stroke(-12, 6, -5, 6);
        stroke(-5, 6, -12, -3);
        stroke(-8, .5f, -8, -11);
        stroke(-8, 2, -4, -2);
        stroke(-2, 10, 10, 10);
        stroke(-1, 7, 8, 7);
        stroke(-1, 3, 8, 3);
        stroke(-1, 7, -1, 3);
        stroke(8, 7, 8, 3);
        for (float y : {0.f, -4.7f, -9.4f})
            stroke(-2, y, 10, y);
        for (float x : {-2.f, 4.f, 10.f})
            stroke(x, 0, x, -9.4f);
        pop();
        pop();
    }
    luckyLantern(V{-.86f, 1.503f, .212f});
    box(V{-.077f, -.014f, -.197f}, V{.126f, .709f, .232f}, 0x663521, METAL);
    for (float side : {-1.f, 1.f}) {
        V end = {-.077f, .267f * side, -.069f};
        pivot(end, 1, .043f);
        rod(end, V{.126f, -.045f, .023f}, .028f, 0xc48451, METAL);
    }
}
inline void track(V bird, float t) {
    float travel = drift(.40f, t);
    float pull = smooth(3.53f, 5.62f, t);
    float coast = smooth(1.42f, 3.72f, t);
    float curl = sinf(PI * travel);
    float snap = smooth(.13f, 1.37f, t);
    float race = smooth(5.53f, 8.29f, t);
    float swing = sinf(PI * race);
    V offset = lerp(wall + V{1.47f, -.54f, .22f}, perch + V{2.67f, .62f, -.19f}, travel);
    offset += V{.15f * snap * (1 - travel),
                .28f * snap * (1 - travel) + 1.17f * curl - .29f * sinf(PI * coast),
                .66f * snap * (1 - travel) + .68f * curl};
    V gaze = lerp(offset, bird + V{.39f * swing, -1.05f + .44f * swing, 0}, pull);
    gaze.y +=
        .59f * smooth(3.68f, 4.31f, t) * (1 - smooth(4.31f, 5.28f, t)) + .96f * smooth(7.f, 7.71f, t);
    gaze.x -= .09f * curl;

    V lens = lerp(V{1.07f, -.63f, 4.14f}, V{.59f, -1.55f, 3.61f}, coast);
    lens += V{-.22f * curl, .24f * curl, .51f * snap * (1 - travel) + .73f * curl};
    V wide = {-6.1f + 12.05f * race, -4.64f - .98f * race + 2.39f * swing,
              11.85f + 1.28f * race - 1.24f * swing};
    float fov = 40.5f + 5.44f * pull + 3.88f * swing;
    camera(gaze + lerp(lens, wide, pull), gaze, fov,
           -.023f - .066f * coast - .036f * pull + .228f * race + .108f * sinf(race * TAU));
    float sun = smooth(2.03f, 5.51f, t);
    light(lerp(V{.48f, .74f, -.81f}, V{.18f, .335f, .57f}, sun), 0xffe1bc, 0x1550b8, 0x9ccdfa,
          mix(.008f, .005f, sun), 1.04f - .08f * sun, .56f - .19f * sun);
    frame.key.xyz = lerp(frame.key.xyz, pigment(0xffd49b), sun);
    frame.zen.xyz = lerp(frame.zen.xyz, pigment(0x1746ac), sun);
    frame.hor.xyz = lerp(frame.hor.xyz, pigment(0xa0c2f4), sun);
}
} // namespace Unfurl
