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
| 4. Run the game for real (import disc data, playtest) | ⏭️ Next — nothing started yet |

Current state: `decompilation/cpp/build-linux/recovered_world_explorer` builds and links with
clang++ with 0 errors / 0 warnings (ELF 64-bit, ~11 MB). Runtime smoke tests pass
(`--simulate-error` exits 0, `--simulate-abort` exits 3 and writes a crash report).
The Windows build path is untouched: everything is additive or `#if`-guarded.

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

## Milestone 4 — next steps (in this order)

1. **Import the disc data.** The game needs `game/GameData` (not in the repo — it comes from the
   disc). A converted CHD of the required disc is ready at:
   `/run/media/fransis/ROMS16TB/decomps/alien trylogi/Alien_Trilogy_Enhanced_Version_v0.9.9-beta/Alien Trilogy (USA).chd`
   (272 MB, 26 tracks incl. audio, made from the USA PS1 dump SLUS-00007 with `chdman createcd`).
   The repo's importer is Python: `tools/build_game_data.py` plus `DemoWork/` scripts
   (`chd_reader.py`, `disc_input.py`, `mdec.py`) — these already read CHD natively
   (`DemoWork/third_party/libchdr-build`). Verify the importer runs on Linux and produces GameData.
2. **First real run:** launch `recovered_world_explorer` with the imported data, Vulkan renderer,
   confirm window + input + video. Fix whatever breaks at runtime (compile-clean ≠ runtime-clean).
3. **Audio:** replace the WASAPI stub with an SDL/ALSA/PipeWire backend in `ExplorerAudio.cpp`.
4. **HD textures:** Linux image codec for the WIC stub.
5. **Coop (optional):** decide C# → native port vs. dotnet runtime for `CoopSecureTransport.cs`.
6. **Upstream:** when it works end to end, open a PR to Atlantean98 keeping the credit note
   required by CONTRIBUTING.md ("Forks and ports keep the copyright notices and credit
   Atlantean / NobleElite with a link back here").

## Rules that apply to this branch

- Never commit game data (disc contents, `GameData/`, anything generated from the disc).
- Keep the Windows build path intact: all changes additive or guarded (`if(WIN32)` / `#if`).
- Source files use CRLF line endings (upstream convention).
- Commit per milestone with descriptive messages.