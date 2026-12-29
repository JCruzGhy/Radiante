# How we work in this fork

This is Radiante with changes to draw several players at once for Couchcraft. We follow Couchcraft's conventions. `AGENTS.md` is Radiante's own guide: it holds for
everything that isn't said here, and it is left as its author wrote it.

- Talk to the user in Spanish, briefly and in plain words. Code, comments, commits, PRs and `docs/couch/VIEWS.md` are in English.
  `docs/couch/ESTADO.md` is in Spanish.
- Readability is the absolute priority, then simplicity. Don't add layers or options nobody asked for.
- With one player, Radiante must stay as it was: the same picture and the same frame rate.
- Say what was checked, how, and what was not. Never report a test, a platform or a graphics card that wasn't tried.
- If an idea turns out to be too complicated, write it down in `docs/couch/ESTADO.md` instead of forcing it.

## Code

- Radiante changes almost daily, and its new versions have to be merged here. Touch as few of its files as possible, and put what is new in files of its own.
- In its files, write as the code around does: four spaces, its names, its comments. Couchcraft's style (tabs, `final` parameters) is for Couchcraft.
- What becomes a view's own only loses its `static` and keeps its name, and the class gets a `here()` that gives the selected view's (`PerView`).
- Radiante is GPL-3.0 and Couchcraft is MIT. Never copy code from here to Couchcraft. Couchcraft only calls `com.g2806.radiante.api`.

## Git

- `origin` is `JCruzGhy/Radiante`, where we work. `upstream` is `Gabrieli2806/Radiante`: only fetch from it.
- Work on a branch, `feat/<version>` or `fix/<what>`, never straight on `main`. It gets there through a PR.
- The user opens and merges the PRs. Write the title and description when asked, but never create or merge one.
- Commit after each working step, one topic per commit. Each commit builds and passes the tests on its own.
- Never push, tag or release unless the user asks.
- **Never push a `mc/...` branch to `origin`.** The workflow publishes a release when it finds no tag for the version.
- The author comes from the git config. Don't change it.
- Subject: `Area: what changes for whoever plays or develops`, with no final period. Body: what was wrong and why it is done this way.
  No attribution to an AI, as `AGENTS.md` asks.

  ```text
  Clouds: they are no longer built again for every player in every frame
  ```

- To take a new version of Radiante: fetch `upstream`, merge `upstream/mc/26.4` into a branch `feat/<its version>-couch.1`, and check one and two players again.

## Documents to keep up to date, in the same piece of work

| When this changes | Update |
| --- | --- |
| Something is solved, found or left for later | `docs/couch/ESTADO.md` |
| How Radiante behaves with several views, or the design | `docs/couch/VIEWS.md` |
| A file of Radiante is changed for the first time | "Qué cambia respecto a Radiante", in `docs/couch/ESTADO.md` |
| The public API | `docs/en/api.md` and `docs/es/api.md` |
| Where the work of both projects stands | `Docs/ESTADO.md` in the folder that holds them, if it is there |
