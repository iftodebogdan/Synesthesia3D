using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.CompilerServices;
using System.Text.Json;
using Sharpmake;

namespace Synesthesia
{
    [Fragment, Flags]
    public enum Optimization
    {
        Debug = 1 << 0,
        Profile = 1 << 1,
        Release = 1 << 2,
    }

    public class Target : ITarget
    {
        public Platform Platform;
        public DevEnv DevEnv;
        public Optimization Optimization;

        public static Target All => For(Optimization.Debug | Optimization.Profile | Optimization.Release);

        public static Target For(Optimization optimization)
        {
            return new Target { Platform = Platform.win64, DevEnv = DevEnv.vs2026, Optimization = optimization };
        }

        public override string Name => Optimization.ToString();
    }

    public static partial class Folders
    {
        // The repository that is being built. Everything generated goes into its build folder.
        public static string Root;

        public static string Build => Path.Combine(Root, "build");
        public static string Run => Path.Combine(Build, "run");
        public static string Tools => Path.Combine(Build, "tools");

        public static readonly string Synesthesia3D = Path.GetDirectoryName(OfThisScript());

        public static string OfThisScript([CallerFilePath] string script = "")
        {
            return Path.GetDirectoryName(script);
        }
    }

    public abstract class CommonProject : Project
    {
        private readonly string _folder;

        // The sources are in the subfolder "src", unless a project changes SourceRootPath
        protected CommonProject(string name, string folder, Target targets = null) : base(typeof(Target))
        {
            _folder = folder;
            Name = name;
            SourceRootPath = Path.Combine(folder, "src");
            IsFileNameToLower = false;
            IsTargetFileNameToLower = false;
            AddTargets(targets ?? Target.All);
        }

        [Configure]
        public virtual void ConfigureAll(Configuration conf, Target target)
        {
            conf.ProjectPath = Path.Combine(Folders.Build, "projects");
            conf.IntermediatePath = Path.Combine(Folders.Build, "obj", "[target.Optimization]", "[project.Name]");
            conf.TargetPath = Path.Combine(Folders.Build, "bin", "[target.Optimization]");
            conf.TargetLibraryPath = "[conf.IntermediatePath]";
            conf.CustomPropsFiles.Add(Path.Combine(Folders.Synesthesia3D, @"sharpmake\BuildSteps.props"));

            // "+nul" gives the copy the current time. With the time of the original, every build would copy again.
            conf.CreateTargetCopyCommand = (source, folder, workingPath) =>
                $"copy /y /b \"{source}\"+nul \"{Path.Combine(folder, Path.GetFileName(source))}\" >nul";

            conf.DefaultOption = target.Optimization == Optimization.Debug ? Options.DefaultTarget.Debug : Options.DefaultTarget.Release;

            // Many of Sharpmake's defaults differ from Visual Studio's
            conf.Options.Add(Options.Vc.General.WindowsTargetPlatformVersion.Latest);
            conf.Options.Add(Options.Vc.General.CharacterSet.Default);
            conf.Options.Add(Options.Vc.General.WarningLevel.Level3);
            conf.Options.Add(Options.Vc.General.TreatWarningsAsErrors.Enable);
            conf.Options.Add(Options.Vc.Compiler.CppLanguageStandard.CPP20);
            conf.Options.Add(Options.Vc.Compiler.Exceptions.Enable);
            conf.Options.Add(Options.Vc.Compiler.RTTI.Enable);
            conf.Options.Add(Options.Vc.Compiler.FloatingPointModel.Precise);
            conf.Options.Add(Options.Vc.Compiler.BufferSecurityCheck.Enable);
            conf.Options.Add(Options.Vc.Compiler.Inline.Default);
            conf.Options.Add(Options.Vc.Compiler.FavorSizeOrSpeed.Neither);
            conf.Options.Add(Options.Vc.Compiler.FunctionLevelLinking.Enable);
            conf.Options.Add(Options.Vc.Linker.SubSystem.Windows);
            conf.Options.Add(Options.Vc.Linker.GenerateMapFile.Disable);

            conf.Defines.Add("WIN32", "_WINDOWS");
            conf.Defines.Add("NOMINMAX"); // GLM and the standard library have functions with these names
            conf.Defines.Add("GLM_FORCE_CTOR_INIT"); // vectors start as zero, matrices as identity

            if (target.Optimization == Optimization.Debug)
            {
                conf.Options.Add(Options.Vc.General.DebugInformation.ProgramDatabaseEnC);
                conf.Options.Add(Options.Vc.Compiler.RuntimeLibrary.MultiThreadedDebugDLL);
                conf.Options.Add(Options.Vc.Compiler.RuntimeChecks.Both);
                conf.Options.Add(Options.Vc.Compiler.Intrinsic.Disable);
                conf.Options.Add(Options.Vc.Linker.Incremental.Enable);
            }
            else
            {
                conf.Options.Add(Options.Vc.Compiler.RuntimeLibrary.MultiThreadedDLL);
                conf.Options.Add(Options.Vc.Compiler.Optimization.MaximizeSpeed);
            }

            if (target.Optimization == Optimization.Profile)
            {
                conf.Defines.Add("_PROFILE");
                conf.AdditionalLinkerOptions.Add("/PROFILE");
            }
        }

