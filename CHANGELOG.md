# Changelog

Notable changes, newest first. The Linux port's milestones are the release units (PORT-LINUX.md
holds the build steps and the state of each milestone). Upstream releases keep their own version
numbers; this file tracks the port's work.

## Unreleased (2027-01-02)

### Fixed

- The Steam on-screen keyboard no longer pops up when the game starts on Steam Deck (and in
  Big Picture in general): the compat layer disables SDL3's OSK hints before `SDL_Init`
  (`SDL_ENABLE_SCREEN_KEYBOARD` and `SDL_ENABLE_STEAM_SCREEN_KEYBOARD` = `0`, the Steam one
  with `SDL_HINT_OVERRIDE`), because Steam's `SteamDeck=1` makes SDL's "auto" default turn
  the OSK on even with a physical keyboard attached. Menu text input (WM_CHAR) keeps working
  from the physical keyboard.
- Black screen (audio only) with the Vulkan renderer when launching from Steam's Game Mode on a
  Steam Deck: gamescope never presents the native Wayland `wl_surface` bgfx draws into (the
  software renderer worked because SDL paints its window over SHM). The compat layer now detects
  a gamescope session (`GAMESCOPE_WAYLAND_DISPLAY` set, or `XDG_CURRENT_DESKTOP` containing
  "gamescope") and, unless the user already set `SDL_VIDEODRIVER`, forces `SDL_VIDEODRIVER=x11`
  so the window goes through XWayland, which Game Mode does composite — the same trick WProton
  uses for its menus. An explicit `SDL_VIDEODRIVER` in the environment still overrides this.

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
- Supersampling (Options > Graphics > Supersampling, Off / 1.5x / 2x): the world is rendered
  at 1.5x or 2x the window's resolution and scaled down with linear sampling, smoothing edges
  and texture shimmer on top of MSAA; the HUD stays at native resolution. Self-test: the SSAA
  block in `--gpu-self-test` (a diagonal edge smooths at 2x and stays hard at 1x).
- Anisotropic texture filtering (Options > Graphics > Texture filtering now cycles Nearest /
  Bilinear / Anisotropic): keeps floor and wall textures sharp at a distance on Vulkan.
- Ambient occlusion (Options > Graphics > Ambient occlusion, off by default, 0-100% in steps of 10): darkens the
  corners and creases where geometry meets, using the world's depth buffer. A half-resolution
  screen-space pass samples a golden-angle spiral of depth taps and multiplies the result over
  the world (after the depth-of-field composite, before bloom); the HUD and CRT passes run after
  it and are never touched. Works alongside depth of field and bloom. With Ambient occlusion at 0%
  no pass is issued and the frame path is unchanged. Self-test: the ambient occlusion block in
  `--gpu-self-test` (creases darken around a bright box, HUD and distant background untouched,
  DoF + occlusion combined).
- Bloom reads clearly now: the bright pass starts at ~30% luminance instead of 40% (larger
  knee), the blur step is doubled (wider glow) and the combine goes up to 1.5x.

### Fixed
- Self-tests no longer write the player's `decompilation/user/settings.cfg` (they ran with
  menu instances whose root was empty, so `persist()` wrote to a path relative to the working
  directory; run from the game folder that was the real settings file, resetting the player's
  options). Every self-test menu now gets a fixture root under `decompilation/reports/`.
- `--gpu-self-test` no longer depended on the player's menu picture settings: it loaded the
  real menu settings and the world draw applied their tone curve (contrast/gamma/highlights/
  midtones/shadows), which failed the photo-filter palette check against `applyPhotoFilter`
  on a customized profile. It now loads the menu from a fixture root and resets picture,
  bloom, supersampling, filtering, HD textures and draw distance values.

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
- The hidden self-test check windows keep the size the test asks for on Linux: a compositor
  that force-resizes resizable windows (this machine's Xwayland shrinks them to a fixed size)
  would otherwise shrink the window mid-test, and the pixel checks read the window's own
  backbuffer. The GPU and retro check windows are now non-resizable on Linux (the main game
  window stays resizable), `--gpu-self-test` waits for the compositor to apply each resize
  before it captures, and `explorerWindowBounds` returns the picture's own size for a display
  that reports a 0x0 work area instead of a 0x0 rect. Game rendering is unchanged.

## Milestone 6 — HD texture packs on Linux (2026-12-30) ✅

HD texture packs read and written with the vendored stb PNG codec instead of the WIC stubs
(`8d1005b`; docs `f42a5e8`). The round-trip is bit-exact; `--texture-dump-self-test` verifies it.

## Milestone 5 — audio on Linux (2026-12-30) ✅

Audio plays through SDL3's stream backend instead of the WASAPI stub (`24fe0c0`; docs `00f6056`).
`--audio-device-self-test` green; the mixer feeds the device on PipeWire/ALSA/Pulse.

## Milestones 1–4 — the port itself

Core library, Linux build system, Win32 host layer and a game that runs on Vulkan and Software:
see PORT-LINUX.md (commits `485d86e`, `3b9852a`, `28c6f92`, `03530b0`, `b124df7`, `835da19`).