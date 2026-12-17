# NEON demos for Apple silicon

Two real-time films with different answers to the same question. How much of a world can a small Mac executable draw?

| Demo | Renderer | Duration | Signed size on M4 |
| --- | --- | ---: | ---: |
| [Another Sixth Floor](sixth-floor/) | Metal and NEON · 1920 × 1080 | 2:30 | 1,979,088 B executable |
| [Subsignal 64K](subsignal/) | CPU and NEON · 1024 × 768 | 1:36 loop | 62,641 B app |

## [Another Sixth Floor](sixth-floor/README.md)

A drop of water falls past an endless stack of apartments. A carp escapes an enamel basin, a cat works a sewing machine, and the laundry takes a balcony into the sky.

<p>
  <a href="sixth-floor/"><img src="sixth-floor/docs/clips/koi.webp" width="32%" alt="A carp springs out of a painted enamel basin"></a>
  <a href="sixth-floor/"><img src="sixth-floor/docs/clips/unfurl.webp" width="32%" alt="A sheet billows and unfolds into a crane's wing"></a>
  <a href="sixth-floor/"><img src="sixth-floor/docs/clips/water.webp" width="32%" alt="Cranes skim flooded rice fields carrying glass balconies"></a>
</p>

[Play in WebGL 2](https://another-sixth-floor.pages.dev/) · `make -C sixth-floor run` · macOS 14+ · [One-take storyboard](sixth-floor/docs/storyboard.md) · [Design and byte budget](sixth-floor/design.md)

## [Subsignal 64K](subsignal/README.md)

A neon equalizer turns out to be part of a face. One camera follows the figure through water, vines and a landscape of floating silicon.

<p>
  <a href="subsignal/"><img src="subsignal/docs/clips/awakening.webp" width="32%" alt="The camera pulls away from a glowing forehead display"></a>
  <a href="subsignal/"><img src="subsignal/docs/clips/river.webp" width="32%" alt="A hand cuts the river surface near a waterfall"></a>
  <a href="subsignal/"><img src="subsignal/docs/clips/silicon.webp" width="32%" alt="Circuit boards and chips drift in the clouds"></a>
</p>

`make -C subsignal run` · macOS 13+ · [Design and byte budget](subsignal/design.md)

## Build

Use an Apple silicon Mac with the Xcode Command Line Tools. Each directory builds independently. Another Sixth Floor also uses Python 3 with the standard `lzma` module. Neither demo downloads assets at build time or during playback.

From the repository root, `make` builds both demos and `make check` runs both test suites. The full check needs a Metal device and the macOS audio frameworks. The independent builds enforce their size limits after local signing.

## License

[MIT](LICENSE) © 2026 Yuzhong Wen. See [Another Sixth Floor's media credits](sixth-floor/CREDITS.md) for the soundtrack and asset sources.
