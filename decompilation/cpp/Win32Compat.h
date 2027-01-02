#pragma once
// ---------------------------------------------------------------------------
// Win32Compat.h - the Linux port's stand-in for <windows.h>.
//
// The game's host layer (LevelExplorer.cpp and the Explorer*.cpp/.h files) was
// written against the Win32 API: GDI drawing, a classic window/message loop,
// COM, waitable timers and the like. This header maps the subset of that API
// the game actually uses onto portable Linux facilities:
//
//   * windows / messages / input  -> SDL3 (SDL_CreateWindow, SDL_PollEvent,
//     SDL events translated into WM_* messages for the game's WndProc). The
//     game renders each frame through InvalidateRect+UpdateWindow, so
//     UpdateWindow() dispatches WM_PAINT synchronously, exactly as Win32 does.
//   * GDI device contexts          -> software 32-bit BGRA pixel buffers. The
//     game draws its HUD/menus into a DIB section and uploads it to bgfx, so a
//     faithful software DC is all that is needed; window DCs blit to the SDL
//     surface on EndPaint (only when something was actually drawn, so the bgfx
//     path - which never touches the window DC - is not clobbered).
//   * GDI text                     -> the generated 16x16 bitmap font in
//     ExplorerBuiltInFont.h. Real font rasterisation is NOT ported: TextOutW /
//     DrawTextW draw ASCII 32..127 only; non-ASCII glyphs come out blank.
//   * timing / synchronisation     -> <chrono>, std::binary_semaphore,
//     std::condition_variable, std::mutex.
//   * wide strings                 -> wchar_t is UTF-32 here (Windows treats
//     it as UTF-16); every conversion below works over code points.
//   * monitors / DPI               -> SDL_GetDisplays / SDL_GetDisplayBounds.
//   * file I/O                     -> open(2)/read/write; MoveFileExW -> rename.
//
// NOT ported (their files are guarded and stubbed elsewhere, and this header
// keeps the build honest about it): the co-op transport (named pipes + the C#
// helper), the WASAPI audio backend, WIC texture packs, minidumps and SEH, and
// the COM/MMDevice audio endpoint. The stubs below compile but return
// "unavailable"; nothing here pretends to be a working Windows backend.
//
// Everything is inline and only compiled on non-Windows platforms; the Windows
// build never sees this file.
// ---------------------------------------------------------------------------
#if !defined(_WIN32)

#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED 1
#endif
#include <SDL3/SDL.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <fstream>
#include <condition_variable>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <climits>
#include <ctime>
#include <deque>
#include <map>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <vector>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

// ----- calling conventions and basic types -----
#define WINAPI
#define CALLBACK
#define APIENTRY
#define STDMETHODCALLTYPE
#define FAR
#define VOID void

using BYTE = unsigned char;
using WORD = unsigned short;
using USHORT = unsigned short;
using DWORD = unsigned int;
using LONG = int;                       // Win32 LONG is 32-bit everywhere
using ULONG = unsigned int;
using SHORT = short;
using BOOL = int;
using INT = int;
using UINT = unsigned int;
using INT8 = signed char;
using UINT8 = unsigned char;
using INT16 = short;
using UINT16 = unsigned short;
using INT32 = int;
using UINT32 = unsigned int;
using INT64 = long long;
using UINT64 = unsigned long long;
using LONGLONG = long long;
using ULONGLONG = unsigned long long;
using FLOAT = float;
using DOUBLE = double;
using CHAR = char;
using WCHAR = wchar_t;
using LONG_PTR = long;
using ULONG_PTR = uintptr_t;
using SIZE_T = uintptr_t;

using HANDLE = void*;
using HMODULE = void*;
using HINSTANCE = void*;
using HWND = SDL_Window*;
using HDC = void*;
using HBITMAP = void*;
using HBRUSH = void*;
using HPEN = void*;
using HFONT = void*;
using HGDIOBJ = void*;
using HICON = void*;
using HCURSOR = void*;
using HMENU = void*;
using HPALETTE = void*;
using HLOCAL = void*;
using HGLOBAL = void*;
using HRSRC = void*;
using HRGN = void*;
using ATOM = unsigned short;
using COLORREF = DWORD;
using HRESULT = LONG;
using LPARAM = intptr_t;
using WPARAM = uintptr_t;
using INT_PTR = intptr_t;
using LRESULT = intptr_t;

using LPVOID = void*;
using LPCVOID = const void*;
using LPSTR = char*;
using LPCSTR = const char*;
using LPWSTR = wchar_t*;
using LPCWSTR = const wchar_t*;
using PWCH = wchar_t*;
using PCWCH = const wchar_t*;
using PDWORD = DWORD*;
using PLONG = LONG*;
using PBYTE = unsigned char*;
using PUCHAR = unsigned char*;
using LPCUCHAR = const unsigned char*;
using LPBYTE = unsigned char*;
using FARPROC = int (*)();

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define MAX_PATH 260
#define INVALID_HANDLE_VALUE reinterpret_cast<HANDLE>(~static_cast<uintptr_t>(0))
#define INFINITE 0xFFFFFFFF
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258
#define WAIT_FAILED 0xFFFFFFFF
#define NO_ERROR 0
#define ERROR_ALREADY_EXISTS 183
#define ERROR_NO_DATA 232
#define ERROR_INSUFFICIENT_BUFFER 122
#define ERROR_SUCCESS 0
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_PATH_NOT_FOUND 3
#define ERROR_ACCESS_DENIED 5
#define ERROR_SHARING_VIOLATION 32
#define ERROR_INVALID_HANDLE 6

#define CP_UTF8 65001
#define CP_ACP 0
#define CP_UTF7 65002

// ----- messages -----
#define WM_NULL 0x0000
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_MOVE 0x0003
#define WM_SIZE 0x0005
#define WM_ACTIVATE 0x0006
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_ENABLE 0x000A
#define WM_SETREDRAW 0x000B
#define WM_SETTEXT 0x000C
#define WM_GETTEXT 0x000D
#define WM_GETTEXTLENGTH 0x000E
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUERYENDSESSION 0x0011
#define WM_QUIT 0x0012
#define WM_ERASEBKGND 0x0014
#define WM_ACTIVATEAPP 0x001C
#define WM_SETCURSOR 0x0020
#define WM_MOUSEACTIVATE 0x0021
#define WM_GETMINMAXINFO 0x0024
#define WM_WINDOWPOSCHANGING 0x0046
#define WM_WINDOWPOSCHANGED 0x0047
#define WM_NCPAINT 0x0185
#define WM_DISPLAYCHANGE 0x012E
#define WM_INPUT 0x00FF
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_DEADCHAR 0x0103
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_SYSCHAR 0x0106
#define WM_SYSDEADCHAR 0x0107
#define WM_UNICHAR 0x0109
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_LBUTTONDBLCLK 0x0203
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_RBUTTONDBLCLK 0x0206
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONUP 0x0208
#define WM_MBUTTONDBLCLK 0x0209
#define WM_MOUSEWHEEL 0x020A
#define WM_XBUTTONDOWN 0x020B
#define WM_XBUTTONUP 0x020C
#define WM_XBUTTONDBLCLK 0x020D
#define WM_MOUSEHOVER 0x02A1
#define WM_MOUSELEAVE 0x02A3
#define WM_DPICHANGED 0x02E0
#define SIZE_RESTORED 0
#define SIZE_MINIMIZED 1
#define SIZE_MAXIMIZED 2
#define WHEEL_DELTA 120

#define MK_LBUTTON 0x0001
#define MK_RBUTTON 0x0002
#define MK_SHIFT 0x0004
#define MK_CONTROL 0x0008
#define MK_MBUTTON 0x0010
#define MK_XBUTTON1 0x0020
#define MK_XBUTTON2 0x0040
#define XBUTTON1 0x0001
// windowsx.h helper the game uses on WM_XBUTTONDOWN/UP.
#define GET_XBUTTON_WPARAM(wParam) LOWORD(wParam)
#define XBUTTON2 0x0002

#ifndef GET_WHEEL_DELTA_WPARAM
#define GET_WHEEL_DELTA_WPARAM(wParam) ((SHORT)((wParam) >> 16))
#endif
#ifndef GET_KEYSTATE_WPARAM
#define GET_KEYSTATE_WPARAM(wParam) ((WORD)(wParam))
#endif

#define PM_NOREMOVE 0x0000
#define PM_REMOVE 0x0001
#define PM_NOYIELD 0x0002

// ----- virtual keys -----
#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_CANCEL 0x03
#define VK_MBUTTON 0x04
#define VK_XBUTTON1 0x05
#define VK_XBUTTON2 0x06
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_CLEAR 0x0C
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_CAPITAL 0x14
#define VK_KANA 0x15
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_SELECT 0x29
#define VK_PRINT 0x2A
#define VK_EXECUTE 0x2B
#define VK_SNAPSHOT 0x2C
#define VK_INSERT 0x2D
#define VK_DELETE 0x2E
#define VK_HELP 0x2F
#define VK_0 0x30
#define VK_1 0x31
#define VK_2 0x32
#define VK_3 0x33
#define VK_4 0x34
#define VK_5 0x35
#define VK_6 0x36
#define VK_7 0x37
#define VK_8 0x38
#define VK_9 0x39
#define VK_A 0x41
#define VK_B 0x42
#define VK_C 0x43
#define VK_D 0x44
#define VK_E 0x45
#define VK_F 0x46
#define VK_G 0x47
#define VK_H 0x48
#define VK_I 0x49
#define VK_J 0x4A
#define VK_K 0x4B
#define VK_L 0x4C
#define VK_M 0x4D
#define VK_N 0x4E
#define VK_O 0x4F
#define VK_P 0x50
#define VK_Q 0x51
#define VK_R 0x52
#define VK_S 0x53
#define VK_T 0x54
#define VK_U 0x55
#define VK_V 0x56
#define VK_W 0x57
#define VK_X 0x58
#define VK_Y 0x59
#define VK_Z 0x5A
#define VK_LWIN 0x5B
#define VK_RWIN 0x5C
#define VK_APPS 0x5D
#define VK_NUMPAD0 0x60
#define VK_NUMPAD1 0x61
#define VK_NUMPAD2 0x62
#define VK_NUMPAD3 0x63
#define VK_NUMPAD4 0x64
#define VK_NUMPAD5 0x65
#define VK_NUMPAD6 0x66
#define VK_NUMPAD7 0x67
#define VK_NUMPAD8 0x68
#define VK_NUMPAD9 0x69
#define VK_MULTIPLY 0x6A
#define VK_ADD 0x6B
#define VK_SEPARATOR 0x6C
#define VK_SUBTRACT 0x6D
#define VK_DECIMAL 0x6E
#define VK_DIVIDE 0x6F
#define VK_F1 0x70
#define VK_F2 0x71
#define VK_F3 0x72
#define VK_F4 0x73
#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F7 0x76
#define VK_F8 0x77
#define VK_F9 0x78
#define VK_F10 0x79
#define VK_F11 0x7A
#define VK_F12 0x7B
#define VK_F13 0x7C
#define VK_F14 0x7D
#define VK_F15 0x7E
#define VK_F16 0x7F
#define VK_F17 0x80
#define VK_F18 0x81
#define VK_F19 0x82
#define VK_F20 0x83
#define VK_F21 0x84
#define VK_F22 0x85
#define VK_F23 0x86
#define VK_F24 0x87
#define VK_NUMLOCK 0x90
#define VK_SCROLL 0x91
#define VK_OEM_1 0xBA
#define VK_OEM_PLUS 0xBB
#define VK_OEM_COMMA 0xBC
#define VK_OEM_MINUS 0xBD
#define VK_OEM_PERIOD 0xBE
#define VK_OEM_2 0xBF
#define VK_OEM_3 0xC0
#define VK_OEM_4 0xDB
#define VK_OEM_5 0xDC
#define VK_OEM_6 0xDD
#define VK_OEM_7 0xDE
#define VK_OEM_8 0xDF
#define VK_OEM_102 0xE2

// ----- window styles and window operations -----
#define WS_TOPMOST 0x0001
#define WS_OVERLAPPED 0x00000000
#define WS_POPUP 0x80000000
#define WS_CHILD 0x40000000
#define WS_MINIMIZE 0x20000000
#define WS_VISIBLE 0x10000000
#define WS_DISABLED 0x08000000
#define WS_CLIPSIBLINGS 0x04000000
#define WS_CLIPCHILDREN 0x02000000
#define WS_MAXIMIZE 0x01000000
#define WS_CAPTION 0x00C00000
#define WS_BORDER 0x00800000
#define WS_DLGFRAME 0x00400000
#define WS_VSCROLL 0x00200000
#define WS_HSCROLL 0x00100000
#define WS_SYSMENU 0x00080000
#define WS_THICKFRAME 0x00040000
#define WS_GROUP 0x00020000
#define WS_TABSTOP 0x00010000
#define WS_MINIMIZEBOX 0x00020000
#define WS_MAXIMIZEBOX 0x00010000
#define WS_OVERLAPPEDWINDOW (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)
#define WS_EX_TOPMOST 0x00000008
#define WS_EX_TOOLWINDOW 0x00000080
#define WS_EX_TRANSPARENT 0x00000020
#define WS_EX_LAYERED 0x00080000
#define GWL_STYLE -16
#define GWL_EXSTYLE -20
#define GWL_HWNDPARENT -8
#define GWL_ID -12
#define SW_HIDE 0
#define SW_SHOWNORMAL 1
#define SW_NORMAL 1
#define SW_SHOWMINIMIZED 2
#define SW_SHOWMAXIMIZED 3
#define SW_MAXIMIZE 3
#define SW_SHOWNOACTIVATE 4
#define SW_SHOW 5
#define SW_MINIMIZE 6
#define SW_SHOWMINNOACTIVE 7
#define SW_RESTORE 9
#define SW_SHOWDEFAULT 10
#define SW_FORCEMINIMIZE 11
#define CW_USEDEFAULT 0x80000000
#define CW_DEFAULT 0x00000001
#define HWND_TOP 0
#define HWND_BOTTOM 1
#define HWND_TOPMOST -1
#define HWND_NOTOPMOST -2
#define SWP_NOSIZE 0x0001
#define SWP_NOMOVE 0x0002
#define SWP_NOZORDER 0x0004
#define SWP_NOREDRAW 0x0008
#define SWP_NOACTIVATE 0x0010
#define SWP_FRAMECHANGED 0x0020
#define SWP_SHOWWINDOW 0x0040
#define SWP_HIDEWINDOW 0x0080
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1

// ----- GDI constants -----
#define SRCCOPY 0x00CC0020
#define SRCERASE 0x44030284
#define NOTSRCCOPY 0x33000008
#define SRCINVERT 0x00660046
#define DIB_RGB_COLORS 0
#define DIB_PAL_COLORS 1
#define BI_RGB 0
#define BI_BITFIELDS 3
#define PS_SOLID 0
#define PS_DASH 1
#define PS_NULL 5
#define FW_DONTCARE 0
#define FW_THIN 100
#define FW_LIGHT 300
#define FW_NORMAL 400
#define FW_MEDIUM 500
#define FW_SEMIBOLD 600
#define FW_BOLD 700
#define FW_BLACK 900
#define FF_DECORATIVE 15
#define FF_MODERN 3
#define FF_ROMAN 14
#define FF_SWISS 15
#define FF_DONTCARE 0
#define SHIFTJIS_CHARSET 128
#define DEFAULT_CHARSET 1
#define OUT_DEFAULT_PRECIS 0
#define CLIP_DEFAULT_PRECIS 0
#define NONANTIALIASED_QUALITY 3
#define CLEARTYPE_QUALITY 5
#define DEFAULT_QUALITY 0
#define DRAFT_QUALITY 1
#define PROOF_QUALITY 2
#define OPAQUE 2
#define TRANSPARENT 1
#define DT_TOP 0x00000000
#define DT_LEFT 0x00000000
#define DT_CENTER 0x00000001
#define DT_RIGHT 0x00000002
#define DT_VCENTER 0x00000004
#define DT_BOTTOM 0x00000008
#define DT_SINGLELINE 0x00000020
#define DT_EXPANDTABS 0x00000040
#define DT_NOCLIP 0x00000100
#define DT_CALCRECT 0x00000400
#define HALFTONE 4
#define COLORONCOLOR 3
#define BLACKONWHITE 1
#define WHITEONBLACK 2
#define STRETCH_ANDSCANS 1
#define STRETCH_ORSCANS 2
#define STRETCH_DELETESCANS 3
#define BLACKNESS 0x00000042
#define WHITENESS 0x00FF0062
#define PATPAINT 0x00F000A5
#define PATINVERT 0x59000463
#define DSTINVERT 0x55000909
#define BLACK_BRUSH 4
#define WHITE_BRUSH 0
#define NULL_BRUSH 5
#define LTGRAY_BRUSH 1
#define GRAY_BRUSH 2
#define DKGRAY_BRUSH 3
#define HOLLOW_BRUSH NULL_BRUSH
#define NULL_PEN 8
#define DEFAULT_GUI_FONT 17
#ifndef MAKEINTRESOURCEA
#define MAKEINTRESOURCEA(i) ((LPCSTR)(uintptr_t)(WORD)(i))
#endif
#ifndef MAKEINTRESOURCEW
#define MAKEINTRESOURCEW(i) ((LPCWSTR)(uintptr_t)(WORD)(i))
#endif
#define IDC_ARROW MAKEINTRESOURCEA(32512)
#define IDC_HAND MAKEINTRESOURCEA(32649)
#define IDI_APPLICATION MAKEINTRESOURCEA(32512)
#define IDI_ICON MAKEINTRESOURCEA(32513)
#ifndef RGB
#define RGB(r, g, b) ((COLORREF)((((BYTE)(r)) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
#endif
#ifndef GetRValue
#define GetRValue(c) ((BYTE)(c))
#endif
#ifndef GetGValue
#define GetGValue(c) ((BYTE)(((WORD)(c)) >> 8))
#endif
#ifndef GetBValue
#define GetBValue(c) ((BYTE)((c) >> 16))
#endif
#ifndef MAKELPARAM
#define MAKELPARAM(l, h) ((LPARAM)(((WORD)(l)) | (((DWORD)(WORD)(h)) << 16)))
#endif
#ifndef MAKELONG
#define MAKELONG(l, h) ((WORD)(l) | (((WORD)(h)) << 16))
#endif
#ifndef LOWORD
#define LOWORD(l) ((WORD)(l))
#endif
#ifndef HIWORD
#define HIWORD(l) ((WORD)(((DWORD)(l) >> 16) & 0xFFFF))
#endif
#ifndef GET_X_LPARAM
#define GET_X_LPARAM(l) ((int)(short)LOWORD(l))
#endif
#ifndef GET_Y_LPARAM
#define GET_Y_LPARAM(l) ((int)(short)HIWORD(l))
#endif

