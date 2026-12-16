# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

"""Give the Finder bundle its own signature. Leave the standalone Mach-O intact."""

import plistlib
import shutil
import subprocess
from pathlib import Path

app = Path("dist/SixthFloor.app")
contents = app / "Contents"
binary = contents / "MacOS" / "SixthFloor"
binary.parent.mkdir(parents=True, exist_ok=True)
shutil.copy2("dist/SixthFloor", binary)

info = {
    "CFBundleExecutable": binary.name,
    "CFBundleIdentifier": "io.github.supermartian.sixthfloor",
    "CFBundleName": "Another Sixth Floor",
    "CFBundleDisplayName": "Another Sixth Floor",
    "CFBundlePackageType": "APPL",
    "CFBundleShortVersionString": "1.0",
    "CFBundleVersion": "1",
    "LSMinimumSystemVersion": "14.0",
    "NSHighResolutionCapable": True,
    "NSPrincipalClass": "NSApplication",
}
(contents / "Info.plist").write_bytes(plistlib.dumps(info))
subprocess.run(["codesign", "--force", "-s", "-", app], check=True)
subprocess.run(["codesign", "--verify", "--strict", app], check=True)
size = sum(p.stat().st_size for p in contents.rglob("*") if p.is_file())
print(f"Signed application: {size:,} bytes")
if size >= 2_000_000:
    raise SystemExit("Signed application exceeds the decimal 2 MB budget")
