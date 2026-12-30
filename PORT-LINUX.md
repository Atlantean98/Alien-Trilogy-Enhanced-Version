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

Current state: `decompilation/cpp/build-linux/recovered_world_explorer` builds and links with
clang++ with 0 errors / 0 warnings (ELF 64-bit, ~11 MB). Runtime smoke tests pass
(`--simulate-error` exits 0, `--simulate-abort` exits 3 and writes a crash report).
The game also **runs for real**: with the disc imported into `GameData/` it boots to the main
menu at 60 fps on the Vulkan backend (AMD RX 6750 XT / RADR) and on the software backend, with
no crash at init (window, renderer, SDL input all up). The Windows build path is untouched:
everything is additive or `#if`-guarded.

## How to build

```sh
cmake -S decompilation/cpp -B decompilation/cpp/build-linux -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build decompilation/cpp/build-linux
ctest --test-dir decompilation/cpp/build-linux
./decompilation/cpp/build-linux/recovered_world_explorer --simulate-error   # smoke test
```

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
| Audio | WASAPI (`ExplorerAudio.cpp`) | `start()` returns false — game runs **silent**. Port to SDL/ALSA/PipeWire next. |
| Coop transport | Named pipes + C# helper (`build_coop_transport.ps1`) | Delta codec portable, transport stubbed; `TRILOGY_BUILD_COOP` option exists but doesn't build on Linux yet. |
| HD textures | WIC / `windowscodecs` | Inline always-fail stubs in `ExplorerCompression.h` + `ExplorerHdTextures.h`. Needs a Linux codec (libwebp/stb or stb_image-based). |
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
capture reads back a full-colour frame). Audio stays silent (known debt below). Note: Vulkan is
**not** available under `Xvfb` (no GPU presentation path on a virtual X server) — the game correctly
detects this and falls back to software; use a real display for the Vulkan backend.

## Remaining work (next milestones)

1. **Audio:** replace the WASAPI stub with an SDL/ALSA/PipeWire backend in `ExplorerAudio.cpp`
   (the game currently runs silent — `start()` returns false).
2. **HD textures:** Linux image codec for the WIC stub (`ExplorerCompression.h` / `ExplorerHdTextures.h`).
3. **Coop (optional):** decide C# → native port vs. dotnet runtime for `CoopSecureTransport.cs`.
4. **Upstream:** when it works end to end, open a PR to Atlantean98 keeping the credit note
   required by CONTRIBUTING.md ("Forks and ports keep the copyright notices and credit
   Atlantean / NobleElite with a link back here").

## Rules that apply to this branch

- Never commit game data (disc contents, `GameData/`, anything generated from the disc).
- Keep the Windows build path intact: all changes additive or guarded (`if(WIN32)` / `#if`).
- Source files use CRLF line endings (upstream convention).
- Commit per milestone with descriptive messages.