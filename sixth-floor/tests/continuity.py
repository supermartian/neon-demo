# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

"""Compare the rendered pixels across every internal score mark."""

from pathlib import Path
import re
import subprocess

RATE = 48000
FRAME = 1920 * 1080 * 4
source = Path("sound/Motion.inc").read_text()
marks = re.search(r"cuts\[\]\s*=\s*\{([^}]+)\}", source)
samples = [int(x) for x in marks[1].split(",")]
assert len(samples) == 41 and samples[0] == 0 and samples[-1] == 150 * RATE

# Visit in reverse order. Each pair straddles just one audio sample. At that
# spacing even a fast pan should move very little. Raw transforms cannot be
# compared across the change in fish scale or through a refracting pupil.
edges = list(enumerate(samples[1:-1], 1))[::-1]
times = [str(at / RATE) for _, p in edges for at in (p - 1, p)]
deltas = []
with subprocess.Popen(["dist/SixthFloor", "--capture", *times], stdout=subprocess.PIPE) as player:
    for index, p in edges:
        left, right = (player.stdout.read(FRAME) for _ in range(2))
        if len(left) != FRAME or len(right) != FRAME:
            raise RuntimeError(f"Truncated render near cue {index}")
        # A prime stride in pixels covers all rows without tracking a repeating
        # facade pattern. Exclude the opaque alpha channel. Film grain changes
        # with sample time, so allow a small difference on ordinary frames.
        changes = [abs(a - b) for channel in range(3)
                   for a, b in zip(left[channel::4 * 137], right[channel::4 * 137])]
        mean = sum(changes) / len(changes)
        deltas.append((mean, index))
        limit = 1 if index in (15, 16, 23) else 15
        if mean > limit:
            raise AssertionError(f"Cue {index} at {p / RATE:.4f}s changed by {mean:.2f}/255")
    if player.wait():
        raise RuntimeError("Offscreen capture failed")
worst, cue = max(deltas)
print(f"{len(edges)} cue boundaries, largest mean RGB change {worst:.2f}/255 at cue {cue}")
