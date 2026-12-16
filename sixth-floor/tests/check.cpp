// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#include "../sound/PCM.hpp"
#include <cmath>
#include <vector>
#include <chrono>
#include <cstdio>
#include <cassert>
int main(int argc, char** argv) {
    using namespace Music;
    prepare();
    assert(readyFrames == 8192);
    float back[512], forward[512], initial[512];
    render(initial, 0, 256);
    render(forward, 96000, 256);
    assert(readyFrames == 98304);
    render(back, 0, 256);
    assert(readyFrames == 98304 && !memcmp(back, initial, sizeof(initial)));
    puts("8192-frame prefetch, uncached forward seek and replay passed");
    FILE* ref = fopen("sound/Envelopes.u8", "rb");
    assert(ref);
    for (int i = 0; i < 15000; i++)
        for (int c = 0; c < 8; c++) {
            int b = fgetc(ref);
            assert(b == envelopes()[15000 * c + i]);
            assert(curve(c, i * 480) == float(b) / 255.f);
        }
    assert(fgetc(ref) == EOF);
    fclose(ref);
    puts("120000 curve samples exact");
    std::vector<float> out(frames * 2);
    auto begin = std::chrono::steady_clock::now();
    std::vector<double> times;
    int n = 512;
    for (int s = 0; s < frames; s += n) {
        auto t = std::chrono::steady_clock::now();
        render(out.data() + 2 * s, s, std::min(n, frames - s));
        times.push_back(
            std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t).count());
    }
    auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
    std::sort(times.begin(), times.end());
    printf("render %.3f s, in 512-frame blocks us P50/P95/P99/max %.1f %.1f %.1f %.1f\n", seconds,
           times[times.size() / 2], times[times.size() * 95 / 100], times[times.size() * 99 / 100],
           times.back());
    assert(readyFrames == frames && decoder == nullptr);
    // Compare against the same decode in each process. AudioToolbox may round
    // the final bit differently across independent runs.
    for (size_t i = 0; i < out.size(); i++)
        assert(out[i] == float(pcm[i]) / 32768.f);
    puts("All 14400000 conversions exact against the decoder's PCM16");
    float hi = 0;
    double ss = 0, dc = 0;
    for (float x : out) {
        assert(std::isfinite(x));
        hi = std::max(hi, std::fabs(x));
        ss += x * x;
        dc += x;
    }
    printf("peak %.6f RMS %.6f DC %.7f\n", hi, std::sqrt(ss / out.size()), dc / out.size());
    assert(hi <= 1 && hi > .1 && out[0] == 0 && out.back() == 0);
    float buf[2 * 1112];
    auto verify = [&](int s, int n) {
        render(buf, s, n);
        for (int k = 0; k < n * 2; k++) {
            assert(buf[k] == ((s + k / 2 < 0 || s + k / 2 >= frames) ? 0 : out[2 * s + k]));
        }
        for (int t = 0; t < tracks; t++) {
            float p = pulse(t, s, .25f);
            assert(p >= 0 && p <= 1.00001f);
        }
    };
    for (int len : {1, 127, 128, 255, 256, 511, 512, 1112}) {
        verify(-3, len);
        verify(frames - 3, len);
        for (int j = 0; j < 125; j++)
            verify((j * 670269u) % frames, len);
    }
    puts("seek, callback length, tail silence and pulse range OK");
    if (argc == 2) {
        FILE* f = fopen(argv[1], "wb");
        assert(f && fwrite(out.data(), sizeof(float), out.size(), f) == out.size());
        fclose(f);
    }
}
