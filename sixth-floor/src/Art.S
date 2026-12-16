// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

.section __TEXT,__const
.globl _introData
_introData:
.incbin "build/scene.xz"
.section __TEXT,__maps,regular,no_dead_strip
.p2align 4
.globl _surfaceMaps
_surfaceMaps:
.incbin "build/textures.bin"
.section __TEXT,__tabby,regular,no_dead_strip
.p2align 4
.globl _tabbySkin, _tabbySkinEnd
_tabbySkin:
.incbin "media/Tabby.skin"
_tabbySkinEnd:
