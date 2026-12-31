using System.IO;
using Sharpmake;

[module: Sharpmake.Include("Synesthesia3D.sharpmake.cs")]
[module: Sharpmake.Include("Synesthesia3DTools.sharpmake.cs")]

namespace Synesthesia
{
    // Google Test
    [Sharpmake.Export]
    public class TestLibraries : VcpkgLibraries
    {
        public TestLibraries() : base(Path.Combine(Folders.Synesthesia3D, "tests"))
        {
        }
    }

    [Sharpmake.Generate]
    public class Synesthesia3DTests : CommonProject
    {
        public Synesthesia3DTests() : base("Synesthesia3DTests", Folders.Synesthesia3D, Target.For(Optimization.Debug | Optimization.Release))
        {
            SourceRootPath = Path.Combine(Folders.Synesthesia3D, "tests");
            NoneFiles.Add(Path.Combine(SourceRootPath, "vcpkg.json"));
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);
            conf.Output = Configuration.OutputType.Exe;
            conf.SolutionFolder = "Tests";
            conf.Options.Add(Options.Vc.Linker.SubSystem.Console);
            AddPrecompiledHeader(conf);
            conf.IncludePrivatePaths.Add("[project.SourceRootPath]");
            conf.IncludePrivatePaths.Add(Path.Combine(Folders.Synesthesia3D, "src")); // for tests of the inside
            conf.AddPrivateDependency<TestLibraries>(target);
            conf.AddPrivateDependency<Synesthesia3DLibraries>(target); // LZ4
            conf.AddPrivateDependency<Synesthesia3D>(target);
            Synesthesia3D.ConfigureProgram(conf);

            // The tests run them
            conf.AddPrivateDependency<ModelCompiler>(target, DependencySetting.OnlyBuildOrder);
            conf.AddPrivateDependency<TextureCompiler>(target, DependencySetting.OnlyBuildOrder);
        }
    }
}
