using System;
using UnityEngine;

namespace MeGUI
{
    /// <summary>A .megui file in the project: one form, or several pages. Double-click it to open MeGUI Creator.</summary>
    [HelpURL("https://github.com/taithedev/MeGUI/tree/unity")]
    public sealed class MeGUIForm : ScriptableObject
    {
        [TextArea(5, 40)] public string source = "";
        [Serializable] public struct OwnBackground { public string name; public Shader shader; }
        /// <summary>The backgrounds that were made for this form, as shaders.</summary>
        [HideInInspector] public OwnBackground[] backgrounds = Array.Empty<OwnBackground>();
        internal void Ready() { foreach (OwnBackground b in backgrounds) Ui.OwnEffect(b.name, b.shader); }
        /// <summary>The form, ready to draw and to ask for its controls.</summary>
        public Form Open() => Form.Open(this);
    }
}
