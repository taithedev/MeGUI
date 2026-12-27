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
        private static readonly Dictionary<string, Material?> _effects = new();
        private static readonly List<string> _effectNames = new(); // in the order the library knows them
        private static readonly Dictionary<string, Shader> _own = new(); // backgrounds that belong to a form
        private static readonly List<Material> _made = new();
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
            _effects[name] = material;
        }
        /// <summary>The background of a form, made into a shader when its file was imported.</summary>
        internal static void OwnEffect(string name, Shader? shader)
        {
            if (shader == null || (_own.TryGetValue(name, out Shader old) && old == shader)) return;
            _own[name] = shader;
            _effects.Remove(name);
        }
        internal static Material? EffectOf(int effect)
        {
            while (_effectNames.Count < effect) _effectNames.Add(Str(Native.mg_effect_name(_effectNames.Count + 1)));
            string name = _effectNames[effect - 1];
            if (_effects.TryGetValue(name, out Material? m)) return m;
            if (_own.TryGetValue(name, out Shader s) && s != null && s.isSupported) { m = new Material(s) { hideFlags = HideFlags.HideAndDontSave }; _made.Add(m); }
            return _effects[name] = m;
        }

        /// <summary>0xRRGGBBAA, as every color in MeGUI.</summary>
        public static uint Rgba(Color color) { Color32 c = color; return (uint)(c.r << 24 | c.g << 16 | c.b << 8 | c.a); }
        public static bool Color(string label, ref Color color) { Vector4 v = color; bool r = Color(label, ref v); if (r) color = v; return r; }
        public static void Text(string text, Color color) => Text(text, Rgba(color));
        public static void Accent(Color color) => Accent(Rgba(color));

        public static bool Shortcut(KeyCode key, Mods mods = Mods.None) => Shortcut(MeGUIInput.KeyOf(key), mods);

        internal static void Forget() { Textures.Clear(); _effects.Clear(); _effectNames.Clear(); _ids.Clear(); foreach (Material m in _made) if (m != null) { if (Application.isPlaying) UnityEngine.Object.Destroy(m); else UnityEngine.Object.DestroyImmediate(m); } _made.Clear(); }
    }

    public sealed partial class Form
    {
        private MeGUIForm? _asset;
        private string? _source;
        /// <summary>Reads a form asset. In the editor it changes while the game runs when the asset does.</summary>
        public static Form Open(MeGUIForm asset)
        {
            if (asset == null) throw new ArgumentNullException(nameof(asset), "Drag a .megui file onto the field in the Inspector.");
            asset.Ready();
            Form form = Parse(asset.name, asset.source);
            form._asset = asset; form._source = asset.source;
            return form;
        }
        private void Follow()
        {
#if UNITY_EDITOR
            if (_asset == null || ReferenceEquals(_asset.source, _source) || _asset.source == _source) return;
            _source = _asset.source;
            _asset.Ready();
            if (Native.mg_form_parse(Name, _source) == 0) Debug.LogWarning($"MeGUI: {_asset.name}: {Ui.Str(Native.mg_error())}", _asset);
#endif
        }
    }
}
