#!/bin/sh
# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

set -eu
cd "$(dirname "$0")/.."
mkdir -p build
xcrun clang++ -std=c++20 -mcpu=apple-m1 -Oz -fno-math-errno tests/check.cpp sound/PCM.S -lcompression -framework AudioToolbox -ffp-contract=off -o build/PCMNeon
xcrun clang++ -std=c++20 -DSCALAR -mcpu=apple-m1 -Oz -fno-math-errno -fno-slp-vectorize -fno-vectorize tests/check.cpp sound/PCM.S -lcompression -framework AudioToolbox -ffp-contract=off -o build/PCMScalar
echo NEON
build/PCMNeon build/neon.f32
echo Scalar
build/PCMScalar build/scalar.f32
python3 - <<'PYEND'
import array
def load(path):
    v=array.array("f")
    with open(path,"rb") as f:v.fromfile(f,14400000)
    return v
a,b=load("build/neon.f32"),load("build/scalar.f32")
if a==b:
    print("Both independent decodes identical")
else:
    diffs=[abs(x-y)*32768 for x,y in zip(a,b) if x!=y]
    print("Independent decoder variation",len(diffs),"samples, maximum",max(diffs),"PCM16 LSB")
    assert max(diffs)<=1
PYEND
shasum -a 256 build/neon.f32 media/Song.m4a
