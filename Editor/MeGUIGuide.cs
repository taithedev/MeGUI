#nullable enable
using System;
using System.IO;
using UnityEditor;
using UnityEngine;

namespace MeGUI
{
    /// <summary>The tutorial and the answers to usual questions, inside of Unity. Most steps have a button that does them.</summary>
    internal sealed class MeGUIGuide : EditorWindow
    {
        private sealed class Part
        {
            public string Title = "", Text = "", Code = "", Button = "";
            public Action? Do;
        }
        private static readonly string[] Tabs = { "Tutorial", "How do I ...", "AI" };
        [SerializeField] private int _tab, _step;
        private Vector2 _scroll;
        private GUIStyle? _text, _code, _head;
        private string _copied = "";

        [MenuItem("Window/MeGUI Guide", priority = 2050)] internal static void Open() => Open(0);
        [MenuItem("Window/MeGUI with AI", priority = 2051)] private static void OpenAI() => Open(2);
        internal Action? Drawn; // for the tests
        internal void Look(int tab, int step) { _tab = tab; _step = step; }
        internal static MeGUIGuide Open(int tab)
        {
            var w = GetWindow<MeGUIGuide>("MeGUI Guide");
            w.minSize = new Vector2(420, 360); w._tab = tab; w.Show();
            return w;
        }

        private const string Folder = "Assets/MeGUI Tutorial", File_ = Folder + "/Counter.megui";
        internal static void MakeForm(string path)
        {
            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            if (!File.Exists(path)) File.WriteAllText(path, "megui form 1\nform title=Counter size=320,190 theme=midnight\nlabel count at=0,0 size=320,0 text=0 style=title anchor=left,top,right\nbutton add at=0,50 size=320,44 text=Add icon=plus style=accent sound=pop anchor=left,top,right\ntoggle fast at=0,110 size=320,0 text=\"Ten at a time\" anchor=left,top,right\n");
            AssetDatabase.ImportAsset(path);
            Selection.activeObject = AssetDatabase.LoadMainAssetAtPath(path);
            EditorGUIUtility.PingObject(Selection.activeObject);
        }
        private static bool Has => File.Exists(File_);
        private static void Need(Action a) { if (Has) a(); else EditorUtility.DisplayDialog("MeGUI", "Do step 1 first: it makes the form.", "OK"); }