        protected static void OptimizeWholeProgram(Configuration conf, Target target)
        {
            if (target.Optimization == Optimization.Debug)
                return;

            conf.Options.Add(Options.Vc.General.WholeProgramOptimization.LinkTime);
            conf.Options.Add(Options.Vc.Linker.LinkTimeCodeGeneration.UseFastLinkTimeCodeGeneration);
        }

        protected static void AddPrecompiledHeader(Configuration conf)
        {
            conf.PrecompHeader = "stdafx.h";
            conf.PrecompSource = "stdafx.cpp";
        }

        // Shows the files in Visual Studio in the same folders as on disk
        public override bool ResolveFilterPath(string relativePath, out string filterPath)
        {
            filterPath = Path.GetRelativePath(_folder, Path.GetFullPath(Path.Combine(SourceRootPath, relativePath)));
            return true;
        }
    }

    // A library that comes as headers and binaries
    public abstract class ExternalLibrary : Project
    {
        protected ExternalLibrary() : base(typeof(Target))
        {
            AddTargets(Target.All);
        }

        [Configure]
        public abstract void ConfigureAll(Configuration conf, Target target);
    }

    // The libraries of a vcpkg.json. vcpkg builds them from source, as static libraries for Debug and Release.
    public abstract class VcpkgLibraries : ExternalLibrary
    {
        protected const string Triplet = "x64-windows-static-md";
        private static readonly object InstallLock = new object();

        private readonly string _manifestFolder;

        protected VcpkgLibraries(string manifestFolder)
        {
            _manifestFolder = manifestFolder;
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            string installed = Install();
            string libraries = Path.Combine(installed, target.Optimization == Optimization.Debug ? @"debug\lib" : "lib");

            conf.IncludePaths.Add(Path.Combine(installed, "include"));
            conf.LibraryPaths.Add(libraries);
            conf.LibraryFiles.AddRange(Directory.GetFiles(libraries, "*.lib").Select(Path.GetFileName));
        }

        private string Install()
        {
            string vcpkg = Environment.GetEnvironmentVariable("VCPKG_ROOT")
                ?? throw new Error("VCPKG_ROOT is not set. Run Sharpmake through generate.bat.");
            string manifest = File.ReadAllText(Path.Combine(_manifestFolder, "vcpkg.json"));
            string name = JsonDocument.Parse(manifest).RootElement.GetProperty("name").GetString();
            string root = Path.Combine(Folders.Build, "libraries", name);

            // Without this, vcpkg would need seconds every time to find out that there is nothing to do
            string stateFile = Path.Combine(root, "installed.txt");
            string state = $"{Path.GetFileName(vcpkg)} {Triplet}\n{manifest}";
            string ports = Path.Combine(_manifestFolder, "external", "vcpkg-ports"); // recipes of our own
            if (Directory.Exists(ports))
                state += string.Concat(Directory.GetFiles(ports, "*", SearchOption.AllDirectories).Select(File.ReadAllText));

            lock (InstallLock)
            {
                if (!File.Exists(stateFile) || File.ReadAllText(stateFile) != state)
                {
                    Console.WriteLine($"Installing the libraries of {_manifestFolder}. The first time on a PC, this takes minutes.");
                    RunVcpkg(vcpkg, root);

                    // Headers can have the date of the original. Visual Studio would not notice that they are new.
                    foreach (string header in Directory.GetFiles(Path.Combine(root, Triplet, "include"), "*", SearchOption.AllDirectories))
                        File.SetLastWriteTime(header, DateTime.Now);

                    File.WriteAllText(stateFile, state);
                }
            }

            return Path.Combine(root, Triplet);
        }

