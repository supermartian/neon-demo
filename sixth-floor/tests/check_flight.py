# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

"""Exercise the actual mesh generators without a GPU or an audio device."""

import re
import subprocess
from pathlib import Path


def check(name):
    exe = Path("build") / name
    subprocess.run([
        "xcrun", "clang++", "-std=c++20", "-O3", "-ffp-contract=off", "-I.",
        f"tests/{name}.cpp", "sound/PCM.S", "src/Art.S", "-lcompression",
        "-framework", "AudioToolbox", "-o", exe,
    ], check=True)
    report = subprocess.check_output([exe], text=True)
    print(report, flush=True)
    return report


birds = check("bird_clearance")
assert "lens 1599 matched" in birds
assert float(re.search(r"max claw mismatch ([0-9.]+)", birds)[1]) < 0.001
samples = re.findall(r"frames (\d+) birds (\d+) overlaps (\d+)", birds)
assert sum(int(s[0]) for s in samples) == 3084 and all(s[2] == "0" for s in samples)
assert all(float(v) > 0 for v in re.findall(r"(?:eye-tank|wall|min gap) (-?[0-9.]+)", birds))

wings = check("wing_clearance")
gaps = re.findall(r"min\.(?:roof|harness)=(-?[0-9.]+)", wings)
assert len(gaps) == 8 and min(map(float, gaps)) > 0
for test in ("paw_contact", "hind_clearance", "rack_clearance"):
    check(test)