// ----- COM / HRESULTs -----
#define S_OK 0
#define S_FALSE 1
#define E_FAIL 0x80004005
#define E_UNEXPECTED 0x8000FFFF
#define E_OUTOFMEMORY 0x8007000E
#define E_POINTER 0x80004003
#define COINIT_APARTMENTTHREADED 0x2
#define COINIT_MULTITHREADED 0x0
#define CLSCTX_INPROC_SERVER 0x1
#define CLSCTX_LOCAL_SERVER 0x4
#define CLSCTX_ALL 0x17
#ifndef SUCCEEDED
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#endif
#ifndef FAILED
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#endif
#ifndef HRESULT_FROM_WIN32
#define HRESULT_FROM_WIN32(x) ((HRESULT)(x) <= 0 ? (HRESULT)(x) : (HRESULT)(0x80070000 | (x)))
#endif

// ----- display settings (the Linux port does not change display modes) -----
#define DM_PELSWIDTH 0x00080000
#define DM_PELSHEIGHT 0x00100000
#define DISP_CHANGE_SUCCESSFUL 0
#define DISP_CHANGE_RESTART 1
#define DISP_CHANGE_BADPARAM 2
#define DISP_CHANGE_FAILED 3
#define DISP_CHANGE_BADMODE 4
#define DISP_CHANGE_NOTUPDATED 5
#define CDS_FULLSCREEN 4
struct DEVMODEW {
    wchar_t dmDeviceName[32];
    WORD dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra;
    DWORD dmFields;
    int dmOrientation, dmPaperSize, dmPaperLength, dmPaperWidth;
    int dmScale, dmCopies, dmDefaultSource, dmPrintQuality;
    int dmColor, dmDuplex, dmYResolution, dmTTOption, dmCollate;
    wchar_t dmFormName[32];
    WORD dmUnusedPadding;
    UINT dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags, dmDisplayFrequency;
};

// ----- waitable timers / queue states -----
#define TIMER_ALL_ACCESS 0x001F01FF
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#define QS_ALLINPUT 0x0413
#define MWMO_INPUTAVAILABLE 0x0004

// ----- clipboard -----
#define CF_TEXT 1
#define CF_BITMAP 2
#define CF_UNICODETEXT 13
#define GMEM_MOVEABLE 0x0002
#define GMEM_ZEROINIT 0x0040

// ----- file access (CreateFileW maps onto open(2) here) -----
#define FILE_SHARE_READ 0x00000001
#define FILE_SHARE_WRITE 0x00000002
#define FILE_SHARE_DELETE 0x00000004
#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
#define GENERIC_ALL 0x10000000
#define CREATE_NEW 1
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define TRUNCATE_EXISTING 5
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_APPEND_DATA 0x0004
#define FILE_FLAG_OVERLAPPED 0x40000000
#define FILE_READ_EA 0x0008
#define FILE_WRITE_EA 0x0010

// ----- MoveFileExW -----
#define MOVEFILE_REPLACE_EXISTING 0x00000001
#define MOVEFILE_WRITE_THROUGH 0x00000008
#define MOVEFILE_COPY_ALLOWED 0x00000002
#define MOVEFILE_DELAY_UNTIL_REBOOT 0x00000004

// ----- message box -----
#define MB_ICONERROR 0x00000010
#define MB_ICONINFORMATION 0x00000040
#define MB_OK 0x00000000
#define IDOK 1
#define IDCANCEL 2

// ----- DPI (no-ops: SDL/X11 handle scaling itself) -----
#define DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE 0
#define DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 ((void*)-4)

// ----- structures -----
struct POINT { LONG x, y; };
using LPPOINT = POINT*;
using LPCPOINT = const POINT*;
struct SIZE {
    union {
        struct { LONG cx, cy; };
        struct { LONG width, height; };
    };
};
using LPSIZE = SIZE*;
struct RECT { LONG left, top, right, bottom; };
using LPRECT = RECT*;
using LPCRECT = const RECT*;
struct MSG {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
};
using LPMSG = MSG*;
struct MINMAXINFO {
    POINT ptReserved;
    POINT ptMaxSize;
    POINT ptMaxPosition;
    POINT ptMinTrackSize;
    POINT ptMaxTrackSize;
};
struct SYSTEMTIME {
    WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
};
struct LARGE_INTEGER {
    // Win32 aliases QuadPart with LowPart/HighPart; keep that so callers reading
    // either representation see the same 64-bit value.
    union {
        LONGLONG QuadPart;
        struct { DWORD LowPart; LONG HighPart; };
    };
};
using PLARGE_INTEGER = LARGE_INTEGER*;
struct PAINTSTRUCT {
    HDC hdc;
    BOOL fErase;
    RECT rcPaint;
    BOOL fRestore;
    BOOL fIncUpdate;
    BYTE rgbReserved[32];
};
#pragma pack(push,2)   // as Windows: 14 bytes, not 16 (the BMP files the game writes depend on it)
struct BITMAPFILEHEADER {
    WORD bfType;
    DWORD bfSize;
    WORD bfReserved1, bfReserved2;
    DWORD bfOffBits;
};
#pragma pack(pop)
struct BITMAPINFOHEADER {
    DWORD biSize;
    LONG biWidth, biHeight;
    WORD biPlanes, biBitCount;
    DWORD biCompression, biSizeImage, biXPelsPerMeter, biYPelsPerMeter, biClrUsed, biClrImportant;
};
struct BITMAPINFO {
    BITMAPINFOHEADER bmiHeader;
    DWORD bmiColors[1];
};
struct BLENDFUNCTION {
    BYTE BlendOp, BlendFlags, SourceConstantAlpha, AlphaFormat;
};
#define AC_SRC_OVER 0x00
#define AC_SRC_ALPHA 0x01
#define AC_SRC_ALPHA_PREMULTIPLIED 0x02
struct GUID {
    unsigned long Data1;
    unsigned short Data2, Data3;
    unsigned char Data4[8];
};
struct WNDCLASSW {
    UINT style;
    LRESULT (*lpfnWndProc)(HWND, UINT, WPARAM, LPARAM);
    int cbClsExtra, cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCWSTR lpszMenuName;
    LPCWSTR lpszClassName;
};
struct SECURITY_ATTRIBUTES {
    DWORD nLength;
    LPVOID lpSecurityDescriptor;
    BOOL bInheritHandle;
};
struct OVERLAPPED {
    ULONG_PTR Internal, InternalHigh;
    DWORD Offset, OffsetHigh;
    HANDLE hEvent;
};

#include <functional>
#include <unordered_map>

