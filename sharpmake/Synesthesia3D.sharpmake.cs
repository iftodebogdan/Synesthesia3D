using System.IO;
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

    [Sharpmake.Generate]
    public class Synesthesia3D : CommonProject
    {
        public Synesthesia3D() : this("Synesthesia3D", Target.All)
        {
        }

        protected Synesthesia3D(string name, Target targets) : base(name, Folders.Synesthesia3D, targets)
        {
            AdditionalSourceRootPaths.Add(Path.Combine(Folders.Synesthesia3D, "include"));
            AdditionalSourceRootPaths.Add(Path.Combine(Folders.Synesthesia3D, "external"));
            SourceFilesCompileAsCPPRegex.Add(@"\\lz4\\.*\.c$");
            NoneFiles.Add(Path.Combine(Folders.Synesthesia3D, "Synesthesia3D.licenseheader"));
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

            conf.IncludePaths.Add(Path.Combine(Folders.Synesthesia3D, "include"));
            conf.IncludePaths.Add(Path.Combine(Folders.Synesthesia3D, @"external\gmtl\include"));
            conf.IncludePrivatePaths.Add(Path.Combine(Folders.Synesthesia3D, "src"));
            conf.IncludePrivatePaths.Add(Path.Combine(Folders.Synesthesia3D, "external"));
            conf.AddPrivateDependency<Direct3D9>(target);

            if (target.Optimization == Optimization.Debug)
            {
                conf.Defines.Add("D3D_DEBUG_INFO");
                conf.LibraryFiles.Add("dbghelp"); // for the memory leak detector
            }
        }
    }
}
