// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
#ifdef __wasm__
inline uint8_t tabbySkin[2097152];
#else
#include <compression.h>
extern "C" const uint8_t tabbySkin[], tabbySkinEnd[];
#endif
namespace Tabby {
// Decode the column deltas once and retain an aligned indexable buffer.
inline const uint32_t* meshData() {
    static const auto decoded = []() {
        uint32_t n, m;
        memcpy(&n, tabbySkin, 4);
        memcpy(&m, tabbySkin + 4, 4);
        const size_t bytes = size_t(n) * 20 + size_t(m) * 2;
        std::vector<uint8_t> planes(bytes);
        std::vector<uint32_t> raw(2 + (bytes + 3) / 4);
#ifdef __wasm__
        if (bytes > sizeof(tabbySkin) - 8)
            abort();
        memcpy(planes.data(), tabbySkin + 8, bytes);
#else
        if (compression_decode_buffer(planes.data(), bytes, tabbySkin + 8,
                                      uintptr_t(tabbySkinEnd) - uintptr_t(tabbySkin) - 8, nullptr,
                                      COMPRESSION_LZMA) != bytes)
            abort();
#endif
        raw[0] = n;
        raw[1] = m;
        auto vertices = reinterpret_cast<uint8_t*>(raw.data() + 2);
        // Zigzag restores the signed delta. Accumulation wraps in 16 bits
        // for UVs and indices that cross the signed integer boundary.
        auto restore16 = [&](size_t start, unsigned count, uint8_t* out, unsigned stride) {
            uint16_t last = 0;
            for (unsigned i = 0; i < count; i++) {
                int z = planes[start + i] + 256 * planes[start + count + i];
                last += (z >> 1) ^ -(z & 1);
                memcpy(out + stride * i, &last, 2);
            }
        };
        for (unsigned j : {0, 2, 4, 16, 18})
            restore16(j * n, n, vertices + j, 20);
        for (unsigned j = 6; j < 16; j++) {
            uint8_t v = 0;
            for (unsigned i = 0; i < n; i++)
                vertices[i * 20 + j] = (v += planes[j * n + i]);
        }
        restore16(20 * n, m, vertices + 20 * n, 2);
        return raw;
    }();
    return decoded.data();
}
} // namespace Tabby