// ===================================================================
// 1. Timing
// ===================================================================
inline ULONGLONG GetTickCount64() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
inline DWORD GetTickCount() { return DWORD(GetTickCount64()); }
inline void Sleep(DWORD ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
inline void SwitchToThread() {}
inline BOOL QueryPerformanceFrequency(LARGE_INTEGER* freq) {
    if (!freq) return FALSE;
    // ticks per second; this port uses nanosecond resolution
    freq->QuadPart = 1000000000LL;
    freq->LowPart = DWORD(1000000000LL & 0xFFFFFFFF);
    freq->HighPart = LONG(int64_t(1000000000LL) >> 32);
    return TRUE;
}
inline BOOL QueryPerformanceCounter(LARGE_INTEGER* counter) {
    if (!counter) return FALSE;
    using namespace std::chrono;
    counter->QuadPart = duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
    return TRUE;
}
inline void explorerFillSystemTime(SYSTEMTIME* t, bool local) {
    if (!t) return;
    std::time_t now = std::time(nullptr);
    std::tm parts{};
    if (local) localtime_r(&now, &parts); else gmtime_r(&now, &parts);
    t->wYear = WORD(parts.tm_year + 1900);
    t->wMonth = WORD(parts.tm_mon + 1);
    t->wDayOfWeek = WORD((parts.tm_wday + 6) % 7);   // Sunday = 0, as SYSTEMTIME wants
    t->wDay = WORD(parts.tm_mday);
    t->wHour = WORD(parts.tm_hour);
    t->wMinute = WORD(parts.tm_min);
    t->wSecond = WORD(parts.tm_sec);
    t->wMilliseconds = 0;
}
inline void GetLocalTime(SYSTEMTIME* t) { explorerFillSystemTime(t, true); }
inline void GetSystemTime(SYSTEMTIME* t) { explorerFillSystemTime(t, false); }
inline void GetSystemTimeAsFileTime(ULONGLONG* ft) {
    if (!ft) return;
    using namespace std::chrono;
    auto now = system_clock::now().time_since_epoch();
    auto ns = duration_cast<nanoseconds>(now);
    // FILETIME is 100ns ticks since 1601-01-01; unix epoch offset = 116444736000000000
    *ft = ULONGLONG(ns.count() / 100) + 116444736000000000ULL;
}

// ===================================================================
// 2. Wide strings. wchar_t is UTF-32 here; Windows treats it as UTF-16.
//    The game converts UTF-8 <-> its wide strings, so both directions are
//    implemented over code points (invalid input becomes U+FFFD).
// ===================================================================
inline void explorerEncodeUtf8(unsigned int cp, std::string& out) {
    if (cp < 0x80) { out += char(cp); return; }
    if (cp < 0x800) { out += char(0xC0 | (cp >> 6)); out += char(0x80 | (cp & 0x3F)); return; }
    if (cp < 0x10000) { out += char(0xE0 | (cp >> 12)); out += char(0x80 | ((cp >> 6) & 0x3F)); out += char(0x80 | (cp & 0x3F)); return; }
    out += char(0xF0 | (cp >> 18)); out += char(0x80 | ((cp >> 12) & 0x3F)); out += char(0x80 | ((cp >> 6) & 0x3F)); out += char(0x80 | (cp & 0x3F));
}
inline unsigned int explorerDecodeUtf8(const char*& p, const char* end) {
    unsigned char b = static_cast<unsigned char>(*p);
    if (b < 0x80) { ++p; return b; }
    unsigned int cp; int extra;
    if ((b & 0xE0) == 0xC0) { cp = b & 0x1F; extra = 1; }
    else if ((b & 0xF0) == 0xE0) { cp = b & 0x0F; extra = 2; }
    else if ((b & 0xF8) == 0xF0) { cp = b & 0x07; extra = 3; }
    else { ++p; return 0xFFFD; }
    if (p + extra >= end) { ++p; return 0xFFFD; }
    for (int i = 1; i <= extra; ++i) {
        unsigned char c = static_cast<unsigned char>(p[i]);
        if ((c & 0xC0) != 0x80) { ++p; return 0xFFFD; }
        cp = (cp << 6) | (c & 0x3F);
    }
    p += extra + 1;
    if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return 0xFFFD;
    return cp;
}
inline size_t explorerUtf8Length(const wchar_t* text, size_t count) {
    size_t bytes = 0;
    for (size_t i = 0; i < count; ++i) {
        unsigned int cp = static_cast<unsigned int>(text[i]);
        if (cp < 0x80) bytes += 1;
        else if (cp < 0x800) bytes += 2;
        else if (cp < 0x10000) bytes += 3;
        else bytes += 4;
    }
    return bytes;
}
inline std::string explorerUtf8Of(const wchar_t* text, size_t count) {
    std::string out;
    out.reserve(explorerUtf8Length(text, count));
    for (size_t i = 0; i < count; ++i) explorerEncodeUtf8(static_cast<unsigned int>(text[i]), out);
    return out;
}
inline std::string explorerUtf8Of(const std::wstring& text) { return explorerUtf8Of(text.data(), text.size()); }
inline std::wstring explorerWideOf(const char* text, size_t count) {
    std::wstring out;
    out.reserve(count);
    const char* p = text;
    const char* end = text + count;
    while (p < end) out += wchar_t(explorerDecodeUtf8(p, end));
    return out;
}
inline std::wstring explorerWideOf(const std::string& text) { return explorerWideOf(text.data(), text.size()); }
inline std::wstring explorerWideOf(const char* text) { return explorerWideOf(text, text ? std::strlen(text) : 0); }
// Case-insensitive compare (used by the HD-texture index reader); avoids <strings.h>.
inline int _stricmp(const char* a, const char* b) {
    auto lower = [](unsigned char c) { return (c >= 'A' && c <= 'Z') ? static_cast<unsigned char>(c - 'A' + 'a') : c; };
    for (;; ++a, ++b) {
        unsigned char la = lower(static_cast<unsigned char>(*a)), lb = lower(static_cast<unsigned char>(*b));
        if (la != lb) return static_cast<int>(la) - static_cast<int>(lb);
        if (la == 0) return 0;
    }
}
// swprintf_s: the secure-CRT name the game uses; on Linux it is vswprintf with
// the caller's buffer size (and -1 when the text does not fit, as on Windows).
inline int swprintf_s(wchar_t* buffer, size_t count, const wchar_t* format, ...) {
    va_list args;
    va_start(args, format);
    const int written = vswprintf(buffer, count, format, args);
    va_end(args);
    return written;
}
// The array form the game actually calls: the bound comes from the buffer itself.
template<size_t N>
inline int swprintf_s(wchar_t (&buffer)[N], const wchar_t* format, ...) {
    va_list args;
    va_start(args, format);
    const int written = vswprintf(buffer, N - 1, format, args);
    va_end(args);
    return written;
}

// Win32: int WideCharToMultiByte(UINT cp, DWORD flags, PCWCH src, int cchSrc,
//   LPSTR dst, int cbDst, LPCCH def, BOOL* used). cchSrc counts characters (the
//   game passes the length of a std::wstring). dst == NULL returns bytes needed.
inline int WideCharToMultiByte(UINT codePage, DWORD, const wchar_t* src, int cchSrc, char* dst, int cbDst, const char*, BOOL* used) {
    if (codePage != CP_UTF8) { if (used) *used = FALSE; return 0; }
    size_t count = cchSrc < 0 ? (src ? std::wcslen(src) : 0) : size_t(cchSrc);
    if (!src) count = 0;
    size_t needed = explorerUtf8Length(src ? src : L"", count);
    if (used) *used = FALSE;
    if (!dst || cbDst <= 0) return int(needed);
    size_t written = std::min(size_t(cbDst), needed);
    char* out = dst;
    const wchar_t* p = src;
    const wchar_t* end = src + count;
    while (p < end && out < dst + written) {
        unsigned int cp = static_cast<unsigned int>(*p);
        char buffer[4]; size_t n = 0;
        if (cp < 0x80) buffer[n++] = char(cp);
        else if (cp < 0x800) { buffer[n++] = char(0xC0 | (cp >> 6)); buffer[n++] = char(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) { buffer[n++] = char(0xE0 | (cp >> 12)); buffer[n++] = char(0x80 | ((cp >> 6) & 0x3F)); buffer[n++] = char(0x80 | (cp & 0x3F)); }
        else { buffer[n++] = char(0xF0 | (cp >> 18)); buffer[n++] = char(0x80 | ((cp >> 12) & 0x3F)); buffer[n++] = char(0x80 | ((cp >> 6) & 0x3F)); buffer[n++] = char(0x80 | (cp & 0x3F)); }
        for (size_t i = 0; i < n && out < dst + written; ++i) *out++ = buffer[i];
        ++p;
    }
    return int(written);
}
// Win32: int MultiByteToWideChar(UINT cp, DWORD flags, LPCCH src, int cbSrc,
//   LPWCH dst, int cbDst). cbSrc counts bytes. dst == NULL returns chars needed.
inline int MultiByteToWideChar(UINT codePage, DWORD, const char* src, int cbSrc, wchar_t* dst, int cbDst) {
    if (codePage != CP_UTF8) return 0;
    size_t count = cbSrc < 0 ? (src ? std::strlen(src) : 0) : size_t(cbSrc);
    const char* p = src ? src : "";
    const char* end = p + count;
    if (!dst || cbDst <= 0) {
        size_t n = 0;
        const char* q = p;
        while (q < end) { explorerDecodeUtf8(q, end); ++n; }
        return int(n);
    }
    size_t written = 0;
    wchar_t* limit = dst + size_t(cbDst);
    // dst is advanced by the loop: bounding on dst + written stopped it halfway and left
    // the rest of the buffer zeroed (which broke the language packs: names and lines were cut).
    while (p < end && dst < limit) {
        unsigned int cp = explorerDecodeUtf8(p, end);
        *dst++ = wchar_t(cp);
        ++written;
    }
    return int(written);
}

// ===================================================================
// 3. Command line, modules, processes, users, environment
// ===================================================================
inline const std::wstring& explorerCommandLineStore() {
    static const std::wstring line = [] {
        std::string raw;
        std::ifstream f("/proc/self/cmdline", std::ios::binary);
        if (f) {
            std::string argument;
            while (std::getline(f, argument, '\0')) {
                if (!argument.empty()) {
                    if (!raw.empty()) raw += ' ';
                    raw += argument;
                }
            }
        }
        return explorerWideOf(raw);
    }();
    return line;
}
inline LPCWSTR GetCommandLineW() { return explorerCommandLineStore().c_str(); }
inline LPCSTR GetCommandLineA() { static std::string a = explorerUtf8Of(explorerCommandLineStore()); return a.c_str(); }
// Splits a Windows command line into quoted/unquoted arguments, as CommandLineToArgvW
// does. The pointer array is the malloc'd block itself, so the game's LocalFree()
// on the returned pointer frees exactly what was allocated (Windows lets LocalFree
// take any pointer into a LocalAlloc block; here block == array, no bookkeeping).
inline LPWSTR* CommandLineToArgvW(LPCWSTR line, int* count) {
    std::vector<std::wstring> arguments;
    std::wstring current;
    bool quoted = false;
    for (const wchar_t* p = line; *p; ++p) {
        if (*p == L'"') { quoted = !quoted; current += *p; }
        else if (*p == L' ' && !quoted) {
            if (!current.empty()) { arguments.push_back(current); current.clear(); }
        } else current += *p;
    }
    if (!current.empty()) arguments.push_back(current);
    std::wstring text;
    for (const auto& a : arguments) { text += a; text += wchar_t(0); }
    size_t bytes = text.size() * sizeof(wchar_t);
    size_t total = (arguments.size() + 1) * sizeof(LPWSTR) + bytes;
    char* block = static_cast<char*>(std::malloc(total));
    if (!block) { if (count) *count = 0; return nullptr; }
    LPWSTR* pointers = reinterpret_cast<LPWSTR*>(block);
    wchar_t* characters = reinterpret_cast<wchar_t*>(block + (arguments.size() + 1) * sizeof(LPWSTR));
    std::memcpy(characters, text.data(), bytes);
    for (size_t i = 0; i < arguments.size(); ++i) { pointers[i] = characters; characters += arguments[i].size() + 1; }
    pointers[arguments.size()] = nullptr;
    if (count) *count = int(arguments.size());
    return pointers;
}
inline DWORD GetModuleFileNameW(HMODULE, wchar_t* buffer, DWORD size) {
    if (!buffer || !size) return 0;
    char path[4096];
    ssize_t n = ::readlink("/proc/self/exe", path, sizeof path - 1);
    if (n <= 0) { buffer[0] = wchar_t(0); return 0; }
    path[n] = '\0';
    std::wstring wide = explorerWideOf(path, size_t(n));
    DWORD copied = DWORD(std::min(wide.size(), size_t(size) - 1));
    std::copy_n(wide.begin(), copied, buffer);
    buffer[copied] = wchar_t(0);
    return copied;
}
inline DWORD GetModuleFileNameA(HMODULE, char* buffer, DWORD size) {
    if (!buffer || !size) return 0;
    char path[4096];
    ssize_t n = ::readlink("/proc/self/exe", path, sizeof path - 1);
    if (n <= 0) { buffer[0] = '\0'; return 0; }
    path[n] = '\0';
    DWORD copied = DWORD(std::min(size_t(n), size_t(size) - 1));
    std::memcpy(buffer, path, copied);
    buffer[copied] = '\0';
    return copied;
}
inline HMODULE GetModuleHandleW(LPCWSTR) { return nullptr; }
inline HMODULE GetModuleHandleA(LPCSTR) { return nullptr; }
inline FARPROC GetProcAddress(HMODULE, LPCSTR) { return nullptr; }
inline DWORD GetCurrentProcessId() { return DWORD(::getpid()); }
inline HANDLE GetCurrentProcess() { return reinterpret_cast<HANDLE>(~static_cast<uintptr_t>(1)); }
inline HANDLE GetCurrentThread() { return reinterpret_cast<HANDLE>(~static_cast<uintptr_t>(2)); }
inline DWORD GetEnvironmentVariableW(LPCWSTR name, wchar_t* buffer, DWORD size) {
    if (!name || !buffer || !size) return 0;
    const char* value = std::getenv(explorerUtf8Of(name, std::wcslen(name)).c_str());
    if (!value) return 0;
    std::wstring wide = explorerWideOf(value);
    DWORD copied = DWORD(std::min(wide.size(), size_t(size) - 1));
    std::copy_n(wide.begin(), copied, buffer);
    buffer[copied] = wchar_t(0);
    return copied + 1;
}
// explorerEnablePerMonitorDpi lives in ExplorerMonitors.h (every caller reaches it
// through ExplorerMenu.h); a second definition here would collide on return type.

// ===================================================================
// 4. Last error
// ===================================================================
inline DWORD& explorerLastError() { static thread_local DWORD value = 0; return value; }
inline DWORD GetLastError() { return explorerLastError(); }
inline void SetLastError(DWORD value) { explorerLastError() = value; }

// ===================================================================
// 5. Handles, events, waitable timers
//    Every handle-backed resource registers a deleter so CloseHandle works
//    uniformly (events, timers; pipes/processes are stubbed elsewhere).
// ===================================================================
inline std::mutex& explorerHandleMutex() { static std::mutex m; return m; }
inline std::unordered_map<HANDLE, std::function<void(HANDLE)>>& explorerHandleRegistry() {
    static std::unordered_map<HANDLE, std::function<void(HANDLE)>> r; return r;
}
inline void explorerRegisterHandle(HANDLE h, std::function<void(HANDLE)> del) {
    std::lock_guard<std::mutex> lock(explorerHandleMutex());
    explorerHandleRegistry()[h] = std::move(del);
}
inline BOOL CloseHandle(HANDLE h) {
    if (!h || h == INVALID_HANDLE_VALUE) { SetLastError(ERROR_INVALID_HANDLE); return FALSE; }
    std::lock_guard<std::mutex> lock(explorerHandleMutex());
    auto it = explorerHandleRegistry().find(h);
    if (it == explorerHandleRegistry().end()) { SetLastError(ERROR_INVALID_HANDLE); return FALSE; }
    auto del = it->second;
    explorerHandleRegistry().erase(it);
    del(h);
    return TRUE;
}
inline LONG InterlockedExchange(LONG* target, LONG value) {
    return std::atomic_ref<LONG>(*target).exchange(value);
}
inline LONG InterlockedIncrement(LONG* target) { return std::atomic_ref<LONG>(*target).fetch_add(1) + 1; }
inline LONG InterlockedDecrement(LONG* target) { return std::atomic_ref<LONG>(*target).fetch_sub(1) - 1; }
inline LONG InterlockedCompareExchange(LONG* dest, LONG exchange, LONG comparand) {
    return std::atomic_ref<LONG>(*dest).compare_exchange_strong(comparand, exchange);
}

struct ExplorerEvent {
    std::mutex mutex;
    std::condition_variable condition;
    bool signaled = false;
    bool manualReset = false;
};
inline HANDLE CreateEventW(void*, BOOL manualReset, BOOL initialState, void*) {
    auto* event = new ExplorerEvent;
    event->manualReset = manualReset != FALSE;
    event->signaled = initialState != FALSE;
    explorerRegisterHandle(event, [](HANDLE h) { delete static_cast<ExplorerEvent*>(h); });
    return event;
}
inline HANDLE CreateEventA(void*, BOOL manualReset, BOOL initialState, void*) { return CreateEventW(nullptr, manualReset, initialState, nullptr); }
inline BOOL SetEvent(HANDLE h) {
    auto* e = static_cast<ExplorerEvent*>(h);
    { std::lock_guard<std::mutex> lock(e->mutex); e->signaled = true; }
    e->condition.notify_all();
    return TRUE;
}
inline BOOL ResetEvent(HANDLE h) {
    auto* e = static_cast<ExplorerEvent*>(h);
    std::lock_guard<std::mutex> lock(e->mutex);
    e->signaled = false;
    return TRUE;
}
inline DWORD WaitForSingleObject(HANDLE h, DWORD ms) {
    auto* e = static_cast<ExplorerEvent*>(h);
    std::unique_lock<std::mutex> lock(e->mutex);
    if (ms == INFINITE) {
        e->condition.wait(lock, [e] { return e->signaled; });
    } else if (!e->condition.wait_for(lock, std::chrono::milliseconds(ms), [e] { return e->signaled; })) {
        return WAIT_TIMEOUT;
    }
    if (!e->manualReset) e->signaled = false;
    return WAIT_OBJECT_0;
}
inline DWORD WaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL waitAll, DWORD ms) {
    // Only used by the (stubbed) audio path; a simple poll is enough.
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    for (;;) {
        bool allSet = true, anySet = false;
        for (DWORD i = 0; i < count; ++i) {
            auto* e = static_cast<ExplorerEvent*>(handles[i]);
            std::unique_lock<std::mutex> lock(e->mutex);
            bool set = e->signaled;
            if (!waitAll && set) { if (!e->manualReset) e->signaled = false; return WAIT_OBJECT_0 + i; }
            anySet = anySet || set;
            allSet = allSet && set;
        }
        if (waitAll && allSet) return WAIT_OBJECT_0;
        if (!waitAll && anySet) return WAIT_OBJECT_0;   // (approximation)
        if (ms != INFINITE && std::chrono::steady_clock::now() >= deadline) return WAIT_TIMEOUT;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

struct ExplorerTimer {
    bool armed = false;
    bool periodic = false;
    std::chrono::steady_clock::time_point due{};
    std::chrono::milliseconds period{0};
};
inline HANDLE CreateWaitableTimerW(void*, BOOL, void*) {
    auto* timer = new ExplorerTimer;
    explorerRegisterHandle(timer, [](HANDLE h) { delete static_cast<ExplorerTimer*>(h); });
    return timer;
}
inline HANDLE CreateWaitableTimerExW(void*, void*, DWORD, DWORD) { return CreateWaitableTimerW(nullptr, FALSE, nullptr); }
inline BOOL SetWaitableTimer(HANDLE h, const LARGE_INTEGER* dueTime, LONG period, void*, void*, BOOL) {
    auto* timer = static_cast<ExplorerTimer*>(h);
    if (dueTime && dueTime->QuadPart < 0) {
        // relative delay in 100ns ticks (negative)
        auto delay = std::chrono::nanoseconds(-dueTime->QuadPart * 100);
        timer->due = std::chrono::steady_clock::now() + delay;
    } else if (dueTime) {
        timer->due = std::chrono::steady_clock::time_point{};   // absolute: not used by the game
    }
    timer->periodic = period != 0;
    timer->period = std::chrono::milliseconds(period > 0 ? period : 0);
    timer->armed = true;
    return TRUE;
}
inline BOOL CancelWaitableTimer(HANDLE h) {
    auto* timer = static_cast<ExplorerTimer*>(h);
    timer->armed = false;
    return TRUE;
}
inline bool explorerTimerDue(ExplorerTimer* timer) {
    if (!timer || !timer->armed) return false;
    if (std::chrono::steady_clock::now() < timer->due) return false;
    if (timer->periodic && timer->period.count() > 0) timer->due += timer->period;
    else timer->armed = false;
    return true;
}
// MsgWaitForMultipleObjectsEx: the game uses it only for frame pacing and
// ignores the result, so wait out the armed timer (or the requested span when
// no handle is given) in short slices. SDL input is drained by the game's own
// pump between frames, so no input wake-up is needed here.
inline DWORD MsgWaitForMultipleObjectsEx(DWORD count, const HANDLE* handles, DWORD milliseconds, DWORD, DWORD) {
    (void)count;
    if (handles && *handles) {
        auto* timer = static_cast<ExplorerTimer*>(*handles);
        while (timer->armed && std::chrono::steady_clock::now() < timer->due)
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        explorerTimerDue(timer);   // let a fired timer disarm itself, as Windows does
    } else if (milliseconds != 0 && milliseconds != INFINITE) {
        std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
    }
    return WAIT_OBJECT_0;
}

// ===================================================================
// 6. GDI - a software 32-bit BGRA device-context system.
//    Pixels are 0xAARRGGBB (BGRA8 in memory), matching what the game uploads
//    to bgfx. COLORREF is 0x00BBGGRR; explorerGdiPixel() converts between the
//    two (GDI brushes are COLORREF, DIB pixels are 0xAARRGGBB).
// ===================================================================
inline uint32_t explorerGdiPixel(COLORREF c) {
    return 0xFF000000u | ((c & 0x000000FFu) << 16) | (c & 0x0000FF00u) | ((c >> 16) & 0xFFu);
}
inline COLORREF explorerGdiColor(uint32_t px) {
    return COLORREF((uint32_t((px >> 16) & 0xFFu) << 16) | (uint32_t((px >> 8) & 0xFFu) << 8) | uint32_t(px & 0xFFu));
}

enum { EXPLORER_GDI_BITMAP = 1, EXPLORER_GDI_BRUSH = 2, EXPLORER_GDI_PEN = 3, EXPLORER_GDI_FONT = 4 };
struct ExplorerGdiObject {
    int type;
    ExplorerGdiObject(int t) : type(t) {}
    virtual ~ExplorerGdiObject() = default;
};
struct ExplorerGdiBitmap : ExplorerGdiObject {
    int width = 0, height = 0;
    std::vector<uint32_t> pixels;   // width*height, top-down, 0xAARRGGBB
    ExplorerGdiBitmap(int w, int h) : ExplorerGdiObject(EXPLORER_GDI_BITMAP), width(w), height(h), pixels(size_t(w) * size_t(h), 0) {}
};
struct ExplorerGdiBrush : ExplorerGdiObject {
    COLORREF color = 0;
    ExplorerGdiBrush() : ExplorerGdiObject(EXPLORER_GDI_BRUSH) {}
    explicit ExplorerGdiBrush(COLORREF c) : ExplorerGdiObject(EXPLORER_GDI_BRUSH), color(c) {}
};
struct ExplorerGdiPen : ExplorerGdiObject {
    int style = PS_SOLID; COLORREF color = 0; int width = 1;
    ExplorerGdiPen() : ExplorerGdiObject(EXPLORER_GDI_PEN) {}
};
struct ExplorerGdiFont : ExplorerGdiObject {
    int height = 0, weight = FW_NORMAL; std::wstring face;
    ExplorerGdiFont() : ExplorerGdiObject(EXPLORER_GDI_FONT) {}
};

struct ExplorerGdiDC {
    std::vector<uint32_t> own;          // pixel storage for the DC itself (window DCs)
    uint32_t* pixels = nullptr;         // active drawing target
    int width = 0, height = 0;
    ExplorerGdiBitmap* selected = nullptr;
    ExplorerGdiBrush* brush = nullptr;
    ExplorerGdiPen* pen = nullptr;
    ExplorerGdiFont* font = nullptr;
    COLORREF textColor = 0, bkColor = 0;
    int bkMode = TRANSPARENT, stretchMode = COLORONCOLOR;
    bool hasClip = false; RECT clip{0, 0, 0, 0};
    POINT brushOrg{0, 0};
    POINT movePos{0, 0};
    bool windowBacked = false;
    HWND window = nullptr;
    bool dirty = false;
    struct SavedState {
        uint32_t* pixels; int width, height;
        ExplorerGdiBitmap* selected; ExplorerGdiBrush* brush; ExplorerGdiPen* pen; ExplorerGdiFont* font;
        COLORREF textColor, bkColor; int bkMode, stretchMode; bool hasClip; RECT clip;
    };
    std::vector<SavedState> stack;
};

inline HDC CreateCompatibleDC(HDC) {
    auto* dc = new ExplorerGdiDC;
    return dc;
}
inline BOOL DeleteDC(HDC hdc) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc) return FALSE;
    delete dc;
    return TRUE;
}
inline HBITMAP CreateDIBSection(HDC, const BITMAPINFO* info, UINT, void** bits, HANDLE, DWORD) {
    if (!info || !bits) return nullptr;
    int w = info->bmiHeader.biWidth;
    int h = info->bmiHeader.biHeight < 0 ? -info->bmiHeader.biHeight : info->bmiHeader.biHeight;
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384) { SetLastError(ERROR_INSUFFICIENT_BUFFER); return nullptr; }
    auto* bmp = new ExplorerGdiBitmap(w, h);
    *bits = bmp->pixels.data();
    return bmp;
}
inline HBITMAP CreateCompatibleBitmap(HDC, int width, int height) {
    if (width <= 0 || height <= 0) return nullptr;
    return new ExplorerGdiBitmap(width, height);
}
inline HBITMAP CreateBitmap(int width, int height, UINT, UINT, const void* bits) {
    if (width <= 0 || height <= 0) return nullptr;
    auto* bmp = new ExplorerGdiBitmap(width, height);
    if (bits) std::memcpy(bmp->pixels.data(), bits, size_t(width) * size_t(height) * 4);
    return bmp;
}
inline HBRUSH CreateSolidBrush(COLORREF color) { return new ExplorerGdiBrush(color); }
inline HPEN CreatePen(int style, int width, COLORREF color) {
    auto* pen = new ExplorerGdiPen;
    pen->style = style; pen->width = width > 0 ? width : 1; pen->color = color;
    return pen;
}
inline HFONT CreateFontW(int height, int, int, int, int weight, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCWSTR face) {
    auto* font = new ExplorerGdiFont;
    font->height = height < 0 ? -height : height;
    font->weight = weight;
    font->face = face ? std::wstring(face) : std::wstring();
    return font;
}
inline HGDIOBJ GetStockObject(int index) {
    static ExplorerGdiBrush black(RGB(0, 0, 0));
    static ExplorerGdiBrush white(RGB(255, 255, 255));
    static ExplorerGdiBrush gray(RGB(128, 128, 128));
    static ExplorerGdiBrush ltgray(RGB(192, 192, 192));
    static ExplorerGdiBrush dkgray(RGB(64, 64, 64));
    switch (index) {
    case BLACK_BRUSH: return &black;
    case WHITE_BRUSH: return &white;
    case GRAY_BRUSH: return &gray;
    case LTGRAY_BRUSH: return &ltgray;
    case DKGRAY_BRUSH: return &dkgray;
    case NULL_BRUSH: return nullptr;
    case NULL_PEN: {
        // A null pen draws no outline; SelectObject() below turns it into
        // "no pen selected" so the draw calls skip their pen pass.
        static ExplorerGdiPen nullPen;
        nullPen.style = PS_NULL;
        return &nullPen;
    }
    default: return &black;
    }
}
inline HGDIOBJ SelectObject(HDC hdc, HGDIOBJ obj) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc) return nullptr;
    if (!obj) {
        // Callers pass back whatever SelectObject returned before; a fresh DC has no
        // brush/pen/font, so that is null. Restoring it must not drop the bitmap that
        // is selected: its pixels are the drawing target (dropping them blanked the
        // GPU renderer's canvas and with it every menu).
        return nullptr;
    }
    auto* o = static_cast<ExplorerGdiObject*>(obj);
    if (o->type == EXPLORER_GDI_BITMAP) {
        auto* bmp = static_cast<ExplorerGdiBitmap*>(obj);
        HGDIOBJ old = dc->selected;
        dc->selected = bmp;
        dc->pixels = bmp->pixels.data();
        dc->width = bmp->width; dc->height = bmp->height;
        return old;
    }
    if (o->type == EXPLORER_GDI_BRUSH) { auto old = dc->brush; dc->brush = static_cast<ExplorerGdiBrush*>(obj); return old; }
    if (o->type == EXPLORER_GDI_PEN) { auto* pen = static_cast<ExplorerGdiPen*>(obj); auto old = dc->pen; dc->pen = pen->style == PS_NULL ? nullptr : pen; return old; }
    if (o->type == EXPLORER_GDI_FONT) { auto old = dc->font; dc->font = static_cast<ExplorerGdiFont*>(obj); return old; }
    return nullptr;
}
inline BOOL DeleteObject(HGDIOBJ obj) {
    if (!obj) return FALSE;
    auto* o = static_cast<ExplorerGdiObject*>(obj);
    switch (o->type) {
    case EXPLORER_GDI_BITMAP: delete static_cast<ExplorerGdiBitmap*>(o); break;
    case EXPLORER_GDI_BRUSH: delete static_cast<ExplorerGdiBrush*>(o); break;
    case EXPLORER_GDI_PEN: delete static_cast<ExplorerGdiPen*>(o); break;
    case EXPLORER_GDI_FONT: delete static_cast<ExplorerGdiFont*>(o); break;
    default: return FALSE;
    }
    return TRUE;
}
// Clip a draw rectangle to the DC's clip region and its own bounds.
inline bool explorerGdiClip(ExplorerGdiDC* dc, int& x0, int& y0, int& x1, int& y1) {
    if (dc->hasClip) {
        x0 = std::max(x0, int(dc->clip.left)); y0 = std::max(y0, int(dc->clip.top));
        x1 = std::min(x1, int(dc->clip.right)); y1 = std::min(y1, int(dc->clip.bottom));
    }
    x1 = std::min(x1, dc->width); y1 = std::min(y1, dc->height);
    x0 = std::max(x0, 0); y0 = std::max(y0, 0);
    return x0 < x1 && y0 < y1;
}
inline int FillRect(HDC hdc, const RECT* rect, HBRUSH brush) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels || !rect || !brush) return 0;
    auto* b = static_cast<ExplorerGdiBrush*>(brush);
    uint32_t color = explorerGdiPixel(b->color);
    int x0, y0, x1, y1;
    if (!explorerGdiClip(dc, x0 = rect->left, y0 = rect->top, x1 = rect->right, y1 = rect->bottom)) return 0;
    for (int y = y0; y < y1; ++y) {
        uint32_t* row = dc->pixels + size_t(y) * size_t(dc->width);
        for (int x = x0; x < x1; ++x) row[x] = color;
    }
    dc->dirty = dc->dirty || dc->windowBacked;
    return 1;
}
inline int FrameRect(HDC hdc, const RECT* rect, HBRUSH brush) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels || !rect || !brush) return 0;
    auto* b = static_cast<ExplorerGdiBrush*>(brush);
    uint32_t color = explorerGdiPixel(b->color);
    int x0, y0, x1, y1;
    if (!explorerGdiClip(dc, x0 = rect->left, y0 = rect->top, x1 = rect->right, y1 = rect->bottom)) return 0;
    for (int x = x0; x < x1; ++x) { dc->pixels[size_t(y0) * dc->width + x] = color; dc->pixels[size_t(y1 - 1) * dc->width + x] = color; }
    for (int y = y0; y < y1; ++y) { dc->pixels[size_t(y) * dc->width + x0] = color; dc->pixels[size_t(y) * dc->width + x1 - 1] = color; }
    dc->dirty = dc->dirty || dc->windowBacked;
    return 1;
}
inline BOOL PatBlt(HDC hdc, int x, int y, int width, int height, DWORD rop) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels) return FALSE;
    uint32_t color = rop == BLACKNESS ? 0xFF000000u : rop == WHITENESS ? 0xFFFFFFFFu : (dc->brush ? explorerGdiPixel(dc->brush->color) : 0);
    int x0, y0, x1, y1;
    if (!explorerGdiClip(dc, x0 = x, y0 = y, x1 = x + width, y1 = y + height)) return TRUE;
    for (int row = y0; row < y1; ++row) {
        uint32_t* p = dc->pixels + size_t(row) * size_t(dc->width);
        for (int col = x0; col < x1; ++col) p[col] = color;
    }
    dc->dirty = dc->dirty || dc->windowBacked;
    return TRUE;
}
inline int SetStretchBltMode(HDC hdc, int mode) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc) return 0;
    int old = dc->stretchMode; dc->stretchMode = mode; return old;
}
inline BOOL SetBrushOrgEx(HDC, int, int, POINT*) { return TRUE; }
inline BOOL BitBlt(HDC dst, int dx, int dy, int w, int h, HDC src, int sx, int sy, DWORD) {
    auto* d = static_cast<ExplorerGdiDC*>(dst);
    auto* s = static_cast<ExplorerGdiDC*>(src);
    if (!d || !s || !d->pixels || !s->pixels) return FALSE;
    if (s->width <= 0 || s->height <= 0) return FALSE;
    int x0, y0, x1, y1;
    if (!explorerGdiClip(d, x0 = dx, y0 = dy, x1 = dx + w, y1 = dy + h)) return TRUE;
    for (int y = y0; y < y1; ++y) {
        int sourceY = sy + (y - dy);
        if (sourceY < 0 || sourceY >= s->height) continue;
        const uint32_t* sourceRow = s->pixels + size_t(sourceY) * size_t(s->width);
        uint32_t* destRow = d->pixels + size_t(y) * size_t(d->width);
        for (int x = x0; x < x1; ++x) {
            int sourceX = sx + (x - dx);
            if (sourceX < 0 || sourceX >= s->width) continue;
            destRow[x] = sourceRow[sourceX];
        }
    }
    d->dirty = d->dirty || d->windowBacked;
    return TRUE;
}
inline BOOL StretchBlt(HDC dst, int dx, int dy, int dw, int dh, HDC src, int sx, int sy, int sw, int sh, DWORD) {
    auto* d = static_cast<ExplorerGdiDC*>(dst);
    auto* s = static_cast<ExplorerGdiDC*>(src);
    if (!d || !s || !d->pixels || !s->pixels || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) return FALSE;
    int x0, y0, x1, y1;
    if (!explorerGdiClip(d, x0 = dx, y0 = dy, x1 = dx + dw, y1 = dy + dh)) return TRUE;
    for (int y = y0; y < y1; ++y) {
        int v = (y - dy) * sh / dh;
        int sourceY = std::clamp(sy + v, 0, s->height - 1);
        const uint32_t* sourceRow = s->pixels + size_t(sourceY) * size_t(s->width);
        uint32_t* destRow = d->pixels + size_t(y) * size_t(d->width);
        for (int x = x0; x < x1; ++x) {
            int u = (x - dx) * sw / dw;
            int sourceX = std::clamp(sx + u, 0, s->width - 1);
            destRow[x] = sourceRow[sourceX];
        }
    }
    d->dirty = d->dirty || d->windowBacked;
    return TRUE;
}
inline int StretchDIBits(HDC hdc, int dx, int dy, int dw, int dh, int sx, int sy, int sw, int sh, const void* bits, const BITMAPINFO* info, UINT, DWORD) {
    auto* d = static_cast<ExplorerGdiDC*>(hdc);
    if (!d || !d->pixels || !bits || !info || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) return 0;
    int sourceWidth = info->bmiHeader.biWidth;
    int sourceHeight = info->bmiHeader.biHeight < 0 ? -info->bmiHeader.biHeight : info->bmiHeader.biHeight;
    const uint32_t* source = static_cast<const uint32_t*>(bits);
    int x0, y0, x1, y1;
    if (!explorerGdiClip(d, x0 = dx, y0 = dy, x1 = dx + dw, y1 = dy + dh)) return 1;
    for (int y = y0; y < y1; ++y) {
        int v = (y - dy) * sh / dh;
        int sourceY = std::clamp(sy + v, 0, sourceHeight - 1);
        const uint32_t* sourceRow = source + size_t(sourceY) * size_t(sourceWidth);
        uint32_t* destRow = d->pixels + size_t(y) * size_t(d->width);
        for (int x = x0; x < x1; ++x) {
            int u = (x - dx) * sw / dw;
            int sourceX = std::clamp(sx + u, 0, sourceWidth - 1);
            destRow[x] = sourceRow[sourceX];
        }
    }
    d->dirty = d->dirty || d->windowBacked;
    return 1;
}
inline int GetDIBits(HDC, HBITMAP bitmap, UINT startLine, UINT endLine, void* bits, const BITMAPINFO* info, UINT) {
    auto* bmp = static_cast<ExplorerGdiBitmap*>(bitmap);
    if (!bmp || !bits) return 0;
    int width = bmp->width;
    int first = std::min<int>(startLine, bmp->height);
    int last = std::min<int>(endLine, bmp->height);
    size_t count = size_t(last - first) * size_t(width);
    std::memcpy(bits, bmp->pixels.data() + size_t(first) * size_t(width), count * 4);
    if (info) {
        // Win32's prototype is CONST BITMAPINFO*, but callers expect the header fields
        // filled in, so write through a const_cast (the game passes a local struct).
        auto* out = const_cast<BITMAPINFO*>(info);
        out->bmiHeader.biWidth = bmp->width;
        out->bmiHeader.biHeight = -bmp->height;
        out->bmiHeader.biBitCount = 32;
    }
    return last - first;
}
inline LONG GetBitmapBits(HBITMAP bitmap, LONG count, void* bits) {
    auto* bmp = static_cast<ExplorerGdiBitmap*>(bitmap);
    if (!bmp || !bits) return 0;
    size_t available = bmp->pixels.size() * 4;
    LONG n = LONG(std::min<size_t>(size_t(count), available));
    std::memcpy(bits, bmp->pixels.data(), size_t(n));
    return n;
}

