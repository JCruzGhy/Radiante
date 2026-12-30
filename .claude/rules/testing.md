# Testing in this fork

What to run after each kind of change is in `AGENTS.md`. On top of that:

- `./gradlew.bat build` must pass before every commit. After a change in `native/`, the native build goes first.
- A bug that can be reproduced without the game gets a test that fails before the fix.
- Every change is played with **one player and with two**. One player shows whether Radiante is still what it was, and two whether it helped.
- Two players are played from Couchcraft: the jar goes in its `run/automated/mods/`, and its scripts play with virtual controllers. Never in worlds or
  profiles someone uses.
- Measure before and after in the same place, resolution and settings, with nothing else using the graphics card. Write the numbers down in
  `docs/couch/ESTADO.md`, with the tracer (PT or Flux) and the upscaler.
- Look at the captures as well as the numbers. Noise is measured with the camera still, comparing one frame with the next.
- Places to look at, because each one breaks something different: together, 30 blocks apart, 3000 blocks apart, one in the Nether, one holding a torch, and one
  turning while the other is still.
