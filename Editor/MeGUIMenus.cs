#nullable enable
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using UnityEditor;
using UnityEditor.IMGUI.Controls;
using UnityEngine;

namespace MeGUI
{
    /// <summary>GameObject > MeGUI: the prefabs of the package.</summary>
    internal static class MeGUIMenus
    {
        internal static GameObject? Put(string prefab, GameObject? parent = null)
        {
            var asset = AssetDatabase.LoadAssetAtPath<GameObject>($"{MeGUIHome.Path}/Prefabs/{prefab}.prefab");
            if (asset == null) { Debug.LogError($"MeGUI: the prefab \"{prefab}\" is missing. Install MeGUI again."); return null; }
            var o = (GameObject)PrefabUtility.InstantiatePrefab(asset);
            GameObjectUtility.SetParentAndAlign(o, parent);
            if (parent == null && o.GetComponent<MeGUISurface>() != null && SceneView.lastActiveSceneView != null) o.transform.position = SceneView.lastActiveSceneView.pivot;
            Undo.RegisterCreatedObjectUndo(o, "MeGUI " + prefab);
            Selection.activeObject = o;
            return o;
        }
        [MenuItem("GameObject/MeGUI/Look", false, 10)] private static void Look(MenuCommand c) => Put("Look", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/Main menu", false, 11)] private static void Menu(MenuCommand c) => Put("Main menu", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/HUD", false, 12)] private static void Hud(MenuCommand c) => Put("HUD", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/Inventory", false, 13)] private static void Bag(MenuCommand c) => Put("Inventory", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/Dialogue", false, 14)] private static void Talk(MenuCommand c) => Put("Dialogue", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/Console", false, 15)] private static void Console(MenuCommand c) => Put("Console", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/Loading screen", false, 16)] private static void Loading(MenuCommand c) => Put("Loading screen", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/Terminal", false, 17)] private static void Terminal(MenuCommand c) => Put("Terminal", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/3D panel", false, 30)] private static void Panel(MenuCommand c) => Put("3D panel", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/3D curved panel", false, 31)] private static void Curved(MenuCommand c) => Put("3D curved panel", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/3D window in the air", false, 32)] private static void Air(MenuCommand c) => Put("3D window in the air", c.context as GameObject);
        [MenuItem("GameObject/MeGUI/3D name tag", false, 33)] private static void Tag(MenuCommand c) => Put("3D name tag", c.context as GameObject);
        private static void Element(MeGUIElement.Kind kind, string name, MenuCommand c)
        {
            var o = new GameObject(name);
            GameObjectUtility.SetParentAndAlign(o, c.context as GameObject);
            MeGUIElement e = o.AddComponent<MeGUIElement>(); e.kind = kind; e.text = name;
            Undo.RegisterCreatedObjectUndo(o, "MeGUI " + name);
            Selection.activeObject = o;
        }
        [MenuItem("GameObject/MeGUI/Element without a form/Button", false, 50)] private static void ElementButton(MenuCommand c) => Element(MeGUIElement.Kind.Button, "Button", c);
        [MenuItem("GameObject/MeGUI/Element without a form/Switch", false, 51)] private static void ElementSwitch(MenuCommand c) => Element(MeGUIElement.Kind.Switch, "Switch", c);
        [MenuItem("GameObject/MeGUI/Element without a form/Slider", false, 52)] private static void ElementSlider(MenuCommand c) => Element(MeGUIElement.Kind.Slider, "Slider", c);
        [MenuItem("GameObject/MeGUI/Element without a form/Text box", false, 53)] private static void ElementTextBox(MenuCommand c) => Element(MeGUIElement.Kind.TextBox, "Text box", c);
        [MenuItem("GameObject/MeGUI/Element without a form/Text", false, 54)] private static void ElementText(MenuCommand c) => Element(MeGUIElement.Kind.Text, "Text", c);
    }

    /// <summary>A text field with a list of the names that MeGUI knows.</summary>
    [CustomPropertyDrawer(typeof(MeGUINameAttribute))]
    internal sealed class MeGUINameDrawer : PropertyDrawer
    {
        internal static IEnumerable<(string Group, string Name)> Names(MeGUIList list) => list switch
        {
            MeGUIList.Themes => Ui.Themes.Select(t => ("", t)), MeGUIList.Backgrounds => Ui.Backgrounds.Select(b => (Ui.BackgroundGroup(b), b)), MeGUIList.SoundPacks => Ui.SoundPacks.Select(s => ("", s)),
            MeGUIList.Soundtracks => Ui.Soundtracks.Select(s => (s.Group, s.Name)), MeGUIList.Sounds => Ui.Sounds.Select(s => (s.Group, s.Name)), _ => Ui.Icons.Select(i => (i.Substring(0, 1).ToUpperInvariant(), i)),
        };
        private sealed class Item : AdvancedDropdownItem { public readonly string Value; public Item(string text, string value) : base(text) { Value = value; } }
        private sealed class List : AdvancedDropdown
        {
            private readonly MeGUIList _list; private readonly System.Action<string> _chosen;
            public List(MeGUIList list, System.Action<string> chosen) : base(new AdvancedDropdownState()) { _list = list; _chosen = chosen; minimumSize = new Vector2(220, 320); }
            protected override AdvancedDropdownItem BuildRoot()
            {
                var root = new AdvancedDropdownItem(_list.ToString());
                root.AddChild(new Item("None", ""));
                foreach (var group in Names(_list).GroupBy(n => n.Group))
                {
                    AdvancedDropdownItem to = root;
                    if (group.Key.Length > 0) { to = new AdvancedDropdownItem(group.Key); root.AddChild(to); }
                    foreach (var n in group) to.AddChild(new Item(n.Name, n.Name));
                }
                return root;
            }
            protected override void ItemSelected(AdvancedDropdownItem item) { if (item is Item i) _chosen(i.Value); }
        }
        public override void OnGUI(Rect at, SerializedProperty property, GUIContent label)
        {
            if (property.propertyType != SerializedPropertyType.String) { EditorGUI.PropertyField(at, property, label); return; }
            var button = new Rect(at.xMax - 24, at.y, 24, at.height);
            EditorGUI.PropertyField(new Rect(at.x, at.y, at.width - 27, at.height), property, label);
            if (!EditorGUI.DropdownButton(button, GUIContent.none, FocusType.Passive)) return;
            SerializedProperty p = property.Copy(); // the list answers later
            new List(((MeGUINameAttribute)attribute).List, value => { p.serializedObject.Update(); p.stringValue = value; p.serializedObject.ApplyModifiedProperties(); }).Show(new Rect(at.xMax - 220, at.y, 220, at.height));
        }
    }

    [CustomEditor(typeof(MeGUITheme))]
    internal sealed class MeGUIThemeEditor : Editor
    {
        private int _from;
        internal static string Nice(string name) => CultureInfo.InvariantCulture.TextInfo.ToTitleCase(name.Replace('_', ' ').Replace("2", " 2"));
        /// <summary>The text of a built-in theme. While the game runs, its own look comes back afterwards.</summary>
        internal static string? BuiltIn(string name)
        {
            string? text = null;
            if (MeGUIExport.With(_ => text = MeGUIExport.ThemeText(name))) return text;
            if (!Application.isPlaying) return null;
            string before = Ui.ThemeText;
            text = MeGUIExport.ThemeText(name);
            if (Ui.ParseTheme("asset/before", before)) Ui.Theme("asset/before");
            return text;
        }
        public override void OnInspectorGUI()
        {
            var theme = (MeGUITheme)target;
            using (new EditorGUILayout.HorizontalScope())
            {
                string[] all = Ui.Themes.Where(t => !t.StartsWith("asset/")).ToArray();
                _from = EditorGUILayout.Popup("Start from", Mathf.Min(_from, all.Length - 1), all);
                if (GUILayout.Button("Take its colors", GUILayout.Width(110)))
                {
                    string? text = BuiltIn(all[_from]);
                    if (text == null) EditorUtility.DisplayDialog("MeGUI", "The designer uses MeGUI now. Close it first.", "OK");
                    else { Undo.RecordObject(theme, "Theme"); theme.Text = text; theme.Touch(); EditorUtility.SetDirty(theme); serializedObject.Update(); }
                }
            }
            if (theme.colors.Count == 0) { EditorGUILayout.HelpBox("Choose a built-in theme and take its colors. Then change what you like.", MessageType.Info); return; }
            Preview(theme);
            serializedObject.Update();
            EditorGUILayout.LabelField("Colors", EditorStyles.boldLabel);
            Draw(serializedObject.FindProperty("colors"), "color");
            EditorGUILayout.Space();
            EditorGUILayout.LabelField("Measures", EditorStyles.boldLabel);
            Draw(serializedObject.FindProperty("measures"), "value");
            if (serializedObject.ApplyModifiedProperties()) theme.Touch();
            EditorGUILayout.HelpBox("Drag this asset onto MeGUI > Look, or call theme.Use(). A running game follows each change.", MessageType.None);
        }
        private static void Draw(SerializedProperty list, string value)
        {
            for (int i = 0; i < list.arraySize; i++) { SerializedProperty e = list.GetArrayElementAtIndex(i); EditorGUILayout.PropertyField(e.FindPropertyRelative(value), new GUIContent(Nice(e.FindPropertyRelative("name").stringValue))); }
        }
        private static void Preview(MeGUITheme theme)
        {
            Color Of(string name) { int i = theme.colors.FindIndex(c => c.name == name); return i < 0 ? Color.gray : theme.colors[i].color; }
            Rect r = GUILayoutUtility.GetRect(10, 96);
            void Box(float x, float y, float w, float h, string color) => EditorGUI.DrawRect(new Rect(r.x + x, r.y + y, w, h), Of(color));
            Box(0, 0, r.width, r.height, "background"); Box(14, 10, r.width - 28, 76, "window"); Box(14, 10, 60, 76, "sidebar"); Box(20, 18, 48, 7, "accent"); Box(20, 31, 36, 5, "text_dim"); Box(20, 42, 40, 5, "text_dim");
            Box(84, 18, r.width - 108, 60, "card"); Box(94, 27, 80, 7, "text"); Box(94, 41, r.width - 128, 11, "field"); Box(94, 60, 56, 11, "accent"); Box(156, 60, 22, 11, "success"); Box(182, 60, 22, 11, "warning"); Box(208, 60, 22, 11, "danger");
        }
    }
}
