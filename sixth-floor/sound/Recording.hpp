// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cstdint>
#include <cstring>
extern "C" const uint8_t recording[], recordingEnd[];
#include <AudioToolbox/AudioToolbox.h>

namespace Music {
constexpr int rate = 48000, frames = 7200000, tracks = 6;
inline std::vector<int16_t> pcm;
inline size_t byteCount() {
    return uintptr_t(recordingEnd) - uintptr_t(recording);
}
inline SInt64 length(void*) {
    return byteCount();
}
inline OSStatus read(void*, SInt64 pos, UInt32 count, void* out, UInt32* actual) {
    if (pos < 0)
        return kAudioFilePositionError;
    *actual = pos >= length(nullptr) ? 0 : std::min<size_t>(count, byteCount() - pos);
    if (*actual)
        memcpy(out, recording + pos, *actual);
    return noErr;
}
inline void checked(OSStatus err) {
    if (err) {
        fprintf(stderr, "AudioToolbox error %d\n", int(err));
        exit(7);
    }
}
// One producer owns the decoder. Pages are cached by absolute sample index so
// replay, reverse seeks and pause never re-prime the HE-AAC overlap window.
inline AudioFileID file = nullptr;
inline ExtAudioFileRef decoder = nullptr;
inline UInt32 readyFrames = 0;
inline float scratch[8192 * 2];
// Grow the cache in 8192-frame pages. A forward seek decodes through the
// gap exactly once. A backward seek only changes the reader's sample index.
inline void decodeTo(UInt32 end) {
    if (end <= readyFrames)
        return;
    end = std::min<UInt32>(frames, ((end + 8191) / 8192) * 8192);
    pcm.resize(end * 2);
    while (readyFrames < end) {
        UInt32 count = std::min<UInt32>(8192, end - readyFrames);
        AudioBufferList b = {1, {{2, count * 8, scratch}}};
        checked(ExtAudioFileRead(decoder, &count, &b));
        if (!count) {
            fprintf(stderr, "Short audio: %u\n", readyFrames);
            exit(7);
        }
        // Keep transients below hard clipping after the perceptual decoder.
        for (unsigned i = 0; i < count * 2; i++) {
            float x = scratch[i], a = fabsf(x);
            if (a > .88f)
                x = copysignf(.88f + .119f * (a - .88f) / (a - .761f), x);
            pcm[2 * readyFrames + i] = int16_t(lrintf(x * 32767.f));
        }
        if (readyFrames == 0)
            pcm[0] = pcm[1] = 0;
        readyFrames += count;
        if (readyFrames == frames)
            pcm[2 * frames - 2] = pcm[2 * frames - 1] = 0;
    }
    if (readyFrames == frames) {
        checked(ExtAudioFileDispose(decoder));
        decoder = nullptr;
        checked(AudioFileClose(file));
        file = nullptr;
    }
}
inline void prepare() {
    checked(
        AudioFileOpenWithCallbacks(&file, read, nullptr, length, nullptr, kAudioFileM4AType, &file));
    checked(ExtAudioFileWrapAudioFileID(file, false, &decoder));
    AudioStreamBasicDescription fmt = {
        rate, kAudioFormatLinearPCM, kAudioFormatFlagsNativeFloatPacked, 8, 1, 8, 2, 32, 0};
    checked(
        ExtAudioFileSetProperty(decoder, kExtAudioFileProperty_ClientDataFormat, sizeof(fmt), &fmt));
    pcm.reserve(2 * frames);
    decodeTo(8192);
}
} // namespace Music
