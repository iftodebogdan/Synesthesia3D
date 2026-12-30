# Known issues

Defects waiting to be fixed. **Delete an entry when you fix it**, and add the ones you find.

Unless an entry says otherwise, it was found by reading the code on 2026-12-20 and has **not been reproduced**, and its suggested fix is untried. Confirm the problem before changing anything. How the surrounding code works is in [ARCHITECTURE.md](ARCHITECTURE.md).

## Fix first

| Where | Problem | Suggested fix |
|---|---|---|
| `ShaderInput::SetIntArray()` | for `int` registers the copy size is a register count used as a byte count, so elements are truncated | copy `nColumns * sizeof(int)` bytes per element |
| `IndexBuffer::GetIndex()` | reads 32 bits regardless of format; wrong for `IBF_INDEX16` | read according to `GetIndexFormat()` |
| `ShaderProgram::CommitShaderInput(input)` | vertex shader textures and sampler states are bound to the pixel sampler slots, so vertex texture fetch does not work | offset vertex shader slots by `D3DVERTEXTEXTURESAMPLER0`; `SamplerState` also needs to track those slots |
| `ColorUtility::ConvertToDXT1()` | uses the height as row pitch, so `TextureCompiler` output is wrong for non-square images | use the width, as `ConvertFromDXT1()` does |

## Other defects

| Where | Problem | Suggested fix |
|---|---|---|
| `ShaderProgram::CommitShaderInput()` (no argument) | passes `nullptr` to an overload that asserts on it and then dereferences it in a second assert. No caller in Synesthesia3D, the tools or the client | make both asserts allow `nullptr`, which means "the current input" |
| `Texture::ComputeTextureProperties()` | the mip count ignores depth (`Math::Max(x, y, x)`) | `Math::Max(x, y, z)` |
| `Texture::ComputeTextureProperties()` | compressed mips use `size / 4` rounded down, so sizes that are not multiples of 4 are under-allocated | round up |
| `RenderTarget`, ratio-sized MRT constructor | asserts that no format is `PF_NONE`, so a depth-only target (`targetCount = 0`) trips it | drop the assert, as in the fixed-size one |
| `TextureD3D9::Lock()` (cube overload) | for non-dynamic textures ORs `~D3DLOCK_DISCARD` into the flags instead of masking the flag out | match the 2D overload |
| `TextureD3D9::Update()` | copies `m_nRowPitch` bytes per row from the shadow copy; over-reads if the driver pads rows | copy the source row size |
| `ModelCompiler`, `TextureCompiler` | every run adds a log with the time in its name, and nothing deletes the old ones. A week of builds left 10,000 files, a folder that Explorer takes very long to open | one log per asset, overwritten by the next run |
| `RendererD3D9::SetDisplayResolution()` | ignores an offset-only change | store the offset even when the present parameters are unchanged |
| `RendererD3D9On12` | the window stays white in windowed mode; fullscreen works. A minimal program has the same problem, so it is in Windows' own layer. Only the swap effect `D3DSWAPEFFECT_FLIPEX` works there (tried) | use the interfaces of Direct3D 9Ex with that swap effect in windowed mode. They have no `D3DPOOL_MANAGED`, which `TextureD3D9` uses, and report a lost device in another way |
| Vulkan, after a lost device | rendering recovers, but the program often crashes at exit in NVIDIA's driver (seen with 610.88 and 621.47). A minimal program does the same, whatever it cleans up | none on our side |

## Smaller things and missing features

| Where | Problem |
|---|---|
| `ColorUtility` | DXT3 and DXT5 conversion is not implemented, so `TextureCompiler` cannot convert to or from them or generate their mips |
| `HalfFloat` | 0.0 converts to the smallest normal half (about 6e-5) |
| `Profiler.cpp` | `new char[]` released with `delete` |
| `Texture::GenerateMips()` | loops over six faces even for non-cube textures |
| asset loading | the sizes stored in a decompressed file are not checked, which makes untrusted files unsafe |
| error handling | several failure paths are only `assert`s, which vanish in Release |
| `RenderTargetNVRHI::CopyColorBuffer()` | not implemented, asserts. Direct3D 9's version can be called in the middle of a frame, which these APIs would need two submissions for |
| `RenderState::SetAlphaTestEnabled()` | the NVRHI backends have no alpha test and assert. Use `clip()` in the pixel shader |
| `ProfilerNVRHI` on Direct3D 12 | PIX shows `<deprecated - use pix3.h instead>` before the name of every marker, because NVRHI writes them in the old format of the Windows SDK. Microsoft's `WinPixEventRuntime` (`winpixevent` in vcpkg) has the new one, but it is another DLL |
| `VertexFormatNVRHI` | `VAT_SHORT2` and `VAT_SHORT4` assert, and so do semantic indices that do not count up from 0 |
| `RendererNVRHIVulkan` | no exclusive fullscreen mode. It does not start on cards without the depth format `D24_UNORM_S8_UINT`, such as AMD's. Textures with the format `PF_X8R8G8B8` only work with `NVRHI_VULKAN_EMULATE_X8_FORMATS`. GPU timing ignores the overflow of timestamps with less than 64 bits |
