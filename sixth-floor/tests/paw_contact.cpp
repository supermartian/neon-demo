// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Probe the IK end effectors in the frame of the treadle, sill and water.
#include "src/Show.hpp"
int main() {
    using namespace Puppet;
    float boardError = 0, descentError = 0, maxLift[2] = {};
    int n = 0, m = 0;
    for (int shot : {11, 39}) {
        const int a = ScoreMotion::cuts[shot], end = ScoreMotion::cuts[shot + 1];
        for (int sample = a; sample < end; sample += 400) {
            beginScene(sample);
            float u = timeSec - ScoreMotion::footfall;
            Tabby::Pose p;
            p.pose(timeSec, shot == 11 ? 0 : u);
            int contact = 0;
            for (int j = 0; j < 4; ++j) {
                float side = j & 1 ? -1 : 1;
                V rest = j < 2 ? v(.132f - .005f * side, 0, .045f * side)
                               : v(-.126f - .018f * side, 0, .058f * side);
                V q = p.b[17 + j * 4].apply(rest);
                if (shot == 11) {
                    V world = v(-.043, 0, -.046) + .91f * simd_act(Tabby::around(-1.21f, 1), q);
                    V onPlate = simd_act(
                        Tabby::around(.175f * sinf(ScoreMotion::pedalPhase(sample)), 0), world);
                    assert(fabsf(onPlate.x) < .212f && fabsf(onPlate.z + .045f) < .1985f);
                    float h = onPlate.y - .006f;
                    assert(h >= -.00001f && h < .03601f);
                    if (j < 2)
                        maxLift[j] = std::max(h, maxLift[j]);
                    if (j >= 2 || h < .00001f) {
                        boardError = std::max(boardError, fabsf(h));
                        ++contact;
                    }
                } else {
                    V absolute = Landing::root(u) + q;
                    V target = Landing::foot(u, j);
                    descentError = std::max(descentError, simd_distance(absolute, target));
                    assert(absolute.y >= -.01501f);
                }
            }
            if (shot == 11) {
                assert(contact >= 3);
                ++n;
            } else
                ++m;
        }
    }
    assert(boardError < .000011f && descentError < .000001f &&
           std::min(maxLift[0], maxLift[1]) > .0359f);
    int hits = 0;
    for (auto k : Landing::steps)
        if (k.h < 0) {
            V at = Landing::foot(k.land, k.limb);
            assert(fabsf(at.y - k.h) < 1.e-6 &&
                   simd_distance(at, Landing::foot(k.land + .03f, k.limb)) < 1.e-6);
            ++hits;
        }
    printf("120 Hz IK anchors: pedal %d poses, >=3 contacts, threshold 0.01 mm, support error %.6f mm, "
           "forepaw lifts %.3f %.3f mm\n",
           n, boardError * 1000, maxLift[0] * 1000, maxLift[1] * 1000);
    printf("sill %d poses, foot goal max error %.6f mm, %d entries held for at least 30 ms\n", m,
           descentError * 1000, hits);
}
