#nullable enable
using System.IO;
using UnityEditor;

namespace MeGUI
{
    /// <summary>Where MeGUI is: a package, or a folder in Assets when it came as a .unitypackage.</summary>
    internal static class MeGUIHome
    {
        private const string Marker = "199241ea5dc4dbb439d7930575b06ee7", End = "/Editor/MeGUI.Editor.asmdef"; // the asmdef of this folder keeps its guid
        /// <summary>As Unity writes it: "Packages/com.taithedev.megui" or "Assets/MeGUI".</summary>
        internal static string Path
        {
            get
            {
                string p = AssetDatabase.GUIDToAssetPath(Marker);
                return p.EndsWith(End, System.StringComparison.Ordinal) ? p.Substring(0, p.Length - End.Length) : "Packages/com.taithedev.megui";
            }
        }
        /// <summary>A folder on the disk. Folders with ~ are only in the package, because Unity does not import them.</summary>
        internal static string? Folder(string name)
        {
            string home = UnityEditor.PackageManager.PackageInfo.FindForAssembly(typeof(MeGUIHome).Assembly)?.resolvedPath ?? Path;
            foreach (string end in new[] { "~", "" }) { string p = System.IO.Path.GetFullPath(System.IO.Path.Combine(home, name + end)); if (Directory.Exists(p)) return p; }
            return null;
        }
    }
}
