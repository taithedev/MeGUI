#nullable enable
using System;
using System.Collections.Generic;
using System.Linq;
using UnityEditor;
using UnityEngine;

namespace MeGUI
{
    /// <summary>Everything that is built into MeGUI, to look at and to put into the project as assets of Unity.</summary>
    internal sealed class MeGUIAssets : EditorWindow
    {
        internal enum Kind { Forms, Themes, Backgrounds, Icons, Sounds, Music, Prefabs }
        internal sealed class Thing { public string Name = "", Group = "", About = ""; public Preset? Preset; }

        [SerializeField] private Kind _kind;
        [SerializeField] private string _find = "", _group = "", _chosen = "";
        [SerializeField] private float _size = 170;
        private Vector2 _scroll;
        private readonly Dictionary<string, Texture2D> _pictures = new();
        private readonly List<(Kind Kind, string Name)> _wanted = new();
        private readonly Dictionary<Kind, List<Thing>> _things = new();
        private GameObject? _speaker;
        private string _done = "";

        [MenuItem("Window/MeGUI Assets", priority = 2049)] internal static void Open() { var w = GetWindow<MeGUIAssets>("MeGUI Assets"); w.minSize = new Vector2(560, 360); w.Show(); }
        private void OnEnable() => EditorApplication.update += Work;
        private void OnDisable()
        {
            EditorApplication.update -= Work;
            foreach (Texture2D t in _pictures.Values) if (t != null) DestroyImmediate(t);
            _pictures.Clear(); _wanted.Clear();
            if (_speaker != null) DestroyImmediate(_speaker);
        }

        internal static List<Thing> Things(Kind kind) => (kind switch
        {
            Kind.Forms => Ui.Presets.Select(p => new Thing { Name = p.Name, Group = p.Whole ? p.Group : "Blocks: " + p.Group, About = p.About, Preset = p }),
            Kind.Themes => Ui.Themes.Where(t => !t.StartsWith("asset/", StringComparison.Ordinal)).Select(t => new Thing { Name = t }),
            Kind.Backgrounds => Ui.Backgrounds.Select(b => new Thing { Name = b, Group = Ui.BackgroundGroup(b) }),
            Kind.Icons => Ui.Icons.Select(i => new Thing { Name = i }),
            Kind.Sounds => Ui.Sounds.Select(s => new Thing { Name = s.Name, Group = s.Group }),
            Kind.Music => Ui.Soundtracks.Select(s => new Thing { Name = s.Name, Group = s.Group, About = s.About }),
            _ => AssetDatabase.FindAssets("t:Prefab", new[] { MeGUIHome.Path + "/Prefabs" }).Select(AssetDatabase.GUIDToAssetPath).Select(p => new Thing { Name = System.IO.Path.GetFileNameWithoutExtension(p), About = p }),
        }).ToList();

        private static bool HasPicture(Kind k) => k is Kind.Forms or Kind.Themes or Kind.Backgrounds or Kind.Icons;
        private static string Key(Kind kind, string name) => kind + "/" + name;

        /// <summary>A few pictures at a time, so that the window never stands still.</summary>
        private void Work()
        {
            if (_wanted.Count == 0) return;
            double until = EditorApplication.timeSinceStartup + .03;
            if (MeGUIExport.With(renderer =>
            {
                if (renderer == null) { _wanted.Clear(); return; }
                do
                {
                    (Kind kind, string name) = _wanted[0]; _wanted.RemoveAt(0);
                    try { _pictures[Key(kind, name)] = Draw(renderer, kind, name); }
                    catch (Exception e) { Debug.LogWarning($"MeGUI: no picture of {name}: {e.Message}"); _pictures[Key(kind, name)] = Texture2D.blackTexture; }
                } while (_wanted.Count > 0 && EditorApplication.timeSinceStartup < until);
            })) Repaint();
        }
        private const string Example = "megui form 1\nform title=Example size=300,170\nlabel a at=0,0 size=300,0 text=\"A theme\" style=title\ntoggle b at=0,44 size=300,0 text=\"A switch\" value=1\nslider c at=0,80 size=300,0 text=\"A slider\" value=60\nbutton d at=0,134 size=145,32 text=Accent style=accent\nbutton e at=155,134 size=145,32 text=Button\n";
        internal static Texture2D Draw(MeGUIRenderer renderer, Kind kind, string name)
        {
            switch (kind)
            {
                case Kind.Forms: return MeGUIExport.FormPicture(renderer, Ui.Presets.First(p => p.Name == name).Text, 480, 320);
                case Kind.Themes: Ui.Theme(name); return MeGUIExport.FormPicture(renderer, Example, 480, 320, name.EndsWith("light", StringComparison.Ordinal)); // glass shows what is behind it
                case Kind.Backgrounds: return MeGUIExport.BackgroundPicture(renderer, name, 360, 240, .5f);
                default: return MeGUIExport.IconPicture(renderer, name, 64);
            }
        }

