// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#import <AppKit/AppKit.h>
#import <AudioToolbox/AudioToolbox.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <ImageIO/ImageIO.h>
#include "Data.hpp"
#include "Mesh.hpp"
#include "Show.hpp"
constexpr int W = 1920, H = 1080, Rate = 48000, Frames = 7200000, Step = 800;
extern "C" const uint8_t introData[];
using Tex = id<MTLTexture>;
using Buf = id<MTLBuffer>;
using Pass = id<MTLRenderCommandEncoder>;
using Pipe = id<MTLRenderPipelineState>;
static id<MTLDevice> gpu;
static id<MTLCommandQueue> queue;
static id<MTLDepthStencilState> lessZ, moreZ;
static id<MTLLibrary> lib;
static Pipe shadowPS, skyPS, scenePS, reflectionPS, blurPS, lightPS, finishPS, skyMS, skinPS;
static Buf vbo, ibo;
struct Slot {
    Buf inst, poly, membrane;
};
static Slot slots[3];
static unsigned seq;
static dispatch_semaphore_t ready;
static Tex geoColor, geoDepth, indirect, shadowZ, hdr, depth, screen, through, mirror, mirrorZ, smallA,
    smallB, tinyA, tinyB;
static Geometry mesh;
constexpr auto rgba = MTLPixelFormatRGBA16Float, bgra = MTLPixelFormatBGRA8Unorm,
               zfmt = MTLPixelFormatDepth32Float;
