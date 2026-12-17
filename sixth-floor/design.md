# Another Sixth Floor · Design

At 88.5 seconds the dark feathers at the end of the wing still have trouser seams. To reproduce that moment, the player needs the positions of the folds, the direction of the wind and the timing of the music. It can calculate all three from a sample index. That choice also makes it possible to seek directly into the transformation.

![Laundry lifting off the rack and opening into a wing](docs/clips/unfurl.webp)

The signed player occupies **1,979,088 bytes**. The largest two items are a 150-second stereo recording and the images that give the world its particular surfaces. The buildings, machines, fish and birds are described by code. The cat is the one stored character mesh.

## Real-time playback in the browser

[scene.cpp](web/scene.cpp) builds the same camera, rigs, meshes and timing rails for a WASI reactor. Clang vector extensions preserve the padded three-component vectors and swizzles. Each frame exposes offsets into linear memory for the 416-byte uniform block, the instanced meshes and two triangle streams. The browser refreshes these views after scene evaluation because a growing vector can move the heap.

[shaders.py](web/shaders.py) translates the math used by this film from Metal to GLSL ES 3.00. It replaces Metal resource arguments with uniforms, maps sampling operations to GLSL and converts depth from the Metal clip range to the OpenGL clip range. All intermediate textures use logical row zero at the top. Only the final full-screen triangle flips vertically. Material synthesis writes two array layers per draw to build colour and relief together.

The scene bundle contains WebAssembly, shader sources, eight 100 Hz envelopes, cat skinning data and the offsets of 62 WebP images. A separate atlas download overlaps shader compilation. The 48 kHz audio clock determines the sample passed to the scene. To correct decoder-dependent AAC priming, the player correlates 256 sparse samples from the native mix at 10 seconds against the browser PCM within ±8,192 samples. It shifts both channels together only for matches above 0.92. Each seek starts a fresh buffer source at the requested position and recomputes the preceding camera for motion blur. A display clock integrates the time between consecutive animation frames, correcting towards the audio clock with a 240 ms time constant. This keeps 128-sample steps in the decoder clock out of smooth pans. A seek, a display interval above 67 ms or a phase error above 25 ms resets the estimate.

### Edges in motion

The browser draws geometry into a multisampled offscreen framebuffer. Desktop GPUs prefer four samples per pixel, touch and low-memory devices prefer two. The player intersects the supported counts for colour and depth, then resolves both buffers before lighting and bloom. With clip control, a zero-to-one clip range and a floating-point depth buffer preserve the precision of reverse Z at the far end of the street. The fallback scales the near plane with the focus distance and corrects depth reconstruction by the same factor.

[resolve.glsl](web/resolve.glsl) filters high-contrast edges along their tangent. It also projects the visible point into the previous displayed camera. Colour and logarithmic depth share an RGBA8 history buffer. A mismatch in depth, brightness or motion reduces the retained weight, and a neighbourhood clamp limits trails on moving feathers. Seeks, optical passages, style changes and resolution switches invalidate history. On GPUs without multisample support the edge filter runs at higher strength. Water ripples fade towards their mean as their wavelength falls below a pixel.

The frame budget allows widths from 768 to 1920 pixels, capped at 1280 on coarse-pointer or low-memory devices. A slow 1.8-second interval lowers resolution. Three fast intervals raise it. This avoids repeatedly reallocating the framebuffer at optical passages that briefly draw two sets.

## From one sample to one frame

```text
Embedded HE-AAC ──► decoder on producer thread ──► PCM cache ──► NEON ──► audio ring
                                                                             │
                                                           Core Audio consumes frames
                                                                             │
                                                                    sample position
                                                                             │
                          ┌──────────────────────────────────────────────────┘
                          ▼
             timing rails + envelopes ──► camera and poses ──► instance and vertex buffers
                                                                           │
                               Metal passes ◄───────────────────────────────┘
                                   │
                        drawable or BGRA capture
```

[Intro.mm](src/Intro.mm) owns the window, transport, Metal pipelines and command queue. [Show.hpp](src/Show.hpp) selects the scene from the choreography clock. The scene functions fill a shared frame description and draw lists. The same render path serves the window, the offline validator and the README clips.

