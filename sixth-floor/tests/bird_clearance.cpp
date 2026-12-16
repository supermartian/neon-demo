// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include "src/World.hpp"
struct Box {
    V lo = V{1, 1, 1} * 1e7f, hi = -lo;
    float minEye = 1e7f;
    void add(V p, V size = {}) {
        lo = simd_min(lo, p - size);
        hi = simd_max(hi, p + size);
        minEye =
            std::min(minEye, simd_length_squared(simd_max(simd_abs(p - frame.eye.xyz) - size, V{})));
    }
    float gap(Box other) const {
        V sep = simd_max(lo - other.hi, other.lo - hi);
        return simd_reduce_max(sep);
    }
};
std::vector<Box> birds;
int nest = 0;
// The test build wraps top-level bird calls, including any suspended cargo.
// Nested calls contribute geometry to their parent's box without duplicating it.
struct BoundsGuard {
    size_t n[6], m = tris.size(), m2 = skin.size();
    BoundsGuard() {
        nest++;
        for (int i = 0; i < RawMesh; i++)
            n[i] = batches[i].size();
    }
    ~BoundsGuard() {
        if (--nest > 0)
            return;
        Box b;
        for (size_t k = m2; k < skin.size(); ++k)
            b.add(skin[k].p.xyz);
        for (size_t k = m; k < tris.size(); ++k)
            b.add(tris[k].p.xyz);
        for (int i = 0; i < RawMesh; i++)
            for (size_t k = n[i]; k < batches[i].size(); ++k) {
                auto& o = batches[i][k];
                V a = simd_abs(o.a.xyz), d = simd_abs(o.b.xyz), c = simd_abs(o.c.xyz);
                if (i == BoxMesh)
                    b.add(o.p.xyz, (a + d + c) * .5f);
                if (i == BallMesh)
                    b.add(o.p.xyz, a + d + c);
                if (i == CylMesh) {
                    b.add(o.p.xyz, (a + c) * o.a.w);
                    b.add(o.p.xyz + o.b.xyz, (a + c) * o.b.w);
                }
                if (i == RingMesh)
                    b.add(o.p.xyz, (a + c) * (o.a.w + o.b.w) + d * o.b.w);
            }
        birds.push_back(b);
    }
};
#define TRACK_BIRD_BOUNDS
#include "src/Show.hpp"
struct Measure {
    float val = 9999, t = 0;
    void test(float v) {
        if (v < val) {
            val = v;
            t = timeSec;
        }
    }
};
struct Audit {
    int frames = 0, number = 0, overlap = 0;
    Measure camera, pairs, ground, wall;
};
Audit reports[41];
int main() {
    Measure mirror, impact, tank;
    int lens = 0, mirrors = 0;

    for (int step = 0; step < 9000; step++) {
        int at = step * 800;
        if (ScoreMotion::localTime(at) < 86.25f || ScoreMotion::localTime(at) >= 138.75f)
            continue;
        birds.clear();
        float t = ScoreMotion::localTime(at);
        bool blur = t >= 99.375f && t < 127.5f;
        Frame lensFrame{};
        if (blur) {
            beginScene(at);
            Stork::flight = 1;
            Stork::hinge = .009f;
            if (t < 120)
                Stork::fly(t, true);
            else
                Block::runway(t, true);
            lensFrame = frame;
            lens++;
            assert(!tris.size() && !skin.size() && !level);
            for (auto& b : batches)
                assert(!b.size());
        }
        compose(at);
        if (blur) {
            assert(memcmp(&frame.eye, &lensFrame.eye, 4 * sizeof(F4)) == 0);
            assert(!following);
        }

        int idx =
            int(std::upper_bound(ScoreMotion::cuts, ScoreMotion::cuts + 41, at) - ScoreMotion::cuts);
        Audit& r = reports[idx];
        r.frames++;
        r.number += birds.size();
        if (idx == 29) {
            V p = simd_abs(frame.eye.xyz - V{-218.2f, 21.72f, 15.87f}) - V{1.47f, 3.57f, 1.47f};
            tank.test(simd_reduce_max(p));
        }
        if (idx == 33) {
            float y = Block::Skim{}.claw(t).y;
            auto b = birds.back();
            float err = fabsf(b.lo.y - y);
            if (err > .01f)
                printf("toe %.4f %.4f %.4f\n", timeSec, y, b.lo.y);
            impact.test(-err);
        }
        auto test = [&](Box b, V origin, V half) {
            Box s;
            s.add(origin, half);
            r.wall.test(b.gap(s));
        };
        std::sort(birds.begin(), birds.end(), [](Box a, Box b) { return a.lo.z < b.lo.z; });
        for (size_t i = 0; i < birds.size(); i++) {
            Box b = birds[i];
            r.camera.test(sqrtf(b.minEye));
            r.ground.test(b.lo.y);
            for (size_t j = i + 1; j < birds.size(); j++) {
                auto c = birds[j];
                if (c.lo.z - b.hi.z > 26)
                    break;
                float d = b.gap(c);
                r.pairs.test(d);
                if (d < 0)
                    r.overlap++;
            }
            if (idx <= 27)
                test(b, V{0, 9, -3.8f}, V{14, 9, 6.2f});
            if (idx == 28)
                test(b, V{60, 10.5f, -64}, V{180, 10.5f, 64.6f});
            if (idx == 29) {
                test(b, V{-218.2f, 21.72f, 15.87f}, V{1.47f, 3.57f, 1.47f});
                test(b, V{-243, 10.5f, -9}, V{61, 10.5f, 63});
            }
            if (idx == 34)
                test(b, V{0, 26, 1.8f}, V{8.65f, 26, 6.35f});
            if (idx == 37)
                test(b, V{284, 10.5f, 0}, V{24, 10.5f, 150});
            if (idx >= 36)
                test(b, V{120, 46, 1.8f}, V{152, 46, 6.35f});
        }
        if (idx == 31) {
            birds.clear();
            Stork::reflection(timeSec);
            mirrors += birds.size();
            for (size_t i = 0; i < birds.size(); i++)
                for (size_t j = i + 1; j < birds.size(); j++)
                    mirror.test(birds[i].gap(birds[j]));
        }
    }
    printf("lens %d matched, reflected birds %d min gap %.4f, eye-tank %.4f, max claw mismatch %.5f\n",
           lens, mirrors, mirror.val, tank.val, -impact.val);
    for (int i = 0; i < 41; i++) {
        auto& r = reports[i];
        if (!r.frames)
            continue;
        printf("shot %02d frames %d birds %d overlaps %d pair %.3f@%.2f eye %.3f@%.2f terrain "
               "%.3f@%.2f wall %.3f@%.2f\n",
               i, r.frames, r.number, r.overlap, r.pairs.val, r.pairs.t, r.camera.val, r.camera.t,
               r.ground.val, r.ground.t, r.wall.val, r.wall.t);
    }
}
