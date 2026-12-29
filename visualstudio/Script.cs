// The script of a form: a file beside it that says what its controls do. The form itself stays free of code.
using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using Microsoft.VisualStudio.Shell;

namespace MeGUI.VisualStudio
{
    public static class Script
    {
        const string Calls = "[MeGUI calls]", Functions = "[MeGUI functions]";
        static string Folder => Path.GetDirectoryName(typeof(Script).Assembly.Location);

        /// <summary>The ending of a script in this project: cs, vb or h.</summary>
        public static string Ending(string project)
        {
            string e = Path.GetExtension(project ?? "").ToLowerInvariant();
            return e == ".vbproj" ? "vb" : e == ".vcxproj" || e == ".vcxitems" ? "h" : "cs";
        }
        public static string Beside(string form, string ending) => Path.ChangeExtension(form, ending);

        /// <summary>A name that every language takes.</summary>
        public static string Named(string s)
        {
            s = Regex.Replace(s, @"[^\p{L}\p{Nd}_]+", "_");
            return s.Length == 0 || char.IsDigit(s[0]) ? "_" + s : s;
        }
        static string Quote(string s, string ending) => ending == "vb" ? "\"" + s.Replace("\"", "\"\"") + "\"" : "\"" + s.Replace("\\", "\\\\").Replace("\"", "\\\"") + "\"";

        /// <summary>The line that asks for a control, and the function it calls.</summary>
        public static (string Call, string Function, string Name) Make(string text, string ending, string control, string gives, string label)
        {
            bool click = gives == "click";
            string name = Named(control) + (ending == "h" ? click ? "_click" : "_changed" : click ? "_Click" : "_Changed"), first = name, q = Quote(control, ending);
            for (int i = 2; Regex.IsMatch(text, @"\b" + Regex.Escape(name) + @"\s*\(", RegexOptions.IgnoreCase); i++) name = first + i;
            string what = Regex.Replace(label.Length > 0 ? label : control, @"\s+", " ").Trim();
            if (what.Length > 60) what = what.Substring(0, 60) + "...";
            what = "\"" + what.Replace("\\", "/") + "\"" + (click ? " was clicked" : " was changed"); // a line that ends with \ would go on in C++
            if (ending == "h")
            {
                string take = click ? "" : gives == "switch" ? "form.on(" + q + ")" : gives == "number" ? "form.number(" + q + ")" : gives == "choice" ? "(int)form.number(" + q + ")" : "form.text(" + q + ")";
                string into = click ? "" : gives == "switch" ? "bool on" : gives == "number" ? "float value" : gives == "choice" ? "int index" : "const std::string& text";
                return ($"        if (form.event({q})) {name}({take});\n", $"    void {name}({into}) {{\n        // {what}\n    }}\n\n", name);
            }
            string read = click ? "" : gives == "switch" ? $"Form.On({q})" : gives == "number" ? $"Form.Number({q})" : gives == "choice" ? ending == "vb" ? $"CInt(Form.Number({q}))" : $"(int)Form.Number({q})" : $"Form.Text({q})";
            if (ending == "vb")
            {
                string into = click ? "" : gives == "switch" ? "isOn As Boolean" : gives == "number" ? "value As Single" : gives == "choice" ? "index As Integer" : "text As String";
                return ($"        If Form.Event({q}) Then {name}({read})\n", $"    Private Sub {name}({into})\n        ' {what}\n    End Sub\n\n", name);
            }
            else
            {
                string into = click ? "" : gives == "switch" ? "bool on" : gives == "number" ? "float value" : gives == "choice" ? "int index" : "string text";
                return ($"            if (Form.Event({q})) {name}({read});\n", $"        private void {name}({into})\n        {{\n            // {what}\n        }}\n\n", name);
            }
        }

        /// <summary>The line of the function that a control has already, counted from 1. 0 = none.</summary>
        public static int Find(string text, string ending, string control)
        {
            Match m = Regex.Match(text, @"\bevent\s*\(\s*" + Regex.Escape(Quote(control, ending)) + @"\s*\)\s*(?:\)|\bThen\b)?\s*\{?\s*([\p{L}_][\p{L}\p{Nd}_]*)?\s*(\()?", RegexOptions.IgnoreCase);
            if (!m.Success) return 0;
            if (m.Groups[2].Success)
            {
                Match f = Regex.Match(text, @"\b(?:void|Sub|Task)\s+" + Regex.Escape(m.Groups[1].Value) + @"\s*\(", RegexOptions.IgnoreCase);
                if (f.Success) return Line(text, f.Index);
            }
            return Line(text, m.Index);
        }
        static int Line(string text, int at) => text.Take(at).Count(c => c == '\n') + 1;

