# Subsignal 64K

A 96-second, single-shot demoscene loop for Apple silicon. A neon equalizer fills the screen. The camera pulls back to reveal a face, then follows the figure through a flooded alley, a rainforest and a sea of floating chips.

C and AArch64 NEON assembly generate the geometry, textures, lighting and stereo score. The CPU renders **1024 × 768** frames at a target of **60 fps**. The signed app, including its decoder, measured **62,641 bytes** on an M4.

## Run

Use an Apple silicon Mac with macOS 13 or later and the Xcode Command Line Tools.

```sh
make run
```

Keep `Subsignal 64K.app` intact. The renderer spans the executable and the signed property list. At launch it expands in memory using the macOS JIT API. Playback needs no temporary files, child processes, external assets or third-party libraries.

| Key | Action |
| --- | --- |
| Space | Pause or resume |
| ← / → | Seek four seconds |
| R | Restart |
| M | Toggle sound |
| F | Toggle full screen |
| Esc / Q | Quit |

`make` builds the app, verifies its signature and enforces a 64,000-byte limit. `make check` tests every frame and the full soundtrack. `make clean` removes the app and build directory.

[Design notes](design.md) cover the camera, character rig, software renderer, audio and size budget.
