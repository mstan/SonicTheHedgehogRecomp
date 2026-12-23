# Sonic the Hedgehog — Recompiled Runner

> A native static recompilation of Sonic the Hedgehog (Sega Genesis/Mega Drive). Supply your own supported ROM.

[![Gameplay Demo](https://img.youtube.com/vi/IINTsq1JBg8/maxresdefault.jpg)](https://youtu.be/IINTsq1JBg8)

The game runner for the [Genesis 68K Static Recompiler](https://github.com/mstan/segagenesisrecomp). Original 68K game routines are generated as C and run on the engine's clean-room Genesis backend, with its VDP, bus, Z80 scheduling and ymfm audio synthesis.

## Status

The native game runner supports the original game routines, levels, bosses,
music and sound effects. Adaptive widescreen and high-refresh presentation are
optional enhancements with bounded validation coverage.

| Area | Behavior |
|------|----------|
| Main game | Uses the original game logic and level data. |
| Audio | YM2612 and PSG music and sound-effect synthesis. |
| Launcher | Audio-device and sample-rate selections persist between launches. |
| Experimental widescreen | Adaptive views with stage-specific scene composition. See the [widescreen guide](docs/EXPERIMENTAL_WIDESCREEN.md). |
| High refresh presentation | Optional presentation above the native simulation rate. |
| Save states | Build-specific snapshots; no cross-build compatibility promise. |

See the [v1.1.1 release notes](docs/RELEASE_NOTES_1.1.1.md) for the quick-load controls.

Builds use the engine's batched VDP scanline renderer, an exact optimization of
the scalar reference renderer (same pixels and sprite status). On Windows the
6,000-frame Green Hill measurement gained 20.5% uncapped FPS and used 10.6% less
process CPU time with rendering and audio synthesis retained; it is not a
performance claim for other games or ports. Build with
`-DGENESIS_VDP_PLANE_IMPL=SCALAR` for the scalar reference renderer.

## Experimental adaptive widescreen

Enable **Mods → Widescreen** in the recomp-ui launcher or in-game Escape menu.
Choose **16:9**, **21:9**, **32:9**, or **Adaptive** and resize/maximize the window.
Fresh installs enable **Fit to screen** by default; saved aspect/mod choices are preserved. The mod uses a separate custom scene renderer, with an
edge-anchored HUD, expanded objects/rings, and wider title/special-stage scenery.
Adaptive has no 32:9 cap; `--widescreen stage` remains a full-stage-width overview
experiment for the command line. Settings persist next to the executable.
The jump-SFX stop/unwind correction is included regardless of renderer mode.
See [the experiment's modes, limits and validation](docs/EXPERIMENTAL_WIDESCREEN.md).

## High refresh presentation

Choose **Mods > High refresh rate > 120 Hz, 144 Hz, or Display** in the launcher
or Escape menu. Display follows the monitor refresh rate. The default is Off.
Movement and camera positions interpolate between completed gameplay frames;
gameplay, audio and native animation keep their original rates. Menus and
special stages retain completed images. The option works with native output
and adaptive widescreen.

The Audio menu also offers **Unfiltered audio**, disabled by default. It bypasses
the native low-pass filters; the separate enhanced FM path retains its own sound.

**Clone Driver + Mega PCM** is a separate, default-off Audio mod. It prepares
music and samples automatically from your Sonic 1 JUE REV00 ROM; no external
sound BIN or assembler is needed. See [sound driver mods](docs/SOUND_DRIVER_MODS.md).

## How It Works

The [recompiler](https://github.com/mstan/segagenesisrecomp) analyzes a Sonic 1 ROM binary and emits native C functions for discovered 68K routines. These generated functions use the same memory layout and register state as the original 68K code, but execute as compiled x64 instead of interpreted instructions.

This runner hosts that generated code on the engine's clean-room backend, which provides VDP rendering (graphics), Z80/FM/PSG (audio — ymfm + superzazu z80), and I/O (controllers). The generated 68K code runs on a cooperative fiber that interleaves with VDP scanline rendering via a yield model — backed by Win32 Fibers on Windows and by `ucontext` on macOS/Linux (see `segagenesisrecomp/runner/fiber_compat.{h,c}`).

Install stable Rust and Cargo for the build tool that unpacks the Z80 program.

The runner uses MinGW GCC/G++ on Windows, Apple Clang on macOS, and Clang or GCC on Linux. SDL2 provides windowing, rendering, audio, and `SDL_GameController` gamepad support on every platform.

The engine's quick development profile provides a TCP debug server (default port 4378) for game-state inspection. Optimized releases disable this server.

## Prerequisites

- A C/C++ compiler:
  - **Windows:** MinGW GCC/G++
  - **macOS:** Apple Clang (Xcode Command Line Tools)
  - **Linux:** Clang or GCC
- CMake 3.24+, Python 3.11+, Git, and [Ninja](https://ninja-build.org/)
- SDL2 development files from the same MinGW installation on Windows; `brew install sdl2` on macOS; SDL2 and OpenGL development packages on Linux
- A supported original raw Sonic the Hedgehog (Genesis) ROM

## Build and Run

Download Windows builds from [Releases](https://github.com/mstan/SonicTheHedgehogRecomp/releases), or build from source below. ROMs are not included. The verified target is Sonic 1 JUE REV00; REV01 is not currently a qualified target. An unverified ROM warning is not evidence that another revision works.

### Source checkout

```bash
git clone --recursive https://github.com/mstan/SonicTheHedgehogRecomp.git
cd SonicTheHedgehogRecomp
```

The committed engine and recomp-ui submodule revisions identify the source combination for the build. `title.json` supplies the game sources, target, ROM prefix and resources to the engine's shared build function.

### Native Build (recompiled code drives the game)

From the title checkout, run the engine command with the path to your original
ROM. It reads that file directly and generates C in the build directory; no ROM
copy or separate regeneration script is needed.

```sh
python segagenesisrecomp/tools/build_title.py --title . --rom "/path/to/original/sonic.bin" --build-dir ../build/sonic1
```

The program is `../build/sonic1/bin/SonicTheHedgehogRecomp` (`.exe` on Windows).
Open it and select your ROM in the launcher. Repeating the same build command
updates the existing build incrementally. The target and prefix come from
`title.json`.

### Development builds

Local builds use the engine's quick profile by default, with native execution
and counted interpreter fallbacks. The engine owns diagnostic settings.
`--engine /path/to/segagenesisrecomp` selects a development engine checkout;
release packages use the committed dependency pins.

### Optimized release packages

Build from clean default-branch source with its committed engine and UI pins.
Packaging requires `--profile release` and refuses a quick or LLE build tree:

```sh
python segagenesisrecomp/tools/build_title.py --title . --rom "/path/to/original/sonic.bin" --build-dir ../build/sonic1-release --profile release
python segagenesisrecomp/tools/package_title.py --title title.json --build-dir ../build/sonic1-release --platform windows --output ../packages/SonicTheHedgehogRecomp-windows-x64.zip
```

On a Linux build host, use `--platform linux --format appimage` and an
`.AppImage` output name for the packaging command. The shared
[build and packaging guide](https://github.com/mstan/segagenesisrecomp/blob/master/docs/BUILDING.md) covers build-host
dependencies, source checks and archive contents. Packaging does not publish a release.

## Controls

| Key | Action |
|-----|--------|
| Arrow keys | D-pad |
| Z | A button (jump) |
| X | B button |
| C | C button |
| Enter | Start |
| Tab (hold) | Turbo mode |
| Shift+F1-F9 | Save state |
| Hold F1-F6 or F9 for 1.5 seconds | Load the corresponding state |
| Hold Ctrl+F7 or Ctrl+F8 for 1.5 seconds | Load slot 7 or 8 |
| Escape | In-game menu |

With a 3-button controller layout, LB saves to slot 1 and holding RB for 1.5
seconds loads it. A progress bar shows the hold. Releasing early, losing focus,
or opening a menu cancels it.

## Audio & video enhancements (opt-in)

The runner includes an optional **verified-enhancement shadow** layer — QoL
audio/video improvements that run alongside the authentic hardware emulation and
substitute only after continuously proving they still match it (reverting loudly
if they ever stop). **Off by default** (output is byte-identical to raw hardware
emulation); enable per-run via environment variables:

| Variable | Values | Effect |
|----------|--------|--------|
| `GENESIS_SCREEN` | `raw` (default), `crt`, `trinitron`, `composite`, `linear` | Present-time color model — maps the Genesis 9-bit gamut through a CRT/phosphor model (gamma + lifted black). `raw` is bit-identical passthrough. |
| `GENESIS_AUDIO_SHADOW` | `0` (default) / `1` | Arms the YM2612 FM shadow — a parallel `ymfm` chip with a relaxed output low-pass that keeps the cleaner, less-aliased highs. |
| `GENESIS_FM_LADDER` | unset (default) / `off` | With `off`, renders the FM shadow through ymfm's ladder-free `ym3438` (no YM2612 DAC crossover crunch). Needs `GENESIS_AUDIO_SHADOW=1`. |

```bash
GENESIS_AUDIO_SHADOW=1 GENESIS_FM_LADDER=off GENESIS_SCREEN=crt ./SonicTheHedgehogRecomp sonic.bin
```

Full design, verifier algorithm, and rationale: `segagenesisrecomp/docs/SHADOW_ENHANCEMENTS.md`.

## Function-discovery evidence

The native runner writes unresolved dispatch entries to
`dispatch_misses.toml`. The Tier-3 fallback similarly writes executed leads to
`floor_coverage.toml`. Both are valid TOML discovery snippets using
`[functions].extra`, but they are evidence rather than authority: verify every
address against the disassembly and fix the appropriate `gen_disasm_*`
extractor or checked-in discovery TOML before rebuilding. Never seed a runtime
address blindly; see `segagenesisrecomp/PRINCIPLES.md` §16.

Interior-label misses are kept separate in `interior_label_misses.log` because
they require a code-generation fix, not a new function entry.

## Debug Tools

With the quick profile, the TCP debug server listens on port 4378 by default
(or the configured development port). It is absent from optimized releases.
The engine's `tools/tcp_cmd.py` sends one JSON command. For example, from a
POSIX shell:

```sh
python segagenesisrecomp/tools/tcp_cmd.py 4378 '{"id":1,"cmd":"ping"}'
```

Python clients can use `genesis_tcp.request(port, command)` from the engine's
`tools/genesis_tcp.py` transport.

## Contributors


## Credits and license

For this project's code covered by the [PolyForm Noncommercial License](LICENSE.md),
[PERMISSIONS.md](PERMISSIONS.md) grants standing permission for voluntary
donations, sponsorships, and advertising revenue, including support for broader
development initiatives. Payment must not buy access to the software, games
built with it, or their updates, features, or game content, including early access.

Matthew Stanley has authority from the relevant copyright holders to grant
these permissions for the project's PolyForm-covered code. Third-party
components and code explicitly licensed under other terms retain those terms.

The optional audio driver uses Clone Driver v2 by Clownacy, with
the [implementation by TheBlad768](https://github.com/TheBlad768/s1disasm-clone-driver)
and Mega PCM 2.1 by Vladikcomper. The driver and PCM license notices
accompany the compiled release packages.

[PolyForm Noncommercial 1.0.0](LICENSE.md) — free for non-commercial use. See [LICENSE.md](LICENSE.md) for details.

ROM files are NOT included — you must provide your own legally obtained copy.

---

<p align="center">
  <sub><b>R.A.I.D. — Retro AI Development</b> · a Discord for AI-assisted retro reverse-engineering, decomp &amp; recomp</sub>
</p>

<p align="center">
  <a href="https://discord.gg/Ad9BwSzctP"><img src=".github/raid-discord.png" alt="Join the Retro AI Development (R.A.I.D.) Discord" width="200"></a>
</p>

## QA

[TheGabeMaster29](https://github.com/TheGabeMaster29) — QA testing.
