#nullable enable
using System;
using System.Collections.Generic;
using System.Linq;
using UnityEngine;

namespace MeGUI
{
    /// <summary>The messages of the game, frames in a second and commands of your own, also in a finished build: <c>MeGUIConsole.Command("god", "Nothing hurts", words => ...)</c></summary>
    [AddComponentMenu("MeGUI/Game/Console"), DefaultExecutionOrder(1000)]
    public sealed class MeGUIConsole : MeGUIBehaviour
    {
        public KeyCode key = KeyCode.F1;
        [Tooltip("Messages it keeps."), Range(50, 5000)] public int most = 500;
        [Tooltip("Open it when an error happens.")] public bool openOnError;
        [Tooltip("Only in the editor and in development builds.")] public bool onlyDevelopment = true;

        private readonly struct Entry { public readonly LogType Type; public readonly string Time, Text; public Entry(LogType type, string time, string text) { Type = type; Time = time; Text = text; } }
        private sealed class Known { public string About = ""; public Action<string[]> Do = _ => { }; }
        private static readonly SortedDictionary<string, Known> _commands = new(StringComparer.OrdinalIgnoreCase);
        private readonly Queue<Entry> _entries = new();
        private readonly Queue<Entry> _new = new(); // messages also come from other threads
        private readonly float[] _frames = new float[90];
        private int _frame, _filter;
        private string _line = "", _find = "";
        private bool _error;
        public bool Open { get; set; }

        /// <summary>Adds a command. It gets the words that were typed behind its name.</summary>
        public static void Command(string name, string about, Action<string[]> run) => _commands[name] = new Known { About = about, Do = run ?? throw new ArgumentNullException(nameof(run)) };
        public static bool Forget(string name) => _commands.Remove(name);
        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.SubsystemRegistration)]
        private static void Fresh()
        {
            _commands.Clear();
            Command("help", "All commands", _ => { foreach (var c in _commands) Debug.Log($"{c.Key}  -  {c.Value.About}"); });
            Command("speed", "How fast time goes: speed 0.5", w => Time.timeScale = w.Length > 0 && float.TryParse(w[0], System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out float s) ? Mathf.Clamp(s, 0, 20) : 1);
            Command("quit", "Closes the game", _ => Application.Quit());
        }
        /// <summary>Runs what somebody typed. False when there is no such command.</summary>
        public static bool Run(string line)
        {
            string[] words = line.Split(new[] { ' ' }, StringSplitOptions.RemoveEmptyEntries);
            if (words.Length == 0) return false;
            if (!_commands.TryGetValue(words[0], out Known c)) { Debug.LogWarning($"There is no command \"{words[0]}\". Type help."); return false; }
            try { c.Do(words.Skip(1).ToArray()); } catch (Exception e) { Debug.LogException(e); }
            return true;
        }

        private bool Allowed => !onlyDevelopment || Debug.isDebugBuild || Application.isEditor;
        protected override void OnEnable() { if (!Allowed) return; if (_commands.Count == 0) Fresh(); Application.logMessageReceivedThreaded += Take; base.OnEnable(); }
        protected override void OnDisable() { Application.logMessageReceivedThreaded -= Take; base.OnDisable(); }
        private void Take(string text, string stack, LogType type)
        {
            if (type == LogType.Exception) text += "\n" + stack.Split('\n')[0];
            lock (_new) { _new.Enqueue(new Entry(type, DateTime.Now.ToString("HH:mm:ss"), text)); while (_new.Count > most) _new.Dequeue(); if (type is LogType.Error or LogType.Exception or LogType.Assert) _error = true; }
        }

        protected override void OnUI()
        {
            lock (_new)
            {
                while (_new.Count > 0) _entries.Enqueue(_new.Dequeue());
                if (_error && openOnError) Open = true;
                _error = false;
            }
            while (_entries.Count > most) _entries.Dequeue();
            _frames[_frame++ % _frames.Length] = Time.unscaledDeltaTime * 1000;
            if (key != KeyCode.None && Ui.Shortcut(key)) Open = !Open;
            if (!Open) return;
            using var window = Ui.Window("Console##megui", 720, Mathf.Min(540, MeGUIScreen.Size.y - 20), WindowFlags.NoControls);
            using (Ui.Header())
            {
                float ms = _frames.Take(Mathf.Min(_frame, _frames.Length)).DefaultIfEmpty(16).Average();
                Ui.Title("Console", $"{1000 / Mathf.Max(.01f, ms):0} frames a second, {ms:0.0} ms, {UnityEngine.Profiling.Profiler.GetTotalAllocatedMemoryLong() / 1048576} MB");
                Ui.HeaderRight();
                Ui.Search("find", ref _find);
                if (Ui.IconButton("clear", "trash", "Clear")) _entries.Clear();
                if (Ui.IconButton("close", "x", "Close")) Open = false;
            }
            using (Ui.Content())
            {
                Ui.Segmented("", ref _filter, "All", "Warnings", "Errors");
                using (Ui.Log("log", 270))
                    foreach (Entry e in _entries)
                    {
                        Level level = e.Type switch { LogType.Log => Level.Info, LogType.Warning => Level.Warning, _ => Level.Error };
                        if ((_filter == 1 && level != Level.Warning) || (_filter == 2 && level != Level.Error) || (_find.Length > 0 && e.Text.IndexOf(_find, StringComparison.OrdinalIgnoreCase) < 0)) continue;
                        Ui.LogLine(level, e.Time, e.Text);
                    }
                Ui.InputSuggest("Command", ref _line, "help", _commands.Keys.ToArray());
                if ((Ui.Shortcut(KeyCode.Return) || Ui.Button("Run", ButtonStyle.Accent, "play")) && _line.Trim().Length > 0) { Run(_line); _line = ""; }
            }
        }
    }
}