#include "ExplorerBuiltInFont.h"

// ----- GDI state -----
inline COLORREF SetTextColor(HDC hdc, COLORREF color) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc) return 0;
    COLORREF old = dc->textColor; dc->textColor = color; return old;
}
inline int SetBkMode(HDC hdc, int mode) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc) return 0;
    int old = dc->bkMode; dc->bkMode = mode; return old;
}
inline COLORREF SetBkColor(HDC hdc, COLORREF color) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc) return 0;
    COLORREF old = dc->bkColor; dc->bkColor = color; return old;
}
inline BOOL GdiFlush() { return TRUE; }

inline int SaveDC(HDC hdc) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc) return 0;
    ExplorerGdiDC::SavedState s{dc->pixels, dc->width, dc->height, dc->selected, dc->brush, dc->pen, dc->font,
                                dc->textColor, dc->bkColor, dc->bkMode, dc->stretchMode, dc->hasClip, dc->clip};
    dc->stack.push_back(s);
    return int(dc->stack.size());
}
inline BOOL RestoreDC(HDC hdc, int id) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || id <= 0 || size_t(id) > dc->stack.size()) return FALSE;
    auto& s = dc->stack[size_t(id) - 1];
    dc->pixels = s.pixels; dc->width = s.width; dc->height = s.height;
    dc->selected = s.selected; dc->brush = s.brush; dc->pen = s.pen; dc->font = s.font;
    dc->textColor = s.textColor; dc->bkColor = s.bkColor; dc->bkMode = s.bkMode; dc->stretchMode = s.stretchMode;
    dc->hasClip = s.hasClip; dc->clip = s.clip;
    dc->stack.resize(size_t(id) - 1);
    return TRUE;
}
inline int SelectClipRgn(HDC hdc, HRGN region) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc) return 0;
    int old = dc->hasClip ? 1 : 0;
    dc->hasClip = region != nullptr;
    return old;
}
// The game uses ExcludeClipRect only to skip the picture area before filling the
// letterbox bars; the picture is blitted afterwards, so a no-op yields the same
// frame (the fill is overwritten). Full region subtraction is not ported.
inline int ExcludeClipRect(HDC, int, int, int, int) { return 1; }
inline int IntersectClipRect(HDC hdc, int left, int top, int right, int bottom) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc) return -1;
    RECT r{left, top, right, bottom};
    if (dc->hasClip) {
        r.left = std::max(r.left, dc->clip.left); r.top = std::max(r.top, dc->clip.top);
        r.right = std::min(r.right, dc->clip.right); r.bottom = std::min(r.bottom, dc->clip.bottom);
    }
    dc->hasClip = true; dc->clip = r;
    return 1;
}

