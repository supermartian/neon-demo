# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT
"""Package release assets only. No native binary, build files or pre-rendered film."""
import gzip
import json
import lzma
from pathlib import Path
from shutil import copyfile
from shaders import shaders

out = Path('dist/web')
out.mkdir(parents=True, exist_ok=True)
media = Path('media')
curves = Path('sound/Envelopes.u8').read_bytes()
skin = (media / 'Tabby.skin').read_bytes()
skin = skin[:8] + lzma.decompress(skin[8:])
assert len(curves) == 120000 and len(skin) <= 2097152
blob = bytearray()


def add(data):
    start = len(blob)
    blob.extend(data)
    return [start, len(data)]


index = dict(wasm=add(Path('build/web/scene.wasm').read_bytes()),
             curves=add(b''.join(curves[i::8] for i in range(8))),
             cat=add(skin), maps={}, shaders=shaders)
scene = blob
blob = bytearray()
for path in sorted(media.rglob('*.webp')):
    index['maps'][path.stem] = add(path.read_bytes())
(out / 'textures.bin').write_bytes(blob)
metadata = json.dumps(index, separators=(',', ':')).encode()
archive = len(metadata).to_bytes(4, 'little') + metadata + scene
# Separate code and textures into two independent downloads so the browser
# can compile the renderer while the image atlas is in flight.
(out / 'film.bin').write_bytes(gzip.compress(archive, compresslevel=9, mtime=0))
copyfile(media/'Song.m4a', out/'Song.m4a')
copyfile('../LICENSE', out/'LICENSE.txt')
for name in ('index.html', 'player.js', 'timing.js', 'renderer.js', 'poster.webp'):
    copyfile(Path('web')/name, out/name)
