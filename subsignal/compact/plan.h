// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
// The linker collects one 64-bit size per buffer. At launch the decoder
// replaces each size with a 128-byte aligned address in the scratch arena.
#define BUFFER(T,id,...) typedef T id##Type __VA_ARGS__; \
    static const size_t id##Bytes __attribute__((used,section("__TEXT,__buffers")))=sizeof(id##Type)
#define GET(id) (*({id##Type *p__; __asm__("ldr %0,%1":"=r"(p__):"m"(id##Bytes));p__;}))
