# CLAUDE.md — SonicTheHedgehogRecomp

This is the Sonic 1 release repo. The canonical session brief lives in the
shared submodule:

→ **`segagenesisrecomp/CLAUDE.md`** — read this first.
→ **`segagenesisrecomp/PRINCIPLES.md`** — the 25 rules.
→ **`segagenesisrecomp/DEBUG.md`** — debug-ring inventory and TCP commands.

## What's in this repo

- `game/` and `sound/` — Sonic 1 hook bodies, discovery inputs and sound data.
- `tools/` — title-specific data converters and development probes.
- `segagenesisrecomp/` — pinned shared runner, recompiler, build and packaging
  tools; shared Sonic mechanisms live in its `components/` directory.
- `title.json` — title sources, generation, resources and distribution data.
- `CMakeLists.txt` — calls the shared `GenesisTitle.cmake` entry point.

Build through `segagenesisrecomp/tools/build_title.py --title . --rom IMAGE
--build-dir BUILD`. Quick/HLE is the development default, with native Z80 and
counted fallback. Use `--profile release` for optimized releases; debug rings
are a build-profile property. LLE is the named `--execution lle` selection.
For a development engine override, pass `--engine PATH` explicitly.

## Editing shared code

The shared runner lives in `segagenesisrecomp/runner/`. When editing it,
you affect every title that adopts that engine revision. Submodule commit order
applies (see below).

## Submodule commit order (PRINCIPLES.md #20)

1. Merge shared engine changes to its default branch first.
2. Pin this title to the actual merged default-branch commit.
3. Merge the title change; other titles update their own pins independently.
