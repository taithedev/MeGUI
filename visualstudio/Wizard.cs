// What a project needs for a form, and the file template: Add, New Item, MeGUI Form.
using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using Microsoft.VisualStudio.ComponentModelHost;
using Microsoft.VisualStudio.Shell;
using Microsoft.VisualStudio.TemplateWizard;
using NuGet.VisualStudio;

namespace MeGUI.VisualStudio
{
    public static class Setup
    {
        public static string File(EnvDTE.Project p) { ThreadHelper.ThrowIfNotOnUIThread(); try { return p?.FullName ?? ""; } catch (Exception e) when (e is COMException || e is NotImplementedException) { return ""; } }
        public static string Folder(EnvDTE.Project p) { ThreadHelper.ThrowIfNotOnUIThread(); string f = File(p); return f.Length > 0 ? Path.GetDirectoryName(f) + "\\" : null; }
        static string Text(EnvDTE.Project p) { ThreadHelper.ThrowIfNotOnUIThread(); string f = File(p); return System.IO.File.Exists(f) ? System.IO.File.ReadAllText(f) : ""; }
        public static object Property(EnvDTE.Project p, string name) { ThreadHelper.ThrowIfNotOnUIThread(); try { return p?.Properties?.Item(name)?.Value; } catch (Exception e) when (e is COMException || e is ArgumentException || e is NotImplementedException) { return null; } }
        /// <summary>Whether the project takes every file in its folder by itself.</summary>
        public static bool Globs(EnvDTE.Project p) { ThreadHelper.ThrowIfNotOnUIThread(); string t = Text(p); return t.Contains("Sdk=\"") || t.Contains("<Sdk "); }

        /// <summary>The program needs the form beside it.</summary>
        public static void Copied(EnvDTE.ProjectItem item, EnvDTE.Project project)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            if (item == null || Script.Ending(File(project)) == "h" || Text(project).Contains("MeGUI.targets")) return; // C++ starts in the folder of the project, and the template of MeGUI puts forms into the program
            try { EnvDTE.Property p = item.Properties.Item("CopyToOutputDirectory"); if (Convert.ToUInt32(p.Value) == 0) p.Value = 2u; } catch (Exception e) when (e is COMException || e is ArgumentException || e is NotImplementedException) { }
        }
        /// <summary>Gets MeGUI from NuGet, unless the project has it in some way.</summary>
        public static void Package(EnvDTE.Project project)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            string file = File(project);
            if (file.Length == 0) return;
            string id = Script.Ending(file) == "h" ? "MeGUI.Cpp" : "MeGUI.Net";
            if (Has(Text(project), id)) return;
            var parts = (IComponentModel)ServiceProvider.GlobalProvider.GetService(typeof(SComponentModel));
            try
            {
                if (parts.GetService<IVsPackageInstallerServices>().IsPackageInstalled(project, id)) return;
                parts.GetService<IVsPackageInstaller>().InstallPackage(null, project, id, (string)null, false);
            }
            catch (Exception e) { throw new InvalidOperationException("The form is ready, but the package " + id + " could not be added to the project. Add it under Project, Manage NuGet Packages.\n\n" + e.Message); }
        }
        static bool Has(string text, string id) => text.IndexOf(id, StringComparison.OrdinalIgnoreCase) >= 0 || text.Contains("MeGUI.targets") || text.Contains("MeGUI.csproj");
    }

    public sealed class FormWizard : IWizard
    {
        EnvDTE.Project project;
        string name = "", ending = "cs";

        public void RunStarted(object automation, Dictionary<string, string> words, WizardRunKind kind, object[] parameters)
        {
            words.TryGetValue("$rootname$", out string root);
            name = Path.GetFileName(root ?? "Form.megui");
            foreach (string e in new[] { ".megui", ".cs", ".vb", ".h" }) if (name.EndsWith(e, StringComparison.OrdinalIgnoreCase)) { name = name.Substring(0, name.Length - e.Length); break; }
            ending = Path.GetFileName(Path.GetDirectoryName(Path.GetDirectoryName(Path.GetDirectoryName((string)parameters[0])))) switch { "VisualBasic" => "vb", "VC" => "h", _ => "cs" };
            var (call, function, _) = Script.Make("", ending, "ok", "click", "Press me");
            string title = name.Replace("\"", "");
            function = ending == "h" ? function.Replace("\n    }", "\n        form.set(\"hello\", \"It works\");\n    }") : ending == "vb" ? function.Replace("\n    End", "\n        Form.Set(\"hello\", \"It works\")\n    End") : function.Replace("\n        }", "\n            Form.Set(\"hello\", \"It works\");\n        }");
            words["$megui$"] = name; words["$class$"] = Script.Named(name); words["$file$"] = name + ".megui"; words["$title$"] = title;
            words["$calls$"] = call.Replace("\n", "\r\n"); words["$functions$"] = function.Replace("\n", "\r\n");
            words["$namespace$"] = words.TryGetValue("$rootnamespace$", out string space) && space.Length > 0 ? space : "App";
        }
        public bool ShouldAddProjectItem(string path) => true;
        public void ProjectItemFinishedGenerating(EnvDTE.ProjectItem item)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            project = item.ContainingProject;
            string file = item.FileNames[1];
            bool form = file.EndsWith(".megui", StringComparison.OrdinalIgnoreCase);
            string text = File.ReadAllText(file).Replace("$path$", Script.Inside(project, Path.ChangeExtension(file, ".megui"))); // only now it is known in which folder it is
            File.WriteAllText(file, text.Replace("\r", "").Replace("\n", "\r\n"), new UTF8Encoding(!form)); // one kind of line ending, or Visual Studio asks about it
            if (form) Setup.Copied(item, project);
        }
        public void BeforeOpeningFile(EnvDTE.ProjectItem item) { }
        public void ProjectFinishedGenerating(EnvDTE.Project p) { }
        public void RunFinished()
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            try { Setup.Package(project); }
            catch (InvalidOperationException e) { VsShellUtilities.ShowMessageBox(ServiceProvider.GlobalProvider, e.Message, "MeGUI", Microsoft.VisualStudio.Shell.Interop.OLEMSGICON.OLEMSGICON_WARNING, Microsoft.VisualStudio.Shell.Interop.OLEMSGBUTTON.OLEMSGBUTTON_OK, Microsoft.VisualStudio.Shell.Interop.OLEMSGDEFBUTTON.OLEMSGDEFBUTTON_FIRST); }
        }
    }
}
