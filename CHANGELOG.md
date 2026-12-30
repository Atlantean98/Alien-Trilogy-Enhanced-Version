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
- Bloom (Options > Graphics > Bloom, off by default, 0-100% in steps of 10): a soft glow around
  the brightest parts of the world. A bright pass with a soft luminance knee, a separable 5-tap
  blur at half the world's resolution (ping-pong textures) and an additive combine, all in the
  GPU renderer and over the world only: the HUD, damage flash and CRT/brightness passes run
  after it and are never touched. Works alongside depth of field (the DoF composite lands first,
  the glow adds on top). With Bloom at 0% no pass is issued and the frame path is unchanged.
  Self-test: the bloom block in `--gpu-self-test` (glow around a bright rectangle, HUD and
  distant background untouched, DoF + bloom combined).

### Fixed

- HUD fonts and status art drawn with `AlphaBlend` (`AC_SRC_ALPHA`) were darkened twice on
  Linux: the shim used straight-alpha blending (`src*sa + dst*(1-sa)`) on sources that are
  already premultiplied (`ExplorerFont::render`, HUD overlay) and forced destination alpha
  to opaque. `AlphaBlend` in `Win32Compat.h` now follows Win32 `msimg32` rules
  (premultiplied source-over for colour and alpha, `SourceConstantAlpha` scaling, and
  four-channel blending without `AC_SRC_ALPHA`). This fixes the GPU self-test's performance
  text check, which failed with `GPU performance text missing` on Vulkan.
- GPU self-test bullet-trail check failed on Vulkan: the fixture left camera head-bob and
  sway on, so the tracer moved between setup and the captured frames, and the expected
  sample point ignored `Scene::StillEyeBob` (the camera eye sits `StillEyeBob` below the
  player). The fixture pins `headBob`/`sway` off and the check adds `Scene::StillEyeBob`
  to the muzzle height offset. Game rendering is unchanged.
- Menus, pause screens and text were black on the Vulkan renderer: the compat shim's
  `SelectObject(dc, null)` (how the game restores a previous brush/pen/font, which the shim
  reports as null) also dropped the DC's selected bitmap, so every GDI draw after it went
  nowhere. Video and in-game world survived because they do not go through that path.
- Language packs did not apply (names came out cut and no line matched): the shim's
  `MultiByteToWideChar` bounded its write loop on `dst + written` while `dst` was being
  advanced, so it wrote half the characters and zeroed the rest.
- Screenshots and the GPU self-test's BMP reads were off by two bytes: the shim's
  `BITMAPFILEHEADER` was 16 bytes (unpacked, aligning the DWORD) instead of Windows' 14.
- Crash on startup after picking `Render resolution: Original (240 lines)`: the world and photo
  targets asked for a D24S8 depth texture, which bgfx on Vulkan only offers when the driver
  takes VK_FORMAT_D24_UNORM_S8_UINT as an attachment (RADV does not), so the handle came
  back invalid and bgfx aborted. The depth format is picked from the live caps now
  (D32FS8 on Vulkan), the same fix unlocks the MSAA modes (they were hidden because the
  caps check used D24S8), and a failed allocation raises a clean error instead of crashing.
- Fullscreen and borderless fullscreen now take effect on Wayland: the window layer asks
  SDL for fullscreen when the game switches the window to its popup style.

## Milestone 6 — HD texture packs on Linux (2026-12-30) ✅

HD texture packs read and written with the vendored stb PNG codec instead of the WIC stubs
(`8d1005b`; docs `f42a5e8`). The round-trip is bit-exact; `--texture-dump-self-test` verifies it.

## Milestone 5 — audio on Linux (2026-12-30) ✅

Audio plays through SDL3's stream backend instead of the WASAPI stub (`24fe0c0`; docs `00f6056`).
`--audio-device-self-test` green; the mixer feeds the device on PipeWire/ALSA/Pulse.

## Milestones 1–4 — the port itself

Core library, Linux build system, Win32 host layer and a game that runs on Vulkan and Software:
see PORT-LINUX.md (commits `485d86e`, `3b9852a`, `28c6f92`, `03530b0`, `b124df7`, `835da19`).