        private void OnGUI()
        {
            using (new EditorGUILayout.HorizontalScope(EditorStyles.toolbar))
            {
                var kind = (Kind)GUILayout.Toolbar((int)_kind, Enum.GetNames(typeof(Kind)), EditorStyles.toolbarButton);
                if (kind != _kind) { _kind = kind; _group = ""; _chosen = ""; _scroll = Vector2.zero; _done = ""; _wanted.Clear(); }
                GUILayout.FlexibleSpace();
                _find = EditorGUILayout.TextField(_find, EditorStyles.toolbarSearchField, GUILayout.Width(170));
            }
            if (!_things.TryGetValue(_kind, out List<Thing> all)) _things[_kind] = all = Things(_kind);
            string[] groups = all.Select(t => t.Group).Where(g => g.Length > 0).Distinct().ToArray();
            List<Thing> shown = all.Where(t => (_group.Length == 0 || t.Group == _group) && (_find.Length == 0 || (t.Name + " " + t.Group + " " + t.About).IndexOf(_find, StringComparison.OrdinalIgnoreCase) >= 0)).ToList();

            using (new EditorGUILayout.HorizontalScope())
            {
                if (groups.Length > 1)
                {
                    int g = Array.IndexOf(groups, _group) + 1, n = EditorGUILayout.Popup(g, new[] { "All" }.Concat(groups.Select(q => q.Replace("/", " "))).ToArray(), GUILayout.Width(180));
                    if (n != g) { _group = n == 0 ? "" : groups[n - 1]; _scroll = Vector2.zero; }
                }
                GUILayout.Label($"{shown.Count} of {all.Count}", EditorStyles.miniLabel);
                GUILayout.FlexibleSpace();
                if (HasPicture(_kind) && _kind != Kind.Icons) _size = GUILayout.HorizontalSlider(_size, 110, 320, GUILayout.Width(90));
                if (_kind != Kind.Prefabs && shown.Count > 0 && GUILayout.Button($"Add these {shown.Count}", GUILayout.Width(120)) && (shown.Count < 60 || EditorUtility.DisplayDialog("MeGUI", $"Put {shown.Count} files into \"{MeGUIExport.Root}\"?", "Add", "Cancel"))) { Add(_kind, shown.Select(t => t.Name).ToList()); GUIUtility.ExitGUI(); }
            }
            if (HasPicture(_kind) && MeGUIContext.Owner != null) EditorGUILayout.HelpBox("The game or the designer uses MeGUI now. New pictures come when it has stopped.", MessageType.Info);

            bool grid = HasPicture(_kind);
            float cell = _kind == Kind.Icons ? 84 : _size, high = !grid ? 30 : _kind == Kind.Icons ? 62 : _size * 2 / 3 + 22, wide = position.width - 18;
            int columns = grid ? Mathf.Max(1, (int)(wide / (cell + 6))) : 1, rows = (shown.Count + columns - 1) / columns;
            _scroll = EditorGUILayout.BeginScrollView(_scroll);
            Rect area = GUILayoutUtility.GetRect(wide - 10, rows * (high + 6));
            int first = Mathf.Max(0, (int)(_scroll.y / (high + 6)) - 1), last = Mathf.Min(rows, first + (int)(position.height / (high + 6)) + 3);
            for (int r = first; r < last; r++)
                for (int c = 0; c < columns && r * columns + c < shown.Count; c++)
                {
                    Thing t = shown[r * columns + c];
                    var at = new Rect(area.x + 4 + c * (cell + 6), area.y + r * (high + 6), grid ? cell : area.width - 8, high);
                    if (t.Name == _chosen) EditorGUI.DrawRect(new Rect(at.x - 2, at.y - 2, at.width + 4, at.height + 4), new Color(.23f, .51f, .96f, .55f));
                    if (grid) Cell(at, t); else Row(at, t);
                    if (Event.current.type == EventType.MouseDown && at.Contains(Event.current.mousePosition)) { _chosen = t.Name; _done = ""; if (Event.current.clickCount == 2) { Do(t); GUIUtility.ExitGUI(); } Event.current.Use(); Repaint(); }
                }
            EditorGUILayout.EndScrollView();
            if (shown.Find(t => t.Name == _chosen) is { } now) Below(now);
        }
        private void Cell(Rect at, Thing t)
        {
            var picture = _kind == Kind.Icons ? new Rect(at.x + 24, at.y + 6, 36, 36) : new Rect(at.x, at.y, at.width, at.height - 22);
            string key = Key(_kind, t.Name);
            if (_pictures.TryGetValue(key, out Texture2D p) && p != null) { if (Event.current.type == EventType.Repaint) GUI.DrawTexture(picture, p, ScaleMode.ScaleToFit, true, 0, _kind == Kind.Icons && !EditorGUIUtility.isProSkin ? new Color(.15f, .15f, .15f) : Color.white, 0, 0); }
            else { EditorGUI.DrawRect(picture, new Color(0, 0, 0, .15f)); if (Event.current.type == EventType.Repaint && !_wanted.Contains((_kind, t.Name))) _wanted.Add((_kind, t.Name)); }
            GUI.Label(_kind == Kind.Icons ? new Rect(at.x, at.y + 44, at.width, 16) : new Rect(at.x, at.yMax - 20, at.width, 18), new GUIContent(t.Name, t.About), EditorStyles.centeredGreyMiniLabel);
        }
        private void Row(Rect at, Thing t)
        {
            EditorGUI.DrawRect(at, new Color(.5f, .5f, .5f, .09f));
            GUI.Label(new Rect(at.x + 8, at.y + 6, 170, 18), t.Name, EditorStyles.boldLabel);
            GUI.Label(new Rect(at.x + 180, at.y + 6, at.width - 260, 18), t.Group.Length > 0 && t.About.Length > 0 ? t.Group + ": " + t.About : t.Group + t.About, EditorStyles.miniLabel);
            if (_kind != Kind.Prefabs && GUI.Button(new Rect(at.xMax - 68, at.y + 4, 60, 22), "Listen")) { _chosen = t.Name; Listen(t.Name); }
        }
        private void Below(Thing t)
        {
            using (new EditorGUILayout.HorizontalScope(EditorStyles.helpBox))
            {
                using (new EditorGUILayout.VerticalScope())
                {
                    GUILayout.Label(t.Name, EditorStyles.boldLabel);
                    EditorGUILayout.SelectableLabel(_done.Length > 0 ? _done : Code(_kind, t.Name), EditorStyles.miniLabel, GUILayout.Height(16));
                }
                if (_kind is Kind.Themes or Kind.Backgrounds or Kind.Music && GUILayout.Button("Use it in the scene", GUILayout.Width(130), GUILayout.Height(30))) UseInScene(_kind, t.Name);
                if (GUILayout.Button(_kind == Kind.Prefabs ? "Put it into the scene" : "Add to project", GUILayout.Width(140), GUILayout.Height(30))) { Do(t); GUIUtility.ExitGUI(); }
            }
        }
        internal static string Code(Kind kind, string name) => kind switch
        {
            Kind.Forms => "Becomes a .megui file. Double-click it to change it in MeGUI Creator.", Kind.Themes => $"Ui.Theme(\"{name}\");", Kind.Backgrounds => $"Ui.Background(\"{name}\");", Kind.Icons => $"Ui.Button(\"Text\", ButtonStyle.Default, \"{name}\")",
            Kind.Sounds => $"Ui.Sound(\"{name}\");", Kind.Music => $"Ui.Soundtrack(\"{name}\", .4f);", _ => "The same as GameObject > MeGUI in the menu.",
        };
        private void Do(Thing t) { if (_kind == Kind.Prefabs) MeGUIMenus.Put(t.Name); else Add(_kind, new List<string> { t.Name }); }

