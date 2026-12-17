// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#ifdef __wasm__
#include <array>
namespace Music {
constexpr int rate = 48000, frames = 7200000;
inline std::array<uint8_t, 120000> tracks;
inline const auto& envelopes() { return tracks; }
#else
#include <arm_neon.h>
#include "Recording.hpp"
#include <compression.h>
#include <array>
extern "C" const uint8_t curves[], curvesEnd[];
namespace Music {

inline const auto& envelopes() {
    static const auto data = []() {
        std::array<uint8_t, 120000> a;
        if (compression_decode_buffer(a.data(), a.size(), curves,
                                      uintptr_t(curvesEnd) - uintptr_t(curves), nullptr,
                                      COMPRESSION_LZMA) != a.size())
            abort();
        return a;
    }();
    return data;
}
inline void render(float* dst, int start, int n) {
    if (n <= 0)
        return;
    if (start < 0) {
        int pad = std::min(n, -start);
        std::memset(dst, 0, pad * 8);
        dst += 2 * pad;
        n -= pad;
        start += pad;
    }
    if (n <= 0)
        return;
    if (start >= frames) {
        std::memset(dst, 0, n * 8);
        return;
    }
    if (start + n > frames) {
        int left = frames - start;
        std::memset(dst + 2 * left, 0, (n - left) * 8);
        n = left;
    }
    decodeTo(start + n);
    auto src = pcm.data() + start * 2;
    int i = 0;
#ifndef SCALAR
    for (; i + 8 <= 2 * n; i += 8) {
        int16x8_t s = vld1q_s16(src + i);
        vst1q_f32(dst + i, vcvtq_n_f32_s32(vmovl_s16(vget_low_s16(s)), 15));
        vst1q_f32(dst + i + 4, vcvtq_n_f32_s32(vmovl_high_s16(s), 15));
    }
#endif
    for (; i < 2 * n; ++i)
        dst[i] = src[i] * (1.f / 32768);
}
#endif
// The eight 100 Hz envelopes are stored by track. Interpolate on the
// sample clock so arbitrary seeks land on exactly the same animation state.
inline float curve(int tr, int s) {
    if (s < 0 || s >= frames || unsigned(tr) >= 8)
        return 0;
    const auto& spectrum = envelopes();
    int a = tr * 15000 + s / 480;
    return (spectrum[a] +
            (spectrum[std::min(a + 1, tr * 15000 + 14999)] - spectrum[a]) * ((s % 480) / 480.f)) /
           255.f;
}
inline float pulse(int tr, int s, float decay) {
    if (s < 0 || s >= frames || decay <= 0)
        return 0;
    float v = curve(tr, s);
    for (int k = 1; k <= 6; ++k)
        v = std::max(v, curve(tr, s - int(decay * rate * .22f * k)) * (1.f / (1.f + k * .32f)));
    return v;
}
} // namespace Music
