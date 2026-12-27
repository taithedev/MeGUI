using System.IO;
using UnityEditor;
using UnityEditor.AssetImporters;
using UnityEditor.Callbacks;
using UnityEngine;

namespace MeGUI
{
    [ScriptedImporter(1, "megui")]
    internal sealed class MeGUIFormImporter : ScriptedImporter
    {
        public override void OnImportAsset(AssetImportContext context)
        {
            var form = ScriptableObject.CreateInstance<MeGUIForm>();
            form.source = File.ReadAllText(context.assetPath);
            context.AddObjectToAsset("form", form);
            context.SetMainObject(form);
        }

        [MenuItem("Assets/Create/MeGUI Form", priority = 90)]
        private static void Create()
        {
            const string text = "megui form 1\nform title=\"My form\" size=420,300\n";
#if UNITY_6000_5_OR_NEWER
            ProjectWindowUtil.CreateAssetWithTextContent("New Form.megui", text);
#else
            ProjectWindowUtil.CreateAssetWithContent("New Form.megui", text);
#endif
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
            MeGUIDesignerWindow.Open(AssetDatabase.GetAssetPath(asset));
            return true;
        }
    }

    [CustomEditor(typeof(MeGUIFormImporter))]
    internal sealed class MeGUIFormImporterEditor : ScriptedImporterEditor
    {
        protected override bool needsApplyRevert => false;
        public override void OnInspectorGUI()
        {
            string path = ((AssetImporter)target).assetPath;
            if (GUILayout.Button("Open in the designer", GUILayout.Height(28))) MeGUIDesignerWindow.Open(path);
            if (GUILayout.Button("Create a script for it")) CreateScript(path);
            EditorGUILayout.HelpBox("Put a script on an object in the scene and drag this file onto its field.", MessageType.None);
        }
        internal static void CreateScript(string path)
        {
            string name = Path.GetFileNameWithoutExtension(path);
            Form form;
            try { form = Form.Parse(name, File.ReadAllText(path)); } catch (System.FormatException e) { Debug.LogError($"{path}: {e.Message}"); return; }
            string code = Ui.Str(Native.mg_form_code(form.Name, Native.CodeUnity, 0)).Replace("\r", "");
            int at = code.IndexOf("public class ") + 13;
            string script = AssetDatabase.GenerateUniqueAssetPath($"{Path.GetDirectoryName(path)}/{code.Substring(at, code.IndexOf(' ', at) - at)}.cs");
            File.WriteAllText(script, code);
            AssetDatabase.ImportAsset(script);
            AssetDatabase.OpenAsset(AssetDatabase.LoadAssetAtPath<MonoScript>(script));
        }
    }
}