        private static readonly Part[] Steps =
        {
            new Part { Title = "1. Make a form", Text = "A form is a window with buttons, switches and so on. It is one file in your project, ending in .megui.\n\nThe button makes a small one: a counter. Later you make your own with Create > MeGUI in the Project window.", Button = "Make \"Counter.megui\"", Do = () => MakeForm(File_) },
            new Part { Title = "2. Change how it looks", Text = "Double-click the file, or press the button. MeGUI Creator opens: a program of its own.\n\nDrag a control from the left onto the form. Click one to change its text, color or effect on the right. The Look of the form itself is there too when nothing is chosen: theme, background, corners.\n\nSave with Ctrl+S. Unity takes it over at once, also while the game runs.", Button = "Open the designer", Do = () => Need(() => MeGUICreator.Open(File_)) },
            new Part { Title = "3. Put it into the scene", Text = "The button writes two scripts and puts them onto a new object in the open scene: one shows the form, the other says what its controls do.\n\nWait until Unity has compiled them. Then press Play, and you see the form over your game.", Button = "Write the scripts and put it into the scene", Do = () => Need(() => MeGUIScripts.Place(File_)) },
            new Part { Title = "4. Make the button count", Text = "Each function has the name of its control above it. Open the script with the functions and make it count:", Button = "Open the function of the button", Do = () => Need(() => MeGUIScripts.OpenFunction(File_, "add")),
                Code = "int _count;\n\n[UIEvent(\"add\")]\nvoid AddClicked()\n{\n    _count += Form.On(\"fast\") ? 10 : 1;\n    Form.Set(\"count\", _count.ToString());\n}" },
            new Part { Title = "5. More than one page", Text = "Create > MeGUI > Form with pages makes a menu with settings. In MeGUI Creator you add pages under Pages, and a button gets the page it leads to under \"When it is clicked\". No code is needed for that.\n\nIn a script, a control of a page is called \"page/control\", and a function can run when a page opens:",
                Code = "[UIEvent(\"menu/play\")]\nvoid Play() => Debug.Log(\"Go!\");\n\n[UIPage(\"settings\")]\nvoid SettingsOpened() => Form.Set(\"settings/volume\", AudioListener.volume * 100);\n\n// from any script with a Form:\nForm.Go(\"settings\");" },
            new Part { Title = "6. A whole game menu", Text = "The sample \"Game menu\" has a main menu, a pause menu with Escape, and settings for sound, music, mouse, quality, resolution and full screen. They work, and stay after the game was closed.\n\nImport it in Window > Package Manager > MeGUI > Samples. Put GameMenu on an object and drag the form onto File.\n\nThat was the tutorial. The other tab has answers for when you need them.", Button = "Open the Package Manager", Do = () => UnityEditor.PackageManager.UI.Window.Open("com.taithedev.megui") },
        };
        private static readonly Part[] Answers =
        {
            new Part { Title = "Stop the game while a menu is open", Text = "MeGUIScreen tells you when the mouse is on the interface or somebody types.", Code = "if (MeGUIScreen.WantsMouse || MeGUIScreen.WantsKeyboard) return; // no shooting, no walking" },
            new Part { Title = "Finished parts for a game", Text = "GameObject > MeGUI has a main menu, a HUD, a bag, conversations, a console, a loading screen and a terminal. Set them up in the Inspector.\n\nWindow > MeGUI Assets has all forms, themes, backgrounds, icons, sounds and music, and makes assets of Unity out of them.", Button = "Open MeGUI Assets", Do = MeGUIAssets.Open },
            new Part { Title = "Show it on an object in the world", Text = "Make a Quad (3D Object > Quad), add MeGUI > Surface to it, and everything of MeGUI is drawn there: a terminal, a door panel, a television. The mouse works on it. While the cursor is locked, the middle of the screen is the pointer. There can be one at a time.", Button = "Add one to the scene", Do = () =>
            {
                GameObject q = GameObject.CreatePrimitive(PrimitiveType.Quad);
                q.name = "MeGUI surface"; q.transform.localScale = new Vector3(1.6f, 1, 1); q.AddComponent<MeGUISurface>();
                if (SceneView.lastActiveSceneView != null) q.transform.position = SceneView.lastActiveSceneView.pivot;
                Undo.RegisterCreatedObjectUndo(q, "MeGUI surface"); Selection.activeObject = q;
            } },
            new Part { Title = "Fill a list or a table", Text = "One text for each line. In a table, | is between the cells and the first line is the header.", Code = "Form.Items(\"scores\", new[] { \"Name|Points\", \"Ada|120\", \"Alan|90\" });\nint chosen = (int)Form.Number(\"scores\");" },
            new Part { Title = "My own background or theme", Text = "In MeGUI Creator, click the form itself. Under Background, choose \"Your own\": move sliders, or write the shader code. Under Theme, pick your colors. Both belong to the file.\n\nWhen Unity imports the form, it makes a real shader of your background, so it also works in the finished game. If the code has a mistake, the Console says where." },
            new Part { Title = "Music and sounds", Text = "They are made by MeGUI itself, so you need no files. A button gets its sound in MeGUI Creator.", Code = "Ui.Soundtrack(\"adventure\", .4f);   // \"\" is silence. All: Ui.Soundtracks\nUi.Sound(\"coin\");\nUi.SoundPack(\"glass\");              // other sounds for all controls" },
            new Part { Title = "Without a form", Text = "You can also write everything in code. Put the script on any object.", Code = "public class Hello : MeGUIBehaviour\n{\n    protected override void OnUI()\n    {\n        using var window = Ui.Window(\"Hello\", 300, 200);\n        using (Ui.Content())\n            if (Ui.Button(\"Click me\")) Debug.Log(\"Clicked\");\n    }\n}" },
            new Part { Title = "Enter presses a button", Text = "In MeGUI Creator, click the text box and choose the button under \"Enter presses\"." },
            new Part { Title = "Nothing shows up", Text = "Look into the Console first.\n\n- MeGUI draws in Play mode, not in the Scene window.\n- Is a form on \"File\" of the script? Is the object active?\n- It needs Direct3D 11 or 12, Vulkan, Metal or OpenGL 4.5, on Windows, Linux or macOS. Phones and the web do not work." },
        };

