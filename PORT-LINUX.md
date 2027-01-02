# Linux Port — Status and How to Continue

Branch: `linux-port` (fork: https://github.com/arcadematicas/Alien-Trilogy-Enhanced-Version)
Upstream: https://github.com/Atlantean98/Alien-Trilogy-Enhanced-Version (MIT, Atlantean / NobleElite)
Last updated: 2026-12-30

## Where we are

| Milestone | Status |
| --- | --- |
| 1. Core library (`trilogy_recovered`) builds on Linux | ✅ Done — `recovered_checks` passes ("Recovered utility checks passed") |
| 2. Linux build system (bgfx + SDL3 from source, Vulkan shaders) | ✅ Done — commit `485d86e` |
| 3. Win32 host layer ported (compat shim) | ✅ Done — commits `3b9852a`, `28c6f92` |
| 4. Run the game for real (import disc data, playtest) | ✅ Done — disc imported, game boots to the main menu on Vulkan and Software (commits `03530b0`, `b124df7`, `835da19`) |
| 5. Audio on Linux (SDL3 stream backend instead of the WASAPI stub) | ✅ Done — device starts and the mixer feeds it; `--audio-device-self-test` green (commit `24fe0c0`) |
| 6. HD texture packs on Linux (stb PNG codec instead of the WIC stubs) | ✅ Done — bit-exact round-trip; `--texture-dump-self-test` green (commit `8d1005b`) |

Current state: `decompilation/cpp/build-linux/recovered_world_explorer` builds and links with
clang++ with 0 errors / 0 warnings (ELF 64-bit, ~11 MB). Runtime smoke tests pass
(`--simulate-error` exits 0, `--simulate-abort` exits 3 and writes a crash report).
The game also **runs for real**: with the disc imported into `GameData/` it boots to the main
menu at 60 fps on the Vulkan backend (AMD RX 6750 XT / RADR) and on the software backend, with
no crash at init (window, renderer, SDL input all up). Audio plays too (milestone 5): SDL3's
stream backend feeds the same mixer the WASAPI worker drives on Windows. HD texture packs load
and dump as well (milestone 6): a vendored stb PNG codec replaces the WIC stubs. The Windows
build path is untouched: everything is additive or `#if`-guarded.

## How to build

```sh
cmake -S decompilation/cpp -B decompilation/cpp/build-linux -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build decompilation/cpp/build-linux
ctest --test-dir decompilation/cpp/build-linux
./decompilation/cpp/build-linux/recovered_world_explorer --simulate-error   # smoke test
```

## Running and self-tests on Linux

Fresh settings now default to `Vulkan` on Linux (`renderer` = `2` in `ExplorerMenu.h`; Windows
keeps `0` = DirectX 11), so the game boots on Vulkan without `--renderer` or menu changes when a
GPU/display is available. If Vulkan init still fails, bgfx falls back to software with a notice.
`--renderer vulkan` or Options → Graphics → Graphics API still overrides and saves the choice.
Linux builds ship SPIR-V shaders for the Vulkan renderer (OpenGL is not shader-compiled).
Vulkan also needs a real display (Wayland or X11 with a GPU driver), not `Xvfb`.

Window sizing: the hidden self-test check windows are created non-resizable on Linux, so a
compositor that force-resizes resizable windows cannot shrink them mid-test; `--gpu-self-test`
waits for the compositor to apply each resize before it captures. A display that reports a 0x0
work area (some X11 compositors) gets the picture's own size.

Steam Deck / Big Picture: the Steam on-screen keyboard (OSK) is suppressed by default.
SDL3 enables the OSK because Steam exports `SteamDeck=1` (and the OSK hint itself from the
environment in Big Picture), and the "auto" default then shows the keyboard even with a
physical keyboard attached. `explorerSdlInit()` (Win32Compat.h) sets
`SDL_ENABLE_SCREEN_KEYBOARD` and `SDL_ENABLE_STEAM_SCREEN_KEYBOARD` to `0` before `SDL_Init`
(the Steam hint with `SDL_HINT_OVERRIDE`, which is what wins over the environment value
Steam injects). Menu text input keeps working from the physical keyboard. As an alternative
the same variables can be exported in the environment (e.g. in the Proton launch options):
`SDL_ENABLE_SCREEN_KEYBOARD=0` and `SDL_ENABLE_STEAM_SCREEN_KEYBOARD=0`.

Steam Deck Game Mode (gamescope session): the port forces SDL to X11/XWayland when running
inside gamescope and no video driver is set by the user. Native Wayland draws into a `wl_surface`
that gamescope's compositor never presents, so with the Vulkan (bgfx) renderer audio plays but the
screen stays black; the software renderer looked fine because SDL paints its window surface over
SHM, which gamescope does composite. Gamescope is detected via `GAMESCOPE_WAYLAND_DISPLAY` or
`XDG_CURRENT_DESKTOP` containing "gamescope", and then `SDL_VIDEODRIVER=x11` is set before
`SDL_Init` (XWayland windows are the ones Game Mode actually shows, the same approach WProton
takes for its SDL/Qt menus). An explicit `SDL_VIDEODRIVER=...` in the environment always wins,
so to test native Wayland under gamescope anyway: `SDL_VIDEODRIVER=wayland ./recovered_world_explorer
--renderer vulkan` (at your own risk: expect a black screen).

With disc data imported (`GameData/PS1/CD`), the port's checks pass on the real display. Self-tests
report through the exit code and `decompilation/reports/exploration-error.txt` (only written on
failure; stdout is normally empty):

```sh
export XDG_RUNTIME_DIR=/run/user/1000 WAYLAND_DISPLAY=wayland-1   # or your DISPLAY on X11
BIN=./decompilation/cpp/build-linux/recovered_world_explorer
$BIN --gpu-self-test --renderer vulkan        # Vulkan pixel checks (menus, text, HUD, DoF, filters, movie)
$BIN --retro-self-test --renderer vulkan
$BIN --glass-self-test --renderer vulkan
$BIN --menu-self-test                       # the three self-tests CONTRIBUTING.md asks for
$BIN --survival-self-test
$BIN --isolation-self-test
$BIN --bullet-trail-self-test
$BIN --texture-dump-self-test
$BIN --audio-device-self-test
$BIN --portable-layout-self-test
```

`--gpu-self-test` without `--renderer vulkan` (or with `--renderer opengl`/`dx11`) asks for
backend `0` (Direct3D 11 on Windows) and exits with `Requested GPU backend unavailable` on Linux;
that is expected, pass `--renderer vulkan`. `--retro-self-test` and `--glass-self-test` without
`--renderer` default to the software renderer (backend 3).

Toolchain used for the port (all available on the dev machine): clang++ 23.1.7, cmake 4.5.2, ninja, python3.
GPU on that machine: AMD RX 6750 XT (RDNA2) — relevant for the Vulkan backend test in milestone 4.

## What was ported (milestone 3)

- `decompilation/cpp/Win32Compat.h` + `decompilation/cpp/linux_compat/windows.h`: on Linux,
  `<windows.h>` resolves to the compat layer (include dir added only inside the CMake `LINUX`
  branch; the Windows source list is untouched). Provides:
  - SDL3-backed windows, messages and input
  - Software 0xAARRGGBB GDI (device contexts, DIB blits incl. affine `PlgBlt`, text)
  - Waitable timers (`MsgWaitForMultipleObjectsEx` for frame pacing)
  - Command line from `/proc` (`CommandLineToArgvW`, fixed to return the malloc'd block —
    this was a `free(): invalid pointer` crash at startup)
  - Raw-input types (`RegisterRawInputDevices` returns TRUE so `WM_CREATE` doesn't fail;
    real input comes from SDL anyway)
  - `ShellExecuteW` via `xdg-open`
  - Types/macros: `INT_PTR`, `USHORT`, `PS_NULL`/`NULL_PEN`, `GET_XBUTTON_WPARAM`,
    `MapVirtualKeyW`/`GetKeyNameTextW`, `swprintf_s`, `STARTUPINFOW`,
    `PROCESS_INFORMATION`, priority-class defines, `MoveFileExW`
- `ExplorerBuiltInFont.h` + `tools/gen_builtin_font.py`: 16x16 1-bit ASCII font (Cascadia Code,
  SIL OFL 1.1) for the GDI text path. Non-ASCII glyphs render blank.
- Conditional ports: monitors via `SDL_GetDisplays`, self-contained Linux diagnostics branch,
  service signing with embedded SHA-256/HMAC, coop delta codec kept portable (transport stubbed),
  compression falls back to the game's zero-run packing, language lookup via `getenv`.
- `LevelExplorer.cpp`: guarded `shellapi.h`/`windowsx.h` includes, int-typed `std::clamp`
  sites (Linux `fs::path::c_str()` is `char*`), Linux `main()` that calls `WinMain`.

## What is stubbed / missing on Linux (known debt)

| Subsystem | Windows impl | Linux status |
| --- | --- | --- |
| Audio | WASAPI (`ExplorerAudio.cpp`) | ✅ Ported (milestone 5): SDL3 audio stream + data callback; PipeWire/ALSA/Pulse detected on the dev machine, dummy driver as a last resort. |
| Coop transport | Named pipes + C# helper (`build_coop_transport.ps1`) | Delta codec portable, transport stubbed. **Decision (2026-12-30): deferred** — the helper is a TLS/SChannel bridge with X509 certificates, so a native port would drag in a TLS stack (OpenSSL/mbedTLS) and a dotnet runtime would add an external dependency; co-op stays stubbed on Linux for now. |
| HD textures | WIC / `windowscodecs` | ✅ Ported (milestone 6): vendored stb PNG codec in `ExplorerHdTextures.h` (bit-exact 0xAARRGGBB round-trip). `ExplorerCompression.h`'s cabinet stub stays by design (replays use the game's own zero-run packing). |
| Cabinet decompression | `cabinet.dll` | Falls back to built-in zero-run packing (`explorerWindowsCompression()` → false). |
| Crash reporting | Minidump / SEH | Linux diagnostics branch works (`--simulate-abort` verified); no minidumps. |
| Display mode | `ChangeDisplaySettingsExW` | Not implemented. |

