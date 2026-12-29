# Radiante for Couchcraft (copy of Gabrieli2806/Radiante)

Ray tracing for Minecraft Java 26.4.1, changed so that several players can share one screen with Couchcraft.

Read before changing code:

- `.claude/rules/` : how we work and test here. Claude Code loads them by itself. Where they differ from `AGENTS.md`, they win
- `docs/couch/ESTADO.md` : what is done, what is pending and what hasn't been tested
- `docs/couch/VIEWS.md` : why Radiante fails with two players, and the design to fix it
- `AGENTS.md`, below: Radiante's own guide, with its map of the code, its builds and its tests

Gradle needs Java 25, and `JAVA_HOME` may point to another: `$env:JAVA_HOME = "$HOME\.jdks\<jdk-25...>"`.

@AGENTS.md
