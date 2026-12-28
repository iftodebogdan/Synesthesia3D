using Sharpmake;

[module: Sharpmake.Include(@"sharpmake\Synesthesia3DTools.sharpmake.cs")]

namespace Synesthesia
{
    [Sharpmake.Generate]
    public class Synesthesia3DSolution : CommonSolution
    {
        public Synesthesia3DSolution() : base("Synesthesia3D")
        {
        }

        [Configure]
        public void ConfigureAll(Configuration conf, Target target)
        {
            conf.AddProject<Synesthesia3D>(target);

            if (target.Optimization != Optimization.Profile)
            {
                conf.AddProject<ModelCompiler>(target);
                conf.AddProject<TextureCompiler>(target);
            }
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