## Milestone 4 — done (disc imported, first real run)

**1. Disc data imported.** The CHD (`Alien Trilogy (USA).chd`, 272 MB, 26 tracks, USA PS1
SLUS-00007) imported cleanly on Linux. The importer is Python (`tools/import_pc_ps1.py` →
`tools/build_game_data.py`); the only Windows-isms were in the CHD reader and the libchdr path,
now portable (commit `03530b0`). Result: a complete `GameData/` (PS1 + SURVIVAL/2/3 + Isolation,
~457 MB) whose file list and generated-level hashes match the Windows release byte for byte.

To reproduce the CHD read on Linux, build libchdr once as a shared object (gitignored — it is a
local build artifact, like the Windows `libchdr.dll`):

```sh
# sources: mamedev/libchdr (BSD) + its LZMA SDK; system zlib/zstd/liblzma
mkdir -p DemoWork/third_party/libchdr-build
clang -O2 -fPIC -shared -DZ7_ST -I<libchdr>/include -I<lzma-sdk>/include \
      <libchdr>/src/*.c <lzma-sdk>/src/*.c -lz -lzstd \
      -o DemoWork/third_party/libchdr-build/libchdr.so
python3 tools/import_pc_ps1.py --disc "<path to the .chd>"   # writes GameData/PS1
python3 tools/build_game_data.py                            # writes SURVIVAL* + Isolation
```

