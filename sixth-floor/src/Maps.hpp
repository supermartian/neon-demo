// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
#import <CoreGraphics/CoreGraphics.h>
extern "C" const uint8_t surfaceMaps[];
static Tex baseMap, normalMap, dayMap, duskMap, balconyMap, koi, fur, koiN, furN, rice, basinMap;
static CGImageRef decodeImage(int i) {
    auto provider = CGDataProviderCreateWithData(nullptr, surfaceMaps + mapOffset[i],
                                                 mapOffset[i + 1] - mapOffset[i], nullptr);
    auto src = CGImageSourceCreateWithDataProvider(provider, nullptr);
    auto im = src ? CGImageSourceCreateImageAtIndex(src, 0, nullptr) : nullptr;
    if (!im || !CGImageGetWidth(im) || !CGImageGetHeight(im)) {
        fprintf(stderr, "Map %d invalid\n", i);
        exit(6);
    }
    CFRelease(src);
    CGDataProviderRelease(provider);
    return im;
}
// Keep the original density where it matters on screen. Feather only the
// outer borders of each connected region, before generating the mip chain.
static void restoreCoat(uint8_t* atlas, CGColorSpaceRef rgb) {
    bool full[1024] = {};
    for (auto k : faceTiles)
        full[k] = true;
    std::vector<uint8_t> rgbaTile(128 * 128 * 4);
    auto ctx =
        CGBitmapContextCreate(rgbaTile.data(), 128, 128, 8, 512, rgb,
                              uint32_t(kCGImageAlphaNoneSkipLast) | uint32_t(kCGBitmapByteOrder32Big));
    CGContextSetBlendMode(ctx, kCGBlendModeCopy);
    int image = 14;
    for (int k : faceTiles) {
        auto im = decodeImage(image++);
        if (CGImageGetWidth(im) != 128 || CGImageGetHeight(im) != 128)
            exit(6);
        CGContextDrawImage(ctx, CGRectMake(0, 0, 128, 128), im);
        CGImageRelease(im);
        int col = k % 32, row = k / 32;
        bool left = col && !full[k - 1], right = col < 31 && !full[k + 1];
        bool top = row && !full[k - 32], bottom = row < 31 && !full[k + 32];
        for (int y = 0; y < 128; y++)
            for (int x = 0; x < 128; x++) {
                int w =
                    std::min({8, left ? x : 8, right ? 127 - x : 8, top ? y : 8, bottom ? 127 - y : 8});
                auto dst = atlas + 4 * ((row * 128 + y) * 4096 + col * 128 + x);
                auto patch = rgbaTile.data() + 4 * (128 * y + x);
                for (int c = 0; c < 3; c++)
                    dst[c] = (dst[c] * (8 - w) + patch[c] * w + 4) / 8;
            }
    }
    CGContextRelease(ctx);
}
static Tex loadMaps(int start, int layers, int width, int height) {
    auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                width:width
                                                               height:height
                                                            mipmapped:YES];
    if (layers > 1) {
        d.textureType = MTLTextureType2DArray;
        d.arrayLength = layers;
    }
    d.usage = MTLTextureUsageShaderRead;
    d.storageMode = MTLStorageModeShared;
    auto texture = [gpu newTextureWithDescriptor:d];
    CGColorSpaceRef rgb = CGColorSpaceCreateDeviceRGB();
    std::vector<uint8_t> pixels(size_t(width) * height * 4);
    for (int l = 0; l < layers; l++)
        @autoreleasepool {
            auto i = start + l;
            auto im = decodeImage(i);
            auto ctx = CGBitmapContextCreate(pixels.data(), width, height, 8, width * 4, rgb,
                                             uint32_t(kCGImageAlphaNoneSkipLast) |
                                                 uint32_t(kCGBitmapByteOrder32Big));
            CGContextSetInterpolationQuality(ctx, kCGInterpolationHigh);
            CGContextSetBlendMode(ctx, kCGBlendModeCopy);
            CGContextDrawImage(ctx, CGRectMake(0, 0, width, height), im);
            if (i == 11)
                restoreCoat(pixels.data(), rgb);
            [texture replaceRegion:MTLRegionMake2D(0, 0, width, height)
                       mipmapLevel:0
                             slice:l
                         withBytes:pixels.data()
                       bytesPerRow:width * 4
                     bytesPerImage:width * height * 4];
            CGContextRelease(ctx);
            CGImageRelease(im);
        }
    CGColorSpaceRelease(rgb);
    return texture;
}
static Tex relief(Tex tex) {
    auto desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                   width:tex.width
                                                                  height:tex.height
                                                               mipmapped:YES];
    desc.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    desc.storageMode = MTLStorageModePrivate;
    Tex result = [gpu newTextureWithDescriptor:desc];
    NSError* err = nil;
    auto ps = [gpu newComputePipelineStateWithFunction:[lib newFunctionWithName:@"emboss"] error:&err];
    if (!ps) {
        NSLog(@"normal pipeline %@", err);
        exit(4);
    }
    auto cmd = [queue commandBuffer];
    auto c = [cmd computeCommandEncoder];
    [c setComputePipelineState:ps];
    [c setTexture:tex atIndex:0];
    [c setTexture:result atIndex:1];
    [c dispatchThreads:MTLSizeMake(tex.width, tex.height, 1)
        threadsPerThreadgroup:MTLSizeMake(16, 16, 1)];
    [c endEncoding];
    [cmd commit];
    return result;
}
// Submit reconstruction first. The same command queue generates mipmaps
// after the compute writes, including the sparse high-resolution coat tiles.
static void prepareMaps() {
    rice = loadMaps(12, 1, 896, 896);
    koi = loadMaps(10, 1, 1902, 827);
    fur = loadMaps(11, 1, 4096, 4096);
    koiN = relief(koi);
    furN = relief(fur);
    basinMap = loadMaps(13, 1, 1024, 1024);
    auto coarse = loadMaps(0, 8, 512, 512);
    auto tex = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                  width:1536
                                                                 height:1536
                                                              mipmapped:YES];
    tex.textureType = MTLTextureType2DArray;
    tex.arrayLength = 8;
    tex.storageMode = MTLStorageModePrivate;
    tex.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    baseMap = [gpu newTextureWithDescriptor:tex];
    normalMap = [gpu newTextureWithDescriptor:tex];
    NSError* err = nil;
    auto ps =
        [gpu newComputePipelineStateWithFunction:[lib newFunctionWithName:@"materials"] error:&err];
    if (!ps) {
        NSLog(@"material pipeline %@", err);
        exit(4);
    }
    auto prep = [queue commandBuffer];
    auto c = [prep computeCommandEncoder];
    [c setComputePipelineState:ps];
    [c setTexture:coarse atIndex:0];
    [c setTexture:baseMap atIndex:1];
    [c setTexture:normalMap atIndex:2];
    [c dispatchThreads:MTLSizeMake(1536, 1536, 8) threadsPerThreadgroup:MTLSizeMake(16, 16, 1)];
    [c endEncoding];
    [prep commit];
    dayMap = loadMaps(8, 1, 3072, 768);
    duskMap = loadMaps(9, 1, 2048, 512);
    auto d =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:rgba width:W height:H mipmapped:YES];
    d.storageMode = MTLStorageModePrivate;
    d.usage = MTLTextureUsageShaderRead;
    balconyMap = [gpu newTextureWithDescriptor:d];
    auto cmd = [queue commandBuffer];
    auto b = [cmd blitCommandEncoder];
    for (Tex a in @[ baseMap, normalMap, dayMap, duskMap, koi, koiN, fur, furN, rice, basinMap ])
        [b generateMipmapsForTexture:a];
    [b endEncoding];
    [cmd commit];
    [cmd waitUntilCompleted];
}
static void bindMaps(Pass pass) {
    [pass setFragmentTexture:basinMap atIndex:15];
    [pass setFragmentTexture:rice atIndex:14];
    [pass setFragmentTexture:koi atIndex:10];
    [pass setFragmentTexture:koiN atIndex:11];
    [pass setFragmentTexture:fur atIndex:12];
    [pass setFragmentTexture:furN atIndex:13];
    [pass setFragmentTexture:baseMap atIndex:2];
    [pass setFragmentTexture:normalMap atIndex:3];
    [pass setFragmentTexture:dayMap atIndex:5];
    [pass setFragmentTexture:duskMap atIndex:6];
    [pass setFragmentTexture:balconyMap atIndex:7];
}
