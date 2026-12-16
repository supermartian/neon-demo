# Another Sixth Floor

**六楼下面还是六楼** · A 150-second real-time film in a single **1,979,072-byte** signed Mac executable.

A drop of water falls from an air conditioner. Every floor below it is the sixth floor. A fish swims out of the pattern on an enamel basin. Under a sewing table, a tabby works the treadle. When the wind picks up, the laundry grows feathers and takes the whole balcony with it.

<p align="center">
  <img src="docs/clips/courtyard.webp" width="32%" alt="A courtyard filled with repeating blue windows">
  <img src="docs/clips/koi.webp" width="32%" alt="A red carp leaps from the enamel basin">
  <img src="docs/clips/treadle.webp" width="32%" alt="A tabby rocks a sewing machine treadle">
  <br>
  <img src="docs/clips/woodcut.webp" width="32%" alt="A red zipper opens in an indigo woodcut">
  <img src="docs/clips/unfurl.webp" width="32%" alt="A red peg leaves the rack as the sheet opens into flight feathers">
  <img src="docs/clips/water.webp" width="32%" alt="Cranes strike the water with their toes">
</p>

These six silent loops were captured from the signed player. The native demo renders at 1920 × 1080 with a 60 Hz target and plays a 48 kHz stereo mix.

## Run

Use an Apple silicon Mac running macOS 14 or later, Xcode Command Line Tools, and Python 3 with `lzma`. From this directory run

```sh
make run
```

`make` builds, signs and checks `dist/SixthFloor`. Copy that file alone to run the demo offline. For a double-clickable application, run `make app` and open `dist/SixthFloor.app`. Both builds use local ad hoc signatures and have no Apple notarization. The compiler and SDK can change the final size. The build rejects a signed executable at or above 2,000,000 bytes.

| Key | Action |
| --- | --- |
| Space | Pause or resume |
| ← / → | Seek two seconds |
| R | Return to the beginning |
| Return | Toggle full screen |
| Esc / Q | Quit |

## Inside the player

[Design notes](design.md) follow a frame from the audio callback through scene construction, Metal rendering and presentation. They also trace the folding wing, the cat's contact constraints and every byte in the executable.

| Directory | What to look for |
| --- | --- |
| [src](src/) | AppKit player, sample clock, scene dispatch, geometry buffers and Metal passes |
| [art](art/) | Procedural sets, animal rigs, the laundry transition and the Metal shader library |
| [sound](sound/) | HE-AAC reader, PCM conversion, envelopes and timed motion cues |
| [media](media/) | Embedded recording, WebP textures, detail tiles and the rigged mesh |
| [tests](tests/) | Audio equivalence, camera framing, clearances and foot contact |
| [tools](tools/) | Asset layout, Mach-O audit, Finder packaging and clip capture |

## Verify and capture

| Command | Result |
| --- | --- |
| `make check` | CPU checks, audio comparison, geometry tests and all 9,000 Metal frames |
| `make audit` | Signed size, section map and vector instruction counts in `build/audit.json` |
| `make sanitize` | Run CPU tests with AddressSanitizer and UndefinedBehaviorSanitizer |
| `make verify` | Two-second muted playback test |
| `make monitor` | Full muted playback with audio underrun and frame timing reports |
| `make clips` | Refresh the six README loops with FFmpeg and libwebp's `img2webp` |
| `make clean` | Remove local build and distribution outputs |

Capture the wing at 88.5 seconds with FFmpeg installed.

```sh
./dist/SixthFloor --capture 88.5 | \
  ffmpeg -v error -f rawvideo -pixel_format bgra -video_size 1920x1080 \
  -i - -frames:v 1 wing.png
```

`--capture` accepts several times in seconds. `--movie` streams all frames as raw BGRA8 at 60 fps. `--pcm` writes interleaved stereo float32 samples at 48 kHz. Redirect these binary streams into a file or pipe.

## License

[MIT](../LICENSE) © 2026 Yuzhong Wen. The recording and third-party materials have separate [credits and terms](CREDITS.md).