**2. First real run.** `recovered_world_explorer` boots to the main menu at 60 fps with the disc
imported, on both backends. Two runtime-only bugs blocked it (compile-clean ≠ runtime-clean),
both fixed with minimal, Windows-preserving changes:

- **Vulkan segfaulted at init** (`b124df7`): bgfx's Vulkan backend needs the real native surface
  + display, not the `SDL_Window*` wrapper. With a NULL display RADV called `XGetXCBConnection(NULL)`
  and crashed in `RendererContextVK::init`. The compat layer now resolves the handle from the SDL
  window (Wayland `wl_surface`/`wl_display`, or X11 `Window`/`Display`) and passes it to bgfx.
- **Software renderer showed a black window** (`835da19`): `EndPaint` copied the GDI frame into the
  SDL surface but never presented it. Added the missing `SDL_UpdateWindowSurface()`.

Verified: Vulkan on the real display (RX 6750 XT / RADR) logs "Initializing backend 2" → main menu
→ "fps 60 (GPU renderer)", closes normally; the software renderer renders the menu (a pure-X11
capture reads back a full-colour frame). Audio stays silent (ported later, in milestone 5). Note: Vulkan is
**not** available under `Xvfb` (no GPU presentation path on a virtual X server) — the game correctly
detects this and falls back to software; use a real display for the Vulkan backend.

## Milestone 5 — done (audio on Linux)

The WASAPI stub is replaced by an SDL3 backend in `ExplorerAudio.cpp` (commit `24fe0c0`),
additive and `#if`-guarded — the Windows path is untouched:

