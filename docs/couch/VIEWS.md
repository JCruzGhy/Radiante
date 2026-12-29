# Several views in one renderer

How Radiante 1.4.0 behaves when one game draws the world for more than one player, and the design to make it work.
Status: **step 1 of three built**. What is done and what comes next: [ESTADO.md](ESTADO.md) (in Spanish).

Read in the code of `8dfb2a7e` on 2026-12-29. Line numbers are of that commit. Nothing here was run, unless it says measured. The numbers come from
Couchcraft's `radiante` script.

## What Couchcraft does to the renderer

- It calls `GameRenderer.render()` once for each player, one after the other, inside the same Minecraft frame. All of them go in **one submit**, at the
  end of the frame.
- Each player has a `LevelRenderer`, a `LevelExtractor`, a `CloudRenderer` and a **`ClientLevel` of their own**, also when they are in the same
  dimension. `Minecraft.level` is another object in every view.
- Iris had the same problem: one of everything, in statics. Couchcraft gives each player their own Iris pipeline and swaps it in with the rest of the
  player's state (`ContextCompat`). This design is the same idea.

Radiante takes the second view for the next frame of the first one. All the faults below come from that.

## Frame rate

Fixed in step 1. These caches were thrown away in **every** view, wherever the players were:

| Cache | Why | Where |
| --- | --- | --- |
| Cloud mesh, the whole cloud range | Compares `TextureData` by reference, and each player's `CloudRenderer` has its own | `CloudGeometry.java:58` |
| Block entities | `currentLevel != level` | `BlockEntityCache.java:77` |
| Shared model parts of mobs | `currentLevel != level` | `RigidPartCache.java:206` |
| Rain height map | `world != level`. It also sets the wetness to 0, so the ground never gets wet | `RainExposure.java:179` |
| Ripples, footprints, steps | `level != lastLevel`, so none ever shows | `WaterRipples.java:95`, `SnowPrints.java:96`, `Footsteps.java:104` |

Measured in the arena at 1440p with Flux: of 19.4 ms of `entities` in each view, some 17 were the clouds, 5 to make the mesh and 12 for the native side to
triangulate it and build its structure again. The other two were most of the rest. With two players: 17 fps before, 28 with the clouds fixed, 102 with
all of them.

Every view's clouds have an entity id of their own as well (`CLOUD_ID`), or the native cache would go on changing from one to the other. And their
versions are counted for all views together, so that a new view isn't given the mesh of one that closed.

There is also a wait. `FRAME_SLOTS` is 3 (`gpu/swapchain.hpp:11`) and two views use two of them a frame, so opening the slot for the second view
waits for the GPU to finish the whole previous frame (`render_framework.cpp:213`, called by `markSubmitted`). It costs little while the GPU is quick,
and a lot with PT at high resolution.

**Three or four players can't work today**, whatever the frame rate:

- Four views of the same size need a slot that belongs to the submit still being recorded, and wait for it for ever.
- Three have views of different sizes, and each change of size builds the whole pipeline again (`render_framework.cpp:331`).

## Noise

Measured with PT and DLSS on a still floor, mean change between frames out of 255: 0.04 alone, 2.1 to 2.6 with two players. Causes:

| What is shared | What it does with two views | Where |
| --- | --- | --- |
| History of DLSS, and of the other upscalers | It is the other player's picture. Dropped every view when they are more than 8 blocks apart, or 1 block or 30 degrees with FSR and XeSS | `dlss_module.cpp:584`, `upscaler_common.hpp:29` |
| Last world uniform | The other player's camera. If one holds a torch and the other doesn't, "the held light changed" is true in every view and drops the history of the upscalers, even side by side. Not seen with Flux without an upscaler, which has no such history | `buffers.cpp:281`, `:284` |
| Sub-pixel jitter | One counter for all, over 128 positions. One player gets the even ones and the other the odd ones, which in base 2 are **the left and the right half of the pixel** | `buffers.cpp:277` |
| Frame counter | One player always has even frames. Whatever takes turns by its parity (lists of faces, layers of the short mean, halves of a reservoir) stays on the same turn | `buffers.cpp:268` |
| Sun of the last frame | In different dimensions the sun seems to jump, so "the time was set" is true in nearly every view and everything kept is dropped | `buffers.cpp:334` |
| Entities of the last frame | Those of the other view, so a mob that moves is told to stand still | `world_prepare.cpp:300` |
| Exposure | One for all: each player's brightness follows the other's | `tone_mapping_module.cpp:479` |

