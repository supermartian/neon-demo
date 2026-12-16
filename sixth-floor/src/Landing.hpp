// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// Paw coordinates are stationary during support. Time zero is the splash in the edited score.
namespace Landing {
constexpr float yaw = -1.747f;
inline V world(V q) {
    return V{-.535f, .0f, 7.223f} +
           V{q.x * cosf(yaw) + q.z * sinf(yaw), q.y, -q.x * sinf(yaw) + q.z * cosf(yaw)};
}
inline V root(float t) {
    constexpr float ts[] = {-1.59f, -1.01f, -.55f, 0, .38f, .79f, 1.2f, 1.63f, 2.16f};
    constexpr float px[] = {0, .012f, .074f, .191f, .289f, .414f, .535f, .602f, .611f};
    constexpr float speed[] = {0, .065f, .185f, .27f, .27f, .31f, .23f, .054f, 0};
    int i = std::clamp(int(std::upper_bound(ts, ts + 9, t) - ts) - 1, 0, 7);
    float d = ts[i + 1] - ts[i], u = sat((t - ts[i]) / d);
    float x = mix(px[i], px[i + 1], u * u * (3 - 2 * u)) +
              d * u * (1 - u) * ((1 - u) * speed[i] - u * speed[i + 1]);
    return {x, 0, 0};
}
// Near and far paws have slightly different offsets in the standing mesh.
constexpr float sill[] = {.168f, .1658f, .169f, .1659f};
struct Step {
    int limb;
    float start, land, x, h, arc;
};
constexpr Step steps[] = {
    {2, -1.21f, -.88f, -.022f, sill[2], .028f}, {0, -.78f, 0, .397f, -.0117668f, .031f},
    {3, -.86f, -.52f, .092f, sill[3], .025f},   {2, -.501f, -.201f, .166f, sill[2], .024f},
    {1, -.192f, .269f, .486f, -.015f, .010f},   {3, .285f, .935f, .354f, -.015f, .019f},
    {0, .325f, .674f, .656f, -.015f, .039f},    {2, .684f, 1.131f, .453f, -.015f, .012f},
    {1, .953f, 1.373f, .777f, -.015f, .038f},   {3, 1.206f, 1.610f, .525f, -.015f, .033f}};
inline V foot(float t, int limb, float* roll = nullptr) {
    float sign = (limb & 1) ? -1.f : 1.f;
    constexpr float start[] = {.118f, .149f, -.151f, -.108f};
    V at = {start[limb], sill[limb], (limb >= 2 ? .052f : .045f) * sign};
    for (auto& k : steps)
        if (k.limb == limb && t > k.start) {
            float u = sat((t - k.start) / (k.land - k.start));
            bool drop = k.h < at.y - .02f;
            float reach = smooth(.0f, drop ? .78f : 1.f, u);
            float hold = limb == 2 ? .26f : limb == 1 ? .203f : .39f;
            float settle = smooth(drop ? hold : 0.f, 1.f, u);
            float lift = sinf(PI * sat(u / (drop ? .58f : 1.f)));
            lift *= lift;
            float swing = sinf(PI * u);
            swing *= swing;
            if (roll)
                *roll = drop ? -.49f * swing : -.39f * swing * cosf(PI * u * .79f);
            at.x = mix(at.x, k.x, reach);
            at.y = mix(at.y, k.h, settle) + k.arc * lift;
            if (k.land == 0)
                at.y += .060f * u * u * (1 - u);
            at.z += (limb < 2 ? .014f : .012f) * sign * swing;
        }
    return at;
}
} // namespace Landing
