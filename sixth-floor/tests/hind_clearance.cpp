// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include "src/Show.hpp"
using namespace Puppet;

static float angle(V u, V v) {
    return 57.29578f * acosf(std::clamp(simd_dot(unitV(u), unitV(v)), -1.f, 1.f));
}
struct Stats {
    float extend = 0, knee = 180, hock = 180, heelGap = 1, velocity = 0, slip = 0;
    V previousKnee = {}, previousPaw = {};
};

struct SkinPoint {
    V bind;
    const Tabby::Compressed* src;
    V deform(const Tabby::Pose& pose) const {
        V q = {};
        for (int j = 0, remainder = 255; j < 4; j++) {
            int w = j == 3 ? remainder : src->w[j];
            remainder -= w;
            q += pose.b[src->j[j]].apply(bind) * (w / 255.f);
        }
        return q;
    }
};

int main() {
    const auto* tabbyMesh = Tabby::meshData();
    std::vector<SkinPoint> mesh, toe;
    auto vert = reinterpret_cast<const Tabby::Compressed*>(tabbyMesh + 2);
    for (unsigned i = 0; i < tabbyMesh[0]; i++) {
        auto& src = vert[i];
        V x = v(src.p[0], src.p[1], src.p[2]) * (1.f / 60000);
        mesh.push_back({x, &src});
        if (x.y < .010f && x.z > 0 && x.x > 0)
            toe.push_back(mesh.back());
    }
    int frames = 0;
    float rim = 1, tile = 1, torso = 0;
    Stats metrics[4];
    for (int sample = ScoreMotion::cuts[39]; sample < ScoreMotion::cuts[40]; sample += 400) {
        beginScene(sample);
        float u = timeSec - ScoreMotion::footfall;
        Tabby::Pose p;
        p.pose(timeSec, u);
        V root = Landing::root(u);
        torso = std::max(
            torso, simd_distance(p.b[0].apply(v(-.115, .231, 0)), p.b[2].apply(v(.112, .223, 0))));
        // Test the skinned surface against both the projecting rim and the tile top.
        // Model the grout gaps as solid, conservatively.
        for (auto& pt : mesh) {
            V y = Landing::world(pt.deform(p) + root);
            rim = std::min(rim, std::max(y.z - 7.4165f, y.y - .1655f));
            tile = std::min(tile, std::max(y.z - 7.402f, y.y - .169f));
        }
        int supports = 0;
        for (int j = 0; j < 4; j++) {
            const bool front = j < 2;
            const float s = (j % 2 ? -1.f : 1.f);
            V sole = front ? v(.132f - .005f * s, 0, .045 * s) : v(-.126f - .018f * s, 0, .058 * s);
            V ankle = front ? v(.116 - .005 * s, .038, .043 * s) : v(-.161 - .006 * s, .059, .049 * s);
            V joint = front ? v(.089 - .006 * s, .128, .052 * s) : v(-.094, .127, .052 * s);
            V attach = front ? v(.124, .229, .045 * s) : v(-.124, .228, .044 * s);
            int k = 14 + j * 4;
            V at = root + p.b[k].apply(attach), bend = root + p.b[k + 1].apply(joint);
            V heel = root + p.b[k + 2].apply(ankle), pad = root + p.b[k + 3].apply(sole);
            auto& m = metrics[j];
            m.extend = std::max({m.extend, simd_distance(at, bend) / simd_distance(attach, joint),
                                 simd_distance(bend, heel) / simd_distance(joint, ankle),
                                 simd_distance(heel, pad) / simd_distance(ankle, sole)});
            m.knee = std::min(m.knee, angle(at - bend, heel - bend));
            m.hock = std::min(m.hock, angle(bend - heel, pad - heel));
            m.heelGap = std::min(m.heelGap, at.y - pad.y);
            bool swing = false;
            for (auto& step : Landing::steps)
                if (step.limb == j && u > step.start && u < step.land)
                    swing = true;
            if (!swing)
                ++supports;
            if (frames) {
                m.velocity = std::max(m.velocity, simd_distance(m.previousKnee, bend) * 120);
                assert(pad.x >= m.previousPaw.x - 1e-6f);
                if (!swing && simd_distance(Landing::foot(u, j),
                                            Landing::foot(ScoreMotion::localTime(sample - 400) -
                                                              ScoreMotion::footfall,
                                                          j)) < 1e-7f)
                    m.slip = std::max(m.slip, simd_distance(m.previousPaw, pad));
            }
            m.previousKnee = bend;
            m.previousPaw = pad;
        }
        assert(supports >= 2);
        frames++;
    }
    printf("120 Hz: %d poses x %zu vertices. Rim %.3f mm, tile %.3f mm, max hip-to-rib %.2f mm\n",
           frames, mesh.size(), rim * 1000, tile * 1000, torso * 1000);
    assert(rim >= 0 && tile > -.0001f && torso < .248f);
    int i = 0;
    for (auto& m : metrics) {
        printf("limb %d max length ratio %.5f min joint angles %.1f/%.1f deg min vertical reach %.1f "
               "mm max knee speed %.3f m/s slip %.6f mm\n",
               i++, m.extend, m.knee, m.hock, m.heelGap * 1000, m.velocity, m.slip * 1000);
        assert(m.extend < 1.001f && m.knee > 55 && m.hock > 60 && m.heelGap > .14f && m.velocity < 2 &&
               m.slip < 1e-6f);
    }
    // Independently measure the first intersection with the water plane of the
    // actual compressed, skinned front paw around the PCM transient.
    constexpr int cue = 7094457;
    int crossing = 0;
    for (int sample = cue - 4800; sample <= cue + 10; sample++) {
        beginScene(sample);
        Tabby::Pose p;
        p.pose(timeSec, timeSec - ScoreMotion::footfall);
        for (auto& pt : toe)
            if (pt.deform(p).y <= -.01f) {
                crossing = sample;
                break;
            }
        if (crossing)
            break;
    }
    printf("First water contact %d (%.7f s)\n", crossing, crossing / 48000.);
    assert(crossing == cue);
}
