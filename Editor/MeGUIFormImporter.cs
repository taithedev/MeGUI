using System.Collections.Generic;
using System.IO;
using System.Linq;
using UnityEditor;
using UnityEditor.AssetImporters;
using UnityEditor.Callbacks;
using UnityEngine;

namespace MeGUI
{
    [ScriptedImporter(2, "megui")]
    internal sealed class MeGUIFormImporter : ScriptedImporter
    {
        public override void OnImportAsset(AssetImportContext context)
        {
            var form = ScriptableObject.CreateInstance<MeGUIForm>();
            form.source = File.ReadAllText(context.assetPath);
            context.AddObjectToAsset("form", form);
            context.SetMainObject(form);
            form.backgrounds = Backgrounds(context, form.source).ToArray();
        }

        /// <summary>Backgrounds people made for this form, with sliders or code. A game cannot compile them while it runs, so it happens here.</summary>
        private static List<MeGUIForm.OwnBackground> Backgrounds(AssetImportContext context, string source)
        {
            var all = new List<MeGUIForm.OwnBackground>();
            Form form;
            try { form = Form.Parse("import of " + context.assetPath, source); }
            catch (System.FormatException e) { context.LogImportError("MeGUI: " + e.Message); return all; }
            foreach (string page in form.Pages.Count > 0 ? form.Pages.Select(p => p + "/") : new[] { "" })
            {
                string name = form.Property(page, "background"), code = form.Property(page, "shader");
                if (name.Length == 0 || code.Trim().Length == 0 || all.Exists(b => b.name == name)) continue;
                if (code.Contains("#") || code.Contains("ENDHLSL") || code.Contains("\"")) { context.LogImportWarning($"MeGUI: the background \"{name}\" was left out, because its code has a # or a quote."); continue; } // it may come from somebody else
                Shader shader = ShaderUtil.CreateShaderAsset(context, $"Shader \"Hidden/MeGUI/{Hash128.Compute(name + code)}\"\n{{\n    SubShader\n    {{\n        Cull Off ZWrite Off ZTest Always\n        Pass\n        {{\n            Blend One OneMinusSrcAlpha\n            HLSLPROGRAM\n            #pragma vertex vert\n            #pragma fragment frag\n            #define MEGUI_EFFECT\n            #include \"Packages/com.taithedev.megui/Runtime/Resources/MeGUIDraw.hlsl\"\n{code}\n            ENDHLSL\n        }}\n    }}\n}}\n", false);
                string why = shader == null ? "" : Mistake(shader);
                if (shader == null || why != null) { context.LogImportWarning($"MeGUI: the background \"{name}\" does not compile. {why}"); continue; }
                shader.name = name;
                context.AddObjectToAsset("background " + name, shader);
                all.Add(new MeGUIForm.OwnBackground { name = name, shader = shader });
            }
            return all;
        }

        private static string Mistake(Shader shader) // Unity compiles shaders when they are needed, which is too late to tell somebody
        {
            const UnityEditor.Rendering.ShaderCompilerPlatform platform =
#if UNITY_EDITOR_OSX
                UnityEditor.Rendering.ShaderCompilerPlatform.Metal;
#elif UNITY_EDITOR_WIN
                UnityEditor.Rendering.ShaderCompilerPlatform.D3D;
#else
                UnityEditor.Rendering.ShaderCompilerPlatform.Vulkan;
#endif
            ShaderData.VariantCompileInfo made = ShaderUtil.GetShaderData(shader).GetSubshader(0).GetPass(0).CompileVariant(UnityEditor.Rendering.ShaderType.Fragment, System.Array.Empty<string>(), platform, EditorUserBuildSettings.activeBuildTarget);
            return made.Success ? null : string.Join("\n", made.Messages.Where(m => m.severity == UnityEditor.Rendering.ShaderCompilerMessageSeverity.Error).Select(m => m.message));
        }

