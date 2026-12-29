using System.IO;
using Sharpmake;

[module: Sharpmake.Include("Synesthesia3D.sharpmake.cs")]

namespace Synesthesia
{
    // assimp and DevIL
    [Sharpmake.Export]
    public class AssetToolLibraries : VcpkgLibraries
    {
        public AssetToolLibraries() : base(Path.Combine(Folders.Synesthesia3D, "tools"))
        {
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);
            conf.ExportDefines.Add("IL_STATIC_LIB"); // for DevIL's headers
        }
    }

    // The DLL for the tools of an application. They are always built in Release, but a solution cannot build two
    // configurations of the same project.
    [Sharpmake.Generate]
    public class Synesthesia3DForTools : Synesthesia3D
    {
        public Synesthesia3DForTools() : base("Synesthesia3D_Tools", Target.For(Optimization.Release))
        {
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);
            conf.TargetPath = Folders.Tools;
            conf.TargetFileSuffix = "";
            conf.SolutionFolder = "Tools";

            // Whole program optimization would slow down every build after an edit
            conf.Options.Add(Options.Vc.General.WholeProgramOptimization.Disable);
            conf.Options.Add(Options.Vc.Linker.LinkTimeCodeGeneration.Default);
        }
    }

    public abstract class AssetTool : CommonProject
    {
        // The solution of this repository turns this off. There, the tools use the normal DLL, also in Debug.
        public static bool IsForApplication = true;

        protected AssetTool(string name) : base(name, Path.Combine(Folders.Synesthesia3D, "tools"),
            Target.For(IsForApplication ? Optimization.Release : Optimization.Debug | Optimization.Release))
        {
            SourceRootPath = Path.Combine(Folders.Synesthesia3D, "tools", name.ToLowerInvariant());
            AdditionalSourceRootPaths.Add(Path.Combine(Folders.Synesthesia3D, @"tools\common"));
            NoneFiles.Add(Path.Combine(Folders.Synesthesia3D, @"tools\vcpkg.json"));
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);
            conf.Output = Configuration.OutputType.Exe;
            conf.SolutionFolder = "Tools";
            conf.Options.Add(Options.Vc.Linker.SubSystem.Console);
            conf.Options.Add(Options.Vc.Compiler.CppLanguageStandard.CPP17); // for assimp's headers
            AddPrecompiledHeader(conf);
            conf.IncludePrivatePaths.Add("[project.SourceRootPath]");
            conf.IncludePrivatePaths.Add(Folders.Synesthesia3D);
            conf.AddPrivateDependency<AssetToolLibraries>(target);

            if (IsForApplication)
            {
                conf.TargetPath = Folders.Tools;
                conf.AddPrivateDependency<Synesthesia3DForTools>(target);
            }
            else
            {
                conf.AddPrivateDependency<Synesthesia3D>(target);
            }
        }
    }

    [Sharpmake.Generate]
    public class ModelCompiler : AssetTool
    {
        public ModelCompiler() : base("ModelCompiler")
        {
        }
    }

    [Sharpmake.Generate]
    public class TextureCompiler : AssetTool
    {
        public TextureCompiler() : base("TextureCompiler")
        {
        }
    }

    // Compiles models and textures into the run folder, each in a build step of its own. It only exists in Release,
    // so that this happens once for all configurations of the application.
    public abstract class AssetProject : CommonProject
    {
        protected AssetProject(string name, string folder) : base(name, folder, Target.For(Optimization.Release))
        {
            SourceRootPath = folder;
            SourceFilesExtensions.Add(".obj", ".mtl", ".dds", ".jpg", ".png", ".tga");

            // Without a type, Visual Studio would take the models for object files and link them
            CustomProperties.Add("ConfigurationType", "Utility");
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);
            conf.Output = Configuration.OutputType.None;
            conf.CustomProperties.Add("OutDir", conf.IntermediatePath + @"\");
            conf.CustomProperties.Add("IntDir", conf.IntermediatePath + @"\");
            conf.AddPrivateDependency<ModelCompiler>(target, DependencySetting.OnlyBuildOrder);
            conf.AddPrivateDependency<TextureCompiler>(target, DependencySetting.OnlyBuildOrder);
        }

        protected BuildStep CompileModel(Configuration conf, string file)
        {
            return Compile(conf, file, "ModelCompiler", "", ".s3dmdl");
        }

        protected BuildStep CompileTexture(Configuration conf, string file, string format, int mipCount = 0)
        {
            return Compile(conf, file, "TextureCompiler", $"-f {format} -mip {mipCount}", ".s3dtex");
        }

        private BuildStep Compile(Configuration conf, string file, string tool, string arguments, string extension)
        {
            string source = Path.Combine(SourceRootPath, file);
            string output = Path.Combine(Folders.Run, Path.ChangeExtension(file, extension));
            string log = Path.Combine(Folders.Build, "logs", Path.GetDirectoryName(file));

            var step = new BuildStep("Compiling " + file, source);
            step.Run(Path.Combine(Folders.Tools, tool + ".exe"), $"-q {arguments} -d \"{Path.GetDirectoryName(output)}\" -log \"{log}\" \"{source}\"");
            step.Outputs.Add(output);

            // What decides how the tools write their files. The tools themselves are new after every change in
            // Synesthesia3D, which would compile all assets again.
            step.AdditionalInputs.Add(
                Path.Combine(Folders.Synesthesia3D, "tools", tool, tool + ".cpp"),
                Path.Combine(Folders.Synesthesia3D, @"tools\vcpkg.json"),
                Path.Combine(Folders.Synesthesia3D, @"include\Synesthesia3D\ResourceData.h"),
                Path.Combine(Folders.Synesthesia3D, @"src\core\ResourceSerialization.cpp"),
                Path.Combine(Folders.Synesthesia3D, @"src\core\Texture.cpp"),
                Path.Combine(Folders.Synesthesia3D, @"src\utils\ColorUtility.cpp"));

            conf.CustomFileBuildSteps.Add(step);
            return step;
        }
    }
}
