# stb (vendored for the Linux port)

- stb_image.h and stb_image_write.h from https://github.com/nothings/stb (master, commit 21866938dc8288aec83f31bb02e655a0d3847cd7).
- Public domain / CC0 — no attribution required; vendored here so the Linux HD-texture
  codec (ExplorerHdTextures.h) needs no system image library. The Windows build keeps
  using WIC and never sees these headers.
