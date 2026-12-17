# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT
"""Package release assets only. No native binary, build files or pre-rendered film."""
import gzip
import hashlib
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
copyfile('web/poster.webp', out/'poster.webp')
copyfile('web/timing.js', out/'timing.js')


# Publish dependency URLs from the leaves up. An updated shader bundle then
# changes the renderer URL, the player URL and finally the HTML entry point.
def publish(name, dependencies):
    source = (Path('web') / name).read_text()
    for asset in dependencies:
        digest = hashlib.sha256((out / asset).read_bytes()).hexdigest()[:16]
        if asset not in source:
            raise ValueError(f"{name} does not reference {asset}")
        source = source.replace(asset, f"{asset}?v={digest}")
    (out / name).write_text(source)


publish('renderer.js', ['film.bin', 'textures.bin'])
publish('player.js', ['renderer.js', 'timing.js', 'Song.m4a'])
publish('index.html', ['player.js', 'poster.webp'])