        /// <summary>A new script, from the same file that the template of Visual Studio uses.</summary>
        public static string New(string ending, string space, string form, string path)
        {
            string kind = ending == "vb" ? "VisualBasic" : ending == "h" ? "VC" : "CSharp";
            string s = File.ReadAllText(Path.Combine(Folder, "ItemTemplates", kind, "1033", "MeGUIForm", "Form." + ending));
            return s.Replace("$calls$", "").Replace("$functions$", "").Replace("$class$", Named(Path.GetFileNameWithoutExtension(form))).Replace("$file$", Path.GetFileName(form)).Replace("$namespace$", space).Replace("$path$", path).Replace("\r", "").Replace("\n", "\r\n");
        }
        /// <summary>Where the form is, seen from the project. The program finds it there too.</summary>
        public static string Inside(EnvDTE.Project project, string form)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            string root = Setup.Folder(project);
            return root != null && form.StartsWith(root, StringComparison.OrdinalIgnoreCase) ? form.Substring(root.Length) : Path.GetFileName(form);
        }
        static string Space(EnvDTE.Project project)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            string s = Setup.Property(project, "RootNamespace") as string;
            if (string.IsNullOrEmpty(s)) s = project?.Name ?? "App";
            return string.Join(".", s.Split('.').Select(Named));
        }

        /// <summary>The script of the form. If there is none, it is written. One that exists stays as it is.</summary>
        public static string Ensure(EnvDTE.Project project, string form)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            string ending = Ending(Setup.File(project)), file = Beside(form, ending);
            if (File.Exists(file)) return file;
            File.WriteAllText(file, New(ending, Space(project), form, Inside(project, form)), new UTF8Encoding(true));
            if (project != null && !Setup.Globs(project)) project.ProjectItems.AddFromFile(file);
            return file;
        }

        /// <summary>Opens the script, at the function of a control if one is named. A function that is not there yet is written first.</summary>
        public static void Show(EnvDTE.DTE dte, EnvDTE.Project project, string form, string control, string gives, string label)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            string file = Ensure(project, form), ending = Path.GetExtension(file).Substring(1);
            VsShellUtilities.OpenDocument(ServiceProvider.GlobalProvider, file, Microsoft.VisualStudio.VSConstants.LOGVIEWID.Code_guid, out _, out _, out Microsoft.VisualStudio.Shell.Interop.IVsWindowFrame frame);
            frame?.Show();
            if (control == null) return;
            if (!(dte.Documents.Item(file)?.Object("TextDocument") is EnvDTE.TextDocument doc)) throw new InvalidOperationException(Path.GetFileName(file) + " could not be opened as text.");
            string text = Text(doc);
            int line = Find(text, ending, control);
            if (line == 0)
            {
                int calls = text.IndexOf(Calls, StringComparison.Ordinal), functions = text.IndexOf(Functions, StringComparison.Ordinal);
                var (call, function, _) = Make(text, ending, control, gives, label);
                if (calls < 0 || functions < 0)
                {
                    System.Windows.Forms.Clipboard.SetText((call + "\n" + function).Replace("\n", "\r\n"));
                    throw new InvalidOperationException(Path.GetFileName(file) + " has no line with " + Calls + " and " + Functions + ", so the designer does not know where the function of \"" + control + "\" belongs.\n\nIts code is on the clipboard: the first line goes where every frame passes, the rest beside your other functions.");
                }
                int a = Line(text, calls), b = Line(text, functions);
                string end = doc.StartPoint.CreateEditPoint().GetText(doc.EndPoint).Contains("\r\n") ? "\r\n" : "\n"; // the line endings that the file has
                foreach (var (at, what) in new[] { (a, call), (b, function) }.OrderByDescending(p => p.Item1)) // from below, so the line above stays where it is
                {
                    EnvDTE.EditPoint p = doc.StartPoint.CreateEditPoint();
                    p.MoveToLineAndOffset(at, 1);
                    p.Insert(what.Replace("\n", end));
                }
                line = Find(Text(doc), ending, control);
            }
            if (line > 0) { doc.Selection.MoveToLineAndOffset(Math.Min(line + (ending == "cs" ? 2 : 1), doc.EndPoint.Line), 1); doc.Selection.EndOfLine(); }
        }
        static string Text(EnvDTE.TextDocument doc) { ThreadHelper.ThrowIfNotOnUIThread(); return doc.StartPoint.CreateEditPoint().GetText(doc.EndPoint).Replace("\r\n", "\n"); }
    }
}