// ----- drawing primitives -----
inline void explorerGdiLine(ExplorerGdiDC* dc, int x0, int y0, int x1, int y1, uint32_t color) {
    int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        if (x0 >= 0 && y0 >= 0 && x0 < dc->width && y0 < dc->height) dc->pixels[size_t(y0) * dc->width + x0] = color;
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
    dc->dirty = dc->dirty || dc->windowBacked;
}
inline COLORREF explorerGdiPenColor(ExplorerGdiDC* dc) {
    return dc->pen ? dc->pen->color : dc->textColor;
}
inline BOOL MoveToEx(HDC hdc, int x, int y, POINT* previous) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels) return FALSE;
    if (previous) *previous = dc->movePos;
    dc->movePos = POINT{x, y};
    return TRUE;
}
inline BOOL LineTo(HDC hdc, int x, int y) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels) return FALSE;
    explorerGdiLine(dc, dc->movePos.x, dc->movePos.y, x, y, explorerGdiPixel(explorerGdiPenColor(dc)));
    dc->movePos = POINT{x, y};
    return TRUE;
}
inline BOOL Polygon(HDC hdc, const POINT* points, int count) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels || !points || count < 2) return FALSE;
    uint32_t color = explorerGdiPixel(explorerGdiPenColor(dc));
    for (int i = 0; i + 1 < count; ++i) explorerGdiLine(dc, points[i].x, points[i].y, points[i + 1].x, points[i + 1].y, color);
    explorerGdiLine(dc, points[count - 1].x, points[count - 1].y, points[0].x, points[0].y, color);
    return TRUE;
}
inline BOOL Rectangle(HDC hdc, int left, int top, int right, int bottom) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels) return FALSE;
    int x0, y0, x1, y1;
    if (!explorerGdiClip(dc, x0 = left, y0 = top, x1 = right, y1 = bottom)) return TRUE;
    if (dc->brush) {
        uint32_t color = explorerGdiPixel(dc->brush->color);
        for (int y = y0; y < y1; ++y) { uint32_t* p = dc->pixels + size_t(y) * dc->width; for (int x = x0; x < x1; ++x) p[x] = color; }
    }
    if (dc->pen) {
        uint32_t color = explorerGdiPixel(dc->pen->color);
        explorerGdiLine(dc, left, top, right, top, color);
        explorerGdiLine(dc, right, top, right, bottom, color);
        explorerGdiLine(dc, right, bottom, left, bottom, color);
        explorerGdiLine(dc, left, bottom, left, top, color);
    }
    dc->dirty = dc->dirty || dc->windowBacked;
    return TRUE;
}
inline COLORREF SetPixel(HDC hdc, int x, int y, COLORREF color) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels || x < 0 || y < 0 || x >= dc->width || y >= dc->height) return 0;
    dc->pixels[size_t(y) * dc->width + x] = explorerGdiPixel(color);
    dc->dirty = dc->dirty || dc->windowBacked;
    return explorerGdiColor(dc->pixels[size_t(y) * dc->width + x]);
}

// ----- extra primitives the HUD/prompts use: Ellipse, Polyline, RoundRect -----
inline BOOL Polyline(HDC hdc, const POINT* points, int count) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels || !points || count < 2) return FALSE;
    uint32_t color = explorerGdiPixel(explorerGdiPenColor(dc));
    for (int i = 0; i + 1 < count; ++i) explorerGdiLine(dc, points[i].x, points[i].y, points[i + 1].x, points[i + 1].y, color);
    dc->dirty = dc->dirty || dc->windowBacked;
    return TRUE;
}
inline BOOL Ellipse(HDC hdc, int left, int top, int right, int bottom) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels) return FALSE;
    double cx = (left + right) / 2.0, cy = (top + bottom) / 2.0;
    double rx = (right - left) / 2.0, ry = (bottom - top) / 2.0;
    if (rx <= 0 || ry <= 0) return TRUE;
    int x0, y0, x1, y1;
    if (!explorerGdiClip(dc, x0 = left, y0 = top, x1 = right, y1 = bottom)) return TRUE;
    if (dc->brush) {
        uint32_t fill = explorerGdiPixel(dc->brush->color);
        for (int y = y0; y < y1; ++y) {
            double t = (y + 0.5 - cy) / ry, s = 1.0 - t * t;
            if (s < 0) continue;
            double half = rx * std::sqrt(s);
            uint32_t* row = dc->pixels + size_t(y) * dc->width;
            for (int x = std::max(x0, int(std::floor(cx - half))); x < std::min(x1, int(std::ceil(cx + half))); ++x) row[x] = fill;
        }
    }
    if (dc->pen) {
        uint32_t pen = explorerGdiPixel(dc->pen->color);
        for (int y = y0; y < y1; ++y) {
            double t = (y + 0.5 - cy) / ry, s = 1.0 - t * t;
            if (s < 0) continue;
            double half = rx * std::sqrt(s);
            uint32_t* row = dc->pixels + size_t(y) * dc->width;
            int xl = int(std::floor(cx - half)), xr = int(std::floor(cx + half));
            if (xl >= x0 && xl < x1) row[xl] = pen;
            if (xr >= x0 && xr < x1) row[xr] = pen;
        }
    }
    dc->dirty = dc->dirty || dc->windowBacked;
    return TRUE;
}
inline BOOL RoundRect(HDC hdc, int left, int top, int right, int bottom, int ellipseWidth, int ellipseHeight) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels) return FALSE;
    int w = right - left, h = bottom - top;
    int ew = std::min(ellipseWidth, w), eh = std::min(ellipseHeight, h);
    if (ew < 1) ew = 1;
    if (eh < 1) eh = 1;
    double rx = ew / 2.0, ry = eh / 2.0;
    auto inside = [&](int x, int y) -> bool {
        if (x < left || x >= right || y < top || y >= bottom) return false;
        bool nearL = x < left + rx, nearR = x >= right - rx;
        bool nearT = y < top + ry, nearB = y >= bottom - ry;
        if ((nearL || nearR) && (nearT || nearB)) {
            double ccx = nearL ? left + rx : right - rx;
            double ccy = nearT ? top + ry : bottom - ry;
            double nx = (x + 0.5 - ccx) / rx, ny = (y + 0.5 - ccy) / ry;
            return nx * nx + ny * ny <= 1.0;
        }
        return true;
    };
    int x0, y0, x1, y1;
    if (!explorerGdiClip(dc, x0 = left, y0 = top, x1 = right, y1 = bottom)) return TRUE;
    bool doFill = dc->brush != nullptr, doPen = dc->pen != nullptr;
    if (!doFill && !doPen) return TRUE;
    uint32_t fill = dc->brush ? explorerGdiPixel(dc->brush->color) : 0;
    uint32_t pen = dc->pen ? explorerGdiPixel(dc->pen->color) : 0;
    for (int y = y0; y < y1; ++y) {
        uint32_t* row = dc->pixels + size_t(y) * dc->width;
        for (int x = x0; x < x1; ++x) {
            if (!inside(x, y)) continue;
            if (doFill) row[x] = fill;
            if (doPen) {
                bool edge = !inside(x - 1, y) || !inside(x + 1, y) || !inside(x, y - 1) || !inside(x, y + 1);
                if (edge) row[x] = pen;
            }
        }
    }
    dc->dirty = dc->dirty || dc->windowBacked;
    return TRUE;
}
// PlgBlt: parallel-line blit. The three corners are the destination origin and
// the images of the source's x and y edges, so this is an affine copy. Windows
// ignores a 32-bit DIB's alpha byte when blitting, so the copy comes out opaque.
inline BOOL PlgBlt(HDC hdc, const POINT* corners, HDC source, int xStart, int yStart, int width, int height, HRGN, int, int) {
    auto* dst = static_cast<ExplorerGdiDC*>(hdc);
    auto* src = static_cast<ExplorerGdiDC*>(source);
    if (!dst || !src || !corners || width <= 0 || height <= 0) return FALSE;
    auto* bmp = src->selected;
    if (!bmp || xStart < 0 || yStart < 0 || xStart + width > bmp->width || yStart + height > bmp->height) return FALSE;
    const double exX = double(corners[1].x - corners[0].x) / width, exY = double(corners[1].y - corners[0].y) / width;
    const double eyX = double(corners[2].x - corners[0].x) / height, eyY = double(corners[2].y - corners[0].y) / height;
    const double det = exX * eyY - exY * eyX;
    if (det == 0) return FALSE;
    const int farX = corners[1].x + corners[2].x - corners[0].x, farY = corners[1].y + corners[2].y - corners[0].y;
    int x0, y0, x1, y1;
    if (!explorerGdiClip(dst, x0 = std::min({corners[0].x, corners[1].x, corners[2].x, farX}), y0 = std::min({corners[0].y, corners[1].y, corners[2].y, farY}),
                         x1 = std::max({corners[0].x, corners[1].x, corners[2].x, farX}) + 1, y1 = std::max({corners[0].y, corners[1].y, corners[2].y, farY}) + 1)) return TRUE;
    const uint32_t* pixels = bmp->pixels.data();
    for (int y = y0; y < y1; ++y) {
        uint32_t* row = dst->pixels + size_t(y) * size_t(dst->width);
        const double dy = y + 0.5 - corners[0].y;
        for (int x = x0; x < x1; ++x) {
            const double dx = x + 0.5 - corners[0].x;
            const double u = (eyY * dx - eyX * dy) / det;
            const double v = (exX * dy - exY * dx) / det;
            if (u < 0 || u >= width || v < 0 || v >= height) continue;
            const int sx = int(std::floor(u)) + xStart, sy = int(std::floor(v)) + yStart;
            row[x] = pixels[size_t(sy) * size_t(bmp->width) + size_t(sx)] | 0xFF000000u;
        }
    }
    dst->dirty = dst->dirty || dst->windowBacked;
    return TRUE;
}
// SetDIBitsToDevice: blit a 32-bit DIB (0xAARRGGBB) into the DC. Transparent
// source pixels (alpha 0) leave the destination untouched, matching how the
// game's model preview marks "nothing drawn here".
inline int SetDIBitsToDevice(HDC hdc, int xDest, int yDest, int width, int height, int, int, int, int,
                             const void* bits, const BITMAPINFO* info, UINT) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels || !bits || !info) return 0;
    int srcWidth = info->bmiHeader.biWidth;
    int srcHeight = std::abs(info->bmiHeader.biHeight);
    if (srcWidth <= 0 || srcHeight <= 0) return 0;
    bool topDown = info->bmiHeader.biHeight < 0;
    const uint32_t* src = static_cast<const uint32_t*>(bits);
    int x0, y0, x1, y1;
    if (!explorerGdiClip(dc, x0 = xDest, y0 = yDest, x1 = xDest + width, y1 = yDest + height)) return height;
    for (int y = y0; y < y1; ++y) {
        int row = y - yDest;
        int sy = topDown ? row : srcHeight - 1 - row;
        if (sy < 0 || sy >= srcHeight) continue;
        uint32_t* dst = dc->pixels + size_t(y) * dc->width;
        for (int x = x0; x < x1; ++x) {
            int sx = x - xDest;
            if (sx < 0 || sx >= srcWidth) continue;
            uint32_t pixel = src[size_t(sy) * srcWidth + sx];
            if ((pixel >> 24) == 0) continue;
            dst[x] = pixel;
        }
    }
    dc->dirty = dc->dirty || dc->windowBacked;
    return std::min(height, srcHeight);
}

// ----- GDI text: the generated 16x16 bitmap font, ASCII 32..127 only -----
inline void explorerDrawGlyph(ExplorerGdiDC* dc, unsigned int codePoint, int x, int y, int size, uint32_t color) {
    if (codePoint < explorer_builtin_font::First || codePoint > explorer_builtin_font::Last) return;
    const unsigned char* glyph = explorer_builtin_font::Glyphs[codePoint - explorer_builtin_font::First];
    int y1 = std::min(y + size, dc->height), x1 = std::min(x + size, dc->width);
    for (int row = std::max(0, y); row < y1; ++row) {
        int sourceRow = (row - y) * int(explorer_builtin_font::Height) / size;
        uint32_t* out = dc->pixels + size_t(row) * dc->width;
        for (int col = std::max(0, x); col < x1; ++col) {
            int sourceCol = (col - x) * int(explorer_builtin_font::Width) / size;
            int bit = sourceCol < 8 ? (glyph[sourceRow * 2] >> (7 - sourceCol)) & 1
                                    : (glyph[sourceRow * 2 + 1] >> (15 - sourceCol)) & 1;
            if (bit) out[col] = color;
        }
    }
    dc->dirty = dc->dirty || dc->windowBacked;
}
inline int explorerTextSize(ExplorerGdiDC* dc) { return dc->font ? std::max(8, dc->font->height) : 16; }
inline int explorerTextAdvance(ExplorerGdiDC* dc) { return explorerTextSize(dc) * 10 / 16; }
inline int GetTextFaceW(HDC hdc, int count, LPWSTR buffer) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !buffer || count <= 0) return 0;
    static const std::wstring empty;
    const std::wstring& face = dc->font ? dc->font->face : empty;
    int n = int(std::min(face.size(), size_t(count - 1)));
    std::copy_n(face.begin(), n, buffer);
    buffer[n] = wchar_t(0);
    return n;
}
inline BOOL TextOutW(HDC hdc, int x, int y, LPCWSTR text, int count) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels || !text) return FALSE;
    if (count < 0) count = int(std::wcslen(text));
    int size = explorerTextSize(dc), advance = explorerTextAdvance(dc);
    uint32_t color = explorerGdiPixel(dc->textColor);
    int cursor = x;
    for (int i = 0; i < count; ++i) {
        if (text[i] == wchar_t(L'\n')) { cursor = x; y += size; continue; }
        explorerDrawGlyph(dc, static_cast<unsigned int>(text[i]), cursor, y, size, color);
        cursor += advance;
    }
    return TRUE;
}
inline int DrawTextW(HDC hdc, LPCWSTR text, int count, LPRECT rect, UINT flags) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !dc->pixels || !rect || !text) return 0;
    if (count < 0) count = int(std::wcslen(text));
    int size = explorerTextSize(dc), advance = explorerTextAdvance(dc);
    int textWidth = count * advance, textHeight = size;
    if (flags & DT_CALCRECT) {
        rect->right = rect->left + textWidth;
        rect->bottom = rect->top + textHeight;
        return textHeight;
    }
    int x = rect->left, y = rect->top;
    if (flags & DT_RIGHT) x = rect->right - textWidth;
    else if (flags & DT_CENTER) x = rect->left + (rect->right - rect->left - textWidth) / 2;
    if (flags & DT_BOTTOM) y = rect->bottom - textHeight;
    else if (flags & DT_VCENTER) y = rect->top + (rect->bottom - rect->top - textHeight) / 2;
    uint32_t color = explorerGdiPixel(dc->textColor);
    int cursor = x;
    for (int i = 0; i < count; ++i) {
        explorerDrawGlyph(dc, static_cast<unsigned int>(text[i]), cursor, y, size, color);
        cursor += advance;
    }
    return textHeight;
}

// Measure a string with the selected font (the built-in 16x16 face).
inline BOOL GetTextExtentPoint32W(HDC hdc, LPCWSTR text, int count, SIZE* size) {
    auto* dc = static_cast<ExplorerGdiDC*>(hdc);
    if (!dc || !text || !size) return FALSE;
    if (count < 0) count = int(std::wcslen(text));
    int height = explorerTextSize(dc), advance = explorerTextAdvance(dc);
    size->cx = count * advance;
    size->cy = height;
    return TRUE;
}

// ----- AlphaBlend: per-pixel source alpha over the destination -----
// ----- AlphaBlend: Win32 source-over blending -----
// With AC_SRC_ALPHA the source pixels are premultiplied, as msimg32!AlphaBlend requires:
// dst = src + dst*(1 - sa), and the destination alpha channel is composited too
// (sa + da*(1 - sa)). SourceConstantAlpha scales both premultiplied colours and source alpha.
// Without AC_SRC_ALPHA, SourceConstantAlpha blends all four channels (including alpha).
inline BOOL AlphaBlend(HDC hdcDest, int xDest, int yDest, int wDest, int hDest, HDC hdcSource, int xSource, int ySource, int wSource, int hSource, BLENDFUNCTION blend) {
    auto* d = static_cast<ExplorerGdiDC*>(hdcDest);
    auto* s = static_cast<ExplorerGdiDC*>(hdcSource);
    if (!d || !s || !d->pixels || !s->pixels || wDest <= 0 || hDest <= 0 || wSource <= 0 || hSource <= 0) return FALSE;
    if (blend.BlendOp != AC_SRC_OVER || blend.BlendFlags != 0) return FALSE;
    int x0, y0, x1, y1;
    if (!explorerGdiClip(d, x0 = xDest, y0 = yDest, x1 = xDest + wDest, y1 = yDest + hDest)) return TRUE;
    const unsigned constant = blend.SourceConstantAlpha;
    const bool perPixelAlpha = (blend.AlphaFormat & AC_SRC_ALPHA) != 0;
    auto over = [](unsigned dst, unsigned src, unsigned inv) { return std::min(255u, src + (dst * inv + 127) / 255); };
    auto scale = [](unsigned channel, unsigned factor) { return (channel * factor + 127) / 255; };
    for (int y = y0; y < y1; ++y) {
        int v = (y - yDest) * hSource / hDest;
        const uint32_t* srow = s->pixels + size_t(std::clamp(ySource + v, 0, s->height - 1)) * s->width;
        uint32_t* drow = d->pixels + size_t(y) * d->width;
        for (int x = x0; x < x1; ++x) {
            int u = (x - xDest) * wSource / wDest;
            uint32_t sp = srow[std::clamp(xSource + u, 0, s->width - 1)], dp = drow[x];
            if (constant == 255) {
                if (perPixelAlpha) {
                    if (sp == 0) continue;                 // transparent premultiplied black leaves dst untouched
                    if ((sp >> 24) == 255) { drow[x] = sp; continue; }
                } else {
                    drow[x] = sp; continue;
                }
            } else if (perPixelAlpha && (constant == 0 || sp == 0)) {
                continue;
            }
            unsigned r, g, b, a;
            if (perPixelAlpha) {
                unsigned sa = constant == 255 ? (sp >> 24) : scale(sp >> 24, constant);
                unsigned inv = 255 - sa;
                unsigned sr = (sp >> 16) & 255, sg = (sp >> 8) & 255, sb = sp & 255;
                if (constant != 255) { sr = scale(sr, constant); sg = scale(sg, constant); sb = scale(sb, constant); }
                r = over((dp >> 16) & 255, sr, inv);
                g = over((dp >> 8) & 255, sg, inv);
                b = over(dp & 255, sb, inv);
                a = std::min(255u, sa + ((dp >> 24) * inv + 127) / 255);
            } else {
                unsigned inv = 255 - constant;
                r = ( ((dp >> 16) & 255) * inv + ((sp >> 16) & 255) * constant + 127) / 255;
                g = ( ((dp >> 8) & 255) * inv + ((sp >> 8) & 255) * constant + 127) / 255;
                b = ( (dp & 255) * inv + (sp & 255) * constant + 127) / 255;
                a = ( (dp >> 24) * inv + (sp >> 24) * constant + 127) / 255;
            }
            drow[x] = (uint32_t(a) << 24) | (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b);
        }
    }
    d->dirty = d->dirty || d->windowBacked;
    return TRUE;
}