### Two clocks for different jobs

The audio device consumes 48,000 stereo frames per second. At 60 Hz, one output frame spans exactly 800 audio frames. Live playback reads the position consumed by the callback. Offline capture visits `0, 800, 1600, …` or accepts a list of absolute times. If a draw takes too long, the next camera pose follows the music.

[Motion.inc](sound/Motion.inc) stores 41 boundaries for 40 intervals. Within each interval, [ScoreMotion.hpp](src/ScoreMotion.hpp) normalizes the sample position to `u` and applies a signed easing coefficient `e`.

```text
progress = u + e × (u² × (3 − 2u) − u)
```

The correction vanishes at both endpoints. A shot can linger before an accent without moving that accent. Separate arrays of attacks give the pedal, wheel, needle and wing their own phases. The needle makes 80 strikes. The bird's downstroke lands on each of 34 selected beats.

Eight continuous envelopes supply local intensity. The build transposes 15,000 rows of eight bytes into eight contiguous tracks. Adjacent values of the same signal compress well together. Playback interpolates between 100 Hz samples, including at arbitrary seek positions.

### Keeping the callback small

[Recording.hpp](sound/Recording.hpp) exposes the embedded M4A bytes to AudioToolbox through read and length callbacks. The producer decodes up to the next 8,192-frame boundary, applies a soft knee to large peaks and retains interleaved PCM16. [PCM.hpp](sound/PCM.hpp) widens eight signed samples at a time and scales by 2⁻¹⁵ with NEON. A 32,768-frame ring separates that work from the device callback.

The producer publishes its write position after filling the block. The callback copies the available range and leaves any missing tail silent. A seek stops the audio unit and joins the producer before resetting the cursors. Backward jumps reuse decoded pages. A forward jump beyond the cache decodes the gap once. At the end the PCM cache holds 28,800,000 bytes. The two-megabyte constraint applies to the signed file on disk.

## One continuous view

The 40 intervals in the score still control timing. The [storyboard](docs/storyboard.md) places 42 reference frames along the camera move. A reference can fall anywhere inside a musical phrase.

[Camera.hpp](src/Camera.hpp) interpolates position, aim, field of view and roll with piecewise cubic Hermite curves. For each component, two successive slopes of the same sign yield a harmonic-mean tangent. Opposite signs give a zero tangent. The lens can reverse vertically while continuing sideways. A separate light interpolation shifts the sun and exposure as the lens travels.

The opening uses basin coordinates from the street to the water. The drain stands 34.35 metres above the origin. The camera orbits the falling bead, then sheds its downward velocity in time to see the fish leave the enamel. In the air, the scale of the next set changes twice. The carp inherits the last airborne pose in body coordinates. Both wheels share a phase and the lens approaches the screw along each wheel's local axis at the same fraction of its radius.

Three passages need simultaneous views of different spaces. [Intro.mm](src/Intro.mm) renders the next set at its entry pose into a reusable 1920 × 1080 BGRA texture. A short dolly along the incoming axis ends with zero offset and zero speed. The outgoing view samples that texture in [scene.metal](art/scene.metal).

| Entry on the recording | View through the foreground | Registration |
| --- | --- | --- |
| 58.998 s | Last stitch into the underside of the cloth | The puncture grows around the needle with an uneven fibre edge. |
| 60.837 s | Underside into the woodcut courtyard | Depth keeps nearby threads in front of the approaching buildings. |
| 84.749 s | Crane pupil into the drying rack | The animated iris supplies the center in world space. Projection sets the radius and curvature of the reflection. |

The carrier climbs past the empty wall and crosses the water tank. Its local rooftop coordinates are translated onto the field map by 238.125 metres along the negative X axis. The camera follows the bird, hands the view to the scout's ankle, then turns along the wake. The same return path carries the lens up through the sunset and back to the cat. The sill and basin are attached to the top floor before it reaches the water.

## Geometry that carries a transition

### An apartment block with no stored floors