#include "Maps.hpp"
static Tex target(MTLPixelFormat f, int w = W, int h = H) {
    auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:w height:h mipmapped:NO];
    d.storageMode = MTLStorageModePrivate;
    d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    return [gpu newTextureWithDescriptor:d];
}
static Pipe pipeline(NSString* vs, NSString* fs, MTLPixelFormat fmt, bool z = false, int samples = 1,
                     bool alpha = false) {
    auto d = [MTLRenderPipelineDescriptor new];
    d.rasterSampleCount = samples;
    d.vertexFunction = [lib newFunctionWithName:vs];
    if (fs) {
        d.fragmentFunction = [lib newFunctionWithName:fs];
        d.colorAttachments[0].pixelFormat = fmt;
    }
    if (alpha) {
        auto a = d.colorAttachments[0];
        a.blendingEnabled = YES;
        a.sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
        a.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
        a.sourceAlphaBlendFactor = MTLBlendFactorZero;
        a.destinationAlphaBlendFactor = MTLBlendFactorOne;
    }
    if (z)
        d.depthAttachmentPixelFormat = zfmt;
    NSError* e = nil;
    auto s = [gpu newRenderPipelineStateWithDescriptor:d error:&e];
    if (!s) {
        NSLog(@"PSO %@", e);
        exit(3);
    }
    return s;
}
static Tex transient(MTLPixelFormat f, int n) {
    auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:W height:H mipmapped:NO];
    d.textureType = MTLTextureType2DMultisample;
    d.sampleCount = n;
    d.storageMode = MTLStorageModeMemoryless;
    d.usage = MTLTextureUsageRenderTarget;
    return [gpu newTextureWithDescriptor:d];
}
// Allocate the render graph once. Only the three submission slots rotate each frame.
// Offscreen capture and interactive playback share every pipeline and target.
static void setup() {
    gpu = MTLCreateSystemDefaultDevice();
    if (!gpu) {
        fprintf(stderr, "Metal unavailable\n");
        exit(2);
    }
    queue = [gpu newCommandQueue];
    ready = dispatch_semaphore_create(3);
    std::vector<uint8_t> text(Raw);
    if (compression_decode_buffer(text.data(), Raw, introData, Packed, nullptr, COMPRESSION_LZMA) !=
        Raw)
        exit(3);
    auto msl = reinterpret_cast<const char*>(text.data());
    NSError* err = nil;
    lib = [gpu newLibraryWithSource:[NSString stringWithUTF8String:msl] options:nil error:&err];
    if (!lib) {
        NSLog(@"MSL %@", err);
        exit(4);
    }
    prepareMaps();
    shadowPS = pipeline(@"worldVS", nil, MTLPixelFormatInvalid, true);
    skyPS = pipeline(@"fullVS", @"background", rgba, true);
    constexpr int samples = 4;
    skyMS = pipeline(@"fullVS", @"background", rgba, true, samples);
    scenePS = pipeline(@"worldVS", @"surface", rgba, true, samples);
    skinPS = pipeline(@"worldVS", @"surface", rgba, true, samples, true);
    geoColor = transient(rgba, samples);
    geoDepth = transient(zfmt, samples);
    indirect = target(rgba, W / 2, H / 2);
    lightPS = pipeline(@"fullVS", @"illumination", rgba);
    reflectionPS = pipeline(@"worldVS", @"reflection", rgba, true);
    mirror = target(rgba, 1280, 720);
    mirrorZ = target(zfmt, 1280, 720);
    blurPS = pipeline(@"fullVS", @"blur", rgba);
    finishPS = pipeline(@"fullVS", @"finish", bgra);
    auto z = [MTLDepthStencilDescriptor new];
    z.depthCompareFunction = MTLCompareFunctionLessEqual;
    z.depthWriteEnabled = YES;
    lessZ = [gpu newDepthStencilStateWithDescriptor:z];
    z.depthCompareFunction = MTLCompareFunctionGreater;
    moreZ = [gpu newDepthStencilStateWithDescriptor:z];
    vbo = [gpu newBufferWithBytes:mesh.v.data() length:mesh.v.size() * sizeof(Vertex) options:0];
    ibo = [gpu newBufferWithBytes:mesh.i.data() length:mesh.i.size() * 2 options:0];
    shadowZ = target(zfmt, 3072, 3072);
    hdr = target(rgba);
    depth = target(zfmt);
    screen = target(bgra);
    through = target(bgra);
    smallA = target(rgba, W / 4, H / 4);
    smallB = target(rgba, W / 4, H / 4);
    tinyA = target(rgba, W / 12, H / 12);
    tinyB = target(rgba, W / 12, H / 12);
}
static Pass startPass(id<MTLCommandBuffer> cmd, Tex out, Tex z = nil, bool sun = false) {
    auto d = [MTLRenderPassDescriptor renderPassDescriptor];
    if (out) {
        auto col = d.colorAttachments[0];
        col.texture = out;
        col.loadAction = MTLLoadActionDontCare;
        col.storeAction = MTLStoreActionStore;
    }
    if (z) {
        d.depthAttachment.texture = z;
        d.depthAttachment.loadAction = MTLLoadActionClear;
        d.depthAttachment.storeAction = MTLStoreActionStore;
        d.depthAttachment.clearDepth = sun ? 1 : 0;
    }
    if (out == hdr && z == depth) {
        auto col = d.colorAttachments[0];
        col.texture = geoColor;
        col.resolveTexture = hdr;
        col.storeAction = MTLStoreActionMultisampleResolve;
        d.depthAttachment.texture = geoDepth;
        d.depthAttachment.resolveTexture = depth;
        d.depthAttachment.storeAction = MTLStoreActionMultisampleResolve;
        d.depthAttachment.depthResolveFilter = MTLMultisampleDepthResolveFilterMax;
    }
    return [cmd renderCommandEncoderWithDescriptor:d];
}
static void full(Pass p, Pipe ps) {
    [p setRenderPipelineState:ps];
    [p drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}
static void blurPass(id<MTLCommandBuffer> cmd, Tex a, Tex b, float dx, float dy, float hi) {
    auto p = startPass(cmd, b);
    F4 u = {dx / b.width, dy / b.height, hi, 0};
    [p setFragmentBytes:&u length:16 atIndex:0];
    [p setFragmentTexture:a atIndex:0];
    full(p, blurPS);
    [p endEncoding];
}
static void ensure(Buf __strong& b, size_t bytes) {
    if (!b || b.length < bytes)
        b = [gpu newBufferWithLength:((bytes >> 16) + 1) * 65536 options:MTLResourceStorageModeShared];
}
static std::atomic<int> failed;
static std::vector<double> gpuTimes;
// The inner set is rendered through the puncture or cornea before crossing
// its surface. Encode both passes in the same queue, with separate upload slots.
// No previous drawable or accumulated transition state is required on seek.
static void renderSet(int sample, id<CAMetalDrawable> surface, Buf copy, bool sync, bool probe,
                      bool inner, float distance) {
    // Evaluate a one-frame shutter from absolute sample time, even after a seek.
    // The shutter can straddle every music cue on this continuous stretch.
    Frame prior = {};
    if (sample >= ScoreMotion::cuts[28] && sample < ScoreMotion::cuts[34]) {
        int old = std::max(ScoreMotion::cuts[28], sample - Step);
        beginScene(old);
        Stork::flight = 1;
        Stork::hinge = .009f;
        if (timeSec < 120.f)
            Stork::fly(timeSec, true);
        else
            Block::runway(timeSec, true);
        prior = frame;
        prior.fwd.w = timeSec;
    }
    compose(sample);
    if (inner)
        frame.eye.xyz += frame.fwd.xyz * distance;
    if (probe)
        frame.hor.w = 1;
    frame.lastEye = prior.eye;
    frame.lastRight = prior.right;
    frame.lastUp = prior.up;
    frame.lastForward = prior.fwd;
    bool flooded = timeSec >= 144.64f;
    bool reflective = timeSec >= 110.625f && timeSec < 116.25f;
    size_t regular[MeshCount];
    for (int j = 0; j < RawMesh; j++)
        regular[j] = batches[j].size();
    regular[RawMesh] = tris.size();
    if (reflective)
        Stork::reflection(timeSec);
    dispatch_semaphore_wait(ready, DISPATCH_TIME_FOREVER);
    auto& slot = slots[(seq++) % 3];
    size_t offsets[MeshCount] = {}, used = 0;
    for (int j = 0; j < RawMesh; j++) {
        offsets[j] = used;
        used += batches[j].size() * sizeof(Instance);
    }
    ensure(slot.inst, used);
    ensure(slot.poly, tris.size() * sizeof(Vertex));
    for (int j = 0; j < RawMesh; j++)
        if (!batches[j].empty())
            memcpy((char*)slot.inst.contents + offsets[j], batches[j].data(),
                   batches[j].size() * sizeof(Instance));
    if (!skin.empty()) {
        ensure(slot.membrane, skin.size() * sizeof(Vertex));
        memcpy(slot.membrane.contents, skin.data(), skin.size() * sizeof(Vertex));
    }
    if (!tris.empty())
        memcpy(slot.poly.contents, tris.data(), tris.size() * sizeof(Vertex));
    auto cmd = [queue commandBuffer];
    for (int job = (reflective || flooded) ? 2 : 1; job >= 0; --job) {
        bool reflect = job == 2, sun = job == 1;
        auto p = startPass(cmd, sun ? nil : (reflect ? mirror : hdr),
                           sun ? shadowZ : (reflect ? mirrorZ : depth), sun);
        if (!sun) {
            bindMaps(p);
            [p setFragmentBytes:&frame length:sizeof(frame) atIndex:0];
            full(p, reflect ? skyPS : skyMS);
            if (!reflect) {
                [p setFragmentTexture:shadowZ atIndex:0];
                [p setFragmentTexture:mirror atIndex:1];
            }
        }
        [p setDepthStencilState:sun ? lessZ : moreZ];
        [p setRenderPipelineState:sun ? shadowPS : (reflect ? reflectionPS : scenePS)];
        [p setVertexBytes:&frame length:sizeof frame atIndex:2];
        [p setVertexBuffer:vbo offset:0 atIndex:0];
        [p setVertexBuffer:slot.inst offset:0 atIndex:1];
        for (int j = 0; j < MeshCount; j++) {
            size_t skip = reflect && !flooded ? regular[j] : 0;
            size_t n = reflect ? (j == RawMesh ? tris.size() : batches[j].size()) - skip : regular[j];
            if (!n)
                continue;
            int mode[] = {j, reflect && flooded ? 2 : int(sun)};
            [p setVertexBytes:mode length:8 atIndex:3];
            if (j == RawMesh) {
                if (!tris.empty()) {
                    [p setVertexBuffer:slot.poly offset:0 atIndex:0];
                    [p drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:skip vertexCount:n];
                }
            } else {
                [p setVertexBufferOffset:offsets[j] + skip * sizeof(Instance) atIndex:1];
                [p drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                              indexCount:mesh.count[j]
                               indexType:MTLIndexTypeUInt16
                             indexBuffer:ibo
                       indexBufferOffset:2 * mesh.first[j]
                           instanceCount:n];
            }
        }
        if (job == 0 && !skin.empty()) {
            [p setRenderPipelineState:skinPS];
            [p setVertexBuffer:slot.membrane offset:0 atIndex:0];
            int mode[] = {RawMesh, 0};
            [p setVertexBytes:mode length:8 atIndex:3];
            [p drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:skin.size()];
        }
        [p endEncoding];
    }
    if (probe) {
        auto b = [cmd blitCommandEncoder];
        [b copyFromTexture:hdr
                  sourceSlice:0
                  sourceLevel:0
                 sourceOrigin:MTLOriginMake(0, 0, 0)
                   sourceSize:MTLSizeMake(W, H, 1)
                    toTexture:balconyMap
             destinationSlice:0
             destinationLevel:0
            destinationOrigin:MTLOriginMake(0, 0, 0)];
        [b generateMipmapsForTexture:balconyMap];
        [b endEncoding];
    }
    auto ao = startPass(cmd, indirect);
    [ao setFragmentBytes:&frame length:sizeof(frame) atIndex:0];
    [ao setFragmentTexture:depth atIndex:0];
    [ao setFragmentTexture:shadowZ atIndex:1];
    full(ao, lightPS);
    [ao endEncoding];
    blurPass(cmd, hdr, smallA, 1, 0, 1);
    blurPass(cmd, smallA, smallB, 0, 1, 0);
    blurPass(cmd, smallB, tinyA, 1.4, 0, 0);
    blurPass(cmd, tinyA, tinyB, 0, 1.4, 0);
    Pass p = startPass(cmd, inner ? through : surface ? surface.texture : screen);
    [p setFragmentBytes:&frame length:sizeof(frame) atIndex:0];
    bindMaps(p);
    [p setFragmentTexture:hdr atIndex:0];
    [p setFragmentTexture:smallB atIndex:1];
    [p setFragmentTexture:tinyB atIndex:2];
    [p setFragmentTexture:depth atIndex:3];
    [p setFragmentTexture:baseMap atIndex:9];
    [p setFragmentTexture:indirect atIndex:8];
    [p setFragmentTexture:inner ? screen : through atIndex:4];
    [p setFragmentBytes:&distance length:sizeof(float) atIndex:1];
    full(p, finishPS);
    [p endEncoding];
    if (copy) {
        auto b = [cmd blitCommandEncoder];
        [b copyFromTexture:screen
                         sourceSlice:0
                         sourceLevel:0
                        sourceOrigin:MTLOriginMake(0, 0, 0)
                          sourceSize:MTLSizeMake(W, H, 1)
                            toBuffer:copy
                   destinationOffset:0
              destinationBytesPerRow:W * 4
            destinationBytesPerImage:W * H * 4];
        [b endEncoding];
    }
    if (surface)
        [cmd presentDrawable:surface];
    [cmd addCompletedHandler:^(id<MTLCommandBuffer> done) {
      if (done.status != MTLCommandBufferStatusCompleted) {
          NSLog(@"GPU %@", done.error);
          failed++;
      }
      dispatch_semaphore_signal(ready);
    }];
    [cmd commit];
    if (sync) {
        [cmd waitUntilCompleted];
        gpuTimes.push_back(1000 * (cmd.GPUEndTime - cmd.GPUStartTime));
        if (cmd.status != MTLCommandBufferStatusCompleted)
            exit(5);
    }
}
static void render(int sample, id<CAMetalDrawable> surface = nil, Buf copy = nil, bool sync = true,
                   bool probe = false) {
    // Pre-roll the next set along its entrance axis. The forward displacement
    // and its derivative both reach zero at the first score sample of that set.
    float window = 0;
    for (int id : {15, 16, 23}) {
        int entry = ScoreMotion::cuts[id];
        float remain = (entry - sample) / 48000.f;
        float duration = id == 15 ? .61f : id == 16 ? 1.11f : .61f;
        if (remain <= 0 || remain >= duration)
            continue;
        float q = remain / duration;
        float dolly = id == 15 ? .24f : id == 16 ? 4.3f : 1.68f;
        renderSet(entry, nil, nil, false, false, true, -dolly * q * q);
        window = 1 - q;
    }
    renderSet(sample, surface, copy, sync, probe, false, window);
}
static void metrics(const char* name, std::vector<double> a) {
    if (a.empty())
        return;
    std::sort(a.begin(), a.end());
    fprintf(stderr, "%s n=%zu p50/95/99/max ms %.3f %.3f %.3f %.3f\n", name, a.size(), a[a.size() / 2],
            a[a.size() * 95 / 100], a[a.size() * 99 / 100], a.back());
}
// Capture times come from the same 48 kHz clock as live playback. An offline
// frame advances exactly 800 samples, independent of GPU completion time.
static int batch(int argc, char** argv) {
    bool capture = !strcmp(argv[1], "--capture"), save = !strcmp(argv[1], "--movie");
    auto buf = [gpu newBufferWithLength:W * H * 4 options:MTLResourceStorageModeShared];
    int count = capture ? argc - 2 : 9000;
    if (!capture && !save && strcmp(argv[1], "--validate"))
        return 6;
    double start = CACurrentMediaTime();
    int dim = 0;
    for (int i = 0; i < count; i++)
        @autoreleasepool {
            int p = capture ? int(llround(atof(argv[2 + i]) * Rate)) : i * Step;
            if (p < 0 || p >= Frames)
                return 7;
            bool read = save || capture || i % 15 == 0;
            render(p, nil, read ? buf : nil);
            if (save || capture) {
                if (fwrite(buf.contents, 4, W * H, stdout) != W * H)
                    return 8;
            }
            if (read && !save) {
                int lo = 765, hi = 0;
                auto s = (uint8_t*)buf.contents;
                for (int j = 0; j < W * H; j += 47) {
                    int a = s[j * 4] + s[j * 4 + 1] + s[j * 4 + 2];
                    lo = std::min(lo, a);
                    hi = std::max(hi, a);
                }
                if (hi - lo < 21 && p < Frames - 24000) {
                    dim++;
                    fprintf(stderr, "low contrast %.3f s: %d..%d\n", p / double(Rate), lo, hi);
                }
            }
            if (i % 900 == 899)
                fprintf(stderr, "%d frames %.2fs\n", i + 1, CACurrentMediaTime() - start);
        }
    metrics("GPU", gpuTimes);
    fprintf(stderr, "%d frames %d low contrast %.3fs\n", count, dim, CACurrentMediaTime() - start);
    return failed || dim;
}
// Single-producer / single-consumer ring. Changing position stops the output
// unit before resetting the cursors, so an old generation can never leak.
struct Transport {
    static constexpr int Size = 32768;
    alignas(64) float ring[Size * 2];
    alignas(64) std::atomic<int> head{0}, tail{0}, underruns{0};
    std::atomic<bool> quit{false}, paused{false};
    bool mute = false;
    AudioUnit unit = nullptr;
    std::thread worker;
    // Publish the tail only after decoding a contiguous block. The callback
    // can then read that block without locking, allocating or calling a codec.
    void fill() {
        int p = tail.load(std::memory_order_relaxed);
        while (!quit.load(std::memory_order_acquire)) {
            int room = Size - (p - head.load(std::memory_order_acquire));
            int index = p % Size, n = std::min({1024, Frames - p, Size - index, room});
            if (n < 1) {
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
                continue;
            }
            Music::render(ring + 2 * index, p, n);
            p += n;
            tail.store(p, std::memory_order_release);
        }
    }
    void stop() {
        if (unit)
            AudioOutputUnitStop(unit);
        quit.store(true);
        if (worker.joinable())
            worker.join();
    }
    void reset(int p) {
        stop();
        head = p;
        tail = p;
        quit = false;
        if (!unit)
            return;
        worker = std::thread([this] { fill(); });
        while (tail.load() < std::min(Frames, p + 8192))
            std::this_thread::yield();
        if (AudioOutputUnitStart(unit) != noErr) {
            stop();
            AudioComponentInstanceDispose(unit);
            unit = nullptr;
        }
    }
    static OSStatus callback(void* ctx, AudioUnitRenderActionFlags*, const AudioTimeStamp*, UInt32,
                             UInt32 n, AudioBufferList* data) {
        auto& s = *(Transport*)ctx;
        float* out = (float*)data->mBuffers[0].mData;
        memset(out, 0, n * 8);
        if (s.paused.load())
            return noErr;
        int p = s.head.load(std::memory_order_relaxed), want = std::min((int)n, Frames - p);
        int count = std::min(want, s.tail.load(std::memory_order_acquire) - p);
        if (count < want)
            s.underruns.fetch_add(1);
        if (!s.mute) {
            int idx = p % Size, take = std::min(Size - idx, count);
            memcpy(out, s.ring + idx * 2, take * 8);
            if (take < count)
                memcpy(out + take * 2, s.ring, (count - take) * 8);
        }
        s.head.store(p + count, std::memory_order_release);
        return noErr;
    }
    bool start(bool quiet) {
        mute = quiet;
        AudioComponentDescription d = {kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput,
                                       kAudioUnitManufacturer_Apple};
        auto c = AudioComponentFindNext(nullptr, &d);
        if (!c || AudioComponentInstanceNew(c, &unit))
            return false;
        AudioStreamBasicDescription fmt = {
            Rate, kAudioFormatLinearPCM, kAudioFormatFlagsNativeFloatPacked, 8, 1, 8, 2, 32};
        AURenderCallbackStruct cb = {callback, this};
        if (AudioUnitSetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &fmt,
                                 sizeof(fmt)) ||
            AudioUnitSetProperty(unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0,
                                 &cb, sizeof(cb)) ||
            AudioUnitInitialize(unit)) {
            AudioComponentInstanceDispose(unit);
            unit = nullptr;
            return false;
        }
        reset(0);
        return unit != nullptr;
    }
    ~Transport() {
        stop();
        if (unit)
            AudioComponentInstanceDispose(unit);
    }
};
static int play(bool verify, bool monitor) {
    auto app = [NSApplication sharedApplication];
    [app setActivationPolicy:NSApplicationActivationPolicyRegular];
    [app finishLaunching];
    auto w = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 1152, 648)
                                         styleMask:15
                                           backing:NSBackingStoreBuffered
                                             defer:NO];
    w.title = @"六楼下面还是六楼   /   ANOTHER SIXTH FLOOR";
    w.contentAspectRatio = NSMakeSize(16, 9);
    w.releasedWhenClosed = NO;
    auto layer = [CAMetalLayer layer];
    layer.device = gpu;
    layer.pixelFormat = bgra;
    layer.framebufferOnly = YES;
    layer.contentsGravity = kCAGravityResizeAspect;
    layer.displaySyncEnabled = YES;
    w.contentView.wantsLayer = YES;
    w.contentView.layer = layer;
    layer.drawableSize = CGSizeMake(W, H);
    [w center];
    if (monitor || verify)
        [w orderBack:nil];
    else {
        [w makeKeyAndOrderFront:nil];
        [app activate];
    }
    render(0);
    Transport player;
    bool audio = player.start(verify || monitor);
    bool run = true;
    if (!audio)
        fprintf(stderr, "Core Audio unavailable; silent visual playback\n");
    int shown = 0, skip = 0, lastShown = -1, missed = 0;
    double start = CACurrentMediaTime(), last = start, clock = 0;
    std::vector<double> frameTimes;
    frameTimes.reserve(12000);
    while (run && (w.visible || w.miniaturized))
        @autoreleasepool {
            while (auto e = [app nextEventMatchingMask:NSEventMaskAny
                                             untilDate:nil
                                                inMode:NSDefaultRunLoopMode
                                               dequeue:YES]) {
                if (e.type != NSEventTypeKeyDown) {
                    [app sendEvent:e];
                    continue;
                }
                switch (e.keyCode) {
                case 53:
                case 12:
                    run = false;
                    break;
                case 49:
                    if (!e.isARepeat)
                        player.paused = !player.paused;
                    break;
                case 36:
                    [w toggleFullScreen:nil];
                    break;
                case 15:
                case 123:
                case 124: {
                    int seek = e.keyCode == 15
                                   ? 0
                                   : std::clamp(player.head.load() + (e.keyCode == 123 ? -2 : 2) * Rate,
                                                0, Frames - 1);
                    player.reset(seek);
                    clock = seek;
                    lastShown = -1;
                    break;
                }
                default:
                    [app sendEvent:e];
                }
            }
            double now = CACurrentMediaTime();
            if (!audio && !player.paused) {
                clock += (now - last) * Rate;
                player.head = int(clock);
            }
            last = now;
            int p = player.head.load();
            if (!run || p >= Frames || (verify && (p >= Rate * 2 || now - start > 6)))
                break;
            if (w.miniaturized || player.paused) {
                [NSThread sleepForTimeInterval:.009];
                if (w.miniaturized || lastShown >= 0)
                    continue;
            }
            if (lastShown >= 0 && p / Step == lastShown / Step) {
                [NSThread sleepForTimeInterval:.001];
                continue;
            }
            if (layer.drawableSize.width != W || layer.drawableSize.height != H)
                layer.drawableSize = CGSizeMake(W, H);
            auto d = [layer nextDrawable];
            if (!d)
                continue;
            p = player.head.load();
            if (p >= Frames)
                break;
            if (lastShown >= 0) {
                if (p > lastShown + Step * 3 / 2)
                    skip++;
                missed += std::max(0, p / Step - lastShown / Step - 1);
            }
            lastShown = p;
            auto t0 = CACurrentMediaTime();
            render(p, d, nil, false);
            frameTimes.push_back(1000 * (CACurrentMediaTime() - t0));
            shown++;
        }
    player.stop();
    auto finish = [queue commandBuffer];
    [finish commit];
    [finish waitUntilCompleted];
    fprintf(stderr, "audio %d samples %d shown %d wall %.3f steps>25ms %d underruns %d\n", int(audio),
            player.head.load(), shown, CACurrentMediaTime() - start, skip, player.underruns.load());
    fprintf(stderr, "missed 60 Hz positions %d, gpu errors %d\n", missed, failed.load());
    metrics("encode", frameTimes);
    return failed || ((verify || monitor) && (!audio || shown < 2 || player.underruns.load() ||
                                              player.head.load() < (verify ? Rate : Frames)));
}
static int testCPU() {
    using namespace ScoreMotion;
    for (int i = 0; i < pedal.count; ++i)
        if (fabsf(sinf(pedalPhase(pedal.x[i])) - (i % 2 ? -1.f : 1.f)) > .0001f)
            return 17;
    for (int i = 0; i < stitches.count; ++i)
        if (fabsf(cosf(wheelPhase(stitches.x[i])) + 1.f) > .0001f)
            return 18;
    for (int i = 0; i < flight.count; ++i)
        if (fabsf(sinf(flightPhase(flight.x[i])) + 1.f) > .0001f)
            return 19;
    for (int p = stitches.x[0] + 1; p < stitches.x[stitches.count]; p += 13)
        if (needlePosition(p) < needlePosition(p - 1))
            return 20;
    printf("PCM sync: %d pedal extrema, %d needle strikes, %d wing downbeats, water samples %d and %d "
           "passed\n",
           pedal.count, stitches.count, flight.count, water.x[0], water.x[1]);
    std::vector<float> ref(Frames * 2);
    int maxInst = 0, maxTris = 0;
    for (int p = 0; p < Frames; p += 512)
        Music::render(ref.data() + p * 2, p, std::min(512, Frames - p));
    float maxVal = 0;
    double energy = 0;
    for (float v : ref) {
        if (!std::isfinite(v) || fabsf(v) > 1)
            return 9;
        maxVal = std::max(fabsf(v), maxVal);
        energy += v * v;
    }
    for (int i = 0; i < 800; i++) {
        int p = int(rnd(i) * (Frames - 1024)), n = 1 + (i * 511) % 1024;
        float check[2048];
        Music::render(check, p, n);
        if (memcmp(check, ref.data() + p * 2, n * 8))
            return 10;
        compose(p);
        Frame saved = frame;
        int num = 0;
        for (auto& g : batches)
            num += int(g.size());
        maxInst = std::max(num, maxInst);
        maxTris = std::max(maxTris, int((tris.size() + skin.size()) / 3));
        compose((p + 3456789) % Frames);
        compose(p);
        if (memcmp(&saved, &frame, sizeof(Frame)))
            return 11;
        auto finite = [](F4 v) {
            return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) && std::isfinite(v.w);
        };
        for (auto& g : batches)
            for (auto& r : g)
                if (!finite(r.a) || !finite(r.b) || !finite(r.c) || !finite(r.p))
                    return 12;
        for (auto& v : skin)
            if (!finite(v.p) || !finite(v.n) || !finite(v.tint))
                return 21;
        for (auto& v : tris)
            if (!finite(v.p) || !finite(v.n))
                return 13;
    }
    Transport player;
    AudioBufferList abl = {};
    abl.mNumberBuffers = 1;
    float audioBlock[4096];
    abl.mBuffers[0].mData = audioBlock;
    abl.mBuffers[0].mDataByteSize = sizeof(audioBlock);
    player.head = player.Size - 13;
    player.tail = player.Size + 83;
    for (int j = player.head; j < player.tail; j++)
        for (int c = 0; c < 2; c++)
            player.ring[2 * (j % player.Size) + c] = ref[j * 2 + c];
    player.paused = true;
    Transport::callback(&player, nullptr, nullptr, 0, 128, &abl);
    if (player.head != player.Size - 13 || audioBlock[0] != 0)
        return 14;
    player.paused = false;
    Transport::callback(&player, nullptr, nullptr, 0, 128, &abl);
    if (player.head != player.tail || player.underruns != 1 ||
        memcmp(audioBlock, ref.data() + (player.Size - 13) * 2, 96 * 8))
        return 15;
    for (int i = 192; i < 256; i++)
        if (audioBlock[i] != 0)
            return 16;
    printf("pause/resume, ring wrap, partial underrun passed\n");
    printf("48 kHz, %d frames, peak %.5f rms %.5f, 800 seeks passed, max %d instances %d submitted raw "
           "triangles\n",
           Frames, maxVal, sqrt(energy / ref.size()), maxInst, maxTris);
    return maxVal < .10f;
}
int main(int argc, char** argv) {
    @autoreleasepool {
        const auto* skin = Puppet::Tabby::meshData();
        if (argc > 1 && !strcmp(argv[1], "--mesh")) {
            size_t size = 8 + 20 * skin[0] + 2 * skin[1];
            return fwrite(skin, 1, size, stdout) == size ? 0 : 9;
        }
        Music::prepare();
        if (argc > 1 && !strcmp(argv[1], "--test"))
            return testCPU();
        if (argc > 1 && !strcmp(argv[1], "--pcm")) {
            float pcm[2048];
            for (int i = 0; i < Frames; i += 1024) {
                int n = std::min(1024, Frames - i);
                Music::render(pcm, i, n);
                if (fwrite(pcm, 8, n, stdout) != n)
                    return 9;
            }
            return 0;
        }
        setup();
        render(243000, nil, nil, true, true);
        gpuTimes.clear();
        if (argc == 1)
            return play(false, false);
        if (!strcmp(argv[1], "--verify"))
            return play(true, false);
        if (!strcmp(argv[1], "--monitor"))
            return play(false, true);
        return batch(argc, argv);
    }
}