// ===================================================================
// 7. Windows, messages and input over SDL3.
//    HWND is an SDL_Window*. SDL events are translated into WM_* messages
//    that the game's WndProc consumes. The game renders through
//    InvalidateRect+UpdateWindow, so UpdateWindow() dispatches WM_PAINT
//    synchronously (see the window-DC section below).
// ===================================================================
inline void explorerSdlInit() {
    static std::once_flag flag;
    std::call_once(flag, [] {
        // Steam Deck / Big Picture: suppress the on-screen keyboard.
        // SDL3 would enable the OSK because Steam sets SteamDeck=1 in the
        // environment and the "auto" default of these hints then forces it on
        // even with a physical keyboard attached. The game only needs text
        // input from the physical keyboard (WM_CHAR in menus), so we disable
        // the OSK here, before SDL_Init (hints must be set before
        // SDL_StartTextInput / subsystem init). The Steam-specific hint is
        // passed as a string literal + SDL_HINT_OVERRIDE in case the installed
        // SDL3 header predates the SDL_HINT_ENABLE_STEAM_SCREEN_KEYBOARD macro
        // (it exists since 3.4.12; we build against 3.4.20).
        SDL_SetHint(SDL_HINT_ENABLE_SCREEN_KEYBOARD, "0");
        SDL_SetHintWithPriority("SDL_ENABLE_STEAM_SCREEN_KEYBOARD", "0", SDL_HINT_OVERRIDE);
        // Steam Deck Game Mode (gamescope session): force SDL onto X11/XWayland
        // when the user has not picked a video driver. With native Wayland the
        // bgfx/Vulkan layer creates the swapchain on a wl_surface that
        // gamescope's compositor never presents, so audio plays but the screen
        // stays black (the software renderer looked fine because SDL paints the
        // window surface over SHM, which gamescope does composite). Gamescope
        // exposes itself either via GAMESCOPE_WAYLAND_DISPLAY or as
        // XDG_CURRENT_DESKTOP=gamescope; XWayland windows are the ones that
        // actually show up in Game Mode, matching what WProton does for its
        // SDL/Qt menus. An explicit SDL_VIDEODRIVER set by the user always wins.
        const char* gsWayland = std::getenv("GAMESCOPE_WAYLAND_DISPLAY");
        const char* desktop = std::getenv("XDG_CURRENT_DESKTOP");
        const char* driver = std::getenv("SDL_VIDEODRIVER");
        bool inGamescope = (gsWayland && gsWayland[0] != '\0')
                        || (desktop && std::strstr(desktop, "gamescope"));
        if (inGamescope && (driver == nullptr || driver[0] == '\0')) {
            ::setenv("SDL_VIDEODRIVER", "x11", 1);
        }
        SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMEPAD);
    });
}
inline std::map<std::wstring, WNDCLASSW>& explorerClasses() { static std::map<std::wstring, WNDCLASSW> m; return m; }
struct ExplorerWindow {
    WNDCLASSW wc{};
    std::wstring title;
    DWORD style = 0, exStyle = 0;
    bool visible = false;
    bool dirty = false;
};
inline std::map<HWND, ExplorerWindow>& explorerWindows() { static std::map<HWND, ExplorerWindow> m; return m; }
inline HWND& explorerTargetWindow() { static HWND w = nullptr; return w; }
inline bool (&explorerKeyState())[256] { static bool keys[256] = {}; return keys; }
inline unsigned& explorerMouseButtons() { static unsigned buttons = 0; return buttons; }
inline std::deque<MSG>& explorerMessages() { static std::deque<MSG> q; return q; }
inline std::map<HWND, HDC>& explorerWindowDCs() { static std::map<HWND, HDC> m; return m; }

// SDL scancode -> Win32 virtual key. Only the keys the game uses are mapped.
inline UINT explorerScancodeToVk(SDL_Scancode sc) {
    switch (sc) {
    case SDL_SCANCODE_A: return VK_A; case SDL_SCANCODE_B: return VK_B; case SDL_SCANCODE_C: return VK_C;
    case SDL_SCANCODE_D: return VK_D; case SDL_SCANCODE_E: return VK_E; case SDL_SCANCODE_F: return VK_F;
    case SDL_SCANCODE_G: return VK_G; case SDL_SCANCODE_H: return VK_H; case SDL_SCANCODE_I: return VK_I;
    case SDL_SCANCODE_J: return VK_J; case SDL_SCANCODE_K: return VK_K; case SDL_SCANCODE_L: return VK_L;
    case SDL_SCANCODE_M: return VK_M; case SDL_SCANCODE_N: return VK_N; case SDL_SCANCODE_O: return VK_O;
    case SDL_SCANCODE_P: return VK_P; case SDL_SCANCODE_Q: return VK_Q; case SDL_SCANCODE_R: return VK_R;
    case SDL_SCANCODE_S: return VK_S; case SDL_SCANCODE_T: return VK_T; case SDL_SCANCODE_U: return VK_U;
    case SDL_SCANCODE_V: return VK_V; case SDL_SCANCODE_W: return VK_W; case SDL_SCANCODE_X: return VK_X;
    case SDL_SCANCODE_Y: return VK_Y; case SDL_SCANCODE_Z: return VK_Z;
    case SDL_SCANCODE_0: return VK_0; case SDL_SCANCODE_1: return VK_1; case SDL_SCANCODE_2: return VK_2;
    case SDL_SCANCODE_3: return VK_3; case SDL_SCANCODE_4: return VK_4; case SDL_SCANCODE_5: return VK_5;
    case SDL_SCANCODE_6: return VK_6; case SDL_SCANCODE_7: return VK_7; case SDL_SCANCODE_8: return VK_8;
    case SDL_SCANCODE_9: return VK_9;
    case SDL_SCANCODE_F1: return VK_F1; case SDL_SCANCODE_F2: return VK_F2; case SDL_SCANCODE_F3: return VK_F3;
    case SDL_SCANCODE_F4: return VK_F4; case SDL_SCANCODE_F5: return VK_F5; case SDL_SCANCODE_F6: return VK_F6;
    case SDL_SCANCODE_F7: return VK_F7; case SDL_SCANCODE_F8: return VK_F8; case SDL_SCANCODE_F9: return VK_F9;
    case SDL_SCANCODE_F10: return VK_F10; case SDL_SCANCODE_F11: return VK_F11; case SDL_SCANCODE_F12: return VK_F12;
    case SDL_SCANCODE_ESCAPE: return VK_ESCAPE;
    case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return VK_RETURN;
    case SDL_SCANCODE_BACKSPACE: return VK_BACK;
    case SDL_SCANCODE_TAB: return VK_TAB;
    case SDL_SCANCODE_SPACE: return VK_SPACE;
    case SDL_SCANCODE_LEFT: return VK_LEFT; case SDL_SCANCODE_RIGHT: return VK_RIGHT;
    case SDL_SCANCODE_UP: return VK_UP; case SDL_SCANCODE_DOWN: return VK_DOWN;
    case SDL_SCANCODE_HOME: return VK_HOME; case SDL_SCANCODE_END: return VK_END;
    case SDL_SCANCODE_PAGEUP: return VK_PRIOR; case SDL_SCANCODE_PAGEDOWN: return VK_NEXT;
    case SDL_SCANCODE_INSERT: return VK_INSERT; case SDL_SCANCODE_DELETE: return VK_DELETE;
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return VK_CONTROL;
    case SDL_SCANCODE_LSHIFT: case SDL_SCANCODE_RSHIFT: return VK_SHIFT;
    case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return VK_MENU;
    case SDL_SCANCODE_LGUI: case SDL_SCANCODE_RGUI: return VK_LWIN;
    case SDL_SCANCODE_NUMLOCKCLEAR: return VK_NUMLOCK;
    case SDL_SCANCODE_SCROLLLOCK: return VK_SCROLL;
    case SDL_SCANCODE_CAPSLOCK: return VK_CAPITAL;
    case SDL_SCANCODE_PRINTSCREEN: return VK_SNAPSHOT;
    case SDL_SCANCODE_PAUSE: return VK_PAUSE;
    case SDL_SCANCODE_MENU: case SDL_SCANCODE_APPLICATION: return VK_APPS;
    case SDL_SCANCODE_KP_0: return VK_NUMPAD0; case SDL_SCANCODE_KP_1: return VK_NUMPAD1;
    case SDL_SCANCODE_KP_2: return VK_NUMPAD2; case SDL_SCANCODE_KP_3: return VK_NUMPAD3;
    case SDL_SCANCODE_KP_4: return VK_NUMPAD4; case SDL_SCANCODE_KP_5: return VK_NUMPAD5;
    case SDL_SCANCODE_KP_6: return VK_NUMPAD6; case SDL_SCANCODE_KP_7: return VK_NUMPAD7;
    case SDL_SCANCODE_KP_8: return VK_NUMPAD8; case SDL_SCANCODE_KP_9: return VK_NUMPAD9;
    case SDL_SCANCODE_KP_PLUS: return VK_ADD; case SDL_SCANCODE_KP_MINUS: return VK_SUBTRACT;
    case SDL_SCANCODE_KP_MULTIPLY: return VK_MULTIPLY; case SDL_SCANCODE_KP_DIVIDE: return VK_DIVIDE;
    case SDL_SCANCODE_KP_DECIMAL: return VK_DECIMAL;
    case SDL_SCANCODE_COMMA: return VK_OEM_COMMA; case SDL_SCANCODE_PERIOD: return VK_OEM_PERIOD;
    case SDL_SCANCODE_MINUS: return VK_OEM_MINUS; case SDL_SCANCODE_EQUALS: return VK_OEM_PLUS;
    case SDL_SCANCODE_SEMICOLON: return VK_OEM_1; case SDL_SCANCODE_SLASH: return VK_OEM_2;
    case SDL_SCANCODE_GRAVE: return VK_OEM_3;
    case SDL_SCANCODE_LEFTBRACKET: return VK_OEM_4; case SDL_SCANCODE_RIGHTBRACKET: return VK_OEM_6;
    case SDL_SCANCODE_BACKSLASH: return VK_OEM_5; case SDL_SCANCODE_NONUSBACKSLASH: return VK_OEM_5;
    case SDL_SCANCODE_INTERNATIONAL1: case SDL_SCANCODE_INTERNATIONAL2: case SDL_SCANCODE_INTERNATIONAL3:
    case SDL_SCANCODE_INTERNATIONAL4: case SDL_SCANCODE_INTERNATIONAL5: case SDL_SCANCODE_INTERNATIONAL6:
    case SDL_SCANCODE_INTERNATIONAL7: case SDL_SCANCODE_INTERNATIONAL8: case SDL_SCANCODE_INTERNATIONAL9:
        return VK_OEM_102;
    default: return 0;
    }
}
inline HWND explorerEventWindow(const SDL_Event& e) {
    HWND target = explorerTargetWindow();
    if (target) return target;
    return nullptr;
}
inline void explorerEnqueue(MSG msg, HWND hwnd) {
    msg.hwnd = hwnd ? hwnd : explorerTargetWindow();
    msg.time = DWORD(GetTickCount());
    explorerMessages().push_back(msg);
}
// Drain SDL's event queue, translating events into WM_* messages.
inline void explorerPumpMessages() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
            UINT vk = explorerScancodeToVk(e.key.scancode);
            if (!vk) continue;
            explorerKeyState()[vk] = (e.type == SDL_EVENT_KEY_DOWN);
            MSG m{};
            m.message = e.type == SDL_EVENT_KEY_DOWN ? WM_KEYDOWN : WM_KEYUP;
            m.wParam = vk;
            m.lParam = 1 | (e.key.repeat ? (1u << 30) : 0);   // repeat count; previous-state bit
            explorerEnqueue(m, explorerEventWindow(e));
            break;
        }
        case SDL_EVENT_TEXT_INPUT: {
            const char* text = e.text.text;
            const char* p = text;
            const char* end = text + std::strlen(text);
            while (p < end) {
                unsigned int cp = explorerDecodeUtf8(p, end);
                MSG m{};
                m.message = WM_CHAR;
                m.wParam = cp;
                m.lParam = 1;
                explorerEnqueue(m, explorerEventWindow(e));
            }
            break;
        }
        case SDL_EVENT_MOUSE_MOTION: {
            MSG m{};
            m.message = WM_MOUSEMOVE;
            m.wParam = explorerMouseButtons();
            m.lParam = MAKELPARAM(int(e.motion.x), int(e.motion.y));
            explorerEnqueue(m, explorerEventWindow(e));
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            unsigned bit = e.button.button == SDL_BUTTON_LEFT ? MK_LBUTTON
                          : e.button.button == SDL_BUTTON_RIGHT ? MK_RBUTTON
                          : e.button.button == SDL_BUTTON_MIDDLE ? MK_MBUTTON
                          : e.button.button == SDL_BUTTON_X1 ? MK_XBUTTON1 : MK_XBUTTON2;
            if (e.button.down) explorerMouseButtons() |= bit; else explorerMouseButtons() &= ~bit;
            MSG m{};
            switch (e.button.button) {
            case SDL_BUTTON_LEFT: m.message = e.button.down ? WM_LBUTTONDOWN : WM_LBUTTONUP; break;
            case SDL_BUTTON_RIGHT: m.message = e.button.down ? WM_RBUTTONDOWN : WM_RBUTTONUP; break;
            case SDL_BUTTON_MIDDLE: m.message = e.button.down ? WM_MBUTTONDOWN : WM_MBUTTONUP; break;
            case SDL_BUTTON_X1: m.message = e.button.down ? WM_XBUTTONDOWN : WM_XBUTTONUP; m.wParam = MAKELONG(XBUTTON1, 0); break;
            default: m.message = e.button.down ? WM_XBUTTONDOWN : WM_XBUTTONUP; m.wParam = MAKELONG(XBUTTON2, 0); break;
            }
            m.lParam = MAKELPARAM(int(e.button.x), int(e.button.y));
            explorerEnqueue(m, explorerEventWindow(e));
            break;
        }
        case SDL_EVENT_MOUSE_WHEEL: {
            int delta = int(e.wheel.y) * WHEEL_DELTA;
            if (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) delta = -delta;
            MSG m{};
            m.message = WM_MOUSEWHEEL;
            m.wParam = MAKELPARAM(0, (SHORT)delta);
            m.lParam = MAKELPARAM(int(e.wheel.mouse_x), int(e.wheel.mouse_y));
            explorerEnqueue(m, explorerEventWindow(e));
            break;
        }
        case SDL_EVENT_WINDOW_RESIZED: {
            MSG m{};
            m.message = WM_SIZE;
            m.wParam = SIZE_RESTORED;
            m.lParam = MAKELPARAM(e.window.data1, e.window.data2);
            explorerEnqueue(m, (HWND)SDL_GetWindowFromID(e.window.windowID));
            break;
        }
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
            MSG m{};
            m.message = WM_CLOSE;
            explorerEnqueue(m, (HWND)SDL_GetWindowFromID(e.window.windowID));
            break;
        }
        case SDL_EVENT_QUIT: {
            MSG m{};
            m.message = WM_QUIT;
            m.wParam = 0;
            explorerEnqueue(m, explorerTargetWindow());
            break;
        }
        default:
            break;
        }
    }
}

