#pragma once
// ---------------------------------------------------------------------------
// Linux-port shim for <windows.h>.
//
// The game's host sources were written against the Win32 API and do
//   #include <windows.h>
// unconditionally. On Windows that resolves to the real SDK header. On Linux
// this directory is added to the include path (only under if(LINUX) in
// CMakeLists.txt), so <windows.h> resolves here instead and pulls in the
// Win32 compatibility layer (Win32Compat.h) - software GDI, SDL3 windows and
// messages, POSIX file I/O, and documented stubs for the subsystems that have
// no Linux equivalent yet (co-op pipes, WASAPI audio, WIC texture packs,
// minidumps). The Windows build never sees this directory.
// ---------------------------------------------------------------------------
#include "Win32Compat.h"