- **CMake**: the Linux SDL3 build flips `SDL_AUDIO` to ON. On the dev machine SDL3 finds
  PipeWire 1.6.12 (dlopen'd), ALSA 1.2.16 and PulseAudio, with the dummy driver as a last
  resort; `SDL_OpenAudioDeviceStream` picks the best available.
- **`start()` (Linux branch)**: `SDL_InitSubSystem(SDL_INIT_AUDIO)`, then
  `SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, …)` with a captureless-lambda
  data callback (the SDL3 example's `FeedTheAudioStreamMore` pattern). The callback takes the
  `additional_amount` bytes SDL asks for, mixes them with the *same* `Impl::fill()` the WASAPI
  worker drives on Windows (stereo int16, 44.1 kHz, `BufferFrames` chunks) and puts them into
  the stream. The device starts paused; `SDL_ResumeAudioStreamDevice` starts its clock.
- **Teardown**: the destructor pauses and destroys the stream (destroying it also closes the
  device); the status report (`audio_device_status.json`) now names the backend
  ("SDL3 audio stream callback") and the device's real buffer size.
- **Exception text**: the self-test's "Cannot start WASAPI output device" became platform-neutral.

Verified: `--audio-device-self-test` exits 0 and writes
`decompilation/reports/audio_device_status.json` with `submitted_buffers: 55` (the pump fired
55 times ≈ 1.3 s of audio at the device's 1024-frame buffer); a normal 8 s run to the main
menu on Wayland streamed 321 buffers (≈ 7.5 s) with no errors. `ctest` and the smoke tests
stay green. An actual audibility check on the desktop is left for human ears.

## Milestone 6 — done (HD texture packs on Linux)

The WIC stubs in `ExplorerHdTextures.h` are replaced by a vendored stb PNG codec
(commit `8d1005b`), additive and `#if`-guarded — Windows keeps WIC and never sees stb:

- **Vendor**: `decompilation/third_party/stb/` holds `stb_image.h` / `stb_image_write.h`
  (nothings/stb, master `21866938`, public domain) plus a README with the provenance. The
  Linux CMake branch adds the folder to the game target's include path.
- **`encode`/`decode`**: the pixels are `0xAARRGGBB`; PNG wants RGBA bytes, so red and blue
  trade places on the way out and back on the way in — the round-trip is bit-exact (the
  self-test compares whole pixel arrays). stb reads any PNG flavour (palette, grayscale,
  alpha) as 8-bit RGBA, the same contract WIC's format converter offered.
- **One implementation TU**: the `STB_IMAGE_*_IMPLEMENTATION` defines live in
  `ExplorerAssets.cpp`; the other TUs that include the header only see declarations.

Verified: `--texture-dump-self-test` exits 0 on Linux — a 256x256 page and a 12x10 sprite
(see-through pixels included) round-trip bit-exactly, an edited pack copy loads with HD
textures on, and 101 HUD pieces dump with a pack swapping them at 4x (tracker 328x296
included). `ctest`, the smoke tests and the audio test stay green.

## Post-milestone hygiene (2026-12-30)

Three small additive changes on top of milestone 6 (the Windows build path is untouched):

- **Clear game-data error**: launching without `GameData/PS1/CD` says where it looked and how to
  import the disc, instead of failing deep inside the asset loader. Verified end-to-end: with the
  folder moved away, the game prints the expected path and exits 1.
- **Portable mode**: a `portable.txt` file beside the executable moves every piece of user state
  (menu settings, service record, save slots, achievements) to `portable/` beside it, so the game
  folder can stay read-only. Game data and session logs stay in the game folder.
  Self-test: `--portable-layout-self-test` (green).
- **Release hygiene**: `CHANGELOG.md` at the root and Linux CI (`.github/workflows/linux.yml`):
  the recovered core builds and passes under ASan+UBSan on every push
  (`tools/check_core_sanitizers.sh`), and the full Linux build runs `ctest` plus the
  `--simulate-error` smoke test. Data self-tests stay local (CI has no disc).

## Remaining work (next milestones)

1. **Coop (optional, deferred):** the `CoopSecureTransport.cs` decision (native port vs.
   dotnet runtime — see the debt table; either way it needs a TLS stack, and co-op stays
   stubbed on Linux meanwhile).
2. **Upstream review:** PR Atlantean98/Alien-Trilogy-Enhanced-Version#82 (`linux-port` → `main`)
   is open, with the credit note required by CONTRIBUTING.md ("Forks and ports keep the copyright
   notices and credit Atlantean / NobleElite with a link back here"). Waiting on maintainer review.

## Rules that apply to this branch

- Never commit game data (disc contents, `GameData/`, anything generated from the disc).
- Keep the Windows build path intact: all changes additive or guarded (`if(WIN32)` / `#if`).
- Source files use CRLF line endings (upstream convention).
- Commit per milestone with descriptive messages.