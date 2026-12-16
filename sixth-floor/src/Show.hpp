// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

#pragma once
#include "World.hpp"
#include "../art/Block.hpp"
#include "../art/Puppet.hpp"
#include "../art/Stork.hpp"
// Draw in choreography time. The first and last sequences share the same
// courtyard geometry, including the balcony that the crane carried away.
inline void compose(int p) {
    beginScene(p);
    Stork::flight = 1;
    Stork::hinge = .009f;
    Block::now = timeSec;
    if (timeSec < 22.5f || timeSec >= 120)
        Block::scene(timeSec);
    else if (timeSec < 60)
        Puppet::scene(timeSec);
    else
        Stork::scene(timeSec);
    endScene();
}