inline ATOM RegisterClassW(const WNDCLASSW* wc) {
    if (!wc || !wc->lpszClassName || !wc->lpfnWndProc) return 0;
    explorerClasses()[std::wstring(wc->lpszClassName)] = *wc;
    return ATOM(1);
}
inline HWND CreateWindowW(LPCWSTR className, LPCWSTR title, DWORD style, int x, int y, int width, int height, HWND, HMENU, HINSTANCE, LPVOID) {
    explorerSdlInit();
    auto it = explorerClasses().find(std::wstring(className));
    if (it == explorerClasses().end()) return nullptr;
    Uint32 flags = 0;
    if (style & WS_MAXIMIZE) flags |= SDL_WINDOW_MAXIMIZED;
    if (style & WS_MINIMIZE) flags |= SDL_WINDOW_MINIMIZED;
    if (style & WS_THICKFRAME) flags |= SDL_WINDOW_RESIZABLE;
    int posX = x < 0 ? SDL_WINDOWPOS_CENTERED : x;
    int posY = y < 0 ? SDL_WINDOWPOS_CENTERED : y;
    int pxWidth = width <= 0 ? 1280 : width;
    int pxHeight = height <= 0 ? 800 : height;
    SDL_Window* win = SDL_CreateWindow(explorerUtf8Of(title).c_str(), pxWidth, pxHeight, flags);
    if (!win) { SetLastError(ERROR_ALREADY_EXISTS); return nullptr; }
    // SDL3 windows are shown by default; hide immediately if the app did not pass WS_VISIBLE.
    if (!(style & WS_VISIBLE)) SDL_HideWindow(win);
    SDL_StartTextInput(win);
    ExplorerWindow info;
    info.wc = it->second;
    info.title = std::wstring(title);
    info.style = style;
    info.visible = (style & WS_VISIBLE) != 0;
    explorerWindows()[win] = info;
    explorerTargetWindow() = win;
    return win;
}
// The native window handle bgfx's Vulkan backend needs on Linux. The SDL3 window is
// a wrapper: bgfx wants the real surface plus its display. A Wayland window exposes a
// wl_surface/wl_display pair, an X11 window an X11 Window/Display. When neither is
// present (valid=false) the caller keeps the bare handle and falls back to software.
struct ExplorerNativeHandle {
    bool valid = false;
    bool wayland = false;   // true: nwh/ndt are a wl_surface*/wl_display*
    void* nwh = nullptr;    // native surface (wl_surface*, or an X11 Window)
    void* ndt = nullptr;    // native display (wl_display*, or a Display*)
};
inline ExplorerNativeHandle explorerNativeHandle(HWND hwnd) {
    ExplorerNativeHandle h;
    if (!hwnd) return h;
    SDL_PropertiesID props = SDL_GetWindowProperties(hwnd);
    if (!props) return h;
    void* surface = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
    void* display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
    if (surface && display) { h.valid = true; h.wayland = true; h.nwh = surface; h.ndt = display; return h; }
    void* x11display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
    Sint64 x11window = SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    if (x11display && x11window != 0) { h.valid = true; h.wayland = false; h.nwh = (void*)uintptr_t(x11window); h.ndt = x11display; return h; }
    return h;
}
inline BOOL DestroyWindow(HWND hwnd) {
    auto& windows = explorerWindows();
    auto it = windows.find(hwnd);
    if (it == windows.end()) return FALSE;
    auto& dcs = explorerWindowDCs();
    auto dcIt = dcs.find(hwnd);
    if (dcIt != dcs.end()) { delete static_cast<ExplorerGdiDC*>(dcIt->second); dcs.erase(dcIt); }
    windows.erase(it);
    if (explorerTargetWindow() == hwnd) explorerTargetWindow() = nullptr;
    SDL_DestroyWindow(hwnd);
    return TRUE;
}
inline void PostQuitMessage(int code) {
    MSG m{};
    m.message = WM_QUIT;
    m.wParam = DWORD(code);
    explorerMessages().push_back(m);
}
inline BOOL PeekMessageW(LPMSG msg, HWND, UINT, UINT, UINT remove) {
    explorerPumpMessages();
    if (explorerMessages().empty()) return FALSE;
    if (msg) *msg = explorerMessages().front();
    if (remove) explorerMessages().pop_front();
    return TRUE;
}
// WM_CHAR is produced directly by the event pump (from SDL text input), so
// TranslateMessage has nothing left to synthesise.
inline void TranslateMessage(const MSG*) {}
inline LRESULT DispatchMessageW(const MSG* msg) {
    if (!msg) return 0;
    auto it = explorerWindows().find(msg->hwnd);
    if (it == explorerWindows().end() || !it->second.wc.lpfnWndProc) return 0;
    return it->second.wc.lpfnWndProc(msg->hwnd, msg->message, msg->wParam, msg->lParam);
}
inline LRESULT SendMessageW(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto it = explorerWindows().find(hwnd);
    if (it == explorerWindows().end() || !it->second.wc.lpfnWndProc) return 0;
    return it->second.wc.lpfnWndProc(hwnd, message, wParam, lParam);
}
inline BOOL PostMessageW(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    MSG m{};
    m.hwnd = hwnd; m.message = message; m.wParam = wParam; m.lParam = lParam;
    explorerMessages().push_back(m);
    return TRUE;
}
inline LRESULT DefWindowProcW(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        if (mmi) {
            mmi->ptMaxSize = POINT{8192, 8192};
            mmi->ptMaxTrackSize = POINT{8192, 8192};
            mmi->ptMinTrackSize = POINT{100, 100};
        }
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;   // the game paints every pixel itself
    case WM_NCPAINT:
        return 0;
    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;
    default:
        return 0;
    }
}

// ----- window geometry and state -----
inline BOOL ShowWindow(HWND hwnd, int cmd) {
    auto it = explorerWindows().find(hwnd);
    if (it == explorerWindows().end()) return FALSE;
    bool minimize = cmd == SW_SHOWMINIMIZED || cmd == SW_MINIMIZE || cmd == SW_FORCEMINIMIZE;
    bool maximize = cmd == SW_SHOWMAXIMIZED || cmd == SW_MAXIMIZE;
    bool hide = cmd == SW_HIDE;
    if (hide) { SDL_HideWindow(hwnd); it->second.visible = false; return TRUE; }
    if (minimize) { SDL_MinimizeWindow(hwnd); it->second.visible = false; return TRUE; }
    if (maximize) { SDL_MaximizeWindow(hwnd); SDL_RaiseWindow(hwnd); it->second.visible = true; return TRUE; }
    if (cmd == SW_RESTORE) { SDL_RestoreWindow(hwnd); SDL_RaiseWindow(hwnd); it->second.visible = true; return TRUE; }
    SDL_ShowWindow(hwnd);
    SDL_RaiseWindow(hwnd);
    it->second.visible = true;
    return TRUE;
}
inline BOOL GetClientRect(HWND hwnd, LPRECT rect) {
    if (!rect) return FALSE;
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(hwnd, &w, &h);
    rect->left = 0; rect->top = 0; rect->right = w > 0 ? w : 1; rect->bottom = h > 0 ? h : 1;
    return TRUE;
}
inline BOOL GetWindowRect(HWND hwnd, LPRECT rect) {
    if (!rect) return FALSE;
    int x = 0, y = 0, w = 0, h = 0;
    SDL_GetWindowPosition(hwnd, &x, &y);
    SDL_GetWindowSizeInPixels(hwnd, &w, &h);
    rect->left = x; rect->top = y; rect->right = x + w; rect->bottom = y + h;
    return TRUE;
}
inline BOOL ClientToScreen(HWND hwnd, POINT* point) {
    if (!point) return FALSE;
    int x = 0, y = 0;
    SDL_GetWindowPosition(hwnd, &x, &y);
    point->x += LONG(x);
    point->y += LONG(y);
    return TRUE;
}
inline BOOL SetWindowPos(HWND hwnd, HWND, int x, int y, int cx, int cy, UINT flags) {
    // The game's fullscreen and borderless fullscreen are a WS_POPUP window covering the
    // monitor. On Wayland the compositor owns a window's size and position, so a borderless
    // window is asked for as real fullscreen through SDL instead.
    auto it = explorerWindows().find(hwnd);
    if (it != explorerWindows().end() && (it->second.style & WS_POPUP) != 0) {
        SDL_SetWindowFullscreen(hwnd, true);
        return TRUE;
    }
    SDL_SetWindowFullscreen(hwnd, false);
    if (!(flags & SWP_NOMOVE)) SDL_SetWindowPosition(hwnd, x, y);
    if (!(flags & SWP_NOSIZE)) SDL_SetWindowSize(hwnd, cx > 0 ? cx : 1, cy > 0 ? cy : 1);
    return TRUE;
}
inline LONG_PTR GetWindowLongPtrW(HWND hwnd, int index) {
    auto it = explorerWindows().find(hwnd);
    if (it == explorerWindows().end()) return 0;
    if (index == GWL_STYLE) return it->second.style;
    if (index == GWL_EXSTYLE) return it->second.exStyle;
    return 0;
}
inline LONG_PTR SetWindowLongPtrW(HWND hwnd, int index, LONG_PTR value) {
    auto it = explorerWindows().find(hwnd);
    if (it == explorerWindows().end()) return 0;
    LONG_PTR old = 0;
    if (index == GWL_STYLE) { old = it->second.style; it->second.style = DWORD(value); }
    if (index == GWL_EXSTYLE) { old = it->second.exStyle; it->second.exStyle = DWORD(value); }
    return old;
}
// SDL_CreateWindow's size is already the client/content size on Linux, so the
// rect is returned unchanged (the Win32 non-client expansion does not apply).
inline BOOL AdjustWindowRect(LPRECT, DWORD, BOOL) { return TRUE; }
inline BOOL IsWindowVisible(HWND hwnd) {
    auto it = explorerWindows().find(hwnd);
    return it != explorerWindows().end() && it->second.visible;
}
inline BOOL IsIconic(HWND) { return FALSE; }
inline BOOL SetForegroundWindow(HWND hwnd) { SDL_RaiseWindow(hwnd); return TRUE; }
inline HWND GetForegroundWindow() { return explorerTargetWindow(); }
inline BOOL SetWindowTextW(HWND hwnd, LPCWSTR text) {
    SDL_SetWindowTitle(hwnd, explorerUtf8Of(text).c_str());
    auto it = explorerWindows().find(hwnd);
    if (it != explorerWindows().end()) it->second.title = text ? std::wstring(text) : std::wstring();
    return TRUE;
}
inline int GetSystemMetrics(int index) {
    int count = 0;
    auto* displays = SDL_GetDisplays(&count);
    if (count > 0 && displays) {
        SDL_Rect rect{};
        SDL_GetDisplayBounds(displays[0], &rect);
        int x = rect.x, y = rect.y, w = rect.w, h = rect.h;
        SDL_free(displays);
        if (index == SM_CXSCREEN) return w;
        if (index == SM_CYSCREEN) return h;
    }
    return 0;
}

// ----- window device contexts and presentation -----
inline HDC explorerEnsureWindowDC(HWND hwnd) {
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(hwnd, &w, &h);
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    auto& dcs = explorerWindowDCs();
    auto it = dcs.find(hwnd);
    if (it == dcs.end()) {
        auto* dc = new ExplorerGdiDC;
        dc->own.assign(size_t(w) * size_t(h), 0xFF000000u);
        dc->pixels = dc->own.data();
        dc->width = w; dc->height = h;
        dc->windowBacked = true; dc->window = hwnd; dc->dirty = false;
        dcs[hwnd] = dc;
        return dc;
    }
    auto* dc = static_cast<ExplorerGdiDC*>(it->second);
    if (dc->width != w || dc->height != h) {
        dc->own.assign(size_t(w) * size_t(h), 0xFF000000u);
        dc->pixels = dc->own.data();
        dc->width = w; dc->height = h;
        dc->dirty = false;
    }
    return it->second;
}
inline HDC BeginPaint(HWND hwnd, PAINTSTRUCT* ps) {
    explorerSdlInit();
    HDC dc = explorerEnsureWindowDC(hwnd);
    auto* dcd = static_cast<ExplorerGdiDC*>(dc);
    dcd->dirty = false;
    if (ps) {
        ps->hdc = dc; ps->fErase = FALSE;
        ps->rcPaint = RECT{0, 0, dcd->width, dcd->height};
        ps->fRestore = FALSE; ps->fIncUpdate = FALSE;
        std::memset(ps->rgbReserved, 0, sizeof ps->rgbReserved);
    }
    return dc;
}
inline BOOL EndPaint(HWND hwnd, const PAINTSTRUCT*) {
    auto it = explorerWindowDCs().find(hwnd);
    if (it == explorerWindowDCs().end()) return TRUE;
    auto* dc = static_cast<ExplorerGdiDC*>(it->second);
    if (!dc || !dc->dirty) return TRUE;   // the bgfx path never draws to the window DC
    SDL_Surface* surface = SDL_GetWindowSurface(hwnd);
    if (surface && surface->pixels && SDL_LockSurface(surface)) {
        int copyW = std::min(dc->width, surface->w), copyH = std::min(dc->height, surface->h);
        unsigned char* base = static_cast<unsigned char*>(surface->pixels);
        for (int y = 0; y < copyH; ++y) {
            uint32_t* dest = reinterpret_cast<uint32_t*>(base + size_t(surface->pitch) * size_t(y));
            std::memcpy(dest, dc->pixels + size_t(y) * size_t(dc->width), size_t(copyW) * 4);
        }
        SDL_UnlockSurface(surface);
        // Reflect the copied frame on the window: SDL does not present the surface
        // on unlock, so without this the software renderer's window stays black.
        SDL_UpdateWindowSurface(hwnd);
    }
    dc->dirty = false;
    return TRUE;
}
inline HDC GetDC(HWND hwnd) {
    explorerSdlInit();
    if (hwnd) return explorerEnsureWindowDC(hwnd);
    // Desktop DC (screenshots/previews): a throwaway. The game only feeds it to
    // CreateCompatibleDC / CreateCompatibleBitmap, which ignore it on Linux.
    auto* dc = new ExplorerGdiDC;
    dc->width = 1; dc->height = 1;
    dc->own.assign(1, 0);
    dc->pixels = dc->own.data();
    return dc;
}
inline int ReleaseDC(HWND hwnd, HDC dc) {
    auto* dcd = static_cast<ExplorerGdiDC*>(dc);
    if (!dcd) return 0;
    if (!hwnd) { delete dcd; return 1; }   // desktop DC: free it
    return 1;                               // window DC: pooled
}
inline BOOL InvalidateRect(HWND hwnd, const RECT*, BOOL) {
    auto it = explorerWindows().find(hwnd);
    if (it != explorerWindows().end()) it->second.dirty = true;
    return TRUE;
}
inline BOOL UpdateWindow(HWND hwnd) {
    // Dispatch WM_PAINT synchronously - this is where the game renders each frame.
    auto it = explorerWindows().find(hwnd);
    if (it == explorerWindows().end() || !it->second.wc.lpfnWndProc) return FALSE;
    it->second.wc.lpfnWndProc(hwnd, WM_PAINT, 0, 0);
    it->second.dirty = false;
    return TRUE;
}

// ----- input state, cursor, icon -----
// Keyboard naming: there is no layout or scan-code table here, so MapVirtualKeyW
// passes the code through and GetKeyNameTextW reports no name; the game falls
// back to showing the raw virtual-key code.
#define MAPVK_VK_TO_VSC 0
#define MAPVK_VSC_TO_VK 1
#define MAPVK_VK_TO_CHAR 2
#define MAPVK_VSC_TO_VK_EX 3
inline UINT MapVirtualKeyW(UINT code, UINT) { return code; }
inline int GetKeyNameTextW(LONG, wchar_t* text, int count) {
    if (text && count > 0) text[0] = wchar_t(0);
    return 0;
}
inline SHORT GetAsyncKeyState(int virtualKey) {
    if (virtualKey < 0 || virtualKey >= 256) return 0;
    return explorerKeyState()[size_t(virtualKey)] ? SHORT(0x8000) : SHORT(0);
}
inline BOOL SetCapture(HWND) { return TRUE; }   // SDL delivers mouse events regardless
inline BOOL ReleaseCapture() { return TRUE; }
inline BOOL ClipCursor(const RECT*) { return TRUE; }
inline int ShowCursor(BOOL show) { return show ? 1 : -1; }
inline HCURSOR SetCursor(HCURSOR) { return nullptr; }
inline HCURSOR LoadCursor(HINSTANCE, LPCSTR) { return reinterpret_cast<HCURSOR>(1); }
inline HICON LoadIconW(HINSTANCE, LPCWSTR) { return reinterpret_cast<HICON>(1); }
inline HICON LoadIconA(HINSTANCE, LPCSTR) { return reinterpret_cast<HICON>(1); }