Flux hides most of it because it keeps light on the faces of the world (`phone_faces.glsl`), but only with the players close together:

- The faces are in a grid of 64x32x64 blocks around the camera that wraps around (`:47`, `:75`). The further apart, the more faces of one take the place of
  the other's, and from 64 blocks on, nearly all. A second, coarser grid covers four times as much, and wraps the same way.
- With another sky type the epoch goes up and all faces are forgotten (`ask_begin.comp:16`). In different dimensions, in every view.

So Flux needs a cache for each view as well. This was not measured: Couchcraft only tried Flux with the players together.

## Terrain

`ChunkManager` is static, with one grid that wraps around one camera, and the native `Chunks` is the other half of it.

- When a guest comes in, or anybody changes dimension, `onTrackerCreated` (`ChunkManager.java:121`) replaces the grid for everyone, with the heights of that
  dimension. In the Nether's grid, what the other player has under y=0 has no slot.
- Sections that changed go in one list, which the first view empties (`:376`). A section waiting to be built is dropped when the tracker of the view that looks
  doesn't know it (`:399`), so it is lost for the player who does.
- Two players apart ask for the same slot, and the last one to write has it (`:494`). Together, each section is built twice, into the same slot.
- Distant Horizons terrain starts over in every view (`LodTerrain.java:167`).
- When the grid is replaced with sections being built, `pendingBuilds` is set to 0 (`ChunkManager.java:178`) and the ones that were running still take one off each
  as they end. It stays below zero, and `hasBuiltEverything` never says yes again. It happens when a guest comes in while terrain is loading.

## Design: a view for each player

A **view** is everything the renderer remembers of one camera. What doesn't depend on the camera stays shared.

| One for each view | Shared |
| --- | --- |
| Frame slots, trace size and target (`FrameworkContext`, `Swapchain`) | Vulkan device, queues, memory, NGX |
| `WorldPipeline`: modules, images, histories, DLSS, exposure, SHaRC, the faces of Flux | Its description (blueprint) and the compiled shaders |
| `Buffers`: uniforms, last frame, jitter, counters | `Textures`: atlases and materials |
| `World`: `Chunks`, `Entities` and the camera | Settings |
| Java: section grid, clouds, caches, rain, water, haze, steps | Java: screens, options, texture tracking |

Why it can be a small change: the native code reaches all this through four accessors, `Renderer::instance().framework()`, `buffers()`, `world()` and `textures()`,
76 calls in total, and nearly every history already belongs to a `WorldPipeline` (the exposure, to the `Pipeline` that owns it). If the accessors answer for the view in use, the modules and the shaders stay
as they are.

### Choosing the view

A small public API, in `com.g2806.radiante.api`:

```java
int view = RadianteViews.create();  // a new player
RadianteViews.select(view);         // from here on, this one draws
RadianteViews.close(view);          // the player left
```

View 0 always exists. A game that never calls the API is Radiante as it was.

The chosen view is kept **for each thread**: the section builders run in the background and must write into the grid their work was made for, whoever draws
at that moment. A builder's task takes its view when it is queued.

### What to be careful with

- `gpu::retire` destroys by slot number, one list for the process. With slots for each view, the number has to be unique among all.
- These are global and belong to a view: `g_lightChanges` and `g_contentVersion` (`chunks.cpp:10`, `:25`).
- `isRecreationNeeded` and live settings (`setRuntimeAttribute`, `setPackParam`) go to every view.
- Off while there is more than one view: Photo Mode, frame generation and HDR output. They compare with the whole window's picture.
- Memory. Images take 787 bytes a pixel (`docs/dev/flux.md`): it depends on the pixels in total, so two halves cost about the same as one whole. What does
  double is the terrain and the caches in the world: SHaRC takes 369 MB a view (`sharcCapacity`, 44 bytes an entry), only with PT.

### Not chosen

- **Only mixins from Couchcraft.** They reach the Java caches, not the jitter, the counters, the histories or the faces of Flux, which are in C++ and shaders.
- **A second `Renderer`.** Textures twice in memory and NGX started twice on the same device.
- **One picture with two cameras inside.** The fastest on paper, but it touches every shader and can't draw two dimensions.

## Order

1. Java caches for each view, with the API choosing among them. No native build: `prismrt.dll` should be able to come from the published 1.4.0 jar, where it is
   packed with xz. Not tried.
2. Slots, `Buffers` and `WorldPipeline` for each view. The noise goes here.
3. `Chunks`, `Entities` and the Java section grid for each view. The terrain is right here.

Each step leaves the game with one player as it was: the same picture and the same frame rate.
