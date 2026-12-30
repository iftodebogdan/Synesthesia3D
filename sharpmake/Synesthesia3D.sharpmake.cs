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

    // LZ4
    [Sharpmake.Export]
    public class Synesthesia3DLibraries : VcpkgLibraries
    {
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
}
