using System.IO;
using System.Linq;
using Sharpmake;

[module: Sharpmake.Include("Common.sharpmake.cs")]

namespace Synesthesia
{
    [Sharpmake.Export]
    public class Direct3D9 : ExternalLibrary
    {
        public override void ConfigureAll(Configuration conf, Target target)
        {
            string external = Path.Combine(Folders.Synesthesia3D, "external");
            conf.IncludePaths.Add(Path.Combine(external, @"d3d9\include"));
            conf.IncludePaths.Add(Path.Combine(external, @"d3d9on12\include"));
            conf.LibraryPaths.Add(Path.Combine(external, @"d3d9\lib\x64"));
            conf.LibraryFiles.Add("d3d9", "d3dx9");
            if (target.Optimization == Optimization.Debug)
                conf.LibraryFiles.Add("dxerr");
        }
    }

    // DXC and LZ4
    [Sharpmake.Export]
    public class Synesthesia3DLibraries : VcpkgLibraries
    {
        public static string Dxc => Path.Combine(Folders.Build, "libraries", "synesthesia3d", Triplet, @"tools\directx-dxc\dxc.exe");

        public Synesthesia3DLibraries() : base(Folders.Synesthesia3D)
        {
        }
    }

    [Sharpmake.Generate]
    public class Synesthesia3D : CommonProject
    {
        private readonly string[] _backends;

        public Synesthesia3D() : this("Synesthesia3D", Target.All, "D3D9", "D3D9_ON_12")
        {
        }

        // Each backend becomes a define, such as ENABLE_D3D9. The NULL backend is always there.
        protected Synesthesia3D(string name, Target targets, params string[] backends) : base(name, Folders.Synesthesia3D, targets)
        {
            _backends = backends;
            AdditionalSourceRootPaths.Add(Path.Combine(Folders.Synesthesia3D, "include"));
            AdditionalSourceRootPaths.Add(Path.Combine(Folders.Synesthesia3D, "external"));
            NoneFiles.Add(Path.Combine(Folders.Synesthesia3D, "vcpkg.json"));
            if (!backends.Contains("D3D9"))
                SourceFilesExcludeRegex.Add(@"\\backends\\d3d9\\");
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);
            conf.Output = Configuration.OutputType.Dll;
            conf.TargetFileSuffix = "_[target.Optimization]";
            conf.SolutionFolder = "Synesthesia";
            OptimizeWholeProgram(conf, target);
            AddPrecompiledHeader(conf);
            conf.PrecompSourceExclude.Add("dllmain.cpp");
            conf.AdditionalCompilerOptions.Add("/sdl");
            conf.Defines.Add("SYNESTHESIA3D_EXPORTS");
            conf.Defines.AddRange(_backends.Select(backend => "ENABLE_" + backend));

            conf.IncludePaths.Add(Path.Combine(Folders.Synesthesia3D, "include"));
            conf.IncludePaths.Add(Path.Combine(Folders.Synesthesia3D, @"external\gmtl\include"));
            conf.IncludePrivatePaths.Add(Path.Combine(Folders.Synesthesia3D, "src"));
            conf.AddPrivateDependency<Synesthesia3DLibraries>(target);
            if (_backends.Contains("D3D9"))
                conf.AddPrivateDependency<Direct3D9>(target);

            if (target.Optimization == Optimization.Debug)
            {
                conf.Defines.Add("D3D_DEBUG_INFO");
                conf.LibraryFiles.Add("dbghelp"); // for the memory leak detector
            }
        }
    }

    // Compiles a shader for every graphics API, with the compiler and the options that Synesthesia3D uses for it at run
    // time, to find errors early. Nothing reads the listings.
    public class ShaderBuildStep : BuildStep
    {
        public ShaderBuildStep(string shader, string includeFolder, string listing) : base("Compiling shader " + Path.GetFileName(shader), shader)
        {
            string fxcD3D9 = Path.Combine(Folders.Synesthesia3D, @"external\d3d9\bin\x64\fxc.exe");
            string fxcD3D11 = "fxc.exe"; // of the Windows SDK, which is on the path during a build
            string dxc = Synesthesia3DLibraries.Dxc;

            foreach (string stage in new[] { "vs", "ps" })
            {
                Compile(fxcD3D9, stage + "_3_0", "D3D9", "-D D3D9");
                Compile(fxcD3D11, stage + "_5_0", "D3D11", "-D NVRHI -D D3D11");
                Compile(dxc, stage + "_6_0", "D3D12", "-D NVRHI -D D3D12 -fdiagnostics-format=msvc");
                Compile(dxc, stage + "_6_0", "Vulkan", "-D NVRHI -D VULKAN -fdiagnostics-format=msvc -spirv -fspv-target-env=vulkan1.2 " +
                    "-fvk-use-dx-layout -auto-binding-space " + (stage == "vs" ? "0" : "1"));

                void Compile(string compiler, string profile, string api, string options)
                {
                    string output = $"{listing}.{api}.{stage}.txt";
                    Run(Shorten(compiler), $"-nologo -O3 -T {profile} -E {stage}main -D HLSL -D {(stage == "vs" ? "VERTEX" : "PIXEL")} {options} " +
                        $"-I \"{Shorten(includeFolder)}\" -Fc \"{Shorten(output)}\" \"{shader}\" >nul");
                    Outputs.Add(output);
                }
            }
        }

        // Relative paths keep the command below Windows' limit of 8191 characters
        private static string Shorten(string path)
        {
            return Path.IsPathRooted(path) ? Path.GetRelativePath(Path.Combine(Folders.Build, "projects"), path) : path;
        }
    }
}
