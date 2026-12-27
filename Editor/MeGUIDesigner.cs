#nullable enable
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using UnityEditor;
using Debug = UnityEngine.Debug;

namespace MeGUI
{
    /// <summary>
    /// Starts the MeGUI designer, a program of its own in the folder Designer~ of this package. It stays open while the game runs and while scripts compile.
    /// The two talk through files, because everything else ends when Unity reloads the scripts: the form itself, and one with a line for each wish.
    /// </summary>
    [InitializeOnLoad]
    internal static class MeGUIDesigner
    {
        private const string Key = "MeGUI.Designers"; // of each designer that runs: number of the process, when the form was saved, and its path
        internal const string Wishes = "Library/MeGUI/designer.txt";
        private static double _next;

        static MeGUIDesigner() => EditorApplication.update += Update;

        /// <summary>The program, or null when this package has none for this system.</summary>
        internal static string? Program
        {
            get
            {
                string? home = UnityEditor.PackageManager.PackageInfo.FindForAssembly(typeof(MeGUIDesigner).Assembly)?.resolvedPath;
#if UNITY_EDITOR_WIN
                const string file = "win-x64/megui_designer.exe";
#elif UNITY_EDITOR_OSX
                const string file = "osx/megui_designer";
#else
                const string file = "linux-x64/megui_designer";
#endif
                string? path = home == null ? null : Path.GetFullPath(Path.Combine(home, "Designer~", file));
                return path != null && File.Exists(path) ? path : null;
            }
        }

        [MenuItem("Window/MeGUI Designer")]
        private static void Menu() => Open(Selection.activeObject is MeGUIForm form ? AssetDatabase.GetAssetPath(form) : "");

        /// <summary>Opens a form. An empty path is a new one.</summary>
        internal static void Open(string path)
        {
            string? program = Program;
            if (program == null) { MeGUIDesignerWindow.Open(path); return; } // a system without the program: the designer in a window of Unity
            List<Running> all = Load();
            if (path.Length > 0 && all.Find(r => r.Path == path) is { } old && Find(old.Process) is { } p) { Show(p); return; }
            try
            {
#if !UNITY_EDITOR_WIN
                Process.Start("chmod", $"+x \"{program}\"")?.WaitForExit(2000); // archives of packages do not keep it
#endif
                Directory.CreateDirectory(Path.GetDirectoryName(Wishes)!);
                string full = path.Length > 0 ? Path.GetFullPath(path) : "";
                using Process? started = Process.Start(new ProcessStartInfo(program, $"\"{full}\" --project \"{Path.GetFullPath(Wishes)}\"") { UseShellExecute = false, WorkingDirectory = Path.GetFullPath("Assets") });
                if (started == null) throw new InvalidOperationException("the program did not start");
                all.RemoveAll(r => r.Path == path);
                all.Add(new Running { Process = started.Id, Saved = Stamp(path), Path = path });
                Save(all);
            }
            catch (Exception e) { Debug.LogError($"MeGUI: the designer did not start ({e.Message}). It opens inside Unity instead."); MeGUIDesignerWindow.Open(path); }
        }

        private sealed class Running { public int Process; public long Saved; public string Path = ""; }
        private static List<Running> Load() => SessionState.GetString(Key, "").Split('\n').Select(l => l.Split(new[] { '|' }, 3)).Where(f => f.Length == 3).Select(f => new Running { Process = int.Parse(f[0]), Saved = long.Parse(f[1]), Path = f[2] }).ToList();
        private static void Save(List<Running> all) => SessionState.SetString(Key, string.Join("\n", all.Select(r => $"{r.Process}|{r.Saved}|{r.Path}")));
        private static long Stamp(string path) => path.Length > 0 && File.Exists(path) ? File.GetLastWriteTimeUtc(path).Ticks : 0;
        private static Process? Find(int id)
        {
            try { Process p = Process.GetProcessById(id); return !p.HasExited && p.ProcessName.StartsWith("megui_designer", StringComparison.Ordinal) ? p : null; } // numbers are used again
            catch (Exception) { return null; }
        }
        /// <summary>The process that has a form open, or 0.</summary>
        internal static int ProcessOf(string path) => Load().Find(r => r.Path == path) is { } r && Find(r.Process) != null ? r.Process : 0;