        [MenuItem("Assets/Create/MeGUI/Form", priority = 90)]
        private static void Create()
        {
            const string text = "megui form 1\nform title=\"My form\" size=420,300\n";
#if UNITY_6000_5_OR_NEWER
            ProjectWindowUtil.CreateAssetWithTextContent("New Form.megui", text);
#else
            ProjectWindowUtil.CreateAssetWithContent("New Form.megui", text);
#endif
        }

        [MenuItem("Assets/Create/MeGUI/Form with pages", priority = 92)]
        private static void CreateWithPages()
        {
#if UNITY_6000_5_OR_NEWER
            ProjectWindowUtil.CreateAssetWithTextContent("New Pages.megui", Pages);
#else
            ProjectWindowUtil.CreateAssetWithContent("New Pages.megui", Pages);
#endif
        }
        internal const string Pages = "megui project 1\nproject title=\"My game\" start=menu change=slide\n==== menu\nmegui form 1\nform title=\"My game\" size=420,240\nlabel title at=0,0 size=420,0 text=\"My game\" style=title anchor=left,top,right\nbutton play at=0,60 size=420,44 text=Play icon=play style=accent anchor=left,top,right\nbutton options at=0,116 size=420,44 text=Settings icon=settings goes=settings anchor=left,top,right\n==== settings\nmegui form 1\nform title=\"My game\" size=420,240\nlabel title at=0,0 size=420,0 text=Settings style=title anchor=left,top,right\nslider volume at=0,60 size=420,0 text=Volume value=80 anchor=left,top,right\nbutton back at=0,140 size=140,34 text=Back icon=arrow-left goes=back\n";

        [MenuItem("Assets/Create/MeGUI/Form with scripts", priority = 91)]
        private static void CreateWithScripts()
        {
            string folder = AssetDatabase.GetAssetPath(Selection.activeObject);
            if (folder.Length > 0 && !AssetDatabase.IsValidFolder(folder)) folder = Path.GetDirectoryName(folder);
            string path = EditorUtility.SaveFilePanelInProject("New form with scripts", "New Form", "megui", "The scripts get the name of the form.", string.IsNullOrEmpty(folder) ? "Assets" : folder);
            if (path.Length > 0) CreateWithScripts(path);
        }
        internal static void CreateWithScripts(string path)
        {
            string title = Path.GetFileNameWithoutExtension(path).Replace("\"", "'");
            File.WriteAllText(path, $"megui form 1\nform title=\"{title}\" size=420,300\nbutton ok at=276,210 size=104,34 text=OK icon=check style=accent anchor=right,bottom\n");
            AssetDatabase.ImportAsset(path);
            MeGUIDesigner.Open(path);
            MeGUIScripts.Place(path);
        }

#if UNITY_6000_4_OR_NEWER
        [OnOpenAsset]
        private static bool Open(EntityId id, int line) => Show(EditorUtility.EntityIdToObject(id));
#else
        [OnOpenAsset]
#pragma warning disable CS0618 // Unity 6 has a new name for it, 2022 does not
        private static bool Open(int id, int line) => Show(EditorUtility.InstanceIDToObject(id));
#pragma warning restore CS0618
#endif
        private static bool Show(Object asset)
        {
            if (asset is not MeGUIForm) return false;
            MeGUIDesigner.Open(AssetDatabase.GetAssetPath(asset));
            return true;
        }
    }

    [CustomEditor(typeof(MeGUIFormImporter))]
    internal sealed class MeGUIFormImporterEditor : ScriptedImporterEditor
    {
        private List<MeGUIScripts.Script> _scripts = new List<MeGUIScripts.Script>();
        private List<MeGUIScripts.Function> _functions = new List<MeGUIScripts.Function>();
        private readonly HashSet<string> _ticked = new HashSet<string>();
        private string _name = "", _problem = "";
        private System.DateTime _read;

