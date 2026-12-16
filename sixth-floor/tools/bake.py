# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

"""Lay out the data read by Art.S and PCM.S, before the linker runs."""

import json
import lzma
from pathlib import Path

OUT = Path("build")
MEDIA = Path("media")
# Order is part of the contract with src/Maps.hpp.
BASE = [f"Diffuse{i}" for i in range(8)] + ["sky0", "sky1", "Koi", "Tabby", "Rice", "Basin"]


def encode(name, data, preset):
    packed = lzma.compress(data, preset=preset)
    if lzma.decompress(packed) != data:
        raise ValueError(f"Invalid XZ stream for {name}")
    (OUT / name).write_bytes(packed)
    return len(packed)


def main():
    OUT.mkdir(exist_ok=True)
    # The shader compiler takes a NUL-terminated UTF-8 string.
    shader = Path("art/scene.metal").read_bytes() + b"\0"
    size = encode("scene.xz", shader, 9)

    # Keep adjacent points of each envelope together during compression.
    curves = Path("sound/Envelopes.u8").read_bytes()
    if len(curves) != 150 * 100 * 8:
        raise ValueError("Expected eight 100 Hz envelopes over 150 seconds")
    curve_size = encode("curves.xz", b"".join(curves[c::8] for c in range(8)), 6)

    tiles = [int(line) for line in (MEDIA / "face.txt").read_text().splitlines()]
    if len(set(tiles)) != len(tiles) or not tiles or min(tiles) < 0 or max(tiles) >= 32**2:
        raise ValueError("Expected distinct 128 px tile IDs within a 4096 px atlas")
    maps = [MEDIA / f"{key}.webp" for key in BASE]
    maps.extend(MEDIA / "face" / f"{tile}.webp" for tile in tiles)
    offsets = [0]
    with (OUT / "textures.bin").open("wb") as output:
        for path in maps:
            data = path.read_bytes()
            if data[:4] != b"RIFF" or data[8:12] != b"WEBP":
                raise ValueError(f"Expected WebP data in {path}")
            output.write(data)
            offsets.append(output.tell())

    ledger = {
        "music": (MEDIA / "Song.m4a").stat().st_size,
        "textures": offsets[-1],
        "skin": (MEDIA / "Tabby.skin").stat().st_size,
        "curves": curve_size,
        "metal": size,
    }
    (OUT / "ledger.json").write_text(json.dumps(ledger, indent=2) + "\n")
    # Write the Make target last so a failed bake cannot mark the build complete.
    (OUT / "Data.hpp").write_text(
        "constexpr unsigned mapOffset[] = {" + ", ".join(map(str, offsets)) + "};\n"
        "constexpr unsigned faceTiles[] = {" + ", ".join(map(str, tiles)) + "};\n"
        f"constexpr size_t Raw = {len(shader)}, Packed = {size};\n"
    )


if __name__ == "__main__":
    main()
