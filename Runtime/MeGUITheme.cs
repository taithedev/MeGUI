#nullable enable
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Text;
using UnityEngine;

namespace MeGUI
{
    /// <summary>A theme as an asset: every color and measure, to change in the Inspector. Put it onto <see cref="MeGUILook"/>, or call <see cref="Use"/>.</summary>
    [CreateAssetMenu(menuName = "MeGUI/Theme", fileName = "New Theme", order = 93), HelpURL("https://github.com/taithedev/MeGUI/tree/unity")]
    public sealed class MeGUITheme : ScriptableObject
    {
        [Serializable] public struct Shade { public string name; public Color color; }
        [Serializable] public struct Measure { public string name; public float value; }
        public List<Shade> colors = new();
        public List<Measure> measures = new();

        /// <summary>The text of a theme file, as MeGUI reads it in every language.</summary>
        public string Text
        {
            get
            {
                var s = new StringBuilder("megui-theme 1\n");
                foreach (Shade c in colors) s.Append("color ").Append(c.name).Append(" #").Append(Ui.Rgba(c.color).ToString("X8")).Append('\n');
                foreach (Measure m in measures) s.Append("metric ").Append(m.name).Append(' ').Append(m.value.ToString("R", CultureInfo.InvariantCulture)).Append('\n');
                return s.ToString();
            }
            set
            {
                if (value == null || !value.StartsWith("megui-theme", StringComparison.Ordinal)) throw new FormatException("This is not a MeGUI theme.");
                colors.Clear(); measures.Clear();
                foreach (string line in value.Split('\n'))
                {
                    string[] part = line.Trim().Split(' ');
                    if (part.Length != 3) continue;
                    if (part[0] == "color" && uint.TryParse(part[2].TrimStart('#'), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out uint c)) colors.Add(new Shade { name = part[1], color = new Color32((byte)(c >> 24), (byte)(c >> 16), (byte)(c >> 8), (byte)c) });
                    else if (part[0] == "metric" && float.TryParse(part[2], NumberStyles.Float, CultureInfo.InvariantCulture, out float v)) measures.Add(new Measure { name = part[1], value = v });
                }
            }
        }
        /// <summary>Everything takes this look, with a soft change of the colors. Call it in OnUI or after the first frame.</summary>
        public bool Use()
        {
            string id = "asset/" + name; // a built-in theme may have the same name
            return colors.Count + measures.Count > 0 && Ui.ParseTheme(id, Text) && Ui.Theme(id);
        }
        /// <summary>Counts the changes in the Inspector, so that a running game follows them.</summary>
        internal int Version { get; private set; }
        private void OnValidate() => Version++;
        internal void Touch() => Version++;
    }
}
