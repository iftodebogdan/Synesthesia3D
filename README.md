## Synesthesia3D [![Build status](https://github.com/iftodebogdan/Synesthesia3D/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/iftodebogdan/Synesthesia3D/actions/workflows/build.yml)
###### Thin graphics layer over Direct3D 12, Direct3D 11, Vulkan and Direct3D 9

![GITechDemo, a global illumination demo built on Synesthesia3D](https://cloud.githubusercontent.com/assets/3004291/15302439/a855f494-1bbb-11e6-85fa-7af9e1429357.png)
*GITechDemo, a global illumination technical demo built on Synesthesia3D*

Synesthesia3D is a thin graphics layer written in C++ and built as a static library. An application uses the same API on Direct3D 12, Direct3D 11 and Vulkan (through NVIDIA's [NVRHI](https://github.com/NVIDIA-RTX/NVRHI)) as well as on Direct3D 9, and chooses one of them at startup. It provides:
- Textures (1D, 2D, 3D and cube maps), render targets (including multiple render targets), vertex and index buffers
- HLSL shaders compiled at run time, with shader constants set by name
- Render and sampler state management which filters out redundant state changes
- Device loss and resolution change handling
- Resource loading from multiple threads
- Profiling markers with GPU timings
- Compact binary texture and model formats, with command line tools to create them
- Experimental support for Microsoft's D3D9On12 mapping layer

It is deliberately thin: scene management, cameras, materials and rendering techniques are left to the application. Its showcase is [GITechDemo](https://github.com/iftodebogdan/GITechDemo), which serves as a testbed for rendering techniques and aids in the continued development of Synesthesia3D by exposing missing features or various bugs.

### Getting started
###### Hardware requirements
You will need a PC running Windows 10 or newer, with the latest drivers for its video card installed. The card has to support the API that the application uses: Direct3D 12 with Shader Model 6.0, Direct3D 11, Vulkan 1.3, or Direct3D 9 with Shader Model 3.0.

###### Software requirements
You will need Visual Studio 2026 in order to compile the code. You can [grab the free Community Edition](https://www.visualstudio.com/) from their official website. Make sure that all projects that link against Synesthesia3D are built with the same platform toolset, configuration and runtime library.

What Direct3D 9 needs for compilation is included in the repository, and what the other graphics APIs need is part of Visual Studio or downloaded automatically. To run an application with Direct3D 9, you will also need the [DirectX End-User Runtimes (June 2010)](https://www.microsoft.com/en-us/download/confirmation.aspx?id=8109).

Debug builds turn on the debug layer of the graphics API if it is installed. Those of Direct3D are part of the optional feature "Graphics Tools" of Windows, and Vulkan's comes with the [Vulkan SDK](https://vulkan.lunarg.com).

###### Compiling from source code guide
Run "generate.bat", which writes the solution. It downloads [Sharpmake](https://github.com/ubisoft/Sharpmake), and [vcpkg](https://github.com/microsoft/vcpkg), which builds the external libraries from source. The first time on a PC, this takes a few minutes and up to 4 GB, and "generate.bat" asks where to keep them. Then open "Synesthesia3D.sln", choose a configuration ('Debug' or 'Release') and build the solution. Alternatively, from a Developer Command Prompt:

```
generate.bat
msbuild Synesthesia3D.sln -m -p:Configuration=Release
```

This builds Synesthesia3D, the asset tools and the tests into "build\bin\\<configuration>". Applications can also build Synesthesia3D in 'Profile'. 'Debug' and 'Profile' have profiling markers enabled, which aid tools such as [PIX for Windows](https://devblogs.microsoft.com/pix/) or [Intel GPA](https://www.intel.com/content/www/us/en/developer/tools/graphics-performance-analyzers/overview.html) in organizing captured draw calls.

###### Using Synesthesia3D in your project
1. Add this repository to yours, for example as a git submodule.
2. If you use Sharpmake, include "sharpmake\Synesthesia3D.sharpmake.cs" in your script and add a dependency on the project `Synesthesia3D`. The [architecture document](docs/ARCHITECTURE.md#consuming-synesthesia3d) shows how.
3. Otherwise, run its "generate.bat", reference "build\projects\Synesthesia3D.vcxproj" from your project, add "include" and "build\libraries\synesthesia3d\x64-windows-static-md\include" (for GLM) to your include directories, and define "GLM_FORCE_CTOR_INIT" and "NOMINMAX" like Synesthesia3D. Link with the libraries in "build\libraries\synesthesia3d\x64-windows-static-md\lib" ("debug\lib" for Debug), add "external\d3d9\lib\x64" to your library directories, and copy "dxcompiler.dll" and "dxil.dll" from "bin" next to your executable. To start without the DirectX End-User Runtimes on other APIs than Direct3D 9, link with "/DELAYLOAD:d3dx9_43.dll".

Public headers are then included as `<Synesthesia3D/Renderer.h>` and so on.

[SynesthesiaFramework](https://github.com/iftodebogdan/SynesthesiaFramework) does this for you. It also provides the window, input, resource loading and render passes that most applications need.

###### Asset tools
`ModelCompiler` converts 3D models to Synesthesia3D's `.s3dmdl` format and `TextureCompiler` converts images to `.s3dtex`. Run either of them without arguments to see their options.

### Documentation
- [Architecture](docs/ARCHITECTURE.md): how Synesthesia3D is put together and how to use and extend it
- [Known issues](docs/KNOWN_ISSUES.md)
- [AI work journal](docs/ai/journal/README.md)

The API is documented in the headers; "docs\Synesthesia3D.doxyfile" can be used to generate it with [Doxygen](https://www.doxygen.nl/).

If you've encountered any problems, be sure to [create an issue](https://github.com/iftodebogdan/Synesthesia3D/issues).

### License
Copyright (C) Iftode Bogdan-Marius

Synesthesia3D is licensed under the [GNU General Public License, version 3](LICENSE) or later. Third party libraries, in "external" or downloaded by vcpkg, are covered by their own licenses.
