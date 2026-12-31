# Known issues

Defects waiting to be fixed. **Delete an entry when you fix it**, and add the ones you find.

Unless an entry says otherwise, it was found by reading the code on 2026-12-20 and has **not been reproduced**, and its suggested fix is untried. Confirm the problem before changing anything. How the surrounding code works is in [ARCHITECTURE.md](ARCHITECTURE.md).

## Defects

| Where | Problem | Suggested fix |
|---|---|---|
| `ModelCompiler`, `TextureCompiler` | every run adds a log with the time in its name, and nothing deletes the old ones. A week of builds left 10,000 files, a folder that Explorer takes very long to open | one log per asset, overwritten by the next run |
| `RendererD3D9::SetDisplayResolution()` | ignores an offset-only change | store the offset even when the present parameters are unchanged |
| `RendererD3D9On12` | the window stays white in windowed mode; fullscreen works. A minimal program has the same problem, so it is in Windows' own layer. Only the swap effect `D3DSWAPEFFECT_FLIPEX` works there (tried) | use the interfaces of Direct3D 9Ex with that swap effect in windowed mode. They have no `D3DPOOL_MANAGED`, which `TextureD3D9` uses, and report a lost device in another way |
| Vulkan, after a lost device | rendering recovers, but the program often crashes at exit in NVIDIA's driver (seen with 610.88 and 621.47). A minimal program does the same, whatever it cleans up | none on our side |

## Smaller things and missing features

| Where | Problem |
|---|---|
| `ColorUtility` | DXT3 and DXT5 conversion is not implemented, so `TextureCompiler` cannot convert to or from them or generate their mips |
| `HalfFloat` | 0.0 converts to the smallest normal half (about 6e-5) |
| `ResourceManager::CreateVertexFormat()` | each backend repeats the code of `VertexFormat::Initialize()`, which nothing calls |
| `CubeFace` | the names do not match the order of the graphics APIs: `FACE_XNEG`, the first one, is their +X |
| asset loading | the sizes stored in a decompressed file are not checked, which makes untrusted files unsafe |
| error handling | several failure paths are only `assert`s, which vanish in Release |
| `RenderState::SetAlphaTestEnabled()` | the NVRHI backends have no alpha test and assert. Use `clip()` in the pixel shader |
| `ProfilerNVRHI` on Direct3D 12 | PIX shows `<deprecated - use pix3.h instead>` before the name of every marker, because NVRHI writes them in the old format of the Windows SDK. Microsoft's `WinPixEventRuntime` (`winpixevent` in vcpkg) has the new one, but it is another DLL |
| `VertexFormatNVRHI` | `VAT_SHORT2` and `VAT_SHORT4` assert, and so do semantic indices that do not count up from 0 |
| `RendererNVRHIVulkan` | no exclusive fullscreen mode. It does not start on cards without the depth format `D24_UNORM_S8_UINT`, such as AMD's. Textures with the format `PF_X8R8G8B8` only work with `NVRHI_VULKAN_EMULATE_X8_FORMATS`. GPU timing ignores the overflow of timestamps with less than 64 bits |
