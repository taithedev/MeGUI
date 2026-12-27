#nullable enable
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.RegularExpressions;
using UnityEditor;
using UnityEditor.Callbacks;
using UnityEngine;

namespace MeGUI
{
    /// <summary>Writes and finds the scripts of a form: one that shows it, and any number with functions for its controls.</summary>
    internal static class MeGUIScripts
    {
        internal sealed class Script { public string Path = "", Text = "", Name = ""; public bool IsView; }
        internal sealed class Function { public string Control = "", Code = ""; }

        private static string Title(string path) => Path.GetFileNameWithoutExtension(path);
        private static string Quote(string s) => "\"" + s.Replace("\\", "\\\\").Replace("\"", "\\\"") + "\"";

        /// <summary>The scripts with [UIForm("...")] for this form, the view first.</summary>
        internal static List<Script> Of(string path)
        {
            var all = new List<Script>();
            string mark = $"[UIForm({Quote(Title(path))})]";
            bool twin = AssetDatabase.FindAssets("t:MeGUIForm", new[] { "Assets" }).Select(AssetDatabase.GUIDToAssetPath).Any(p => p != path && Title(p) == Title(path));
            string where = twin ? Path.GetDirectoryName(path)!.Replace('\\', '/') : "Assets"; // another form has this name, so only the scripts beside this one are its own
            foreach (string guid in AssetDatabase.FindAssets("t:MonoScript", new[] { where }))
            {
                string file = AssetDatabase.GUIDToAssetPath(guid);
                if (!file.EndsWith(".cs", StringComparison.OrdinalIgnoreCase) || !File.Exists(file)) continue;
                string text = File.ReadAllText(file);
                int at = text.IndexOf(mark, StringComparison.Ordinal);
                if (at < 0) continue;
                Match c = Regex.Match(text.Substring(at), @"class\s+(\w+)\s*:\s*(\w+)");
                if (c.Success) all.Add(new Script { Path = file, Text = text, Name = c.Groups[1].Value, IsView = c.Groups[2].Value == nameof(MeGUIView) });
            }
            return all.OrderBy(s => !s.IsView).ThenBy(s => s.Path, StringComparer.Ordinal).ToList();
        }

        /// <summary>A function for each control people can use.</summary>
        internal static List<Function> Functions(string path)
        {
            Form form = Read(path);
            string code = Ui.Str(Native.mg_form_code(form.Name, Native.CodeUnity, 0)).Replace("\r", "");
            return Regex.Matches(code, "    \\[UIEvent\\(\"((?:[^\"\\\\]|\\\\.)*)\"\\)\\]\n.*?\n    }\n", RegexOptions.Singleline).Cast<Match>()
                .Select(m => new Function { Control = Regex.Unescape(m.Groups[1].Value), Code = m.Value }).ToList();
        }
        private static Form Read(string path) => Form.Parse("scripts of " + path, File.ReadAllText(path));
        internal static bool Handles(Script s, string control) => s.Text.Contains($"[UIEvent({Quote(control)})]");

        private static string ClassName(string wanted, string folder)
        {
            string name = Regex.Replace(wanted, @"[^\p{L}\p{Nd}]+(.)?", m => m.Groups[1].Value.ToUpperInvariant());
            if (name.Length == 0 || char.IsDigit(name[0])) name = "Form" + name;
            name = char.ToUpperInvariant(name[0]) + name.Substring(1);
            bool Taken(string n) => File.Exists($"{folder}/{n}.cs") || new[] { "", "UnityEngine.", "MeGUI." }.Any(space => AppDomain.CurrentDomain.GetAssemblies().Any(a => a.GetType(space + n) != null)) || n == nameof(MeGUI);
            if (!Taken(name)) return name;
            for (int i = 2; ; i++) if (!Taken(name + i)) return name + i;
        }
        private static string Write(string folder, string name, string text)
        {
            string file = $"{folder}/{name}.cs";
            File.WriteAllText(file, text);
            return file;
        }