        private static void Update()
        {
            if (EditorApplication.timeSinceStartup < _next) return;
            _next = EditorApplication.timeSinceStartup + .25;
            if (SessionState.GetString(Key, "").Length > 0) Follow();
            if (File.Exists(Wishes)) Listen();
        }
        internal static void Follow() // takes over what was saved, without a click on Unity
        {
            List<Running> all = Load();
            bool changed = false;
            foreach (Running r in all.ToArray())
            {
                long now = Stamp(r.Path);
                if (now != 0 && now != r.Saved) { r.Saved = now; changed = true; AssetDatabase.ImportAsset(r.Path); }
                if (Find(r.Process) == null) { all.Remove(r); changed = true; }
            }
            if (changed) Save(all);
        }
        internal static void Listen()
        {
            string[] lines;
            try { lines = File.ReadAllLines(Wishes); File.Delete(Wishes); } catch (IOException) { return; } // being written, so in a moment
            foreach (string line in lines)
            {
                string[] part = line.Split('\t');
                string? path = part.Length > 1 ? Inside(part[part.Length - 1]) : null;
                if (path == null) { Debug.LogWarning("MeGUI: save the form inside the Assets folder of this project first. Then it can have scripts."); continue; }
                AssetDatabase.ImportAsset(path);
                try { if (part[0] == "function" && part.Length > 2) MeGUIScripts.OpenFunction(path, part[1]); else if (part[0] == "scripts") MeGUIScripts.OpenOrCreate(path); }
                catch (Exception e) { Debug.LogError($"MeGUI: {path}: {e.Message}"); }
            }
        }
        /// <summary>A path as Unity has it, or null when it is somewhere else.</summary>
        internal static string? Inside(string full)
        {
            if (full.Length == 0) return null;
            string home = Path.GetFullPath(".").Replace('\\', '/').TrimEnd('/') + "/", path = Path.GetFullPath(full).Replace('\\', '/');
            return path.StartsWith(home + "Assets/", StringComparison.OrdinalIgnoreCase) && File.Exists(path) ? path.Substring(home.Length) : null;
        }

#if UNITY_EDITOR_WIN
        [System.Runtime.InteropServices.DllImport("user32.dll")] private static extern bool SetForegroundWindow(IntPtr window);
        [System.Runtime.InteropServices.DllImport("user32.dll")] private static extern bool ShowWindow(IntPtr window, int how);
        [System.Runtime.InteropServices.DllImport("user32.dll")] private static extern bool IsIconic(IntPtr window);
        [System.Runtime.InteropServices.DllImport("user32.dll")] private static extern bool IsWindowVisible(IntPtr window);
        [System.Runtime.InteropServices.DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr window, out int process);
        [System.Runtime.InteropServices.DllImport("user32.dll", CharSet = System.Runtime.InteropServices.CharSet.Unicode)] private static extern IntPtr FindWindowExW(IntPtr parent, IntPtr after, string? kind, string? title);
        [System.Runtime.InteropServices.DllImport("user32.dll", CharSet = System.Runtime.InteropServices.CharSet.Unicode)] private static extern int GetWindowTextW(IntPtr window, System.Text.StringBuilder text, int size);
        private static IntPtr WindowOf(int process) // Process.MainWindowHandle is always empty in Unity
        {
            for (IntPtr w = FindWindowExW(IntPtr.Zero, IntPtr.Zero, null, null); w != IntPtr.Zero; w = FindWindowExW(IntPtr.Zero, w, null, null))
                if (IsWindowVisible(w) && GetWindowThreadProcessId(w, out int id) != 0 && id == process) return w;
            return IntPtr.Zero;
        }
        internal static string TitleOf(int process) { var text = new System.Text.StringBuilder(512); GetWindowTextW(WindowOf(process), text, text.Capacity); return text.ToString(); }
        private static void Show(Process p) { IntPtr w = WindowOf(p.Id); if (IsIconic(w)) ShowWindow(w, 9); SetForegroundWindow(w); }
#else
        internal static string TitleOf(int process) => "";
        private static void Show(Process p) => Debug.Log("MeGUI: this form is already open in the designer.");
#endif
    }
}
