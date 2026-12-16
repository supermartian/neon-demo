# Subsignal 64K

A 96-second, single-shot demoscene loop for Apple silicon. A neon equalizer fills the screen. The camera pulls back to reveal a face, then follows the figure through a flooded alley, a rainforest and a sea of floating chips.

<p align="center">
  <img src="docs/clips/awakening.webp" width="32%" alt="Cyan eyes open beneath the neon equalizer">
  <img src="docs/clips/undertow.webp" width="32%" alt="Cables pull the figure beneath the flooded alley">
  <img src="docs/clips/breakout.webp" width="32%" alt="Vines snap as the figure lunges into the rainforest">
  <br>
  <img src="docs/clips/river.webp" width="32%" alt="A hand skims the river on a bank past the waterfalls">
  <img src="docs/clips/descent.webp" width="32%" alt="The figure dives into sunlit clouds">
  <img src="docs/clips/silicon.webp" width="32%" alt="The camera flies between chips suspended in the clouds">
</p>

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

## License

[MIT](../LICENSE) © 2026 Yuzhong Wen.
