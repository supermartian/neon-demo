// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// Rig in metres. +X forward, +Y vertical. Bind pose measured on the retopologized tabby.
#include "Skin.hpp"
namespace Tabby {
using Q = simd_quatf;
inline Q around(float a, int axis) {
    V d = {0, 0, 0};
    d[axis] = 1;
    return simd_quaternion(a, d);
}
inline Q turn(float yaw, float pitch = 0, float bank = 0) {
    return simd_mul(around(yaw, 1), simd_mul(around(pitch, 2), around(bank, 0)));
}
inline float bell(float t, float c, float w) {
    float q = (t - c) / w;
    return expf(-q * q);
}
struct Bone {
    V a, b, c, d;
    V rotate(V x) const { return a * x.x + b * x.y + c * x.z; }
    V apply(V x) const { return rotate(x) + d; }
    void set(V bind, V pos, Q q) {
        auto m = simd_matrix3x3(q);
        a = m.columns[0];
        b = m.columns[1];
        c = m.columns[2];
        d = pos - rotate(bind);
    }
    void link(V from, V to, V x, V y) {
        V ref = to - from, actual = y - x;
        set(from, x, simd_quaternion(unitV(ref), unitV(actual)));
        // Small axial compliance between the skin and the two neighbouring joints.
        V de = (actual - rotate(ref)) / simd_dot(ref, ref);
        a += de * ref.x;
        b += de * ref.y;
        c += de * ref.z;
        d = x - rotate(from);
    }
};
struct Pose {
    Bone b[30];
    float t, u, phase, press, blink;
    bool sewing;
    static V eye(int i) { return i ? v(.237, .354, .0704) : v(.1956, .3531, .098); }
    void pose(float now, float elapsed) {
        t = now;
        u = elapsed;
        sewing = t < 60;
        phase = sewing ? ScoreMotion::pedalPhase(sampleTime) : 0;
        press = sinf(phase);
        float lean = sewing ? .009f * cosf(phase - .37f) : .01f * sinf(8.2f * u) * bell(u, .46f, 1.08f);
        float breath = .0036f * sinf(t * 3.86f);
        V hip0 = v(-.115, .231, 0), rib0 = v(.112, .223, 0);
        V hip = hip0, rib = rib0;
        float bow = 0, tilt = 0, glance = 0;
        if (sewing) {
            float pulse = sinf(phase - .48f);
            hip += v(.0015 * press, .001 + .0195f * (-press) + breath, .55f * lean);
            rib += v(.009f * cosf(phase), -.014f + .013f * pulse + breath, lean);
            bow = atan2f(rib.y - hip.y + .008f, .227f);
            tilt = -.19f - .23f * bell(t, 41.84, .55) + .141f * smooth(43.1, 44.1, t) -
                   .31f * bell(t, 45.3, .46) + .027f * sinf(phase - .86);
            glance = .59f + .51f * smooth(42.17, 43.34, t) - .34f * smooth(44.25, 44.94, t) +
                     .45f * smooth(45.55, 46.36, t) - .33f * smooth(46.53, 47.01, t);
            blink = bell(t, 42.29, .071) + bell(t, 45.07, .072) + bell(t, 46.58, .049);
        } else {
            // Walk the weight over the sill. Shoulders absorb first, pelvis stays high
            // until the supporting hind paw rolls off the lip.
            float fore = smooth(-.52f, .217f, u), back = smooth(.645f, 1.045f, u);
            float shift = .009f * bell(u, -.25, .25) - .012f * bell(u, .18, .22) +
                          .009f * bell(u, .55, .16) - .008f * bell(u, 1.04, .18);
            hip += v(0,
                     .166f - .18f * back - .043f * bell(u, .632f, .297f) -
                         .012f * bell(u, 1.074f, .11f) + .004f * sinf(9 * u),
                     shift);
            rib += v(0,
                     .163f - .182f * fore - .031f * bell(u, -.606f, .355f) +
                         .002f * bell(u, .154f, .105f) - .006f * bell(u, .277f, .073f) + breath,
                     lean);
            float dy = hip.y - rib.y;
            float pitchWidth = .227f - sqrtf(std::max(.021f, .227f * .227f - .86f * dy * dy));
            hip.x += .55f * pitchWidth;
            rib.x -= .45f * pitchWidth;
            bow = atan2f(rib.y - hip.y + .008f, rib.x - hip.x);
            tilt = -.15f - .43f * bell(u, -.702f, .612f) - .155f * bell(u, .42f, .543f) +
                   .026f * sinf(6 * u);
            glance = .73f + .29f * smooth(-1.42f, -.67f, u) - .16f * smooth(-.55f, .28f, u) -
                     .91f * smooth(.77f, 1.62f, u);
            blink = bell(u, -1.07f, .061f) + bell(u, 1.128f, .066f);
        }
        b[0].set(hip0, hip, turn(lean * 3, bow * .61, -lean * 2.4));
        b[1].link(hip0, rib0, hip, rib);
        b[2].set(rib0, rib, turn(-lean * 3, bow * .63, lean * 3));
        V pivot = v(.17, .326, .033);
        V center = rib + simd_act(turn(glance * .16f, bow * .66f + tilt * .34f), pivot - rib0);
        center.z -= .014f * smooth(.06, 1.2, glance);
        float roll = .056f * sinf(t * 3.3f) + lean * 2.75f;
        Q head = simd_mul(around(tilt, 2), turn(glance, 0, roll));
        b[3].set(lerp(rib0, pivot, .54), lerp(rib, center, .54),
                 simd_mul(around(.51f * tilt + .32f * bow, 2), turn(.44f * glance)));
        b[4].set(pivot, center, head);
        for (int i = 0; i < 2; i++) {
            V root = i ? v(.221, .39, .008) : v(.145, .391, .066);
            float flick = .227f * bell(t, i ? 45.61 : 43.13, .111) +
                          .27f * bell(u, i ? 1.47 : -.7, .072) * (!sewing);
            b[5 + i].set(root, b[4].apply(root),
                         simd_mul(head, turn(0, -flick, .069f * sinf(t * 5 + i * 3))));
        }
        // Carry the hips' impulse along six successive flexible tail segments.
        V last = v(-.161, .257, .004), where = b[0].apply(last);
        for (int i = 0; i < 7; i++) {
            constexpr float tx[] = {-.191f, -.205f, -.216f, -.224f, -.226f, -.211f, -.163f};
            V next = v(tx[i], std::min(.48f, .297f + .035f * i), .009f + .036f * sinf(.485f * i));
            float a = t * 2.76f - .41f * i;
            float swish = sewing ? -.36f + .168f * sinf(a)
                                 : .239f * sinf(a) + .267f * bell(u, .23f + i * .047f, .47f);
            V tip = where +
                    simd_act(turn(.27f * cosf(a), .155f * sinf(a * .83f) + .035f, swish), next - last);
            b[7 + i].link(last, next, where, tip);
            last = next;
            where = tip;
        }
        for (int i = 0; i < 4; i++)
            leg(i);
    }
    void leg(int j) {
        const bool front = j < 2;
        const float s = (j % 2 ? -1.f : 1.f);
        V sole = front ? v(.132f - .005f * s, 0, .045 * s) : v(-.126f - .018f * s, 0, .058 * s);
        V ankle = front ? v(.116 - .005 * s, .038, .043 * s) : v(-.161 - .006 * s, .059, .049 * s);
        V joint = front ? v(.089 - .006 * s, .128, .052 * s) : v(-.094, .127, .052 * s);
        V attach = front ? v(.124, .229, .045 * s) : v(-.124, .228, .044 * s);
        V start = b[front ? 2 : 0].apply(attach);
        V goal;
        Q foot;
        if (sewing) {
            float raise = front ? smooth(.09, .98, -s * sinf(phase - .19f)) : 0;
            float slide = front ? .016f * raise : 0.f;
            float pitch = -.175f * press;
            goal = sole + v(slide, 0, .004 * s);
            // Convert contact to the frame of the treadle. Both position and paw plane rotate with it.
            Q orient = around(-1.21f, 1), inv = around(1.21f, 1);
            V origin = v(-.043, 0, -.046);
            V plate = origin + simd_act(orient, goal) * .91f;
            plate.y = .006f + .036f * raise;
            goal = simd_act(inv, simd_act(around(pitch, 0), plate) - origin) / .91f;
            foot =
                simd_mul(simd_mul(inv, simd_mul(around(pitch, 0), orient)), around(-raise * .23f, 2));
            start += v(.007f * raise, .013f * raise + .004f * press * s, .0024f * s);
        } else {
            float roll = 0;
            goal = Landing::foot(u, j, &roll) - Landing::root(u);
            foot = around(roll, 2);
            float glide = goal.x - sole.x;
            start.x += glide * (front ? .41f : .22f);
            float brace = smooth(.077f, .185f, start.y - goal.y);
            start.y += .004f * cosf(8.04f * u + j * PI) + (front ? .064f : .014f) * (1 - brace);
            if (!front)
                start.y += s * .024f * bell(u, .845, .174);
        }
        V heel = goal + simd_act(foot, ankle - sole);
        if (!sewing && !front) {
            // The metatarsus tips forward on push-off and tucks under the hock in swing.
            float pitch = std::clamp(4.8f * (goal.x - sole.x), -.60f, .22f);
            heel = goal + simd_act(around(pitch, 2), ankle - sole);
        } else if (!front)
            heel = goal + simd_act(around(-.28f * sat(6.f * (sole.x - goal.x)), 2), heel - goal);
        // Scapular glide keeps the wrist within reach. The pelvis has less give.
        // Ease into extension so the leg never crosses its pole at full length.
        if (!sewing) {
            float limit = simd_distance(attach, joint) + simd_distance(joint, ankle) - .006f;
            V ray = heel - start;
            float excess = simd_length(ray) - limit;
            float pay = excess > .014f    ? excess
                        : excess < -.014f ? 0
                                          : (excess + .014f) * (excess + .014f) / .056f;
            start += unitV(ray) * pay;
        }
        // Two-bone IK with opposite elbow and stifle poles.
        V delta = heel - start, axis = unitV(delta);
        float d = std::max(.01f, simd_length(delta));
        float a = simd_distance(attach, joint), c = simd_distance(joint, ankle);
        float stretch = std::max(1.f, d / (a + c - .001f));
        a *= stretch;
        c *= stretch;
        float h = std::clamp((d * d + a * a - c * c) / (2 * d), .07f * d, .90f * d);
        V pole = front ? v(-1, -.02, s * .14) : v(1, .04, s * .16);
        V bend = start + axis * h +
                 unitV(pole - axis * simd_dot(axis, pole)) * sqrtf(std::max(.00004f, a * a - h * h));
        int k = 14 + j * 4;
        b[k].link(attach, joint, start, bend);
        b[k + 1].link(joint, ankle, bend, heel);
        b[k + 2].link(ankle, sole, heel, goal);
        b[k + 3].set(sole, goal, foot);
    }
};
struct Compressed {
    int16_t p[3];
    int8_t n[3];
    uint8_t w[3], j[4];
    uint16_t uv[2];
};
static_assert(sizeof(Compressed) == 20);
struct Rest {
    V p, n;
    float u, v, iris, lid;
    F4 weights;
    uint8_t j[4];
};
inline void draw(const Pose& pose) {
    const auto* tabbyMesh = meshData();
    const uint32_t count = tabbyMesh[0], ni = tabbyMesh[1];
    const auto* vert = reinterpret_cast<const Compressed*>(tabbyMesh + 2);
    const auto* idx = reinterpret_cast<const uint16_t*>(vert + count);
    // Expand the four weights and the rest-space eyelid mask once. Only
    // the current pose and transformed vertices change during a frame.
    static std::vector<Rest> rest;
    static std::vector<Vertex> points;
    if (rest.empty()) {
        rest.resize(count);
        points.resize(count);
        for (unsigned i = 0; i < count; i++) {
            auto& src = vert[i];
            auto& dst = rest[i];
            dst.p = v(src.p[0], src.p[1], src.p[2]) * (1.f / 60000);
            dst.n = v(src.n[0], src.n[1], src.n[2]) * (1.f / 127);
            dst.u = src.uv[0] / 65535.f;
            dst.v = src.uv[1] / 65535.f;
            V q = dst.p - Pose::eye(dst.p.x > .217);
            float r = simd_length(q * v(1, 1.43, 1));
            dst.iris = smooth(.016f, .007f, r);
            dst.lid = smooth(.026, .013, r);
            dst.weights = F4{float(src.w[0]), float(src.w[1]), float(src.w[2]),
                             float(255 - src.w[0] - src.w[1] - src.w[2])} /
                          255.f;
            memcpy(dst.j, src.j, 4);
        }
    }
    for (unsigned i = 0; i < count; i++) {
        auto& src = rest[i];
        V x = src.p, p = {}, n = {};
        if (src.lid > 0)
            x.y += (.3536f - x.y) * src.lid * .94f * pose.blink;
        for (int j = 0; j < 4; j++) {
            auto& joint = pose.b[src.j[j]];
            float w = src.weights[j];
            p += joint.apply(x) * w;
            n += joint.rotate(src.n) * w;
        }
        auto r = point(p, n, v(1, src.iris * (1 - pose.blink), 0), FUR);
        r.p.w = src.u;
        r.n.w = src.v;
        points[i] = r;
    }
    size_t start = tris.size();
    tris.resize(start + ni);
    for (unsigned i = 0; i < ni; i++)
        tris[start + i] = points[idx[i]];
    // Fine tapered vibrissae track the bridge of the muzzle, independently of the neck.
    for (int s : {-1, 1}) {
        for (int k = 0; k < 11; k++) {
            float h = rnd(k + 17 * s);
            V side = v(-.823, 0, .568) * float(s), forward = v(.568, 0, .823);
            V base = v(.224, .32, .088) + v(0, -.009 + .012 * h, 0) + side * (.016f + .006f * rnd(k));
            V tip = base + side * (.062f + .039f * rnd(k * 21)) +
                    forward * (.026f + .023f * rnd(k + 4)) +
                    v(0, .05 * h - .031 + .005 * cosf(pose.t * 5 + k), 0);
            V mid = lerp(base, tip, .51) + v(0, .016, 0) + forward * .014f;
            auto& bone = pose.b[4];
            path(bone.apply(base), bone.apply(mid), bone.apply(tip), .00038, 0xf5ebd5, MATTE, 8,
                 .000079);
        }
    }
}
} // namespace Tabby
inline void cat(float t, float elapsed) {
    if (t < 60 && (t < 41.25f || t >= 47.91f))
        return;
    Tabby::Pose pose;
    pose.pose(t, elapsed);
    Tabby::draw(pose);
}
