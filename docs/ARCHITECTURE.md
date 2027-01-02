# Synesthesia3D architecture

Synesthesia3D's structure, contracts and pitfalls, so that a change can start here and not with a read of every source file.

## Contents

1. [How to read and maintain this document](#1-how-to-read-and-maintain-this-document)
2. [Overview](#2-overview)
3. [Layout and header boundary](#3-layout-and-header-boundary)
4. [Build](#4-build)
5. [Object model](#5-object-model)
6. [Resources](#6-resources)
7. [Lifecycle](#7-lifecycle)
8. [Backends](#8-backends)
9. [Threading model](#9-threading-model)
10. [Serialization](#10-serialization)
11. [Utilities](#11-utilities)
12. [Tools](#12-tools)
13. [How to make common changes](#13-how-to-make-common-changes)
14. [Portability and known issues](#14-portability-and-known-issues)

## 1. How to read and maintain this document

- Read sections 2 and 3, then only the sections your task touches. Open sources for the details of what you are changing.
- **The code is the authority.** Where this document disagrees with it, fix the document in the same change.
- **Update it in the same change** when files, structure, public API, build settings, file formats or behaviour change. Known defects belong in [KNOWN_ISSUES.md](KNOWN_ISSUES.md), not here.
- Cite files and symbol names, never line numbers.
- State only what the code shows. Label anything unverified.

## 2. Overview

Synesthesia3D is a small C++ graphics layer for Windows, built as a static library. It runs on **Direct3D 12, Direct3D 11 and Vulkan**, through NVIDIA's [NVRHI](https://github.com/NVIDIA-RTX/NVRHI), and on **Direct3D 9**, whose concepts still shape its API. It is licensed under the GPL, version 3 or later.

It provides a thin abstraction over the graphics API:

- resource creation and lifetime (buffers, textures, render targets, shaders), addressed by typed handles;
- shader constant management;
- render and sampler state with redundant-change filtering;
- device loss and resolution changes;
- profiler markers with GPU timing;
- binary texture and model formats, with offline converters.

It does **not** provide a scene graph, camera, material system, window or input handling, or any rendering technique. Those belong to the application.

Its consumer is [SynesthesiaFramework](https://github.com/iftodebogdan/SynesthesiaFramework), which contains this repository as a git submodule, and through it [GITechDemo](https://github.com/iftodebogdan/GITechDemo), a global illumination demo (the "client"). Their build scripts include `sharpmake/Synesthesia3D.sharpmake.cs`. A public API change usually needs matching changes there.

A minimal use:

```cpp
if (Renderer::CreateInstance(API_NVRHI_D3D12, hWnd) != Result::OK)
    return false;   // the Result says why
Renderer* renderer = Renderer::GetInstance();
ResourceManager* resources = renderer->GetResourceManager();
```

## 3. Layout and header boundary

```text
include/Synesthesia3D/        public API
include/Synesthesia3D/utils/  public utility headers
src/core/                     API-independent implementation
src/backends/nvrhi/           Direct3D 11, 12 and Vulkan
src/backends/d3d9/            Direct3D 9 and 9On12
src/backends/null/            NULL backend
src/utils/                    utility implementations and private helpers
src/                          precompiled header
external/                     vendored: d3d9, d3d9on12
external/vcpkg-ports/         vcpkg recipes of our own: NVRHI
tools/                        ModelCompiler, TextureCompiler, common code, and vcpkg.json with the libraries only they need
tests/                        the test program, vcpkg.json with Google Test, and a script that downloads WARP and lavapipe
sharpmake/                    build scripts, also included by consumers
docs/                         this document, AI journal, Doxygen config and logo
.github/workflows/            builds everything and runs the tests for every pull request on GitHub, and merges it
build/                        generated, ignored by git
```

At the root: `generate.bat`, `Synesthesia3DSolution.sharpmake.cs`, which is the solution of this repository, and `vcpkg.json` with the libraries it needs itself.

### The boundary

- Consumers get `include/` and the headers of the libraries from vcpkg, and write `#include <Synesthesia3D/Renderer.h>`. Of those libraries, only [GLM](https://github.com/g-truc/glm) is part of the public API: do not use the others through Synesthesia3D.
- A public header may include only other public headers, GLM and the standard library. `src/` headers are private.
- Synesthesia3D and its consumers must be built with the same toolset, configuration and runtime, like any static library.
- All code writes GLM's names in full (`glm::vec4`): `using namespace glm` collides with the standard library. Public headers contain no using-directives.
- `CommonProject` defines `GLM_FORCE_CTOR_INIT` for every project, so vectors start as zero and matrices as identity. Files that were compiled with and without it must not be mixed.

### Public headers

| Header | Declares | Implemented in |
|---|---|---|
| `Renderer.h` | `Renderer`, `DeviceCaps` | `src/core/Renderer.cpp` |
| `ResourceManager.h` | `ResourceManager` | `src/core/ResourceManager.cpp` |
| `Handle.h` | `Handle<T>` | - |
| `ResourceData.h` | enums (`API`, `PixelFormat`, `BufferUsage`, ...), `s3d*` types, `VertexElement`, `ShaderInputDesc`, `Model`, file format constants | `src/core/ResourceSerialization.cpp` |
| `Buffer.h` | `Buffer` | `src/core/Buffer.cpp` |
| `VertexFormat.h` | `VertexFormat` | `src/core/VertexFormat.cpp` |
| `VertexBuffer.h`, `VertexBuffer.inl` | `VertexBuffer` | `src/core/VertexBuffer.cpp` |
| `IndexBuffer.h` | `IndexBuffer` | `src/core/IndexBuffer.cpp` |
| `Texture.h` | `Texture` | `src/core/Texture.cpp` |
| `RenderTarget.h` | `RenderTarget` | `src/core/RenderTarget.cpp` |
| `ShaderProgram.h` | `ShaderProgram` | `src/core/ShaderProgram.cpp` |
| `ShaderInput.h`, `ShaderInput.inl` | `ShaderInput` | `src/core/ShaderInput.cpp` |
| `RenderState.h` | `RenderState` | `src/core/RenderState.cpp` |
| `SamplerState.h` | `SamplerState` | `src/core/SamplerState.cpp` |
| `Profiler.h` | `Profiler`, profiler macros | `src/core/Profiler.cpp` |

Public utilities are in section 11.

### Backend files

In `src/backends/d3d9/`, each of `Renderer`, `ResourceManager`, `RenderState`, `SamplerState`, `Profiler`, `ShaderProgram`, `Texture`, `RenderTarget`, `VertexBuffer`, `IndexBuffer` and `VertexFormat` has a `<Name>D3D9.h` / `.cpp` pair. In addition:

- `MappingsD3D9.h` / `.cpp`: tables from Synesthesia3D's enums to D3D9 values;
- `RendererD3D9On12.h` / `.cpp`;
- `HalfPixelCorrectionD3D9.h` / `.cpp`: changes compiled vertex shaders, see [Direct3D 9](#direct3d-9).

`src/backends/null/` has the same set as `<Name>NULL.h` / `.cpp`, without mappings.

`src/backends/nvrhi/` has it as `<Name>NVRHI.h` / `.cpp`, with `MappingsNVRHI`. `RendererNVRHI` contains what the three APIs have in common. The others are:

| File | Contents |
|---|---|
| `RendererNVRHID3D11`, `RendererNVRHID3D12` | the device, frame pacing, timestamps |
| `RendererNVRHIDXGI` | their base class: choice of the graphics card, swap chain, resizing, exclusive fullscreen, display modes, new device |
| `RendererNVRHIVulkan` | all of this for Vulkan |
| `VulkanPlatformNVRHI.h`, `VulkanPlatformNVRHIWin` | what Vulkan leaves to the platform: an interface, and its implementation for Windows |
| `ShaderCompilerNVRHI` | compiles shaders and reads their reflection data |

## 4. Build

`generate.bat` writes `Synesthesia3D.sln` for Visual Studio 2026, with the configurations `Debug` and `Release`. The project of the library also has `Profile`, for applications, and GitHub builds that too. Everything is built for 64-bit Windows 10 or newer, because the C++ runtime of Visual Studio 2026 does not support older versions.

```text
generate.bat
MSBuild.exe Synesthesia3D.sln -m -p:Configuration=Release
```

It runs [Sharpmake](https://github.com/ubisoft/Sharpmake), which creates the projects from C# scripts, and [vcpkg](https://github.com/microsoft/vcpkg) for the [external libraries](#external-libraries). `sharpmake/generate.ps1` downloads the pinned versions of both the first time and checks their hashes. To update one, change its version and hashes there.

| File | Role |
|---|---|
| `Synesthesia3DSolution.sharpmake.cs` | the solution of this repository. Consumers do not include it |
| `sharpmake/Common.sharpmake.cs` | target, folders, and the settings of every project: `CommonProject`, `CommonSolution`, `ExternalLibrary`, `VcpkgLibraries`, `BuildStep` |
| `sharpmake/Synesthesia3D.sharpmake.cs` | the library, with the list of its backends, and `ShaderBuildStep`, which compiles a shader of an application for every graphics API, to find errors early |
| `sharpmake/Synesthesia3DTools.sharpmake.cs` | the asset tools, and `AssetProject` for applications |
| `sharpmake/Synesthesia3DTests.sharpmake.cs` | the test program. Consumers do not include it |
| `sharpmake/generate.ps1`, `download.ps1` | what `generate.bat` runs, and its function for downloads with a hash |
| `sharpmake/BuildSteps.props` | runs build steps in parallel, for which Sharpmake has no setting |

A project takes every source file in its folders. **Run `generate.bat` again after adding, moving or deleting files**, and never edit a generated project.

| Output | Path |
|---|---|
| programs, and the DLLs of DXC | `build/bin/<configuration>/` |
| static libraries and intermediates | `build/obj/<configuration>/<project>/` |
| projects | `build/projects/` |
| libraries from vcpkg | `build/libraries/` |

An application that includes the scripts builds everything into its own `build` folder (`Folders.Root`), and nothing into this repository. The asset tools go into `build/tools` there.

Things to know about Sharpmake:

- Many of its defaults differ from Visual Studio's, such as no exceptions, no RTTI and fast floating point math. `CommonProject` changes the ones that matter.
- `[project.SharpmakeCsPath]` is the folder of the base class if a class has no constructor of its own. The projects use `Folders` instead.
- It leaves out references to projects that only run build steps. `AssetProject` shows what it takes for one to be built first.
- For IntelliSense in the scripts, run `generate.bat /generateDebugSolution` and open `sharpmake_debugsolution.vs2022.sln`.

### Settings

| | Debug | Profile | Release |
|---|---|---|---|
| defines | `_DEBUG`, `D3D_DEBUG_INFO` | `_PROFILE`, `NDEBUG` | `NDEBUG` |
| optimisation | off | on | on |
| extra libraries | `dxerr.lib`, `dbghelp.lib` | - | - |
| lists leaked memory at exit | yes | no | no |
| profile markers | yes | yes | no |

All configurations use C++20 and warning level 3 with **warnings as errors**. Sources name the libraries of Windows and DirectX that they need in a `#pragma comment(lib)`. Whole program optimization is off, because it would slow down linking every application.

Include directories: `include`, `src`, `external/d3d9/include`, `external/d3d9on12/include`, and the one of the libraries from vcpkg.

Every `.cpp` uses the precompiled header `src/stdafx.h`.

### External libraries

vcpkg builds the libraries of a `vcpkg.json` from source. The one in the root lists those of Synesthesia3D itself: NVRHI, LZ4, GLM (vectors and matrices), DXC (the shader compiler for Direct3D 12 and Vulkan, which `ShaderBuildStep` uses, too) and SPIRV-Reflect. `tools/vcpkg.json` lists the libraries that only the asset tools need (assimp and DevIL), and `tests/vcpkg.json` Google Test. The classes `Synesthesia3DLibraries`, `AssetToolLibraries` and `TestLibraries` install them when a project that uses them is generated, so an application only gets what it needs.

- They are static: Debug versions for `Debug`, Release versions for the other configurations. A project links with all libraries of the `vcpkg.json`, and the linker takes what is used.
- DXC is the exception: Microsoft only offers `dxcompiler.dll` and `dxil.dll`. The build copies them next to every program, and `ShaderCompilerNVRHI` loads them from there.
- **NVRHI is built with a recipe of our own**, `external/vcpkg-ports/nvrhi` (vcpkg calls recipes "ports"). Like vcpkg's own ones, it only says where to download the source and how to build it. It takes a certain commit of [NVIDIA's repository](https://github.com/NVIDIA-RTX/NVRHI), because later ones have dropped Direct3D 11, and patches it: `lost-device.patch` for [device loss](#device-loss-and-display-modes-nvrhi), and `graphics-state.patch` for the blend factor on Direct3D 12, and for the slope scaled depth bias and the 16-bit texture formats on Vulkan. `configuration` in `vcpkg.json` names the folder. Any other library can get a recipe there as well, for a patch or a fork.
- `overrides` has the version of each library. `builtin-baseline`, a commit of vcpkg's repository, pins everything else: the libraries they need themselves, and how all of them are built.
- **To update a library**, change its version and run `generate.bat`. If it says that it does not know the version, use a newer commit as the baseline.
- The first time on a PC, building them takes minutes. vcpkg keeps the result in `%LOCALAPPDATA%\vcpkg` for all clones, together with the sources, so that a debugger can step through the libraries. The folder can be deleted at any time.
- If that folder does not exist, `generate.ps1` asks where to keep the files, and makes it a link to the chosen place. It does not ask on a build machine (`CI`), or when another program runs it.
- On GitHub, the workflow keeps `build/libraries` in the repository's cache. Pull requests can only use what a build of `main` has put there, so the merge job starts one.

These are in the repository instead:

| Directory | Use |
|---|---|
| `external/d3d9` | DirectX SDK headers and libraries (D3DX, DxErr), and `fxc.exe` under `bin/`, which `ShaderBuildStep` uses for Direct3D 9 |
| `external/d3d9on12` | 9On12 headers |

At run time, Direct3D 9 also needs the DirectX End-User Runtimes (June 2010) for D3DX. The other APIs do not, because `RendererD3D9` loads the DLL when it is created. For that, a program needs the linker option that `Synesthesia3D.ConfigureProgram()` sets. Without it, Windows wants the DLL as soon as the program starts.

### Consuming Synesthesia3D

A consumer with Sharpmake includes `sharpmake/Synesthesia3D.sharpmake.cs` in its script. A dependency then brings the include paths and all libraries:

```cs
[Sharpmake.Generate]
public class MyApplication : CommonProject
{
    public MyApplication() : base("MyApplication", Folders.Root)
    {
    }

    public override void ConfigureAll(Configuration conf, Target target)
    {
        base.ConfigureAll(conf, target);
        conf.Output = Configuration.OutputType.Exe;
        conf.AddPrivateDependency<Synesthesia3D>(target);
        Synesthesia3D.ConfigureProgram(conf);
    }
}
```

`Synesthesia3DSolution.sharpmake.cs` shows the rest: a solution, and a `SharpmakeMain()` that sets `Folders.Root`. The DLLs of DXC are copied next to the program.

### Preprocessor switches

| Macro | Set in | Effect |
|---|---|---|
| `ENABLE_D3D9`, `ENABLE_D3D9_ON_12`, `ENABLE_NVRHI_D3D11`, `ENABLE_NVRHI_D3D12`, `ENABLE_NVRHI_VULKAN` | `Synesthesia3D.sharpmake.cs`, from the list of backends | the library contains this backend |
| `ENABLE_PROFILE_MARKERS` | `Profiler.h`, from `_DEBUG` / `_PROFILE` | profiler macros |

### API documentation

`docs/Synesthesia3D.doxyfile` configures Doxygen; its output (`docs/html/`) is ignored by git.

## 5. Object model

### Renderer singleton

`Renderer` (`include/Synesthesia3D/Renderer.h`, `src/core/Renderer.cpp`) is the root object. There is at most one.

- `Renderer::CreateInstance(API, hWnd, RendererSettings)` creates the renderer class of that API (section 8), its device and the managers below. `RendererSettings` has what cannot be changed later: drawing in software, GPU-based validation, whether to load RenderDoc or PIX, and the half-pixel correction of Direct3D 9.
- If the `Result` is not `OK`, nothing has changed. `ALREADY_EXISTS` means that the previous renderer is still there; call `DestroyInstance()` first. After `API_NOT_SUPPORTED`, `DEVICE_FAILED` or `D3DX_NOT_FOUND`, there is no renderer, and another API can be tried.
- `Renderer::GetInstance()`, `GetAPI()` and `GetAPIName()` are static.
- `Renderer::DestroyInstance()` calls `ResourceManager::ReleaseAll()` while the instance pointer is still set, then clears the pointer and deletes the renderer. Keep that order: releasing resources reaches back into `Renderer::GetInstance()`.

The renderer owns one of each:

| Accessor | Class | Role |
|---|---|---|
| `GetResourceManager()` | `ResourceManager` | creates, finds and destroys resources |
| `GetRenderStateManager()` | `RenderState` | blend, depth, stencil, cull, fill, scissor, sRGB write |
| `GetSamplerStateManager()` | `SamplerState` | state of the texture slots: 16 for pixel shaders, then 4 for vertex shaders |
| `GetProfiler()` | `Profiler` | markers and GPU timing |

`GetDeviceCaps()` returns the `DeviceCaps` filled in by the backend.

### Core classes and backend subclasses

Each class with API-specific behaviour is an abstract (or partly abstract) class in `include/Synesthesia3D/`, with shared logic in `src/core/` and one subclass per backend in `src/backends/`. Constructors and destructors are protected: only `ResourceManager` (for resources) and `Renderer` (for managers) create them. Client code holds handles and raw pointers, and never deletes these objects itself.

A backend override normally calls the base method, which does the API-independent bookkeeping (render target stack, active shader input, lock state, device state).

### Handles

`ResourceManager` keeps one `ResourcePool` per resource type: vertex formats, index buffers, vertex buffers, shader inputs, shader programs, textures, render targets, models.

- `Create*` returns a `Handle<T>`, such as `Handle<Texture>`. It is a 32-bit value: the slot in the pool (low 16 bits) and that slot's generation (high 16 bits). Handles of different types do not convert into each other.
- A default constructed handle (value 0) means failure or "none", which can also be written as `NullHandle`. Test it with `if (handle)`. This does not tell whether the resource still exists; `Get*` does.
- `Release*` deletes the object and raises the slot's generation before the slot is reused, so the old handles are stale: they never refer to another resource. It also sets the handle it is given to `NullHandle`, unless that is const or a temporary; other copies become stale. It ignores an empty handle, and asserts on a stale one, because that means a double release.
- `Get*` returns `nullptr` for an empty or stale handle, without an assert.
- `Get*Count()` is the number of existing resources. Resources cannot be enumerated by counting up handles.
- A pool has at most 65,536 slots, and a slot is retired after 65,535 uses. `Create*` asserts and returns an empty handle when the pool is full.
- `FindTexture()` and `FindModel()` look up by the path the resource was loaded from; with `strict = false` a substring match is tried after the exact one.

### Ownership rules that are easy to get wrong

- Every resource has **one owner, which releases it**; there is no reference counting. Everything else keeps the handle and calls `Get*` when it needs the object. Only the owner may also keep the pointer, because it dangles after the release.
- A `Model` owns its meshes' vertex format, index buffer and vertex buffer: `ReleaseModel()` releases them through `Model::Mesh::~Mesh()`.
- A `Model` does **not** own or load textures. `Model::TextureDesc` only stores a file path; the application loads the texture itself.
- A `RenderTarget` owns its color and depth textures: it creates them through the `ResourceManager` and releases them when it is released. Never release one of them yourself.
- A `VertexBuffer` keeps pointers to its `VertexFormat` and `IndexBuffer`, and a `ShaderInput` to its `ShaderProgram`. Release the vertex buffer before the other two, and the input before the program.
- `ReleaseAll()` unbinds everything, then deletes models, vertex buffers, index buffers, vertex formats, shader inputs, shader programs, render targets and textures, in that order. All handles are stale afterwards, and new resources can be created.

## 6. Resources

### Buffer: the CPU shadow copy

`Buffer` is the base of `IndexBuffer`, `VertexBuffer`, `Texture` and `ShaderInput`. It owns a block of system memory (`GetData()`), zero-filled on creation. The client only ever edits this shadow copy; `Update()` copies it into the GPU resource.

The update flow is `Lock(mode)`, write into the shadow copy, `Update()`, `Unlock()`. `Bind()` creates the GPU resource and `Unbind()` destroys it (used at creation and around a device reset); `Enable()` and `Disable()` attach it to the pipeline.

Render targets and depth textures (`BU_RENDERTAGET`, spelled that way in `BufferUsage`, and `BU_DEPTHSTENCIL`) get no shadow copy until `Texture::GetMipData()` is first called.

### Vertex format, vertex buffer, index buffer

- `VertexFormat` is an array of up to 16 `VertexElement` (offset, `VertexAttributeType`, `VertexAttributeSemantic`, semantic index) plus a stride. `Initialize()` takes variadic (semantic, type, index) triples and packs them tightly; `SetAttribute()` sets one, after which you call `SetStride(CalculateStride())`. `Update()` rebuilds the API declaration.
- `VertexBuffer` is bound to one `VertexFormat` and optionally one `IndexBuffer`. Enabling it also binds both.
- `VertexBuffer::Position<T>()`, `Normal<T>()`, `TexCoord<T>()` and the other accessors (`VertexBuffer.inl`) return a reference into the shadow copy. If the attribute is missing they silently use offset 0, so check `Has*()` first.
- `IndexBuffer` holds 16-bit (`IBF_INDEX16`) or 32-bit (`IBF_INDEX32`) indices.
- `Renderer::DrawVertexBuffer()` draws one buffer; a buffer without an index buffer is drawn non-indexed.

### Textures

`Texture` covers 1D, 2D, 3D and cube textures (`TextureType`) in the `PixelFormat` list.

- All mip levels (and all six faces of a cube) are in one allocation. Cube data is face-major: `face index * GetCubeFaceOffset() + GetMipOffset(mip)`. Use `GetMipData(face, mip)` for cubes and `GetMipData(mip)` for the rest; `GetData()` and `GetElementCount()` assert on a `Texture`.
- `mipCount = 0` means a full chain. `R32F`-family and depth formats are not mipmapable.
- Compressed formats (DXT1/3/5) are limited to 2D and cube. Dimensions are rounded up to a multiple of 4, and `GetBytesPerPixel()` returns the size of a 4x4 block.
- `ValidatePixelFormat()` replaces a format the device does not support with the closest supported one, so the created format can differ from the requested one.
- **Sampler settings live on the texture** (filter, addressing, anisotropy, LOD bias, border color, sRGB). They are copied into the `SamplerState` manager every time a shader input that references the texture is committed.
- `GenerateMips()` runs on the CPU through `ColorUtility` and is slow.
- `BU_NONE` construction is deferred: it only happens when loading from file. A file keeps its format, so the NVRHI backends assert if the device does not support it.

### Render targets

`RenderTarget` wraps up to four color textures (MRT) and an optional depth texture.

- Sizes are either fixed, or ratios of the back buffer. Ratio-based ("dynamic") targets are recomputed when rebound, for example after a resolution change.
- `targetCount = 0` (depth only) creates one `PF_NONE` color target (the D3D9 `NULL` FourCC), because D3D9 cannot bind a depth buffer alone.
- The contents of a new target are undefined, and a new resolution or a lost device creates it anew. If a target is read before something is drawn into it, give it an initial color once, with `SetInitialColor()`: every new color buffer is filled with it. Without one, nothing is filled.
- `Enable()` pushes onto a static stack and `Disable()` pops and re-enables the previous target; with an empty stack the back buffer is current. Pair them strictly, and disable only the active target (`GetActiveRenderTarget()`).
- `CopyColorBuffer()` reads a color buffer back into the shadow copy of a 2D texture with the same size and format. It only fills mip 0 and does not upload it. Call it between two frames. It waits for the GPU, so it is slow. `Renderer::CopyBackBuffer()` does the same for the finished picture, between `EndFrame()` and `SwapBuffers()`.

### Shader programs and shader inputs

`ShaderProgram` is a compiled vertex or pixel shader with its constant table (`std::vector<ShaderInputDesc>`). `ShaderInput` is a `Buffer` holding the values for those constants; several inputs can exist for one program.

Usage:

1. `CreateShaderProgram(path, type, entry)` compiles the file and builds the table.
2. `CreateShaderInput(program)` allocates the values buffer.
3. Look up each constant once with `GetInputHandleByName()` or `GetInputHandleByNameHash(S3DHASH("name"))`. The returned handle is an index into the table.
4. `SetFloat4()`, `SetMatrix4x4()`, `SetTexture()`, `SetStruct()` and so on write into the buffer only.
5. `program->Enable(input)` uploads every constant and binds every sampler's texture; then draw; then `program->Disable()`.

Rules:

- Values changed after `Enable()` are not uploaded until `CommitShaderInput()`. With another input as its argument, it also switches to that one.
- A sampler constant stores a `Handle<Texture>` (`s3dSampler`). An unset one is empty, and so is one whose texture was released: `Enable()` then binds no texture for it.
- `Enable()` asserts if the program is already enabled.
- Constants are packed in table order at `ShaderInputDesc::nOffsetInBytes`, each with its whole size, also if the shader only uses a part of it. Array elements are spaced 16 bytes apart (one `float4` register).
- Matrices are uploaded one column per register, which is HLSL's default. GLM stores them by column too: `matrix[column][row]`, and its constructors take one column after the other. Its names also start with the columns: HLSL's `float4x3` is `glm::mat3x4`. `SetMatrix()` and `GetMatrix()` take rows and columns in HLSL's order.
- In `_DEBUG` builds a failed name lookup is printed to `std::cout`; it returns `false` in all builds (constants optimised away by the compiler are absent from the table).

### Render and sampler state

`RenderState` and `SamplerState` are deferred: setters only record values. The backend's `Flush()` sends them to the API, and `Renderer::DrawVertexBuffer()` flushes both just before drawing. Each has `Reset()` to restore defaults and flush.

`RenderState::Reset()` defaults: no blending (`ONE`/`ZERO`), no alpha test, cull CCW, depth test on with `CMP_LESSEQUAL` and depth writes on, all color channels written, no depth bias, no stencil, solid fill, no scissor, no sRGB write.

`SamplerState` defaults: point filtering without mips, wrap addressing, anisotropy 1, no sRGB.

### Profiler

`Profiler` provides nested markers, optionally with GPU timing, through `PUSH_PROFILE_MARKER`, `PUSH_PROFILE_MARKER_WITH_GPU_QUERY` and `POP_PROFILE_MARKER`.

- `ENABLE_PROFILE_MARKERS` is 1 in `_DEBUG` and `_PROFILE` builds and 0 otherwise; the macros then expand to nothing.
- Pushes and pops must balance (the destructor asserts).
- GPU results arrive frames later. `RetrieveGPUProfileMarkerResult(label)` returns a negative value until one is ready. Only the newest ready result per label is kept, so labels of timed markers should be unique within a frame. Start and end times are microseconds since the first measurement, in `double`: a `float` would soon be too inexact to subtract them.

## 7. Lifecycle

### Startup

1. `Renderer::CreateInstance(api, hWnd, settings)`. The client calls it on the thread that owns the window. It loads the graphics debuggers that `settings` asks for, creates the renderer and calls its `Initialize()`. `RendererD3D9::Initialize()` then:
   - loads D3DX;
   - creates the `IDirect3D9` driver (`CreateDriver()`);
   - builds present parameters: windowed, `D3DSWAPEFFECT_DISCARD`, `A2R10G10B10` back buffer preferred, `D24S8` auto depth-stencil, no VSync;
   - reads the device caps and picks the lowest supported resolution;
   - creates the device with hardware vertex processing and `D3DCREATE_MULTITHREADED`, falling back to software vertex processing;
   - returns an error if any of this fails, for example while no display adapter is available;
   - creates the resource manager, render state, sampler state and profiler;
   - sets the state `DS_READY`.

   The NVRHI backends do the same with their own devices. Their swap chain starts with the size of the window.
2. `SetDisplayResolution(size, offset, fullscreen, refreshRate, vsync)` with the real window size. The client does this from its update loop.
3. Load resources (`ResourceManager::Create*`).

### Frame

The device state (`DeviceState`, `Renderer::GetDeviceState()`) drives the loop. The framework's `App::Draw()` is the reference:

```cpp
if (renderer->GetDeviceState() == DS_PRESENTING)
    renderer->SwapBuffers();        // presents the PREVIOUS frame

if (renderer->BeginFrame())         // false while the device is lost
{
    // Clear, Enable render targets and shaders, DrawVertexBuffer, Disable
    renderer->EndFrame();
}
```

| Call | State before | State after |
|---|---|---|
| `BeginFrame()` | `DS_READY` | `DS_RENDERING` |
| `EndFrame()` | `DS_RENDERING` | `DS_PRESENTING` |
| `SwapBuffers()` | `DS_PRESENTING` | `DS_READY` |

`BeginFrame()` asserts if `SwapBuffers()` was skipped. Presenting at the start of the next frame gives the GPU more time to finish. `BeginFrame()` and `EndFrame()` also bracket the profiler's disjoint timestamp query.

### Drawing

`DrawVertexBuffer(vb, vtxOffset, primCount, vtxCount, idxOffset)`:

1. flushes sampler states, then render states;
2. enables the vertex buffer (and with it its format and index buffer);
3. draws a **triangle list** (the only primitive type), indexed if the buffer has an index buffer; a `primCount` of 0 means "everything";
4. disables the vertex buffer.

`Clear()` clears color, plus depth if a depth surface is set, plus stencil if that surface is `D24S8`. It does not flush pending render states first.

### Device loss and reset (D3D9)

`D3DPOOL_DEFAULT` resources do not survive a device reset, so Synesthesia3D releases and recreates them.

- `BeginFrame()` calls `TestCooperativeLevel()`. On `D3DERR_DEVICELOST` it sets `DS_NOT_READY`, sleeps 1 ms and returns `false`. On `D3DERR_DEVICENOTRESET` it runs the reset sequence.
- When a Remote Desktop session is disconnected, its display adapter disappears, and a new one takes its place once the session is connected again. The old `IDirect3D9` object never sees it, so the device would stay lost. While the device is lost, `BeginFrame()` therefore checks once a second whether the adapter still exists (`IsAdapterGone()`). If it doesn't, `RecreateDevice()` creates a new `IDirect3D9` object and device as a test, which can fail for several seconds after a reconnect. Until it works, the old ones stay, so `GetDevice()` never returns null while the device is lost. Then it releases both the old and the test ones, creates the final ones and rebinds all resources, shader programs included. The test ones cannot be kept: after a switch from Remote Desktop to the local screen, a device that was created while the old one still existed is refused fullscreen (`D3DERR_INVALIDCALL`). If the old device was fullscreen, this waits until the window is in the foreground, and restores the window if Direct3D has minimized it. The new device is always windowed, because each failed attempt to create a fullscreen one switches the display mode and makes the screen flicker. `BeginFrame()` returns `false` for that frame too, so that the application can call `SetDisplayResolution()` before it draws. `GetDeviceCaps()` then describes the new adapter, including its display modes.
- `SetDisplayResolution()` runs the same sequence when a present parameter changes:
  `ResourceManager::UnbindAll()` → `IDirect3DDevice9::Reset()` (up to 3 attempts) → `ResourceManager::BindAll()` → `SamplerState::Reset()` → `RenderState::Reset()`.

Consequences:

- Render states and sampler states return to their defaults. Set them again every frame, or after a resize.
- Buffers, textures and vertex declarations are rebuilt from the CPU shadow copy. **Render target contents are lost.**
- Shader programs are not rebound; they survive a reset. Only a new device needs them again: `BindShaderPrograms()` creates them from the byte code that `ShaderProgramD3D9` keeps, without compiling.
- A new resource type that holds a `D3DPOOL_DEFAULT` object must be added to `UnbindAll()` and `BindAll()`, or `Reset()` fails.

If the reset in `SetDisplayResolution()` fails, for example because the display refuses the fullscreen mode, it resets the device to the previous settings and returns `false`. If the device is lost, it returns `false` and sets `DS_NOT_READY`.

`SetDisplayResolution()` ignores a change of `offset` alone, because the offset is not part of the present parameters that are compared.

### Device loss and display modes (NVRHI)

- **A device that is gone cannot be reset**, for example after the graphics card hung, or while its driver is updated. `BeginFrame()` then calls `RecreateDevice()`: it creates the device, the swap chain and the GPU objects of every resource again, shader programs included, from what is kept in system memory. If that fails, it tries again in the next frame. As with a new Direct3D 9 device, `BeginFrame()` returns `false` for that frame, the device caps are read again, and the application has to call `SetDisplayResolution()` before it draws.
- **Any call can fail when the device is lost**, also in the middle of a frame or on a thread that is loading. While the graphics card is being reset, calls that create something wait, and then fail. This is likely, because the CPU needs new upload buffers when a hanging GPU does not release the old ones. So everything that is created can be missing. NVRHI reports each failure, and `OnError()` makes the rest of the frame's draw calls be skipped. Nothing is submitted any more, and resources stay unbound until the next device. NVRHI needed a patch for this, `external/vcpkg-ports/nvrhi/lost-device.patch`.
- **Resizing** only recreates the back buffers and the render targets whose size is a ratio of theirs. Everything else keeps its contents, and so do render and sampler states, unlike on Direct3D 9.
- **Exclusive fullscreen mode** (Direct3D 11 and 12) uses the primary display. On Direct3D 12 it is [not really exclusive](https://learn.microsoft.com/en-us/windows/win32/direct3d12/swap-chains): DXGI only changes the display mode, and Windows' Fullscreen Optimizations do the rest. DXGI leaves the mode when the window loses the focus, on Direct3D 12 only during the program's next call. `BeginFrame()` then returns `false` with the state `DS_NOT_READY`, until the window is in the foreground again. After that, the application has to call `SetDisplayResolution()`, as with a new device. This can fail, for example over Remote Desktop.
- **Other displays**, for example those of a Remote Desktop session, are noticed by DXGI (`IDXGIFactory1::IsCurrent()`). `BeginFrame()` then puts their display modes into the device caps (`UpdateDisplayModes()`) and returns `false` once, as with a new device. Device and swap chain keep working, unlike on Direct3D 9. If the display does not report any modes, as for a moment after a reset of the graphics card, they are read again every second. The Vulkan backend keeps its list, because nothing uses it without exclusive fullscreen mode.
- If a display mode cannot be applied, `SetDisplayResolution()` returns `false`, and the previous one stays. Vulkan has no exclusive fullscreen mode here, so it always refuses it.
- The offset within the window is ignored, because these swap chains always cover all of it.

### Shutdown

Release application objects that hold handles or pointers, then `Renderer::DestroyInstance()`. It releases every remaining resource.

## 8. Backends

The backend is chosen at run time by the `API` value passed to `Renderer::CreateInstance()`.

| `API` | Renderer class | Code | Used by |
|---|---|---|---|
| `API_NVRHI_D3D12` | `RendererNVRHID3D12` | `src/backends/nvrhi/` | the framework's first choice |
| `API_NVRHI_D3D11` | `RendererNVRHID3D11` | `src/backends/nvrhi/` | its second |
| `API_NVRHI_VULKAN` | `RendererNVRHIVulkan` | `src/backends/nvrhi/` | on request |
| `API_D3D9` | `RendererD3D9` | `src/backends/d3d9/` | its third choice, and the reference for the pictures of the others |
| `API_D3D9On12` | `RendererD3D9On12` | `src/backends/d3d9/` | experimental |
| `API_NULL` | `RendererNULL` | `src/backends/null/` | the asset tools |

Each backend provides a subclass of `Renderer`, `ResourceManager`, `RenderState`, `SamplerState`, `Profiler`, `ShaderProgram`, `Texture`, `RenderTarget`, `VertexBuffer`, `IndexBuffer` and `VertexFormat`. The `ResourceManager` subclass is the factory: it implements the pure virtual `Create*` methods, which construct that backend's resource classes. `ShaderInput` and `Model` have no backend subclass.

**Clip space** is the same for all of them, as in Direct3D: y points up, and depths go from 0 to 1. So the client can use the same projection matrices for every API. SynesthesiaFramework has functions for them.

### NVRHI (Direct3D 11, 12 and Vulkan)

NVRHI is a common interface over the three APIs. It keeps track of the states and lifetimes of GPU resources. Devices, swap chains and shader compilation are up to us, and so is everything that makes these APIs behave like Direct3D 9. The names below are in `RendererNVRHI` unless another class is given.

**Errors.** NVRHI's messages go to `GetMessageCallback()`, which prints them and asserts on errors. Debug builds turn on NVRHI's validation layer and the debug layer of the API. Direct3D's layers are part of Windows' optional feature "Graphics Tools", Vulkan's is part of the [Vulkan SDK](https://vulkan.lunarg.com). If a layer is missing, a warning says so, and the program runs without it. `RendererSettings::bGPUValidation` adds GPU-based validation, which Direct3D 11 does not have.

**Uploads** go through `ExecuteCommands()`. On the render thread, during a frame, it records them into the frame's command list. Otherwise it uses a command list of its own and submits it at once.

**Drawing.** `DrawVertexBuffer()` puts together what these APIs want to know in advance: input layout, bindings and pipeline. They come from caches, whose keys contain everything that they are made of. Bindings that were not used for a while are thrown away (`PurgeCaches()`).

**Shaders** (`ShaderCompilerNVRHI`, `ShaderProgramNVRHI`):

- compiled **at run time**, as on Direct3D 9. Direct3D 11 uses FXC (`d3dcompiler_47.dll`, part of Windows) with Shader Model 5.0. Direct3D 12 and Vulkan use DXC with Shader Model 6.0, which writes DXIL for the one and SPIR-V for the other;
- predefined macros: `VERTEX` or `PIXEL`, `HLSL` and `DEBUG` as on Direct3D 9, `NVRHI`, and one of `D3D11`, `D3D12` and `VULKAN`. `D3D9` is not defined;
- **a texture and its sampler find each other by name**: `Name.Texture` and `Name.Sampler`. This is what the compilers call the members of a global `struct { Texture2D Texture; SamplerState Sampler; } Name;`. Together they are one sampler constant, `Name`. One without the other asserts;
- constants are structs in a `cbuffer`. The application fills them as for Direct3D 9, with a register of 16 bytes for every number, vector and matrix column. The newer shader models pack them more tightly, so `SetFloat()` copies them with a table made from the reflection data, and converts the numbers of `int`, `uint` and `bool` members. On Vulkan, a `bool` constant is listed as `IT_INT`, because SPIR-V stores it as a number. `GetBool()` accepts both;
- the compiled code is kept, so a new device does not need the compiler;
- the options in `ShaderCompilerNVRHI.cpp` and in `ShaderBuildStep` have to be the same;
- after an update of DXC or SPIRV-Reflect, set `S3D_NVRHI_CHECK_SPIRV_REFLECTION` in `ShaderProgramNVRHI.cpp` to 1 and run a Debug build on Direct3D 12 and 11. It compares what is found out about each shader for Vulkan with what Direct3D says.

**Vertex formats.** Input layouts depend on the vertex shader, so `VertexFormatNVRHI` creates them when they are needed. An input that the format does not have reads zeros from a dummy buffer.

**Textures and render targets.** Formats with an sRGB variant are created without a type, so that sRGB can be switched per read and write. The mips of a render target are generated when it is read for the first time after drawing (`GenerateMips()`). If a texture is read while it is the render target, a dummy texture takes its place and a warning is printed.

**Depth bias** is a depth on Direct3D 9, but a number of steps of the depth buffer here. A step can be twice as large on Vulkan, depending on the driver (`GetDepthBiasScale()`).

**Profiler** (`ProfilerNVRHI`). Markers show up in PIX and RenderDoc. NVRHI can only measure durations, so each API implements `GPUTimestampQueriesNVRHI` with its own timestamps.

**Direct3D 11 and 12** (`RendererNVRHIDXGI`) prefer the fastest graphics card, and present with a flip model swap chain. With `RendererSettings::bSoftwareRenderer`, they draw on the processor instead, with WARP, which is part of Windows. Vulkan then needs a driver that draws on the processor, such as Mesa's lavapipe, and returns `API_NOT_SUPPORTED` without one. Direct3D 9 and 9On12 always return that: given WARP, 9On12 would silently use Direct3D 9 on the graphics card. Direct3D 11 has a single command list for everything, see section 9.

**Vulkan** (`RendererNVRHIVulkan`):

- needs Vulkan 1.3. The loader, `vulkan-1.dll`, comes with the graphics driver and is loaded at run time. Because NVRHI is linked statically, it leaves loading Vulkan's functions to us; both use the same table (`VULKAN_HPP_DEFAULT_DISPATCHER`);
- vertex and pixel shaders have their resources in different descriptor sets, and vertex attributes are found by location;
- a window that covers the whole screen stays an ordinary window (`VulkanPlatformNVRHI::GetSwapChainOption()`). Otherwise the driver may take over the display, and screenshots are black;
- a constant buffer has a fixed number of versions, one per write. `WriteConstantBuffer()` creates a bigger one when a frame needs more;
- on a lost device, some of NVRHI's functions throw an exception. The class avoids these and waits for the GPU through Vulkan itself.

### Direct3D 9

**Errors.** `S3D_VALIDATE_HRESULT` (`RendererD3D9.h`) logs and asserts in `_DEBUG` builds and does nothing otherwise. Release builds mostly carry on after a failed call.

**Device access.** Backend code reaches the device through `RendererD3D9::GetInstance()`, which is valid for both D3D9 APIs.

**Memory pools.** `BU_TEXTURE` textures use `D3DPOOL_MANAGED`. Everything else (dynamic textures, render targets, depth textures, all vertex and index buffers) uses `D3DPOOL_DEFAULT`.

**Locking** (`BufferLockingD3D9` in `MappingsD3D9.cpp`). `BL_WRITE_ONLY` maps to `D3DLOCK_DISCARD`. Upload is a full copy of the shadow copy.

**State caching.** `RenderStateD3D9` and `SamplerStateD3D9` keep a copy of the device state and only call `SetRenderState()` / `SetSamplerState()` for values that changed. Code that changes device state behind their back breaks the cache. An anisotropy above 1 overrides the min filter with anisotropic filtering.

**Shaders** (`ShaderProgramD3D9`):

- compiled **at run time** from HLSL source with `D3DXCompileShaderFromFile`; the source files must ship with the application;
- profiles `vs_3_0` and `ps_3_0`; default entry points `vsmain` and `psmain`;
- predefined macros: `VERTEX` or `PIXEL`, `HLSL`, `D3D9`, plus `DEBUG` (with debug info) in `_DEBUG` and `_PROFILE` builds, and `D3D9_HALF_PIXEL_CORRECTION` (see below); full optimisation (`O3`) outside `_DEBUG`;
- the constant table comes from D3DX reflection. Constants inside structs must map to float registers;
- compile errors are kept in `GetCompilationErrors()`. `CreateShaderProgram()` returns a handle even when compilation failed, so check that string.

**Pixel centers** (`HalfPixelCorrectionD3D9`). Direct3D 9 has the centers of its pixels at whole coordinates, all newer APIs at half ones, so it draws everything half a pixel further to the right and down. With `RendererSettings::bD3D9HalfPixelCorrection`, which is the default, the backend makes up for it, and shaders don't have to care. The macro `D3D9_HALF_PIXEL_CORRECTION` is then defined in them:

- `ShaderProgramD3D9::Compile()` adds two instructions to every vertex shader. The shader writes its position to the temporary register `r31`, and from there they move it by half a pixel. Graphics debuggers show them, although they are not in the source;
- `RendererD3D9::OnViewportChanged()` keeps the constant `c255` at the size of half a pixel. Everything that changes the viewport has to call it: `SetViewport()`, a change of the render target, and `BeginFrame()`, because the device may be new or reset;
- a vertex shader that uses all 256 constants or all 32 temporary registers does not compile, and `GetCompilationErrors()` says why.

Without it, the rules of Direct3D 9 apply. A library whose shaders have to work either way can check for the macro and correct them itself.

**Render targets** (`RenderTargetD3D9`):

- enabling the first target saves the back buffer's color and depth surfaces; disabling the last one restores them;
- disabling a target generates its mips, each from the one above with a linear filter, like the NVRHI backend does. Drivers do it differently with `D3DUSAGE_AUTOGENMIPMAP`;
- `CopyColorBuffer()` goes through `GetRenderTargetData()` into system memory.

**Profiler** (`ProfilerD3D9`). Markers are `D3DPERF_BeginEvent` / `EndEvent` (visible in graphics debuggers). GPU timing uses timestamp queries inside a per-frame disjoint query; disjoint results are dropped.

### Direct3D 9On12

`RendererD3D9On12` derives from `RendererD3D9` and replaces only:

- `CreateDriver()`: picks the first DXGI hardware adapter with feature level 11_0, creates a D3D12 device (with the debug layer in `_DEBUG`) and passes it to `Direct3DCreate9On12`, loaded from `d3d9.dll` at run time;
- `ValidateDevice()`: checks for `IDirect3DDevice9On12`.

Everything else is inherited.

### NULL

A backend that never touches a GPU. `ModelCompiler` and `TextureCompiler` use it so that they can build `Model` and `Texture` objects and serialize them:

```cpp
Renderer::CreateInstance(API_NULL);
```

- Resources keep their shadow copies, so creating, filling and saving them works.
- Binding, drawing and state changes do nothing. `ShaderProgramNULL` does not compile and has no constants.
- Pixel format validation and the render target count check are skipped.

## 9. Threading model

One renderer, one rendering thread. Only resource bookkeeping is designed for concurrent use.

| Area | Protection |
|---|---|
| `ResourceManager` pools | `ResourcePool` (`src/utils/ResourcePool.h`), one `std::shared_mutex` per resource type |
| `Profiler` | a `std::recursive_mutex` |
| D3D9 device | created with `D3DCREATE_MULTITHREADED` |
| NVRHI: uploads, submissions, garbage collection, presenting on Vulkan | `RendererNVRHI::m_tUploadMutex` |
| resource objects, render and sampler state | none |

- GITechDemo creates resources from one worker thread per CPU core (`CreateModel()`, `CreateTexture()` and so on) while the window thread keeps pumping messages.
- A resource object must be used by one thread at a time.
- `Get*` releases the pool's lock before returning the raw pointer, so releasing a resource on one thread while another uses it is a use-after-free.
- "Find, then create if missing" is not atomic.
- `BindAll()` and `UnbindAll()` hold a pool's lock while they call the resources' `Bind()` or `Unbind()`, so these must not create or release resources of their own type. Destructors run outside the lock.
- Direct3D 11 only has one command list at a time. So the render thread holds the mutex for uploads during the whole frame, and other threads upload between frames.
- Shaders are compiled on several threads at once. DXC's objects are not thread safe, so each compilation creates its own.
- Initialization, drawing, `SetDisplayResolution()` and `DestroyInstance()` belong on the window thread, with no loaders running.

## 10. Serialization

Stream operators are in `src/core/ResourceSerialization.cpp`; loading is in `ResourceManager::CreateTexture(path)` and `CreateModel(path)` in `src/core/ResourceManager.cpp`. The exported `operator<<` for `Model` and `Texture` is what the tools use to write the contents of the files. `src/utils/AssetFile.cpp` writes and reads the container around them.

### Container (both file types)

| Field | Size | `.s3dtex` | `.s3dmdl` |
|---|---|---|---|
| magic | 11 bytes | `S3D_TEXTURE_FILE_HEADER` (`\x89S3DTEX\r\n\x1a\n`) | `S3D_MODEL_FILE_HEADER` (`\x89S3DMDL\r\n\x1a\n`) |
| version | u32 | `S3D_TEXTURE_FILE_VERSION` = 2 | `S3D_MODEL_FILE_VERSION` = 3 |
| payload | the rest | one LZ4 frame | one LZ4 frame |

A file that is damaged or manipulated is not loaded. The reason goes to the debugger's output window, and Debug builds assert.

- **Damage:** the LZ4 frame states the size of the contents, which can be up to 2 GB, and has a checksum for each of its blocks of up to 4 MB.
- **Manipulated files:** the reading operators compare each size with what is left of the file before they allocate memory, and check every number that is used as an index, an offset or an enum. If one is impossible, they set the stream's fail bit, and nothing is bound.

All fields are raw little-endian memory: enums are 4 bytes, `bool` is 1 byte, `glm::vec3` is 12 bytes. Strings are a u32 length followed by the characters, without a terminator.

### Texture payload

1. `Buffer`: element count, element size, `BufferUsage`, byte size (all u32), then the data.
2. `PixelFormat`, `TextureType`, mip count, dimension count.
3. For each mip: dimensions (`glm::uvec3`).
4. For each mip: byte size. Then for each mip: byte offset.

Everything but the data follows from the format, the type, the mip count and the dimensions of the first mip. Loading calculates it again with `Texture::ComputeTextureProperties()` and refuses a file that says something else.

Sampler settings and the source path are not stored. Deserialization ends by calling `Texture::Bind()`.

### Model payload

1. Name, mesh count.
2. For each mesh:
   - name;
   - `VertexFormat`: attribute count, then per element offset, type, semantic, semantic index, then the stride;
   - `IndexBuffer`: `Buffer` block, then `IndexBufferFormat`;
   - `VertexBuffer`: `Buffer` block;
   - material index.
3. Material count.
4. For each `Model::Material`: name, `bTwoSided`, `eShadingModel`, `bEnableWireframe`, `eBlendMode`, opacity, `eAlphaMode`, alpha cutoff, metalness, roughness, five more floats (bump scaling, shininess, reflectivity, shininess strength, refraction index), six `glm::vec3` colors (diffuse, ambient, specular, emissive, transparent, reflective), texture count, then each `Model::TextureDesc`: file path, type, channel, stack index, UV channel, blend op, mapping, blend factor, map mode U, map mode V.

Loading a mesh creates and binds the three resources through the `ResourceManager`. Each mesh needs a material.

**Changing anything serialized** (these structs, `PixelFormat`, the vertex enums) means bumping the version constant and recompiling all assets with the tools. There is no backward compatibility.

## 11. Utilities

| File | Visibility | Contents |
|---|---|---|
| `include/Synesthesia3D/utils/Hash.h` | public | `S3DHASH("...")`, for hashing constant names once instead of comparing strings |
| `include/Synesthesia3D/utils/HalfFloat.h`, `src/utils/HalfFloat.cpp` | public | `HalfFloat` (`s3dHalf`), a 16-bit float |
| `include/Synesthesia3D/utils/ColorUtility.h`, `src/utils/ColorUtility.cpp` | public | packing helpers and per-format conversion to and from `glm::vec4` |
| `src/utils/AssetFile.h`, `AssetFile.cpp` | private | `WriteAssetFile()` and `ReadAssetFile()`, for the files of compiled models and textures (section 10). The tools use the first one |
| `src/utils/ResourcePool.h` | private | `ResourcePool`, the locked storage behind the handles of `ResourceManager` |
| `src/utils/Debug.h`, `Debug.cpp` | private | `S3D_DBGPRINT`, printed with `OutputDebugString` in `_DEBUG` builds only |
| `src/utils/MemoryLeakDetector.cpp` | private | lists leaked memory when a `_DEBUG` program ends |
| `src/utils/GraphicsDebugger.h`, `GraphicsDebuggerWin.cpp` | private | loads an installed RenderDoc or PIX (`RendererSettings`), so that it can attach later. They are not part of the repository, because PIX only accepts the DLL of its own version |
| `src/stdafx.h` | private | precompiled header: Windows headers, `<assert.h>`, `<malloc.h>` |

`HalfFloat` is a type around GLM's conversion functions. It clamps to the largest half (65504) instead of producing infinity.

`ColorUtility::ConvertFrom[format]` and `ConvertTo[format]` are function tables indexed by `PixelFormat`. They work on a `glm::vec4` array in RGBA order with one element per texel. Entries for `PF_NONE` and the depth formats are null.

- DXT3 and DXT5 are not implemented in either direction (`assert(false)`).
- DXT1 decompression and compression need dimensions that are multiples of 4.

`Debug.h` also defines `assert` as a no-op if nothing else has defined it.

The memory leak detector needs no setup: every Debug program that links with Synesthesia3D is covered, including its own allocations. Nothing calls the detector, so `Renderer.cpp` tells the linker to keep it. When the program ends, the debugger's output window lists each place that leaked, with its call stack; a double click opens the source file. It sees `new` and `malloc` in all modules built with the Debug runtime, not what Windows or a driver allocates. For memory that is freed at exit but grows until then, compare snapshots in Visual Studio's Memory Usage tool.

## 12. Tools

Two offline converters turn source assets into Synesthesia3D's binary formats (section 10). Both use the NULL backend.

| | `ModelCompiler` | `TextureCompiler` |
|---|---|---|
| sources | `tools/modelcompiler/` | `tools/texturecompiler/` |
| external library | assimp | DevIL |
| output | `.s3dmdl` | `.s3dtex` |

Shared code is `tools/common/Logging.h` (`Synesthesia3DTools::mstream`, which writes to a log file, the console and, in `_DEBUG`, the debugger).

`sharpmake/Synesthesia3DTools.sharpmake.cs` describes them, and has `AssetProject`, the base class for an application's assets. It compiles each file added with `CompileModel()` or `CompileTexture()` in a build step of its own, several at a time:

- A step runs again when the asset changes, or one of the few files that decide what the tools write. `AssetProject.Compile()` lists those; add a file there if it starts to matter. The tools themselves are not inputs, because they are new after every change in Synesthesia3D.
- In an application, the tools and its `AssetProject` are always built in Release, so the assets are compiled once for all configurations. The Debug tools would need more than four times as long, too. The application depends on its assets with `Target.For(Optimization.Release)`.
- A solution cannot build two configurations of the same project. That is why there is a second project for the library, `Synesthesia3DForTools`. Its only backend is the NULL one, so the tools need neither a graphics device nor the DirectX runtime.
- In the solution of this repository, the tools can also be built in Debug, to step through them.

### Command lines

The input file is always the **last** argument.

```text
ModelCompiler   [-q] [-d out\dir] [-log log\dir] path\to\model.ext
TextureCompiler [-q] [-f FORMAT] [-mip N] [-d out\dir] [-log log\dir] path\to\texture.ext
```

- `-q`: no console output.
- `-d`: output directory. Without it the output is `Out\Models\<name>\` or `Out\Textures\<name>\`.
- `-log`: log directory, default `Logs`.
- `-f`: target pixel format, a `PixelFormat` name without `PF_` (for example `A8R8G8B8`, `DXT1`). Default: the source's format.
- `-mip`: mip level count; 0 (default) is a full chain, 1 is none.

The `-d` and `-log` directories are created if they do not exist.

### ModelCompiler pipeline

1. Assimp import with `aiProcessPreset_TargetRealtime_MaxQuality | aiProcess_ConvertToLeftHanded | aiProcess_OptimizeGraph`, without `aiProcess_FindDegenerates`.
2. Models have no scene graph. Every place where the file's scene graph puts a mesh becomes a mesh of its own, with the transform applied to its vertices. Copies in the same place are left out. (Assimp's `aiProcess_PreTransformVertices` would do it too, but it leaves mirrored objects inside out.)
3. Per mesh, a vertex format is built from what the mesh has: position, normal (`FLOAT3`), texture coordinates (`FLOAT1`-`FLOAT3` per channel), colors (`UBYTE4`), tangent and binormal (`FLOAT3`).
4. A 16-bit index buffer, or 32-bit above 65535 indices. Faces that are not triangles are skipped with a warning.
5. Material properties and texture references are copied. **Textures are not converted**: run `TextureCompiler` on each one. The client looks for `<model directory>/<texture path with .s3dtex extension>`. Textures that are embedded in the model's file are an error.

Material enum values are cast directly from Assimp's, so `Model::Material` and `Model::TextureDesc` enums must stay in Assimp's order. Only texture types are translated, in `ModelCompiler::GetTextureType()`, because Assimp has more of them. Those without a counterpart become `TT_UNKNOWN`. Ask `aiMaterial::Get()` for enums as `int`: with their own type, it only finds those that an importer has stored as raw bytes.

`ModelCompiler::CompleteMaterial()` sets what depends on the textures:

| | Rule |
|---|---|
| `fMetalness`, `fRoughness` | the file's value, which is multiplied with the texture. Without one, the metalness is 1 if there is a texture for it, otherwise 0, and the roughness is 1 |
| `eShadingModel` | `SM_PBR` if the file has a value or a texture for either of them, unless it says that the material is not lit |
| `eAlphaMode` | what a glTF file says. In other formats, `AM_MASK` with an opacity texture, `AM_BLEND` without one and an opacity below 1, otherwise `AM_OPAQUE` |
| `eChannel` | `TC_ALPHA` if the opacity texture is also the color texture, otherwise `TC_ALL`. glTF: occlusion (`TT_LIGHTMAP`) red, roughness green, metalness blue |

The opacity is always in a texture of the type `TT_OPACITY`, if there is one. glTF has it in the color texture, so `ModelCompiler` lists that one a second time.

Wavefront (`.obj`) and glTF (`.gltf`) are the formats that the tests cover. Of glTF, it reads meshes and materials, not skeletons, animations, cameras and lights. A Wavefront material (`.mtl`) has physically based values as `Pm` and `Pr`, and the textures as `map_Pm`, `map_Pr`, `norm` and `map_d`.

### TextureCompiler pipeline

1. Load with DevIL; map its format to a `PixelFormat` (`TextureCompiler::GetPixelFormat()`). RGB-ordered sources are swizzled and images with a lower-left origin are flipped.
2. The texture type comes from the image: cube map, else 1D if the height is 1, else 2D if the depth is 1, else 3D.
3. Copy mip 0 as is when the format is unchanged, otherwise convert through `ColorUtility`.
4. Generate mips on the CPU, serialize, compress.

In `_DEBUG` builds each tool reloads its output and checks it against what it wrote.

When something fails, the exit code is 1, and the reason also goes to `stderr` as `<input file> : error : <reason>`, which Visual Studio adds to its error list. `-q` does not hide it.

## 13. How to make common changes

General rules:

- Folder names are lowercase. File names have no `S3D` prefix.
- Public headers go in `include/Synesthesia3D/`, private ones in `src/`.
- Source files have no licence header.
- Files use CRLF line endings, and some have a UTF-8 BOM. Keep both.

### Add a source file

1. Put it in the right folder.
2. Run `generate.bat`, here or in the application you are building.
3. Start a `.cpp` with `#include "stdafx.h"`.
4. Build at least one Debug and one Release configuration.

### Add to the public API

1. Declare it in a header under `include/Synesthesia3D/`.
2. Implement it in `src/core/`; add backend overrides if behaviour depends on the API.
3. Keep private headers out of the public one.
4. Build the client too.

### Test a change

`Synesthesia3DTests` renders small images into render targets, reads them back and compares pixels with calculated numbers. There are no reference images. Its window stays hidden. Visual Studio's Test Explorer lists the tests, and can run and debug a single one.

- `RendererTest` is the base class of a test that draws. `INSTANTIATE_FOR_ALL_APIS` runs it on every API, and a second time on Direct3D 11 and 12 in software rendering mode (`RendererSettings::bSoftwareRenderer`), which uses the processor instead of a graphics card. The name says where: `Vulkan/DrawTest.UsesIndices/0`. To run one API, use `--gtest_filter=Vulkan*`.
- The tests of an API share one renderer, because creating it takes longest. A test that fails or changes the size gets it replaced.
- In Debug, a test also fails if a debug layer complains (`ExpectNoProblems()`), and the program fails if memory leaks. A missing debug layer is reported once.
- GitHub runs the tests that need no graphics API, those of Direct3D 11 and 12 in software rendering mode, and those of Vulkan, in Debug and Release. Its machines have no graphics card, so the Vulkan tests use lavapipe, Mesa's software rendering driver. Direct3D 9 and graphics cards are only tested on a developer's PC.
- `tests/get_software_renderer.ps1` downloads lavapipe, or Microsoft's package of WARP, in a pinned version. The render tests of applications use it too, because every version renders slightly different images. To update one, change its version and hash there. On GitHub, it also installs Vulkan's loader and registers lavapipe.
- To run the Vulkan tests with lavapipe on a PC with a graphics card, set the environment variable `VK_DRIVER_FILES` to the path of its `lvp_icd.x86_64.json`, with backslashes.
- The asset tools are tested with a tiny model and a tiny image. The test program starts them from its own folder.
- Not covered: exclusive fullscreen, Alt+Tab, Remote Desktop and a real reset of the graphics card.

### Add a resource type

1. Public class in `include/`, shared logic in `src/core/`, subclasses in **every** backend.
2. In `ResourceManager`: a pool in `ResourcePools` (`src/core/ResourceManager.cpp`), pure virtual `Create*`, `Get*`, `Release*`, and `Create*` in the managers of all backends.
3. Include it in `ReleaseAll()`, and in `UnbindAll()` / `BindAll()` if it holds device objects.

### Add a backend

1. Add a value to `API` (`ResourceData.h`), cases to `Renderer::CreateInstance()` and `GetAPIName()`, and a name to the list of backends in `Synesthesia3D.sharpmake.cs`.
2. Subclass all the classes listed in section 8.
3. Review the `API_NULL` special cases in `src/core/`, and the code assumptions that are D3D shaped: constant register layout in `ShaderInput`, HLSL reflection types, the pixel format list.

### Add a pixel format

Append to `PixelFormat` (inserting in the middle breaks existing `.s3dtex` files), then update:

- the per-format tables in `src/core/Texture.cpp`;
- `Renderer::GetEnumString(PixelFormat)`;
- the format tables in `MappingsD3D9.cpp` and `MappingsNVRHI.cpp`;
- `ColorUtility::ConvertFrom` and `ConvertTo`;
- the `-f` parsing and help text in `TextureCompiler`.

## 14. Portability and known issues

Known defects are listed in [KNOWN_ISSUES.md](KNOWN_ISSUES.md). Check it before relying on an API that behaves oddly.

### Portability

A port is intended. What currently ties the code to Windows and MSVC:

- of the backends, only Vulkan's exists elsewhere. It needs a `VulkanPlatformNVRHI` for the platform, and `ShaderCompilerNVRHI` has to do without FXC. NVRHI supports Windows and Linux;
- `__FUNCSIG__`, `_BitScanReverse`;
- `<windows.h>` in `src/stdafx.h`, and Win32 types and calls in core code and tools (`OutputDebugString`, `GetTickCount64`, `CreateDirectoryA`, `_splitpath_s`);
- serialization writes raw memory, so file layout depends on type sizes and endianness;
- `s3dDword` is `unsigned long`, which is 64 bits on 64-bit Linux;
- the scripts only describe Windows, although Sharpmake can also write makefiles and Xcode projects; `external/` holds Windows binaries.