        private static string? Server
        {
            get
            {
                string? p = MeGUICreator.Program;
                string? s = p == null ? null : Path.Combine(Path.GetDirectoryName(p)!, Application.platform == RuntimePlatform.WindowsEditor ? "megui_mcp.exe" : "megui_mcp");
                return s != null && File.Exists(s) ? s.Replace('\\', '/') : null;
            }
        }
        internal static string Settings(string server, string key) => $"{{ \"{key}\": {{ \"megui\": {{ {(key == "servers" ? "\"type\": \"stdio\", " : "")}\"command\": \"{server}\", \"args\": [\"--folder\", \"{Path.GetFullPath("Assets").Replace('\\', '/')}\"] }} }} }}";
        private void AI()
        {
            string? server = Server;
            GUILayout.Label("Let an AI make and change your forms", _head);
            GUILayout.Label("It gets tools to read the forms in Assets, change them, and look at a picture of the result. It can only reach .megui files there. You see each change in MeGUI Creator and in the running game.", _text);
            if (server == null) { EditorGUILayout.HelpBox("This package has no AI server for this system. Get megui_mcp from the releases on GitHub.", MessageType.Info); return; }
            string folder = Path.GetFullPath("Assets").Replace('\\', '/');
            Show(new Part { Title = "Claude Code", Text = "Run this in a terminal:", Code = $"claude mcp add megui -- \"{server}\" --folder \"{folder}\"" });
            Show(new Part { Title = "ChatGPT, in Codex", Text = "Run this in a terminal:", Code = $"codex mcp add megui -- \"{server}\" --folder \"{folder}\"" });
            Show(new Part { Title = "Gemini CLI", Text = "Run this in a terminal:", Code = $"gemini mcp add megui \"{server}\" -- --folder \"{folder}\"" });
            Show(new Part { Title = "Claude for the desktop", Text = "Settings, Developer, Edit config:", Code = Settings(server, "mcpServers") });
            Show(new Part { Title = "GitHub Copilot", Text = "In the file .vscode/mcp.json for Visual Studio Code, or .mcp.json beside the solution for Visual Studio:", Code = Settings(server, "servers") });
            GUILayout.Label("Then ask for something: \"Make a settings page for my game with volume, quality and a back button.\"", _text);
        }

        private void OnGUI()
        {
            _text ??= new GUIStyle(EditorStyles.label) { wordWrap = true, richText = false, fontSize = 12, margin = new RectOffset(8, 8, 4, 6) };
            _head ??= new GUIStyle(EditorStyles.boldLabel) { fontSize = 16, wordWrap = true, margin = new RectOffset(8, 8, 10, 4) };
            _code ??= new GUIStyle(EditorStyles.textArea) { wordWrap = true, fontSize = 12, padding = new RectOffset(8, 8, 8, 8), margin = new RectOffset(8, 8, 2, 4) };
            int tab = GUILayout.Toolbar(_tab, Tabs, GUILayout.Height(26));
            if (tab != _tab) { _tab = tab; _scroll = Vector2.zero; }
            _scroll = EditorGUILayout.BeginScrollView(_scroll);
            if (_tab == 0) Show(Steps[Mathf.Clamp(_step, 0, Steps.Length - 1)]);
            else if (_tab == 1) foreach (Part p in Answers) Show(p);
            else AI();
            EditorGUILayout.EndScrollView();
            Drawn?.Invoke();
            if (_tab != 0) return;
            using (new EditorGUILayout.HorizontalScope())
            {
                using (new EditorGUI.DisabledScope(_step == 0)) if (GUILayout.Button("Back", GUILayout.Height(28))) _step--;
                GUILayout.Label($"{_step + 1} of {Steps.Length}", EditorStyles.centeredGreyMiniLabel, GUILayout.Width(60), GUILayout.Height(28));
                using (new EditorGUI.DisabledScope(_step == Steps.Length - 1)) if (GUILayout.Button("Next", GUILayout.Height(28))) _step++;
            }
            GUILayout.Space(4);
        }
        private void Show(Part p)
        {
            GUILayout.Label(p.Title, _head);
            GUILayout.Label(p.Text, _text);
            if (p.Code.Length > 0)
            {
                EditorGUILayout.SelectableLabel(p.Code, _code, GUILayout.Height(_code!.CalcHeight(new GUIContent(p.Code), position.width - 40)));
                using (new EditorGUILayout.HorizontalScope())
                {
                    GUILayout.FlexibleSpace();
                    if (GUILayout.Button(_copied == p.Code ? "Copied" : "Copy", GUILayout.Width(80))) { GUIUtility.systemCopyBuffer = p.Code; _copied = p.Code; }
                    GUILayout.Space(8);
                }
            }
            if (p.Do != null && GUILayout.Button(p.Button, GUILayout.Height(30))) { p.Do(); GUIUtility.ExitGUI(); }
        }
    }
}
