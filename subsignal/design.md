# Subsignal design

The first shot is close enough that the equalizer fills the frame. Pulling the camera back reveals its mounting on the character’s forehead. That reversal sets the rule for the rest of the loop. Each new space has to appear through something already in view.

## Choreography

[The timeline](src/timeline.c) evaluates the camera at an absolute time modulo 96 seconds. It stores key times in centiseconds and interpolates them with cubic Hermite curves. A tangent falls to zero when adjacent slopes change sign, which keeps a reversal from overshooting its key. Projected character height uses logarithmic interpolation so the same fractional change in scale feels similar in a close-up and a wide shot.

| Time | Action | What carries the shot |
| --- | --- | --- |
| 0–11 s | The camera moves off the display and around the face. The eyes open in 105 ms at 8 s. | The LEDs stay attached to the curved forehead as the viewing angle changes. |
| 11–22 s | The camera clears the shoulders and reveals the alley. | Reflected signs, steam and the figure’s reflection establish the water plane. |
| 22–33.2 s | The cables tighten. The knees buckle, recover and buckle again. | The crown crosses the water at 31.38 s. The lens follows at 33.18 s, leaving time to see the pull from above. |
| 33.2–42 s | The camera looks up underwater. The cables sprout leaves, snap and recoil. | The same six curves hold the figure in both worlds. The leading fist breaks the silhouette as the body lunges forward. |
| 42–55 s | The camera moves behind the figure, changes shoulders and banks past the falls. | Three low passes at 45.3, 50.5 and 54.8 s put a hand near the surface. Its wake gives the viewer a speed reference. |
| 55–66 s | The forest opens onto a cloud shelf. The figure slows and dives. | The sky enters behind the trees before cloud cover obscures the body. |
| 66–79 s | The camera flies alone through drifting chips. | Cloud density reveals different parts of each chip at different depths. |
| 79–96 s | A distant figure returns. The camera closes in on the face and display. | The lens and pose settle into the starting composition as the score wraps. |

The times in the table describe the action. The rendering passes overlap. At 33.2 s the alley gives way to an underwater column. Refraction continues across the change, and the forest starts drawing behind it at 34 s. The cloud background begins at 55 s while the forest still draws through the cliff exit. The final focus pass starts at 89 s.

## Modeling and motion

**Head.** [figure.c](src/figure.c) builds closed rings from width, front and rear profile curves. The rings put more samples near the face. Neighboring points give the surface normals. The projected height selects a grid step of 1, 2, 4 or 8. New vertices start near the coarser surface and blend into place as the camera approaches. Close shots resolve ten LED segments in each of 23 columns. Distant shots draw a single bar per column.

**Armor.** [armor.c](src/armor.c) measures a standing figure in 1,000 units from crown to sole. Short records describe beveled plates, ring sections, pins, bolts and vents relative to local height bands. Both sides reuse the same limb records. Anchoring fittings to points on a plate keeps them flush when the plate moves.

Fourteen rigid transforms drive the chest, head and six parts on each side. Arms inherit the shoulder bank. The legs use absolute angles so the torso can fold while the feet stay planted. During the first pull the hips descend 18.63% of standing height. At 41.22 s the leading fist is about 15% of a body length ahead of the crown. In flight, roll moves the shoulders around the spine, bringing alternating hands down toward the river.

**Cables and vines.** [tether.c](src/tether.c) sweeps rings along 34 outer cables and six principal coils. Each principal coil has a pitch, handedness, radius and anchor. The tube frame follows the local tangent. A growth front changes the material and adds folded leaves along the same path. At rupture each coil splits into six pieces. Each piece recoils around its own pivot before tumbling away.

## Rendering depth on the CPU

[mesh.c](src/mesh.c) projects the character and coils into a shared depth buffer. It bins triangles into 16-row strips. Each strip owns its color and depth samples, so workers can rasterize concurrently without per-pixel locks. Two diagonal samples per pixel soften thin highlights. The resolve keeps the nearer depth for later effects such as the hand wakes.

| Space | Representation | Main tradeoff |
| --- | --- | --- |
| [Alley](src/alley.c) | Projected signs, procedural facades, steam, rain and a wet ground plane | Screen-space reflections distort existing pixels instead of rendering the street twice. Objects outside the frame cannot appear in the reflection. |
| [Rainforest](src/forest.c) | Seeded geometry for trees, riverbanks, three mountain ridges and five cascades with 2, 3, 4, 5 and 3 drops | Terrace lips define both rock edges and falling water. A shared light field drives shafts and water highlights. The river bend steers the camera so nearby foliage moves faster across the frame than distant ridges. |
| [Clouds](src/cloud.c) | A 320 × 224 × 1008 density grid with precomputed lighting and empty-space masks | A 513 × 385 grid of rays samples up to 18 groups of eight steps. Storing transmittance at group boundaries lets chips and the figure enter the volume without repeating the march for each object. |

