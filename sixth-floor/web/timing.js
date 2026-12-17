// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Web Audio advances in render quanta, whereas the display has its own clock.
// Integrate only between consecutive vsyncs and correct towards the sound over
// 240 ms. Explicit jumps and long stalls must snap, never slew into a new shot.
export class FrameClock {
    reset() {
        this.last = undefined;
        this.continuous = false;
    }
    sample(vsyncMs, audioSeconds) {
        const dt = (vsyncMs - this.last) * .001;
        const predicted = this.position + dt;
        const error = audioSeconds - predicted;
        this.continuous = dt > 0 && dt <= .067 && Math.abs(error) <= .025;
        this.last = vsyncMs;
        this.position = this.continuous
            ? predicted + error * (1 - Math.exp(-dt / .24))
            : audioSeconds;
        return this.position;
    }
}

// Switch targets only after sustained load. A transient double render at
// a portal shouldn't trigger a drop followed by an immediate resize back up.
export class Quality {
    since = null;
    count = 0;
    fast = 0;
    update(now, width, limit) {
        if (this.since === null) this.since = now;
        this.count++;
        const elapsed = now - this.since;
        if (elapsed < 1800) return width;
        const frame = elapsed / Math.max(1, this.count - 1);
        this.since = null;
        this.count = 0;
        this.fast = frame < 18.5 ? this.fast + 1 : 0;
        if (frame > 29 && width > 768) return Math.max(768, width * .8);
        if (this.fast >= 3 && width < limit) {
            this.fast = 0;
            return Math.min(limit, width * 1.2);
        }
        return width;
    }
}
