#pragma once
#define NOMINMAX
// <windows.h> resolves to the Win32 compat shim on Linux, which provides RECT and
// GetSystemMetrics; SDL3 is added there for display enumeration.
#include <windows.h>
#if !defined(_WIN32)
#include <SDL3/SDL.h>
#include <cstdio>
#endif
#include <algorithm>
#include <string>
#include <vector>
struct ExplorerMonitor {std::string id;std::wstring label;RECT area{},work{};bool primary=false;unsigned dpi=96;std::wstring device;};
#if defined(_WIN32)
inline BOOL CALLBACK explorerMonitorCallback(HMONITOR monitor,HDC,LPRECT,LPARAM user){MONITORINFOEXW info{};info.cbSize=sizeof(info);if(!GetMonitorInfoW(monitor,&info))return TRUE;if(info.rcMonitor.right<=info.rcMonitor.left||info.rcMonitor.bottom<=info.rcMonitor.top)return TRUE;DISPLAY_DEVICEW device{};device.cb=sizeof(device);std::wstring identity=info.szDevice,friendly; if(EnumDisplayDevicesW(info.szDevice,0,&device,EDD_GET_DEVICE_INTERFACE_NAME)){if(device.DeviceID[0])identity=device.DeviceID;friendly=device.DeviceString;}ExplorerMonitor value;value.device=info.szDevice;value.id.assign(identity.begin(),identity.end());value.area=info.rcMonitor;value.work=info.rcWork;value.primary=(info.dwFlags&MONITORINFOF_PRIMARY)!=0;auto shcore=LoadLibraryExW(L"shcore.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(shcore){using ReadDpi=HRESULT(WINAPI*)(HMONITOR,int,UINT*,UINT*);auto readDpi=reinterpret_cast<ReadDpi>(GetProcAddress(shcore,"GetDpiForMonitor"));UINT x=96,y=96;if(readDpi&&SUCCEEDED(readDpi(monitor,0,&x,&y)))value.dpi=x;FreeLibrary(shcore);}value.label=(friendly.empty()?std::wstring(info.szDevice):friendly)+L" ("+std::to_wstring(info.rcMonitor.right-info.rcMonitor.left)+L" x "+std::to_wstring(info.rcMonitor.bottom-info.rcMonitor.top)+L")"+(value.primary?L" [Primary]":L"");static_cast<std::vector<ExplorerMonitor>*>(reinterpret_cast<void*>(user))->push_back(std::move(value));return TRUE;}
inline std::vector<ExplorerMonitor> explorerMonitors(){std::vector<ExplorerMonitor> result;EnumDisplayMonitors(nullptr,nullptr,explorerMonitorCallback,reinterpret_cast<LPARAM>(&result));std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){if(a.primary!=b.primary)return a.primary;return a.id<b.id;});if(result.empty()){ExplorerMonitor fallback;fallback.id="primary";fallback.label=L"Primary display";fallback.area={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};fallback.work=fallback.area;fallback.primary=true;result.push_back(fallback);}return result;}
#else
// Linux: enumerate displays through SDL3 (initialized by the compat window layer).
// SDL gives the bounds of each display; the first is treated as primary. Per-monitor
// DPI awareness and the friendly device name have no Linux equivalent here, so the
// DPI stays at 96 and the label is built from the display id and its size.
inline std::vector<ExplorerMonitor> explorerMonitors(){int count=0;auto* displays=SDL_GetDisplays(&count);std::vector<ExplorerMonitor> result;for(int i=0;i<count;++i){SDL_Rect bounds{};if(!SDL_GetDisplayBounds(displays[i],&bounds)||bounds.w<=0||bounds.h<=0)continue;ExplorerMonitor value;char id[40];std::snprintf(id,sizeof id,"display-%u",(unsigned)displays[i]);value.id=id;value.device=explorerWideOf(id);value.area={bounds.x,bounds.y,bounds.x+bounds.w,bounds.y+bounds.h};value.work=value.area;value.primary=(i==0);value.dpi=96;value.label=explorerWideOf(id)+L" ("+std::to_wstring(bounds.w)+L" x "+std::to_wstring(bounds.h)+L")"+(value.primary?L" [Primary]":L"");result.push_back(std::move(value));}SDL_free(displays);if(result.empty()){ExplorerMonitor fallback;fallback.id="primary";fallback.label=L"Primary display";fallback.area={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};fallback.work=fallback.area;fallback.primary=true;result.push_back(fallback);}std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){if(a.primary!=b.primary)return a.primary;return a.id<b.id;});return result;}
#endif
inline unsigned explorerMonitorIndex(const std::vector<ExplorerMonitor>& monitors,const std::string& id){for(unsigned i=0;i<monitors.size();++i)if(monitors[i].id==id)return i;for(unsigned i=0;i<monitors.size();++i)if(monitors[i].primary)return i;return 0;}
#if defined(_WIN32)
inline RECT explorerWindowBounds(const ExplorerMonitor& monitor,int width,int height,bool borderless){if(borderless)return monitor.area;RECT outer{0,0,width,height};using AdjustDpi=BOOL(WINAPI*)(LPRECT,DWORD,BOOL,DWORD,UINT);auto adjust=reinterpret_cast<AdjustDpi>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"AdjustWindowRectExForDpi"));if(adjust)adjust(&outer,WS_OVERLAPPEDWINDOW,FALSE,0,monitor.dpi);else AdjustWindowRect(&outer,WS_OVERLAPPEDWINDOW,FALSE);LONG w=std::min(outer.right-outer.left,monitor.work.right-monitor.work.left),h=std::min(outer.bottom-outer.top,monitor.work.bottom-monitor.work.top),x=monitor.work.left+(monitor.work.right-monitor.work.left-w)/2,y=monitor.work.top+(monitor.work.bottom-monitor.work.top-h)/2;return {x,y,x+w,y+h};}
#else
// Linux: the compat AdjustWindowRect is a no-op (an SDL window's size is its client
// size), so the window is simply centred in the display's work area. A display that reports no
// usable area (X11 under some compositors gives 0x0) gets the picture's own size, not a 0x0 rect.
inline RECT explorerWindowBounds(const ExplorerMonitor& monitor,int width,int height,bool borderless){if(borderless&&monitor.area.right>monitor.area.left&&monitor.area.bottom>monitor.area.top)return monitor.area;const LONG aw=monitor.work.right-monitor.work.left,ah=monitor.work.bottom-monitor.work.top;if(aw<=0||ah<=0)return {monitor.work.left,monitor.work.top,width,height};LONG w=std::min(LONG(width),aw),h=std::min(LONG(height),ah),x=monitor.work.left+(aw-w)/2,y=monitor.work.top+(ah-h)/2;return {x,y,x+w,y+h};}
#endif
#if defined(_WIN32)
inline void explorerEnablePerMonitorDpi(){using SetDpi=BOOL(WINAPI*)(HANDLE);auto setDpi=reinterpret_cast<SetDpi>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext"));if(!setDpi||!setDpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))SetProcessDPIAware();}
#else
inline void explorerEnablePerMonitorDpi(){}   // no per-monitor DPI awareness on Linux
#endif