[World.hpp](src/World.hpp) maintains a stack of affine bases. The axes carry scale, so moving a balcony moves its mullions, pots and folding rack together. [Mesh.hpp](src/Mesh.hpp) builds four reusable meshes for boxes, spheres, cylinders and rings. Repeating objects contribute transforms, tint and a material ID to instanced draws. Seeded variations stay fixed on the same apartment after a seek.

A second path emits triangles for surfaces whose outlines change with the pose. The carp in [Koi.hpp](art/Koi.hpp) uses a series of dorsal and belly measurements in the coordinates of the original side image. Elliptical sections add thickness. Bending the centerline carries those sections and their texture coordinates through the jump.

### How the sheet becomes a wing

The laundry leaves the rack between 84.749 and 93.015 seconds. The sheet contributes 17 light pleats. The two trouser legs contribute six and five dark pleats. Each pleat shares a boundary with its neighbor while the fabric is taut.

1. [Slipstream.hpp](art/Slipstream.hpp) integrates a rotating tangent along the cloth. The belly can inflate while the seam remains attached to the rack. Release travels across the seam, with a delay at the heavier cuffs.
2. Each strip samples left, middle and right columns on the cloth. A delayed split factor moves those columns toward the posed feather. The additional displacement `4f(1 − f) × curl × v` peaks halfway through the turn and vanishes at both ends. The hem travels around the shoulder instead of collapsing into it.
3. The shader receives interpolated surface normals with consistent orientation. The two sides retain different tints as the dark tips separate. [WingLoom.hpp](art/WingLoom.hpp) transfers the gaze from the inflated sheet to the shoulder, then widens the view as the suspension lines tighten.

The water interaction uses the same principle. [Block.hpp](art/Block.hpp) evaluates a toe trajectory at the current and earlier times. A droplet starts where the claw was when it touched the water. The trail can be reconstructed after a seek without replaying a particle simulation.

### Keeping the paws on the beat

The production model was simplified from 92,397 to 24,000 triangles. A first reduction moved the earliest paw contact. Locking 973 vertices on the pads and toes kept that contact at sample **7,094,457**, or 147.8011875 seconds. The shipped mesh has 18,203 vertices and a 30-bone rig.

[Skin.hpp](art/Skin.hpp) reverses the mesh encoding at startup. A vertex occupies 20 bytes after decoding. It contains three 16-bit coordinates, three signed normal bytes, three weight bytes, four bone indices and two 16-bit UVs. The fourth weight is the remainder to 255. Each byte column is stored separately. The coordinate, UV and index streams use zigzagged differences with 16-bit wraparound. The other columns use byte differences. XZ then codes the resulting planes.

[Tabby.hpp](art/Tabby.hpp) evaluates the skeleton and eyelids for each pose. [Landing.hpp](src/Landing.hpp) holds the support paw fixed while the body moves over it. The tests check the deforming skin against the sill as well as the joint targets.

## Texture budget

### Recover the material from a small color map

The eight scanned surfaces enter [Maps.hpp](src/Maps.hpp) as WebP images. ImageIO decodes them into a 512 × 512 working array. At startup the `materials` kernel in [scene.metal](art/scene.metal) dispatches a 1536 × 1536 grid for each layer.

A center sample and its four neighbors supply a local residual and a gradient. With left, right, upper and lower neighbors named L, R, U and D, the kernel starts from

```text
ridge    = center − (L + R + U + D) / 4
normalXY = 0.83 × (L.green − R.green, D.green − U.green)
```

The residual strengthens existing ridges. The high-frequency terms depend on the material. Wood uses elongated noise along the grain. Linen combines two perpendicular waves. Denim uses diagonal twill. Plaster and concrete cut pits into the height field. These terms live in texture space, so the fine pattern follows the moving surface.

| GPU array | R | G | B | A |
| --- | --- | --- | --- | --- |
| Albedo | Red | Green | Blue | 1 |
| Detail | Biased normal X | Biased normal Y | Occlusion | Roughness |

