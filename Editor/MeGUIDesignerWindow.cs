#nullable enable
using System.IO;
using UnityEditor;
using UnityEngine;

namespace MeGUI
{
    /// <summary>The visual designer inside the Unity editor.</summary>
    internal sealed class MeGUIDesignerWindow : EditorWindow
    {
        [SerializeField] private string _path = "";
        private string _name = "";
        private Form? _form;
        private MeGUIRenderer? _renderer;
        private readonly MeGUIInput _input = new();
        private double _last;
        private string _problem = "";

        [MenuItem("Window/MeGUI Designer")]
        private static void Menu() => Open("");
        internal static void Open(string path)
        {
            var w = GetWindow<MeGUIDesignerWindow>("MeGUI Designer");
            w.minSize = new Vector2(720, 420);
            if (path.Length > 0 && path != w._path) { w._path = path; w._form = null; }
            w.Repaint();
        }

        private void OnEnable()
        {
            wantsMouseMove = true;
            titleContent = new GUIContent("MeGUI Designer");
            EditorApplication.playModeStateChanged += Changed;
            AssemblyReloadEvents.beforeAssemblyReload += Stop;
        }
        private void OnDisable()
        {
            EditorApplication.playModeStateChanged -= Changed;
            AssemblyReloadEvents.beforeAssemblyReload -= Stop;
            Stop();
        }
        private void Changed(PlayModeStateChange change) { if (change == PlayModeStateChange.ExitingEditMode) Stop(); Repaint(); }
        private void Stop()
        {
            // Unsaved work must survive a reload of the scripts and play mode.
            if (_form != null) { SessionState.SetString("MeGUI.Designer", _form.Source); SessionState.SetString("MeGUI.Designer.Path", _path); }
            _form = null;
            _renderer?.Dispose(); _renderer = null;
            MeGUIContext.Release(this);
        }
        private bool Start_()
        {
            if (_renderer != null && _form != null) return true;
            _problem = MeGUIRenderer.Problem ?? "";
            if (_problem.Length > 0) return false;
            if (!MeGUIContext.Acquire(this)) { _problem = "MeGUI is in use by another window."; return false; }
            _renderer ??= new MeGUIRenderer();
            _name = _path.Length > 0 ? _path : "Form.megui";
            string kept = SessionState.GetString("MeGUI.Designer.Path", "") == _path ? SessionState.GetString("MeGUI.Designer", "") : "";
            SessionState.EraseString("MeGUI.Designer"); SessionState.EraseString("MeGUI.Designer.Path");
            try
            {
                _form = _path.Length > 0 && File.Exists(_path) ? Form.Load(_path) : Form.Parse(_name, "megui form 1\nform title=\"My form\" size=420,300\n");
                if (kept.Length > 0 && kept != _form.Source) _form = Form.Parse(_name, kept);
            }
            catch (System.FormatException e) { _problem = $"{_path}: {e.Message}"; return false; }
            Native.mg_theme(EditorGUIUtility.isProSkin ? "graphite" : "light");
            return true;
        }

        private static readonly MouseCursor[] Cursors = { MouseCursor.Arrow, MouseCursor.Text, MouseCursor.Link, MouseCursor.ResizeHorizontal, MouseCursor.ResizeVertical, MouseCursor.ResizeUpLeft };
        private void OnGUI()
        {
            if (EditorApplication.isPlayingOrWillChangePlaymode) { EditorGUILayout.HelpBox("The designer is closed while the game runs. Your form comes back afterwards.", MessageType.Info); return; }
            if (!Start_()) { EditorGUILayout.HelpBox(_problem, MessageType.Error); return; }
            Event e = Event.current;
            float scale = EditorGUIUtility.pixelsPerPoint;
            switch (e.type)
            {
                case EventType.MouseMove: case EventType.MouseDrag: Native.mg_input_mouse(e.mousePosition.x, e.mousePosition.y); break;
                case EventType.MouseDown: GUI.FocusControl(null); GUIUtility.hotControl = GUIUtility.GetControlID(FocusType.Passive); Native.mg_input_mouse(e.mousePosition.x, e.mousePosition.y); Native.mg_input_button(e.button, 1); e.Use(); break;
                case EventType.MouseUp: case EventType.Ignore when e.rawType == EventType.MouseUp: GUIUtility.hotControl = 0; Native.mg_input_button(e.button, 0); if (e.type != EventType.Ignore) e.Use(); break;
                case EventType.ScrollWheel: Native.mg_input_scroll(-e.delta.x / 3, -e.delta.y / 3); e.Use(); break;
                case EventType.KeyDown: case EventType.KeyUp: _input.KeyEvent(e); e.Use(); break;
                case EventType.ValidateCommand: if (e.commandName is "Copy" or "Paste" or "Cut" or "SelectAll" or "Delete" or "SoftDelete" or "Duplicate") e.Use(); break;
                case EventType.ExecuteCommand: Command(e); break;
                case EventType.Repaint:
                    double now = EditorApplication.timeSinceStartup;
                    float dt = _last > 0 ? Mathf.Min((float)(now - _last), .1f) : 1 / 60f;
                    _last = now;
                    Frame(position.width, position.height, scale, dt);
                    EditorGUIUtility.AddCursorRect(new Rect(0, 0, position.width, position.height), Cursors[Mathf.Clamp(Native.mg_cursor(), 0, 5)]);
                    if (_renderer!.Render(null, false, Color.black))
                    {
                        var target = RenderTexture.GetTemporary(_renderer.Canvas!.width, _renderer.Canvas.height, 0, RenderTextureFormat.ARGB32, RenderTextureReadWrite.sRGB);
                        _renderer.Present(target);
                        GUI.DrawTexture(new Rect(0, 0, position.width, position.height), target, ScaleMode.StretchToFill, false);
                        RenderTexture.ReleaseTemporary(target);
                    }
                    break;
            }
        }
        // Unity turns some keys into commands, so they never arrive as keys.
        private void Command(Event e)
        {
            int key = e.commandName switch { "Copy" => 'C', "Paste" => 'V', "Cut" => 'X', "SelectAll" => 'A', "Duplicate" => 'D', "Delete" => 261, "SoftDelete" => 261, _ => 0 };
            if (key == 0) return;
            int mods = key == 261 ? 0 : 2;
            Native.mg_input_key(key, 1, mods); Native.mg_input_key(key, 0, 0);
            e.Use();
        }
        internal void Frame(float width, float height, float scale, float dt)
        {
            Native.mg_frame_begin(width, height, scale, dt);
            bool saved = _form!.Designer();
            Native.mg_frame_end();
            if (saved) AssetDatabase.Refresh();
        }
        private void Update() { if (_form != null && (focusedWindow == this || mouseOverWindow == this)) Repaint(); }
    }
}