        private void RunVcpkg(string vcpkg, string root)
        {
            // vcpkg keeps the finished libraries there too, for all folders on this PC
            string shared = Path.Combine(Environment.GetEnvironmentVariable("LOCALAPPDATA"), "vcpkg");
            string buildTrees = Path.Combine(shared, "buildtrees");

            string[] arguments =
            {
                "install", "--triplet=" + Triplet, "--host-triplet=" + Triplet, "--no-print-usage",
                "--x-manifest-root=" + _manifestFolder, "--x-install-root=" + root,
                "--downloads-root=" + Path.Combine(shared, "downloads"), "--x-buildtrees-root=" + buildTrees,
                "--x-packages-root=" + Path.Combine(shared, "packages"), "--clean-packages-after-build",
            };

            bool TryInstall()
            {
                using Process process = Process.Start(Path.Combine(vcpkg, "vcpkg.exe"), arguments);
                process.WaitForExit();
                return process.ExitCode == 0;
            }

            // A virus scanner can keep vcpkg from renaming a new folder. The second try continues where the first one stopped.
            if (!TryInstall() && !TryInstall())
                throw new Error($"vcpkg could not install the libraries of {_manifestFolder}");

            // The object files take gigabytes. The sources next to them stay, for stepping through the libraries.
            foreach (string port in Directory.GetDirectories(buildTrees))
                foreach (string objects in Directory.GetDirectories(port, Triplet + "-*"))
                    Directory.Delete(objects, true);
        }
    }

    public abstract class CommonSolution : Solution
    {
        protected CommonSolution(string name, Target targets = null) : base(typeof(Target))
        {
            Name = name;
            IsFileNameToLower = false;
            ExtraItems.Add("Build", new Strings(Directory.GetFiles(Folders.Root, "*.sharpmake.cs", SearchOption.AllDirectories)));
            AddTargets(targets ?? Target.All);
        }
    }

    // Runs programs to make files out of another file, when that or another input is newer than the outputs, or
    // when the commands have changed. Sharpmake's own class only has one program and one output.
    public class BuildStep : Project.Configuration.CustomFileBuildStep
    {
        public readonly List<string> Outputs = new List<string>();

        public BuildStep(string description, string input)
        {
            Description = description;
            KeyInput = input;
            UseExecutableFromSystemPath = true; // also works with full paths
        }

        // Only runs if the programs before it have succeeded
        public void Run(string program, string arguments)
        {
            if (Executable.Length == 0)
            {
                Executable = program;
                ExecutableArguments = arguments;
            }
            else
            {
                ExecutableArguments += $" && \"{program}\" {arguments}";
            }
        }

        public void CopyInputTo(string folder)
        {
            Run("xcopy", $"/y /q \"{KeyInput}\" \"{folder}\\\" >nul");
            Outputs.Add(Path.Combine(folder, Path.GetFileName(KeyInput)));
        }

        public override Project.Configuration.CustomFileBuildStepData MakePathRelative(Resolver resolver, Func<string, bool, string> makeRelative)
        {
            Project.Configuration.CustomFileBuildStepData data = base.MakePathRelative(resolver, makeRelative);
            data.Output = string.Join(";", Outputs.Select(output => makeRelative(output, true)));
            return data;
        }
    }
}