        private void Add(Kind kind, List<string> names)
        {
            List<string>? made = AddAll(kind, names);
            if (made == null) { EditorUtility.DisplayDialog("MeGUI", "The game or the designer uses MeGUI now. Stop it first.", "OK"); return; }
            _done = made.Count == 1 ? "Added " + made[0] : $"Added {made.Count} files to {MeGUIExport.Root}/{kind}";
            if (made.Count > 0) { Selection.activeObject = AssetDatabase.LoadMainAssetAtPath(made[made.Count - 1]); EditorGUIUtility.PingObject(Selection.activeObject); }
        }
        /// <summary>Makes the files. null while somebody else uses MeGUI.</summary>
        internal static List<string>? AddAll(Kind kind, List<string> names)
        {
            var made = new List<string>();
            bool ok = MeGUIExport.With(renderer =>
            {
                AssetDatabase.StartAssetEditing(); // Unity imports them together at the end
                try
                {
                    for (int i = 0; i < names.Count; i++)
                    {
                        if (names.Count > 1 && !Application.isBatchMode && EditorUtility.DisplayCancelableProgressBar("MeGUI", names[i], (float)i / names.Count)) break;
                        try
                        {
                            if (kind is Kind.Icons or Kind.Backgrounds && renderer == null) throw new InvalidOperationException(MeGUIRenderer.Problem);
                            made.Add(kind switch
                            {
                                Kind.Forms => MeGUIExport.Form(Ui.Presets.First(p => p.Name == names[i])), Kind.Themes => MeGUIExport.Theme(names[i]), Kind.Backgrounds => MeGUIExport.Background(renderer!, names[i]),
                                Kind.Icons => MeGUIExport.Icon(renderer!, names[i]), Kind.Sounds => MeGUIExport.Sound(names[i]), Kind.Music => MeGUIExport.Music(names[i]), _ => throw new ArgumentException("not a file"),
                            });
                        }
                        catch (Exception e) { Debug.LogError($"MeGUI: {names[i]}: {e.Message}"); }
                    }
                }
                finally { AssetDatabase.StopAssetEditing(); EditorUtility.ClearProgressBar(); }
            });
            if (!ok) return null;
            AssetDatabase.Refresh();
            return made;
        }

