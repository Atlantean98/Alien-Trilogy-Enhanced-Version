# Changelog

Notable changes, newest first. The Linux port's milestones are the release units (PORT-LINUX.md
holds the build steps and the state of each milestone). Upstream releases keep their own version
numbers; this file tracks the port's work.

## Unreleased — post-milestone-6 hygiene (2026-12-30)

### Added

- Portable mode: a `portable.txt` file beside the executable moves every piece of the game's own
  user state (menu settings, the service record, save slots, achievements) to `portable/` beside
  it, so the game folder can stay read-only. Game data and session logs stay where they are.
  Self-test: `--portable-layout-self-test`.
- A clear startup error when the game data is missing: the game now says where it looked for
  `GameData/PS1/CD` and how to import the disc, instead of failing deep inside the asset loader.
- `CHANGELOG.md` (this file) and Linux CI (`.github/workflows/linux.yml`): the recovered core
  builds and its checks pass under AddressSanitizer and UBSan on every push
  (`tools/check_core_sanitizers.sh`), and the full Linux build runs `ctest` plus the
  `--simulate-error` smoke test.

## Milestone 6 — HD texture packs on Linux (2026-12-30) ✅

HD texture packs read and written with the vendored stb PNG codec instead of the WIC stubs
(`8d1005b`; docs `f42a5e8`). The round-trip is bit-exact; `--texture-dump-self-test` verifies it.

## Milestone 5 — audio on Linux (2026-12-30) ✅

Audio plays through SDL3's stream backend instead of the WASAPI stub (`24fe0c0`; docs `00f6056`).
`--audio-device-self-test` green; the mixer feeds the device on PipeWire/ALSA/Pulse.

## Milestones 1–4 — the port itself

Core library, Linux build system, Win32 host layer and a game that runs on Vulkan and Software:
see PORT-LINUX.md (commits `485d86e`, `3b9852a`, `28c6f92`, `03530b0`, `b124df7`, `835da19`).