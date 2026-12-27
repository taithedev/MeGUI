// What only the Unity version has: textures, colors, effects as materials, and forms as assets.
#nullable enable
using System;
using System.Collections.Generic;
using UnityEngine;

namespace MeGUI
{
    public static unsafe partial class Ui
    {
        internal static readonly List<Texture?> Textures = new();
        internal static readonly List<(string Name, Material? Material)> Effects = new();
        private static readonly Dictionary<Texture, uint> _ids = new();

        /// <summary>The number of a texture, for the Native functions that want one.</summary>
        public static uint TextureId(Texture texture)
        {
            if (texture == null) return 0;
            if (_ids.TryGetValue(texture, out uint id)) return id;
            int free = Textures.FindIndex(t => t == null); // gone, or destroyed
            if (free < 0) { free = Textures.Count; Textures.Add(texture); } else Textures[free] = texture;
            foreach (var old in new List<Texture>(_ids.Keys)) if (old == null || _ids[old] == free + 1) _ids.Remove(old!);
            return _ids[texture] = (uint)free + 1;
        }
        public static void Image(Texture texture, float width, float height) => Native.mg_image(TextureId(texture), width, height);

        /// <summary>Adds a background of your own. The shader of the material includes MeGUIDraw.hlsl, see the manual.</summary>
        public static void RegisterEffect(string name, Material material)
        {
            if (material == null) throw new ArgumentNullException(nameof(material));
            if (Native.mg_effect_register(name, "") == 0) throw new InvalidOperationException("MeGUI is not running yet. Register effects in OnUI or after the first frame.");
            int at = Effects.FindIndex(e => e.Name == name);
            if (at < 0) Effects.Add((name, material)); else Effects[at] = (name, material);
        }

        /// <summary>0xRRGGBBAA, as every color in MeGUI.</summary>
        public static uint Rgba(Color color) { Color32 c = color; return (uint)(c.r << 24 | c.g << 16 | c.b << 8 | c.a); }
        public static bool Color(string label, ref Color color) { Vector4 v = color; bool r = Color(label, ref v); if (r) color = v; return r; }
        public static void Text(string text, Color color) => Text(text, Rgba(color));
        public static void Accent(Color color) => Accent(Rgba(color));

        public static bool Shortcut(KeyCode key, Mods mods = Mods.None) => Shortcut(MeGUIInput.KeyOf(key), mods);

        internal static void Forget() { Textures.Clear(); Effects.Clear(); _ids.Clear(); }
    }

    public sealed partial class Form
    {
        private MeGUIForm? _asset;
        private string? _source;
        /// <summary>Reads a form asset. In the editor it changes while the game runs when the asset does.</summary>
        public static Form Open(MeGUIForm asset)
        {
            if (asset == null) throw new ArgumentNullException(nameof(asset), "Drag a .megui file onto the field in the Inspector.");
            Form form = Parse(asset.name, asset.source);
            form._asset = asset; form._source = asset.source;
            return form;
        }
        private void Follow()
        {
#if UNITY_EDITOR
            if (_asset == null || ReferenceEquals(_asset.source, _source) || _asset.source == _source) return;
            _source = _asset.source;
            if (Native.mg_form_parse(Name, _source) == 0) Debug.LogWarning($"MeGUI: {_asset.name}: {Ui.Str(Native.mg_error())}", _asset);
#endif
        }
    }
}
