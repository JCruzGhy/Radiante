# Several views in one renderer

How this copy draws the world for more than one player in one game, and why Radiante as it comes can't. Status: **built**, and played with two and four
players. What is left and what was measured: [ESTADO.md](ESTADO.md). Which files it touches, for the day a new Radiante is merged:
[ACTUALIZAR.md](ACTUALIZAR.md). Both in Spanish.

## What Couchcraft does to the renderer

- It calls `GameRenderer.render()` once for each player, one after the other, inside the same Minecraft frame. All of them go in **one submit**, at the
  end of the frame.
- Each player has a `LevelRenderer`, a `LevelExtractor`, a `CloudRenderer` and a **`ClientLevel` of their own**, also when they are in the same
  dimension. `Minecraft.level` is another object in every view.

Radiante takes the second view for the next frame of the first one. Every fault came from that:

| What was shared | What it did with two players |
| --- | --- |
| The Java caches: clouds, chests and signs, parts of mobs, rain, ripples, footprints | Each compares the level with the one before, which was always another. All was made again in every view: 17 fps instead of 190 |
| History of DLSS and the denoisers, last camera, exposure | It was the other player's picture, so it was dropped or smeared: the picture boiled |
| Counters of the jitter and of the frames | One player got the even ones and the other the odd ones, which is always the same half of each pixel |
| The haze and the water of each biome | They ease as the camera moves, and started over in every view |
| The grid of terrain, in Java (`ChunkManager`) and in C++ (`Chunks`) | Replaced when somebody joined or changed dimension. Apart, both players wrote into the same slots |
| The frame slots, three for everyone | A frame of two views waited for the graphics card in the middle. With four it waited for itself, for ever |

## A view for each player

A **view** is everything the renderer remembers of one camera. What doesn't depend on the camera stays shared.

| One for each view | Shared |
| --- | --- |
| `Framework`: frame slots, traced size, and the world pipeline with its images, histories, DLSS, exposure, SHaRC and the faces of Flux | Vulkan device, queues, memory, NGX, compiled shaders |
| `Buffers`: uniforms, last frame, jitter, counters | `Textures`: atlases and materials |
| `World`: `Chunks`, `Entities` and the camera | Settings |
| Java: section grid, clouds, caches, rain, water, haze, steps (`PerView`) | Java: screens, options, texture tracking |

### Choosing it

The public API is `com.g2806.radiante.api.RadianteViews`: `create`, `select`, `close`. View 0 is Minecraft's own camera and always exists. A game that never calls it
is Radiante as it was.

- **In Java**, a class with a `PerView` answers with the selected view's through `here()`.
- **In C++**, `Renderer::framework()`, `buffers()` and `world()` answer with those of the view **the calling thread** works for (`render/view.hpp`). That is why no
  module and no shader had to change. `Framework` sets it by itself while it records or builds, so its modules are always in their own view.
- **Threads.** Those that build sections, the pipeline or far terrain select their view as they start (`RendererProxy.selectView`). A thread that never does
  works for the main one.
- **What is for all of them** goes through `jni::guardEveryView`: a new pipeline, a live setting, the options of the section builders.

### Rules that keep it from breaking

- **One lock for every frame and every build** (`Framework::recreateMtx`), as before. The queue, the textures and NGX are shared, and NGX is not made for two threads.
- **`gpu::retire` numbers the slots of all views apart** (`Framework::slotBase`). What is retired waits for the slot that opened last, whoever's it is: every view goes in
  the same submit, so that slot is never done before those that may still use it.
- **A build does not destroy what a recorded frame may use.** With several views, one's pipeline may be built after another was drawn in the same Minecraft frame, and
  that one is not submitted yet. Each slot remembers when it opened, and `drain` keeps what was retired since the oldest one that still waits (`Framework::destroyRetired`).
- **Views open and close between two frames**, on the render thread.
- **Off while the screen is split:** Photo Mode, generated frames, and the bright parts of HDR output. They take the window for one camera's picture.

## Frame rate, apart from the views

Four things cost the same with one player, but are paid for each:

- **A shader pack's expressions** (`"condition": "!PHONE_SKY_READY"`, dispatch sizes) were read again in every frame, about a hundred of them, next to the names of all
  the settings. Now they are compiled once (`shader_pack/compiled_expressions.cpp`). Recording a view went from 1.7 to 0.6 ms of the processor.
- **Clouds** were one mesh around the camera, built again at every cell it crossed: 30 ms every 12 blocks, and in every tick while their colour changes. They are tiles now
  (`CloudGeometry`), built once and shared by all views, and only their hue counts, as it is all the shaders look at.
- **Entities**: a crowd of 120 is a thousand parts of models, each placed by itself. The renderer copied the whole record of its shape for every part in every
  frame; now it is one line with a pointer to it (`RigidInstance`), and last frame's are found in a small table instead of being put in order.
- **The list of sections** (`section_list.hpp`) was made again whole, some 5,000, whenever one changed, which while the world loads is in half of the frames. What
  lies between those that changed is now taken over as it was.

What is left is the graphics card's, and it depends on the pixels: two halves cost about the same as one whole. At 4K, a half takes Flux 4.9 ms, shared out in some forty
passes of which none takes more than 0.5. In PT, tracing alone is 6 to 15 ms and DLSS 2.

Memory: two halves need the images of one whole. The terrain is held twice, and with PT the light cache too (369 MB a view).

## Not chosen

- **Collecting a mob once for the players who both see it.** Each `ClientLevel` has its own copy of it, with an age and steps of its own. Compared part by part, a third of
  the poses are the same once one player has been away, and of 15 cows or chickens that walk, 0 to 3. Finding out takes comparing states that are never equal (the distance to
  the camera is in them, and new item models every frame), so it would cost the most for those that move, which are the ones that take time.
- **Only mixins from Couchcraft.** They reach the Java caches, not the jitter, the histories or the faces of Flux, which are in C++ and shaders.
- **A second `Renderer`.** Textures twice in memory and NGX started twice on the same device.
- **One picture with two cameras inside.** The fastest on paper, but it touches every shader and can't draw two dimensions.
- **One terrain for players who are together.** It would save memory and the work of building it twice, but every player has a `ClientLevel` of their own that changes at its
  own moment, and it would have to be split and joined again as they walk away and come back.
