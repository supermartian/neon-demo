# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

"""Capture short, silent README loops from the actual signed player."""

from pathlib import Path
import subprocess
import tempfile

# Start frame at 60 Hz, then the number of output frames at 12 Hz.
CLIPS = {
    "courtyard": (336, 36),
    "koi": (1439, 22),
    "treadle": (2634, 36),
    "woodcut": (4230, 30),
    "unfurl": (5100, 78),
    "water": (7200, 36),
}
OUTPUT = Path("docs/clips")


def capture(name, first, count):
    times = [str((first + 5 * i) / 60) for i in range(count)]
    with tempfile.TemporaryDirectory(dir="build") as tmp:
        folder = Path(tmp)
        # Stream BGRA frames directly into the scaler. Only the small PNGs
        # need to exist on disk for the duration of one animation.
        with subprocess.Popen(
            ["./dist/SixthFloor", "--capture", *times], stdout=subprocess.PIPE
        ) as player:
            subprocess.run([
                "ffmpeg", "-v", "error", "-f", "rawvideo", "-pix_fmt", "bgra",
                "-s", "1920x1080", "-i", "-", "-vf", "scale=416:234:flags=lanczos",
                "-pix_fmt", "rgb24", folder / "%03d.png",
            ], stdin=player.stdout, check=True)
            if player.wait():
                raise RuntimeError(f"Capture failed for {name}")

        frames = sorted(folder.glob("*.png"))
        if len(frames) != count:
            raise RuntimeError(f"Expected {count} frames, found {len(frames)}")
        args = ["img2webp", "-loop", "0", "-lossy", "-q", "74", "-m", "5"]
        for i, frame in enumerate(frames):
            # Round endpoints rather than accumulating the 1/3 ms per-frame error.
            duration = round((i + 1) * 1000 / 12) - round(i * 1000 / 12)
            args.extend(["-d", str(duration), frame])
        subprocess.run([*args, "-o", OUTPUT / f"{name}.webp"], check=True)


if __name__ == "__main__":
    OUTPUT.mkdir(parents=True, exist_ok=True)
    for key, (start, length) in CLIPS.items():
        capture(key, start, length)
