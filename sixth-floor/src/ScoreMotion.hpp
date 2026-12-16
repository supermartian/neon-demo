// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// The PCM timeline drives a separate, elastic clock for choreography.
namespace ScoreMotion {
template <int N> struct Rail {
    static constexpr int count = N;
    int x[N + 1];
    float position(int sample) const {
        // A unit of travel per attack. Coast through exterior intervals at the adjacent rate.
        int lo = 0, hi = count;
        while (lo + 1 < hi) {
            int mid = (lo + hi) / 2;
            if (x[mid] <= sample)
                lo = mid;
            else
                hi = mid;
        }
        return float(lo) + float(sample - x[lo]) / float(x[lo + 1] - x[lo]);
    }
};

#include "../sound/Motion.inc"
constexpr float splash = 144.39f, footfall = 147.84f;
// Map an absolute sample to a point between two animation coordinates.
// Blending linear and cubic progress keeps both authored endpoints fixed.
inline float localTime(int sample) {
    const int j = std::clamp(int(std::upper_bound(cuts, cuts + 41, sample) - cuts) - 1, 0, 39);
    float u = sat(float(sample - cuts[j]) / float(cuts[j + 1] - cuts[j]));
    u += ease[j] * (u * u * (3 - 2 * u) - u);
    return mix(local[j], local[j + 1], u);
}
inline float needlePosition(int s) {
    return std::max(0.f, stitches.position(s));
}
inline float pedalPhase(int s) {
    float q = s < stitches.x[0] ? pedal.position(s) : pedal.count + .25f * needlePosition(s);
    return PI * (.5f + q);
}
inline float wheelPhase(int s) {
    if (s >= stitches.x[0])
        return TAU * needlePosition(s) + PI;
    if (s >= pedal.x[0])
        return PI * (pedal.position(s) - pedal.count + 1);
    return PI * (spokes.position(s) - spokes.count - pedal.count + 1);
}
inline float flightPhase(int s) {
    float f = flight.position(s);
    // Downstroke at each selected kick, slightly longer recovery on the upstroke.
    return TAU * f - PI * .5f + .15f * (1.f - cosf(TAU * f));
}
inline float melody(int s) {
    return (Music::curve(6, s) - .43f) * 1.53f;
}
} // namespace ScoreMotion