        protected override bool needsApplyRevert => false;
        public override void OnEnable() { base.OnEnable(); Look(); }
        private void Look()
        {
            string path = ((AssetImporter)target).assetPath;
            _problem = "";
            if (!File.Exists(path)) return;
            _read = File.GetLastWriteTimeUtc(path);
            try { _scripts = MeGUIScripts.Of(path); _functions = MeGUIScripts.Functions(path); }
            catch (System.FormatException e) { _problem = e.Message; }
        }
        public override void OnInspectorGUI()
        {
            string path = ((AssetImporter)target).assetPath;
            if (File.Exists(path) && File.GetLastWriteTimeUtc(path) != _read && Event.current.type == EventType.Layout) Look();
            if (GUILayout.Button("Open in the designer", GUILayout.Height(30))) MeGUIDesigner.Open(path);
            if (_problem.Length > 0) { EditorGUILayout.HelpBox(_problem, MessageType.Error); return; }
            if (!path.StartsWith("Assets/")) { EditorGUILayout.HelpBox("This form belongs to a package. Copy it into Assets to give it scripts.", MessageType.Info); return; }
            if (GUILayout.Button(_scripts.Count == 0 ? "Create its scripts and put it into the scene" : "Put it into the scene", GUILayout.Height(24))) { MeGUIScripts.Place(path); Look(); GUIUtility.ExitGUI(); }

            if (_scripts.Count > 0)
            {
                EditorGUILayout.Space();
                EditorGUILayout.LabelField("Scripts", EditorStyles.boldLabel);
                foreach (MeGUIScripts.Script s in _scripts)
                    using (new EditorGUILayout.HorizontalScope())
                    {
                        EditorGUILayout.LabelField(s.Name, s.IsView ? "shows the form" : _functions.Count(f => MeGUIScripts.Handles(s, f.Control)) + " functions");
                        if (GUILayout.Button("Open", GUILayout.Width(60))) AssetDatabase.OpenAsset(AssetDatabase.LoadAssetAtPath<MonoScript>(s.Path));
                    }
            }
            if (_functions.Count == 0) { EditorGUILayout.HelpBox("Buttons and other controls people can use show up here with their functions.", MessageType.None); return; }
            EditorGUILayout.Space();
            EditorGUILayout.LabelField("Functions", EditorStyles.boldLabel);
            foreach (MeGUIScripts.Function f in _functions)
                using (new EditorGUILayout.HorizontalScope())
                {
                    bool on = _ticked.Contains(f.Control);
                    if (EditorGUILayout.ToggleLeft(f.Control, on, GUILayout.MinWidth(90)) != on) { if (on) _ticked.Remove(f.Control); else _ticked.Add(f.Control); }
                    string where = string.Join(", ", _scripts.Where(s => MeGUIScripts.Handles(s, f.Control)).Select(s => s.Name));
                    EditorGUILayout.LabelField(where.Length > 0 ? where : "no function yet", EditorStyles.miniLabel, GUILayout.MinWidth(60));
                    if (GUILayout.Button(where.Length > 0 ? "Open" : "Add", GUILayout.Width(60))) { MeGUIScripts.OpenFunction(path, f.Control); Look(); GUIUtility.ExitGUI(); }
                }
            using (new EditorGUILayout.HorizontalScope())
            {
                _name = EditorGUILayout.TextField(_name);
                using (new EditorGUI.DisabledScope(_ticked.Count == 0))
                    if (GUILayout.Button("New script with the ticked ones", GUILayout.Width(210)))
                    {
                        MeGUIScripts.CreateFunctions(path, _ticked, true, _name.Trim().Length > 0 ? _name : null);
                        _ticked.Clear(); _name = ""; Look(); GUIUtility.ExitGUI();
                    }
            }
            EditorGUILayout.HelpBox("Several scripts can have a function for the same control. All of them run. Put a new script on any object, or press \"Put it into the scene\" again.", MessageType.None);
        }
    }
}
