#nullable enable
using System.Collections.Generic;
using UnityEditor;
using UnityEngine;

namespace MeGUI
{
    /// <summary>Shows the form of a panel in the Scene window, while the game does not run.</summary>
    [InitializeOnLoad]
    internal static class MeGUIPanelPicture
    {
        private static readonly Dictionary<(string, int, int), Texture2D> _made = new();
        static MeGUIPanelPicture()
        {
            MeGUIPanel.Picture = Of;
            EditorApplication.playModeStateChanged += _ => Forget();
            AssemblyReloadEvents.beforeAssemblyReload += Forget;
        }
        private static void Forget() { foreach (Texture2D t in _made.Values) if (t != null) Object.DestroyImmediate(t); _made.Clear(); }
        internal static Texture? Of(MeGUISurface surface)
        {
            var view = surface.GetComponentInChildren<MeGUIView>(true);
            string source = view != null && view.file != null ? view.file.source : "";
            if (source.Length == 0) return surface.transparent ? Texture2D.whiteTexture : null; // so that people see where it is
            float smaller = Mathf.Min(1, 1024f / Mathf.Max(surface.width, surface.height));
            var key = (source, Mathf.Max(8, Mathf.RoundToInt(surface.width * smaller)), Mathf.Max(8, Mathf.RoundToInt(surface.height * smaller)));
            if (_made.TryGetValue(key, out Texture2D t) && t != null) return t;
            if (EditorApplication.isPlayingOrWillChangePlaymode) return null;
            if (_made.Count > 40) Forget();
            Texture2D? made = null;
            if (!MeGUIExport.With(r =>
            {
                if (r == null) return;
                made = MeGUIExport.Picture(r, key.Item2, key.Item3, Mathf.Max(.1f, surface.scale * smaller), Color.black, () => Form.Parse("panel", source).Window(WindowFlags.Fill | WindowFlags.NoControls), 3);
            })) return null; // the designer uses it now
            if (made != null) _made[key] = made;
            return made;
        }
    }
}