The two RGBA8 arrays occupy 144 MiB at level zero. Generating their mipmaps after reconstruction gives the minification filter access to the fine pattern. The fish and the coat use a separate `emboss` kernel that samples luminance differences at one- and three-texel offsets. The generated normals approximate relief. They cannot recover every groove present in the source scans.

### Spend resolution where the camera sees it

The tabby's UV islands scatter one eye and its surrounding fur across several parts of the atlas. A rectangular face crop would include unrelated body regions. During production, the posed triangles were projected from six points in the close-up. A depth test selected visible samples. Perspective-correct UV interpolation then counted how many screen samples landed in each 128 × 128 tile of the 4096² atlas.

The player keeps the 48 selected [tile IDs](media/face.txt), their [WebP patches](media/face/) and a low-resolution coat. The patches cost 113,054 bytes and cover 4.69% of the atlas. An eight-texel transition blends each exposed edge into the base. Adjacent detailed tiles meet at full strength. Mipmaps are generated after the patches are in place.

## Rendering the frame

Three sets of shared buffers let the CPU prepare geometry while Metal consumes earlier submissions. A completion handler releases each slot. For a normal frame the renderer runs a 3072² shadow pass, a four-sample HDR geometry pass, half-resolution lighting, two scales of separable bloom, then the final composite. Glass and flooded shots add a 1280 × 720 reflection pass. The close-up droplet can sample a balcony view rendered once at startup.

The woodcut sequence thresholds luminance into ink and paper. Denim texture modulates two sets of hatch lines. In flight, the renderer evaluates the previous lens at most 800 samples earlier, clamped only at the entrance to the chase. Depth and the previous camera basis give a screen-space displacement. The tracked bird and its load receive motion compensation. Seeking straight into a banking shot therefore produces a usable shutter even when the preceding displayed frame came from another scene.

## What the signed file contains

The build uses `-Oz`, link-time optimization and dead stripping. [bake.py](tools/bake.py) writes texture offsets, track data and the compressed Metal source before compilation. [Art.S](src/Art.S) and [PCM.S](sound/PCM.S) embed read-only sections. macOS loads the ARM instructions directly. The final build steps sign the Mach-O, verify it and copy the checked bytes to `dist/`.

| Component | Bytes |
| --- | ---: |
| 40 kbps HE-AAC recording with container and index | 771,335 |
| 14 WebP images and 48 coat tiles | 585,108 |
| Encoded mesh and weights | 242,888 |
| Native instruction section | 196,244 |
| Eight timing envelopes | 70,232 |
| Compressed Metal source | 16,508 |
| Headers, constants, linker data and alignment | 92,629 |
| Code signature | 4,144 |
| **Signed arm64 executable** | **1,979,088** |

The M4 reference build leaves 20,912 bytes to the decimal 2 MB boundary. Run `make audit` to inspect your build. [audit.py](tools/audit.py) reads Mach-O load commands, verifies the signature and separates file-backed data from zero-filled virtual storage. The preview animations and the optional Finder wrapper are outside the executable.

## Regression checks

`make check` exercises 800 random seeks, the audio ring, PCM conversion, 100 Hz envelopes, clearances and 9,000 offscreen frames. [The flight test](tests/bird_clearance.cpp) compares the lens-only path with full scene evaluation. [The rack test](tests/rack_clearance.cpp) samples the transformation at 120 Hz. [The paw test](tests/hind_clearance.cpp) measures first water contact from the skinned vertices. Bounding boxes and sampled positions catch regressions in staging and timing but cannot rule out every triangle intersection.

[The continuity check](tests/continuity.py) renders the samples immediately before and at each of the 39 internal marks in reverse order. It compares average RGB differences on a sparse pixel grid. The three optical passages have a tighter limit because the inner view fills the frame at the boundary. This catches visible resets across coordinate changes. It does not measure the speed or acceleration of the move between marks.

On the M4 reference run, the main Metal command buffer took 6.78 ms at the median and 13.52 ms at the 99th percentile. The separate inner view during each optical passage adds GPU time outside that measurement. Every fifteenth frame was sampled for low contrast, with the final half-second fade excluded. The real-time `make monitor` check separately records frame submissions and audio underruns.