// ----- display mode / raw input: not ported -----
// The Linux port does not switch display modes (SDL/X11 own fullscreen); the
// game's borderless path still works, exclusive fullscreen is a no-op.
inline LONG ChangeDisplaySettingsExW(LPCWSTR, const DEVMODEW*, HDC, DWORD, void*) { return DISP_CHANGE_SUCCESSFUL; }
inline LONG ChangeDisplaySettingsW(const DEVMODEW*, DWORD) { return DISP_CHANGE_SUCCESSFUL; }
// Raw input: SDL supplies the mouse and keyboard, so the game's WM_INPUT path
// never fires here. Accepting the registration keeps CreateWindow succeeding (the
// game bails out of WM_CREATE when registration fails), and GetRawInputData
// reports "no data" without erroring.
typedef struct _RAWINPUTHEADER { DWORD dwType; DWORD dwSize; HANDLE hDevice; WPARAM wParam; } RAWINPUTHEADER;
typedef struct _MOUSERAWINPUT { USHORT usFlags; ULONG ulMouseButtons; LONG lLastX; LONG lLastY; } MOUSERAWINPUT;
typedef struct _KEYBOARDRAWINPUT { USHORT makeCode:1; USHORT reserved:15; } KEYBOARDRAWINPUT;
typedef struct _HIDRAWINPUT { ULONG dwSize; WORD vendorCode; BYTE reportType; } HIDRAWINPUT;
typedef struct _RAWINPUT { RAWINPUTHEADER header; union { MOUSERAWINPUT mouse; KEYBOARDRAWINPUT keyboard; HIDRAWINPUT hid; } data; } RAWINPUT;
typedef RAWINPUT* HRAWINPUT;
typedef struct _RAWINPUTDEVICE { USHORT usUsagePage; USHORT usUsage; DWORD dwFlags; HWND hwndTarget; } RAWINPUTDEVICE;
#define RIM_TYPEMOUSE 0
#define RIM_TYPEKEYBOARD 1
#define RIM_TYPEHID 2
#define RID_INPUT 0x10000003
#define RID_HEADER 0x10000005
#define MOUSE_MOVE_RELATIVE 0x00
#define MOUSE_MOVE_ABSOLUTE 0x01
inline BOOL RegisterRawInputDevices(const void*, unsigned, unsigned) { return TRUE; }   // SDL supplies input
inline UINT GetRawInputData(HANDLE, UINT, void*, UINT*, UINT) { return 0; }

// ===================================================================
// 8. File I/O (CreateFileW maps onto open(2); handles wrap the descriptor)
// ===================================================================
struct ExplorerFile { int fd = -1; };
inline HANDLE CreateFileW(LPCWSTR path, DWORD access, DWORD, void*, DWORD creation, DWORD, HANDLE) {
    std::string utf8 = explorerUtf8Of(path);
    int flags = O_CLOEXEC;
    if ((access & GENERIC_WRITE) && (access & GENERIC_READ)) flags |= O_RDWR;
    else if (access & GENERIC_WRITE) flags |= O_WRONLY;
    else flags |= O_RDONLY;
    if (access & FILE_APPEND_DATA) flags |= O_APPEND;
    if (creation == CREATE_NEW) flags |= O_CREAT | O_EXCL;
    else if (creation == CREATE_ALWAYS) flags |= O_CREAT | O_TRUNC;
    else if (creation == OPEN_ALWAYS) flags |= O_CREAT;
    else if (creation == TRUNCATE_EXISTING) flags |= O_TRUNC;
    int fd = ::open(utf8.c_str(), flags, 0666);
    if (fd < 0) { SetLastError(ERROR_FILE_NOT_FOUND); return INVALID_HANDLE_VALUE; }
    auto* file = new ExplorerFile{fd};
    explorerRegisterHandle(file, [](HANDLE h) {
        auto* f = static_cast<ExplorerFile*>(h);
        if (f->fd >= 0) ::close(f->fd);
        delete f;
    });
    return file;
}
inline HANDLE CreateFileA(LPCSTR path, DWORD access, DWORD, void*, DWORD creation, DWORD, HANDLE) {
    return CreateFileW(explorerWideOf(path).c_str(), access, 0, nullptr, creation, 0, nullptr);
}
inline BOOL ReadFile(HANDLE h, void* buffer, DWORD count, DWORD* read, void*) {
    auto* f = static_cast<ExplorerFile*>(h);
    if (!f || f->fd < 0) return FALSE;
    ssize_t n = ::read(f->fd, buffer, count);
    if (n < 0) { SetLastError(ERROR_NO_DATA); return FALSE; }
    if (read) *read = DWORD(n);
    return TRUE;
}
inline BOOL WriteFile(HANDLE h, const void* buffer, DWORD count, DWORD* written, void*) {
    auto* f = static_cast<ExplorerFile*>(h);
    if (!f || f->fd < 0) return FALSE;
    ssize_t n = ::write(f->fd, buffer, count);
    if (n < 0) { SetLastError(ERROR_NO_DATA); return FALSE; }
    if (written) *written = DWORD(n);
    return TRUE;
}
inline BOOL FlushFileBuffers(HANDLE h) {
    auto* f = static_cast<ExplorerFile*>(h);
    return f && f->fd >= 0 && ::fsync(f->fd) == 0;
}
inline BOOL GetFileSizeEx(HANDLE h, PLARGE_INTEGER size) {
    auto* f = static_cast<ExplorerFile*>(h);
    if (!f || f->fd < 0) return FALSE;
    struct stat st{};
    if (fstat(f->fd, &st) != 0) return FALSE;
    if (size) size->QuadPart = static_cast<LONGLONG>(st.st_size);
    return TRUE;
}
inline LONG SetFilePointer(HANDLE h, LONG distance, LONG* remote, DWORD method) {
    auto* f = static_cast<ExplorerFile*>(h);
    if (!f || f->fd < 0) return -1;
    int whence = method == 1 ? SEEK_SET : method == 2 ? SEEK_END : SEEK_CUR;
    off_t result = ::lseek(f->fd, distance, whence);
    if (remote) *remote = LONG(result >> 32);
    return LONG(result);
}
// The game passes std::filesystem::path::c_str(); on Linux that is the native
// (UTF-8) string, so no wide-to-narrow conversion is needed here.
inline BOOL MoveFileExW(const char* oldPath, const char* newPath, DWORD) {
    // rename(2) replaces an existing destination file, as MOVEFILE_REPLACE_EXISTING asks.
    if (::rename(oldPath, newPath) == 0) return TRUE;
    SetLastError(ERROR_FILE_NOT_FOUND);
    return FALSE;
}

// ===================================================================
// 9. Heap memory. GlobalAlloc prefixes a size header so GlobalSize works;
//    LocalAlloc is a plain malloc (CommandLineToArgvW's block frees with LocalFree).
// ===================================================================
inline HGLOBAL GlobalAlloc(UINT, SIZE_T size) {
    size_t* header = static_cast<size_t*>(std::malloc(sizeof(size_t) + size));
    if (!header) return nullptr;
    header[0] = size;
    return reinterpret_cast<HGLOBAL>(header + 1);
}
inline SIZE_T GlobalSize(HGLOBAL h) {
    if (!h) return 0;
    return *reinterpret_cast<size_t*>(reinterpret_cast<char*>(h) - sizeof(size_t));
}
inline LPVOID GlobalLock(HGLOBAL h) { return h; }
inline BOOL GlobalUnlock(HGLOBAL) { return TRUE; }
inline BOOL GlobalFree(HGLOBAL h) {
    if (!h) return TRUE;
    std::free(reinterpret_cast<void*>(reinterpret_cast<char*>(h) - sizeof(size_t)));
    return TRUE;
}
inline HLOCAL LocalAlloc(UINT, SIZE_T size) { return std::malloc(size); }
inline LPVOID LocalLock(HLOCAL h) { return h; }
inline BOOL LocalFree(HLOCAL h) { std::free(h); return TRUE; }

// ===================================================================
// 10. Clipboard over SDL (CF_UNICODETEXT only)
// ===================================================================
inline BOOL OpenClipboard(HWND) { return TRUE; }
inline BOOL CloseClipboard() { return TRUE; }
inline BOOL EmptyClipboard() { return TRUE; }
inline HANDLE SetClipboardData(UINT format, HANDLE hGlobal) {
    if (format != CF_UNICODETEXT || !hGlobal) return nullptr;
    const wchar_t* text = static_cast<const wchar_t*>(hGlobal);
    std::string utf8 = explorerUtf8Of(text, std::wcslen(text));
    if (!SDL_SetClipboardText(utf8.c_str())) return nullptr;
    return hGlobal;
}
inline HANDLE GetClipboardData(UINT format) {
    if (format != CF_UNICODETEXT) return nullptr;
    char* text = SDL_GetClipboardText();
    if (!text) return nullptr;
    std::wstring wide = explorerWideOf(text);
    SDL_free(text);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (wide.size() + 1) * sizeof(wchar_t));
    if (!memory) return nullptr;
    wchar_t* buffer = static_cast<wchar_t*>(memory);
    std::copy(wide.begin(), wide.end(), buffer);
    buffer[wide.size()] = wchar_t(0);
    return memory;
}

// ===================================================================
// 11. COM - not available on Linux. The MMDevice/WASAPI audio endpoint and
//     any COM object the game creates simply fail to initialise; the game
//     already treats "audio device could not start" as a non-fatal notice.
// ===================================================================
inline HRESULT CoInitializeEx(void*, DWORD) { return S_OK; }
inline void CoUninitialize() {}
#ifndef CLASS_E_CLASSNOTAVAILABLE
#define CLASS_E_CLASSNOTAVAILABLE 0x80040111
#endif
inline HRESULT CoCreateInstance(const GUID*, void*, DWORD, const GUID*, void** out) {
    if (out) *out = nullptr;
    return CLASS_E_CLASSNOTAVAILABLE;
}
inline HRESULT CoCreateGuid(GUID* guid) {
    if (!guid) return E_POINTER;
    ULONGLONG seed = std::chrono::steady_clock::now().time_since_epoch().count()
                   ^ (ULONGLONG(GetCurrentProcessId()) << 32)
                   ^ reinterpret_cast<ULONGLONG>(guid);
    auto next = [&]() { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return DWORD(seed); };
    guid->Data1 = next();
    guid->Data2 = WORD(next());
    guid->Data3 = WORD(next());
    for (int i = 0; i < 8; ++i) guid->Data4[i] = BYTE(next());
    return S_OK;
}
inline int StringFromGUID2(const GUID* guid, LPWSTR buffer, int count) {
    if (!guid || !buffer || count < 39) return 0;
    auto hex = [](unsigned v, int digits) {
        static const char d[] = "0123456789ABCDEF";
        std::wstring out;
        for (int i = digits - 1; i >= 0; --i) out += wchar_t(d[(v >> (i * 4)) & 0xF]);
        return out;
    };
    std::wstring s = L"{";
    s += hex(guid->Data1, 8); s += L"-";
    s += hex(guid->Data2, 4); s += L"-";
    s += hex(guid->Data3, 4); s += L"-";
    s += hex((guid->Data4[0] << 8) | guid->Data4[1], 4); s += L"-";
    for (int i = 2; i < 8; ++i) s += hex(guid->Data4[i], 2);
    s += L"}";
    int n = int(std::min(s.size(), size_t(count - 1)));
    std::copy_n(s.begin(), n, buffer);
    buffer[n] = wchar_t(0);
    return n;
}

// ===================================================================
// 12. Documented stubs - subsystems with no Linux equivalent yet.
//     Each compiles but reports "unavailable"; the guarding files
//     (ExplorerCoop.cpp, ExplorerAudio.cpp, ExplorerHdTextures.h,
//     ExplorerDiagnostics.h) handle the failure and keep the game running.
// ===================================================================
// Co-op transport (named pipes + the Windows C# helper): unavailable.
inline HANDLE CreateNamedPipeW(LPCWSTR, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, void*) { return INVALID_HANDLE_VALUE; }
inline HANDLE CreateNamedPipeA(LPCSTR, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, void*) { return INVALID_HANDLE_VALUE; }
inline BOOL ConnectNamedPipe(HANDLE, void*) { return FALSE; }
inline BOOL DisconnectNamedPipe(HANDLE) { return FALSE; }
inline BOOL PeekNamedPipe(HANDLE, void*, DWORD, DWORD*, DWORD*, DWORD*) { return FALSE; }
inline BOOL GetNamedPipeClientProcessId(HANDLE, ULONG_PTR*) { return FALSE; }
// Launching the C# co-op helper / external tools: unavailable. The game asks for
// STARTUPINFOW/PROCESS_INFORMATION and the priority flags around it, so those
// names and constants exist here even though the spawn itself fails.
typedef struct _STARTUPINFOW {
    DWORD cb;
    LPWSTR lpReserved, lpDesktop, lpTitle;
    DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags;
    WORD wShowWindow;
    USHORT cbReserved2;
    BYTE* lpReserved2;
    HANDLE hStdInput, hStdOutput, hStdError;
} STARTUPINFOW;
typedef struct _PROCESS_INFORMATION {
    HANDLE hProcess, hThread;
    DWORD dwProcessId, dwThreadId;
} PROCESS_INFORMATION;
#define CREATE_NO_WINDOW 0x08000000
#define BELOW_NORMAL_PRIORITY_CLASS 0x00004000
#define ABOVE_NORMAL_PRIORITY_CLASS 0x00008000
#define HIGH_PRIORITY_CLASS 0x00000080
inline BOOL CreateProcessW(LPCWSTR, LPWSTR, void*, void*, BOOL, DWORD, void*, LPCWSTR, void*, void*) { return FALSE; }
inline BOOL CreateProcessA(LPCSTR, LPSTR, void*, void*, BOOL, DWORD, void*, LPCSTR, void*, void*) { return FALSE; }
inline BOOL TerminateProcess(HANDLE, UINT) { return FALSE; }
inline BOOL GetExitCodeProcess(HANDLE, DWORD*) { return FALSE; }
// ShellExecuteW (opening folders / URLs): no Shell API here; xdg-open does the
// same job for folders. The path arrives as a native string (the game passes
// std::filesystem::path::c_str()). Windows reports success as a value above 32,
// which is what the game checks for.
inline HINSTANCE ShellExecuteW(HWND, LPCWSTR, const char* file, LPCWSTR, LPCWSTR, int) {
    std::string quoted;
    for (const char c : std::string(file)) { if (c == '\'') quoted += "'\\''"; else quoted += c; }
    const int rc = std::system(("xdg-open '" + quoted + "' >/dev/null 2>&1").c_str());
    return rc == 0 ? reinterpret_cast<HINSTANCE>(uintptr_t(42)) : reinterpret_cast<HINSTANCE>(uintptr_t(31));
}
inline HINSTANCE ShellExecuteA(HWND, LPCSTR, LPCSTR, LPCSTR, LPCSTR, int) { return nullptr; }
// Crash message box: surfaced on stderr (the session log already has the detail).
inline int MessageBoxA(HWND, LPCSTR text, LPCSTR caption, UINT) {
    std::fprintf(stderr, "%s\n%s\n", caption ? caption : "", text ? text : "");
    return IDOK;
}
inline int MessageBoxW(HWND, LPCWSTR text, LPCWSTR caption, UINT) {
    std::fprintf(stderr, "%s\n%s\n", caption ? explorerUtf8Of(caption).c_str() : "", text ? explorerUtf8Of(text).c_str() : "");
    return IDOK;
}
// Security descriptors (co-op pipe ACLs) and MM thread characteristics: unavailable.
inline BOOL ConvertStringSecurityDescriptorToSecurityDescriptorW(LPCWSTR, DWORD, void**, void*) { return FALSE; }
inline void RevertSecurityDescriptor(void*) {}
inline HANDLE AvSetMmThreadCharacteristicsW(LPCWSTR, DWORD*) { return nullptr; }
inline BOOL AvRevertMmThreadCharacteristics(HANDLE) { return FALSE; }

// ===================================================================
// 13. RECT helpers (macros in Win32; inline here)
// ===================================================================
inline BOOL EqualRect(const RECT* a, const RECT* b) {
    return a && b && a->left == b->left && a->top == b->top && a->right == b->right && a->bottom == b->bottom;
}
inline BOOL IsRectEmpty(const RECT* r) { return r->left >= r->right || r->top >= r->bottom; }
inline void InflateRect(LPRECT r, LONG dx, LONG dy) { r->left -= dx; r->right += dx; r->top -= dy; r->bottom += dy; }
inline void OffsetRect(LPRECT r, LONG dx, LONG dy) { r->left += dx; r->right += dx; r->top += dy; r->bottom += dy; }
inline BOOL PtInRect(const RECT* r, POINT p) { return p.x >= r->left && p.x < r->right && p.y >= r->top && p.y < r->bottom; }

#endif // !defined(_WIN32)