        /// <summary>The script that shows the form, and one with a function for each control. What exists already stays as it is.</summary>
        internal static void Create(string path)
        {
            string folder = Path.GetDirectoryName(path)!.Replace('\\', '/'), title = Title(path);
            List<Script> all = Of(path);
            string? view = null, functions = null;
            if (!all.Exists(s => s.IsView))
            {
                string name = ClassName(title, folder);
                view = Write(folder, name, $"using MeGUI;\n\n// Shows the form \"{title}.megui\". What its controls do is in the scripts with MeGUIFunctions.\n[UIForm({Quote(title)})]\npublic class {name} : MeGUIView\n{{\n}}\n");
            }
            if (!all.Exists(s => !s.IsView)) functions = CreateFunctions(path, Functions(path).Select(f => f.Control), false);
            Import(view, functions);
        }
        private static void Import(params string?[] files) { foreach (string? f in files) if (f != null) AssetDatabase.ImportAsset(f); }

        /// <summary>Another script with functions for some of the controls. Several scripts can handle the same one.</summary>
        internal static string CreateFunctions(string path, IEnumerable<string> controls, bool import = true, string? called = null)
        {
            string folder = Path.GetDirectoryName(path)!.Replace('\\', '/'), title = Title(path), name = ClassName(called ?? title + " Functions", folder);
            var want = new HashSet<string>(controls);
            string body = string.Join("\n", Functions(path).Where(f => want.Contains(f.Control)).Select(f => f.Code));
            string file = Write(folder, name, $"using MeGUI;\nusing UnityEngine;\n\n// What happens when somebody uses \"{title}.megui\". Form reads and changes its controls: Form.Text(\"name\"), Form.Set(\"name\", \"new text\").\n[UIForm({Quote(title)})]\npublic class {name} : MeGUIFunctions\n{{\n{body}}}\n");
            if (import) AssetDatabase.ImportAsset(file);
            return file;
        }

        internal static void OpenOrCreate(string path)
        {
            if (Of(path).Count == 0) Create(path);
            Script? s = Of(path).Find(q => !q.IsView) ?? Of(path).FirstOrDefault();
            if (s != null) Open(s.Path, 1);
        }
        private static void Open(string file, int line) => AssetDatabase.OpenAsset(AssetDatabase.LoadAssetAtPath<MonoScript>(file), line);

