#pragma once
#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <memory>
#include <vector>
#include <array>
#ifdef _WIN32
// Windows: bgfx's D3D11/D3D12/Vulkan backends render into the HWND directly, so there
// is no separate native surface to resolve (and no SDL to ask). explorerNativeHandle()
// reports "not available" and initialize() keeps passing the HWND, exactly as before.
struct ExplorerNativeHandle { bool valid=false; bool wayland=false; void* nwh=nullptr; void* ndt=nullptr; };
inline ExplorerNativeHandle explorerNativeHandle(HWND) { return {}; }
#endif
struct ExplorerGpuVertex {float x,y,z,u,v,r,g,b,a;};
// One GPU scene implementation shared by D3D11, D3D12 and Vulkan.
class ExplorerGpu {
public:
 ExplorerGpu();~ExplorerGpu();
 bool initialize(HWND,const std::filesystem::path&,unsigned backend,bool vsync=true);
 std::vector<unsigned> supportedAntialiasing()const;unsigned setAntialiasing(unsigned);unsigned antialiasing()const;void setTextureFiltering(unsigned);unsigned textureFiltering()const;void setVsync(bool);void invalidate();HDC begin(unsigned width,unsigned height,unsigned uiWidth=0,unsigned uiHeight=0);
 void opaqueFan(const std::vector<unsigned>* texture,const ExplorerGpuVertex* vertices,unsigned count,bool fog);
 void triangle(const std::vector<unsigned>* texture,const std::array<ExplorerGpuVertex,3>&,bool fog=true,bool additive=false,bool translucent=false);
 void sprite(const std::vector<unsigned>& pixels,unsigned width,unsigned height,float left,float top,float scale,float z,bool flipped,float roll=0.0f,float originX=0.0f,float originY=0.0f);
 void splitView(int view);   // split-screen: -1 the whole screen, 0 the top half, 1 the bottom (call begin() .. finish() for each; the bottom's finish shows the frame)
 void spriteQuad(const std::vector<unsigned>& pixels,unsigned width,unsigned height,const std::array<float,8>& corners,float v0,float v1,float z,bool flipped);   // a band of rows v0..v1 (0-1) of a sprite, corners clockwise from top left
 void damageFlash(float amount);
 // Retro (Options > Graphics, issue 74): the world drawn at scale% of the picture's size, or at the PlayStation's 240 lines
 // (120 a view in split-screen), then blown up with hard pixel edges; the HUD stays sharp. wobble: corners snapped to the
 // 240-line grid and textures mapped without perspective, the PlayStation's jitter and warp.
 void setDither(bool on);   /* PS1 dithering: the world (not the HUD) in 15-bit colour through the PlayStation's 4x4 pattern */
 void setRetro(unsigned divisor,bool original,bool wobble,bool integer=false);   /* divisor 1-6 (Render resolution 1/2..1/6), or original 240 lines */
 std::array<unsigned,2> worldSize()const;
 void setCrt(bool on);void setScanlines(unsigned strength);   /* Graphics > Scanlines: 0 off, else 10-100% (ExplorerCrt.h) */   // the CRT filter over this frame's world and HUD (ExplorerCrt.h)
 void setBrightness(float value);void setFogScale(float);void setGrade(const unsigned char* curve,bool on);   // Graphics > Brightness's tone curve, the world only   // the world's (not the HUD's) brightness curve exponent, 1 = as the original
 // A first-person sprite for this frame (the weapon), in HUD coordinates: over the world, under the HUD layer.
 void hudSprite(const std::vector<unsigned>& pixels,unsigned width,unsigned height,float left,float top,float scale);   // a red vignette for this frame, over the world and under the HUD
 // The HUD on its own layer (HUD opacity under 100%): drawn over the HUD layer at alpha (0-255), this frame only.
 void hudLayer(const unsigned* pixels,unsigned width,unsigned height,unsigned alpha);
 void setDepthOfField(float strength);void setBloom(float strength);void setSuperSample(unsigned percent);void setSsao(float strength);void finish(bool opaque,unsigned brightness=255);void setPhotoFilter(unsigned filter);
 void screenshot(const std::filesystem::path&);const char* name()const;
 unsigned drawCalls()const;unsigned triangles()const;
private:struct Impl;std::unique_ptr<Impl> p;
};
