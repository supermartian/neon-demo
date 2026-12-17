#!/bin/sh
# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/web dist/web
export ZIG_GLOBAL_CACHE_DIR="$PWD/build/web/cache"
export ZIG_LOCAL_CACHE_DIR="$PWD/build/web/local"
"${ZIG:-build/web/compiler/ziglang/zig}" c++ -target wasm32-wasi -mexec-model=reactor -msimd128 -O3 -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti -fno-math-errno -DNDEBUG -Wl,--initial-memory=134217728 -Wl,-z,stack-size=4194304 -Wl,--strip-all web/scene.cpp -o build/web/scene.wasm
python3 web/package.py