        /// <summary>Shows the function of a control in the code editor. If there is none, it is written first.</summary>
        internal static void OpenFunction(string path, string control)
        {
            (string file, int line) = EnsureFunction(path, control);
            Open(file, line);
        }
        internal static (string File, int Line) EnsureFunction(string path, string control)
        {
            if (!Of(path).Exists(s => !s.IsView) && !Of(path).Exists(s => Handles(s, control))) Create(path);
            Script? s = Of(path).Find(q => Handles(q, control));
            if (s == null)
            {
                Function f = Functions(path).Find(q => q.Control == control) ?? throw new InvalidOperationException($"\"{control}\" is no control that people can use");
                s = Of(path).Find(q => !q.IsView) ?? throw new InvalidOperationException("its script was not found");
                Add(s, f);
            }
            int at = s.Text.IndexOf($"[UIEvent({Quote(control)})]", StringComparison.Ordinal);
            return (s.Path, s.Text.Take(at).Count(c => c == '\n') + 2);
        }
        /// <summary>Puts a function at the end of the class.</summary>
        internal static void Add(Script s, Function f)
        {
            int start = s.Text.IndexOf("class " + s.Name, StringComparison.Ordinal), end = End(s.Text, start);
            if (end < 0) throw new InvalidOperationException($"{s.Path} has no complete class {s.Name}");
            string code = f.Code, name = Regex.Match(code, @"void (\w+)\(").Groups[1].Value;
            for (int i = 2; Regex.IsMatch(s.Text, $@"\b{name}\s*\("); i++) { string next = Regex.Replace(name, @"\d*$", "") + i; code = code.Replace("void " + name + "(", "void " + next + "("); name = next; }
            bool windows = s.Text.Contains("\r\n"), empty = s.Text.Substring(0, end).TrimEnd().EndsWith("{", StringComparison.Ordinal);
            string text = s.Text.Substring(0, end).TrimEnd() + (empty ? "\n" : "\n\n") + code + s.Text.Substring(end);
            s.Text = windows ? text.Replace("\r\n", "\n").Replace("\n", "\r\n") : text;
            File.WriteAllText(s.Path, s.Text);
            AssetDatabase.ImportAsset(s.Path);
        }
        /// <summary>Where the last brace of a class is. Braces in texts and comments do not count.</summary>
        private static int End(string t, int at)
        {
            int depth = 0;
            for (int i = Math.Max(at, 0); i < t.Length; i++)
            {
                char c = t[i];
                if (c == '/' && i + 1 < t.Length && t[i + 1] == '/') { i = t.IndexOf('\n', i); if (i < 0) return -1; }
                else if (c == '/' && i + 1 < t.Length && t[i + 1] == '*') { i = t.IndexOf("*/", i + 2, StringComparison.Ordinal) + 1; if (i <= 0) return -1; }
                else if (c == '"' && i > 0 && (t[i - 1] == '@' || (t[i - 1] == '$' && i > 1 && t[i - 2] == '@'))) { for (i++; i < t.Length; i++) if (t[i] == '"') { if (i + 1 < t.Length && t[i + 1] == '"') i++; else break; } }
                else if (c == '"' || c == '\'') { for (i++; i < t.Length && t[i] != c && t[i] != '\n'; i++) if (t[i] == '\\') i++; }
                else if (c == '{') depth++;
                else if (c == '}' && --depth == 0) return i;
            }
            return -1;
        }

        private const string Waiting = "MeGUI.Place";
        /// <summary>An object with the form and all its scripts. New scripts have to compile first, then it goes on by itself.</summary>
        internal static void Place(string path)
        {
            Create(path);
            if (!TryPlace(path)) { SessionState.SetString(Waiting, path); AssetDatabase.Refresh(); }
        }
        [DidReloadScripts]
        private static void Reloaded()
        {
            string path = SessionState.GetString(Waiting, "");
            if (path.Length == 0) return;
            SessionState.EraseString(Waiting);
            EditorApplication.delayCall += () => { if (!TryPlace(path)) Debug.LogWarning($"MeGUI: the scripts of {path} do not compile yet. Fix them, then press \"Put it into the scene\" again."); };
        }
        internal static bool TryPlace(string path)
        {
            var asset = AssetDatabase.LoadAssetAtPath<MeGUIForm>(path);
            List<Type?> types = Of(path).Select(s => AssetDatabase.LoadAssetAtPath<MonoScript>(s.Path)?.GetClass()).ToList();
            if (asset == null || types.Count == 0 || types.Contains(null) || !typeof(MeGUIView).IsAssignableFrom(types[0])) return false;
#if UNITY_2023_1_OR_NEWER
            var old = UnityEngine.Object.FindObjectsByType<MeGUIView>(FindObjectsSortMode.None).FirstOrDefault(v => v.file == asset);
#else
            var old = UnityEngine.Object.FindObjectsOfType<MeGUIView>().FirstOrDefault(v => v.file == asset);
#endif
            GameObject o = old != null ? old.gameObject : new GameObject(Title(path));
            if (old == null) { Undo.RegisterCreatedObjectUndo(o, "Put the form into the scene"); ((MeGUIView)o.AddComponent(types[0]!)).file = asset; }
            foreach (Type? t in types.Skip(1)) if (!typeof(MeGUIView).IsAssignableFrom(t) && typeof(Component).IsAssignableFrom(t) && o.GetComponent(t!) == null) Undo.AddComponent(o, t!);
            EditorUtility.SetDirty(o);
            if (!Application.isPlaying) UnityEditor.SceneManagement.EditorSceneManager.MarkSceneDirty(o.scene);
            Selection.activeGameObject = o;
            return true;
        }
    }
}