        private void Listen(string name)
        {
            float[]? samples = null;
            if (!MeGUIExport.With(_ => samples = _kind == Kind.Sounds ? MeGUIExport.SoundSamples(name) : MeGUIExport.MusicSamples(name, 12))) { if (Application.isPlaying) { if (_kind == Kind.Sounds) Ui.Sound(name); else Ui.Soundtrack(name, .5f); } return; }
            if (_speaker == null) { _speaker = EditorUtility.CreateGameObjectWithHideFlags("MeGUI speaker", HideFlags.HideAndDontSave, typeof(AudioSource)); }
            var source = _speaker.GetComponent<AudioSource>();
            if (source.clip != null) DestroyImmediate(source.clip);
            var clip = AudioClip.Create(name, samples!.Length / 2, 2, MeGUIExport.Rate, false);
            clip.SetData(samples, 0);
            source.clip = clip; source.spatialBlend = 0; source.volume = .7f; source.Play();
        }

        internal static MeGUILook UseInScene(Kind kind, string name)
        {
#if UNITY_2023_1_OR_NEWER
            MeGUILook look = FindAnyObjectByType<MeGUILook>();
#else
            MeGUILook look = FindObjectOfType<MeGUILook>();
#endif
            if (look == null) { var o = new GameObject("MeGUI look"); look = o.AddComponent<MeGUILook>(); Undo.RegisterCreatedObjectUndo(o, "MeGUI look"); }
            Undo.RecordObject(look, "MeGUI look");
            if (kind == Kind.Themes) { look.theme = null; look.builtInTheme = name; } else if (kind == Kind.Backgrounds) look.background = name; else look.music = name;
            EditorUtility.SetDirty(look);
            if (!Application.isPlaying) UnityEditor.SceneManagement.EditorSceneManager.MarkSceneDirty(look.gameObject.scene);
            Selection.activeObject = look;
            return look;
        }
    }
}