## Timing and sound

[score.c](src/score.c) builds 96 seconds of stereo Float32 audio at 48 kHz. Oscillators, noise, envelopes and cross-channel delays produce a repeating 120 BPM score. The LED columns read the same arpeggio notes and beat envelopes as the synthesizer. This makes the display respond consistently to a seek, even with sound muted.

[player.c](src/player.c) schedules the picture and audio from the same host clock. A seek changes the time origin. The next frame evaluates the pose, camera and effects at the new time, and the audio callback reads the corresponding sample in the circular buffer.

## Performance budget

At 60 Hz a frame has 16.67 ms. Initialization runs five independent jobs for post-processing tables, the figure, the forest, cloud data and the score. The alley then uses the shared image buffers. During playback each parallel pass joins before the next pass reuses its output.

[fx.c](src/fx.c) extracts bloom at 256 × 192 and expands it backwards in the staging buffer to avoid overwriting unread samples. [simd.S](src/simd.S) implements box reduction, fixed-point blending and a final eight-pixel grading loop. Combining gain, grain, bloom and saturation in one loop saves extra full-frame reads and writes. AppKit receives an RGBA view of the finished frame. Raw exports keep BGRA order.

On an M4, a full windowed run with `--mute --seconds 96` submitted 5,759 frames in 96.05 s (59.96 fps). Three intervals exceeded 20 ms. The counter records submissions to AppKit. Physical display refreshes are outside its scope. The test sandbox denied file writes and child processes.

## Size budget

The budget covers every regular file in the signed app, including the decoder and signing metadata. The limit is 64,000 decimal bytes. The following measurements use Apple Clang 21 on an M4. Compiler, SDK and signing changes can move a build across an alignment boundary.

| File in `Subsignal 64K.app/Contents` | Bytes |
| --- | ---: |
| `MacOS/Subsignal` | 53,680 |
| `Info.plist` | 6,761 |
| `_CodeSignature/CodeResources` | 2,200 |
| **Total** | **62,641** |

The [Makefile](Makefile) links the renderer separately so the encoder can compress its instructions and constants together. Link-time optimization and dead stripping remove unused code. Most translation units use `-Oz`. The post-processing pass uses `-Os` to keep its hot loops inlined.

[The encoder](compact/encode.c) reads the link map to isolate the renderer’s instructions, constants and buffer sizes. [The codec](compact/codec.h) normalizes ARM64 branch and page offsets, models instruction fields up to the start of the constant data and switches to byte contexts there. An integer mixer combines 37 predictions for each bit. Encoder and decoder update the same model as they go, so the stream carries no separate dictionary.

The renderer shrinks from 110,440 to 44,514 bytes. The 64K build fits 5,940 bytes into the code segment and 32,160 into the read-only data segment. The remaining 6,414 bytes occupy the signed property list. Keeping the whole bundle together matters because all three pieces are needed at launch.

[The packed host](compact/pipeline.h) decodes once, verifies the renderer against its embedded SHA-256 digest and binds its workspace through a fixed interface. It uses [Apple’s JIT write callback](https://developer.apple.com/documentation/apple-silicon/porting-just-in-time-compilers-to-apple-silicon) with a callback allowlist. Framebuffers, geometry and audio stay in ordinary process memory. The size limit applies to storage. The renderer alone reserves about 248 MiB of scratch space at runtime.

## Reproducing the checks

`make check` verifies the signature and size, then [checks the host imports](tests/check.sh) for direct file creation and process launches. It pipes the signed app’s PCM and BGRA output into [the verifier](tests/verify.c). Only three frames are held at once.

The verifier checks 4,608,000 samples per channel for signal and range. It samples the green channel on a four-pixel grid in all 5,760 frames to catch blank or repeated images. Around a dive, bank or other transition it bounds both the average change between frames and abrupt changes in that average. The frame at 96 s must match the first frame byte for byte.

After `make`, these commands play the first low pass and measure a full loop in the window.

```sh
"Subsignal 64K.app/Contents/MacOS/Subsignal" --start 44 --seconds 4
"Subsignal 64K.app/Contents/MacOS/Subsignal" --mute --seconds 96
```
