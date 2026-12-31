using Sharpmake;

[module: Sharpmake.Include(@"sharpmake\Synesthesia3DTools.sharpmake.cs")]
[module: Sharpmake.Include(@"sharpmake\Synesthesia3DTests.sharpmake.cs")]

namespace Synesthesia
{
    [Sharpmake.Generate]
    public class Synesthesia3DSolution : CommonSolution
    {
        public Synesthesia3DSolution() : base("Synesthesia3D", Target.For(Optimization.Debug | Optimization.Release))
        {
        }

        [Configure]
        public void ConfigureAll(Configuration conf, Target target)
        {
            conf.AddProject<Synesthesia3D>(target);
            conf.AddProject<ModelCompiler>(target);
            conf.AddProject<TextureCompiler>(target);
            conf.AddProject<Synesthesia3DTests>(target);
        }

        [Sharpmake.Main]
        public static void SharpmakeMain(Arguments arguments)
        {
            Folders.Root = Folders.OfThisScript();
            AssetTool.IsForApplication = false;
            arguments.Generate<Synesthesia3DSolution>();
        }
    }
}
