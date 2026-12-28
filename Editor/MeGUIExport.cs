#nullable enable
using System;
using System.Collections.Generic;
using System.IO;
using UnityEditor;
using UnityEngine;

namespace MeGUI
{
    /// <summary>Makes assets of Unity out of what is built into MeGUI: forms, themes, pictures of icons and backgrounds, sounds and music.</summary>
    internal static class MeGUIExport
    {
        internal const string Root = "Assets/MeGUI Assets";
        internal const int Rate = 44100;

        /// <summary>Runs something with a MeGUI of its own. False while the game or the designer uses it.</summary>
        internal static bool With(Action<MeGUIRenderer?> work)
        {
            var me = new object();
            if (MeGUIContext.Owner != null || !MeGUIContext.Acquire(me)) return false;
            MeGUIRenderer? renderer = null;
            try { renderer = MeGUIRenderer.Problem == null ? new MeGUIRenderer() : null; Ui.Animations(false); work(renderer); }
            finally { renderer?.Dispose(); MeGUIContext.Release(me); }
            return true;
        }
        internal static string Clean(string name) { foreach (char c in Path.GetInvalidFileNameChars()) name = name.Replace(c, ' '); return name.Trim(); }
        internal static string Target(string kind, string name, string ending)
        {
            string folder = $"{Root}/{kind}";
            Directory.CreateDirectory(folder);
            return $"{folder}/{Clean(name)}.{ending}";
        }

        internal static string Form(Preset preset) { string to = Target("Forms", preset.Name, "megui"); if (!File.Exists(to)) File.WriteAllText(to, preset.Text); return to; } // never over a form somebody changed

        internal static string ThemeText(string name) { Ui.Theme(name); return Ui.ThemeText; }
        internal static string Theme(string name)
        {
            string to = Target("Themes", name, "asset");
            if (File.Exists(to)) return to;
            var theme = ScriptableObject.CreateInstance<MeGUITheme>();
            theme.Text = ThemeText(name);
            AssetDatabase.CreateAsset(theme, to);
            return to;
        }

        // ---- pictures ----

        internal static Texture2D Picture(MeGUIRenderer renderer, int width, int height, float scale, Color behind, Action draw, int frames = 1)
        {
            for (int i = 0; i < frames; i++) { Native.mg_frame_begin(width / scale, height / scale, scale, 1 / 30f); draw(); Native.mg_frame_end(); }
            renderer.Render(null, false, behind);
            RenderTexture canvas = renderer.Canvas!, before = RenderTexture.active;
            var t = new Texture2D(canvas.width, canvas.height, TextureFormat.RGBA32, false, false) { hideFlags = HideFlags.HideAndDontSave };
            RenderTexture.active = canvas; t.ReadPixels(new Rect(0, 0, t.width, t.height), 0, 0); t.Apply(false); RenderTexture.active = before; // Apply: the window draws it from the graphics card
            return t;
        }
        internal static Texture2D IconPicture(MeGUIRenderer renderer, string icon, int size)
        {
            Texture2D t = Picture(renderer, size, size, 1, Color.clear, () => Native.mg_draw_icon(size * .04f, size * .04f, size * .92f, 0xFFFFFFFF, icon));
            Color32[] p = t.GetPixels32();
            for (int i = 0; i < p.Length; i++) p[i] = new Color32(255, 255, 255, p[i].a); // white, so that an Image can give it any color
            t.SetPixels32(p); t.Apply();
            return t;
        }
        /// <summary>A white picture of an icon, as a sprite.</summary>
        internal static string Icon(MeGUIRenderer renderer, string icon, int size = 128)
        {
            string to = Target("Icons", icon, "png");
            Sprites.Add(to);
            Save(IconPicture(renderer, icon, size), to);
            return to;
        }
        /// <summary>One moment of a background, for a menu or a loading screen of Unity's own UI.</summary>
        internal static string Background(MeGUIRenderer renderer, string name, int width = 1920, int height = 1080)
        {
            string to = Target("Backgrounds", name, "png");
            Sprites.Add(to);
            Save(BackgroundPicture(renderer, name, width, height, 1), to);
            return to;
        }
        internal static Texture2D BackgroundPicture(MeGUIRenderer renderer, string name, int width, int height, float scale) => Picture(renderer, width, height, scale, Color.black, () => Ui.Background(name), 40); // it fades in
        internal static Texture2D FormPicture(MeGUIRenderer renderer, string source, int width, int height, bool bright = false)
        {
            var form = MeGUI.Form.Parse("picture", source);
            Vector2 size = form.Size + new Vector2(28, 82);
            float scale = Mathf.Min(1.5f, Mathf.Min(width / Mathf.Max(1, size.x), height / Mathf.Max(1, size.y)));
            return Picture(renderer, width, height, scale, bright ? new Color(.82f, .85f, .9f) : new Color(.07f, .08f, .1f), () => form.Window(WindowFlags.Fill), 3);
        }
        private static void Save(Texture2D t, string to) { File.WriteAllBytes(to, t.EncodeToPNG()); UnityEngine.Object.DestroyImmediate(t); }
        internal static readonly HashSet<string> Sprites = new();
        private sealed class AsSprite : AssetPostprocessor
        {
            private void OnPreprocessTexture()
            {
                if (!Sprites.Remove(assetPath) || assetImporter is not TextureImporter i) return;
                i.textureType = TextureImporterType.Sprite; i.spriteImportMode = SpriteImportMode.Single; i.alphaIsTransparency = true; i.mipmapEnabled = false;
            }
        }

        // ---- sounds ----

        /// <summary>The samples of a built-in sound: left, right, left, right ...</summary>
        internal static float[] SoundSamples(string name, float most = 8)
        {
            Native.mg_sound_external(1);
            if (Ui.Sound(name) == 0) throw new ArgumentException($"There is no sound \"{name}\".");
            float[] all = Mix(most, () => Native.mg_sound_playing(0) == 0);
            int end = all.Length;
            while (end > 2 && Mathf.Abs(all[end - 1]) < .0005f && Mathf.Abs(all[end - 2]) < .0005f) end -= 2;
            Array.Resize(ref all, end);
            return all;
        }
        /// <summary>A piece of music whose end goes over into its start, so that it can loop.</summary>
        internal static float[] MusicSamples(string name, float seconds)
        {
            Native.mg_sound_external(1);
            if (!Ui.Soundtrack(name, 1)) throw new ArgumentException($"There is no music \"{name}\".");
            for (double until = EditorApplication.timeSinceStartup + 30; Native.mg_sound_playing(0) == 0; System.Threading.Thread.Sleep(5)) // it is composed meanwhile, and starts in a frame
            {
                if (EditorApplication.timeSinceStartup > until) throw new TimeoutException($"The music \"{name}\" did not start.");
                Native.mg_frame_begin(64, 64, 1, 1 / 60f); Native.mg_frame_end();
            }
            const float blend = 3;
            Mix(4, null); // it fades in
            float[] all = Mix(seconds + blend, null);
            int over = (int)(blend * Rate) * 2, length = all.Length - over;
            for (int i = 0; i < over; i++) { float a = Mathf.Sin(i / (float)over * Mathf.PI / 2), b = Mathf.Cos(i / (float)over * Mathf.PI / 2); all[i] = all[i] * a + all[length + i] * b; }
            Array.Resize(ref all, length);
            return all;
        }
        private static unsafe float[] Mix(float seconds, Func<bool>? done)
        {
            const int step = 512;
            var all = new float[(int)(seconds * Rate / step) * step * 2];
            int at = 0;
            fixed (float* p = all) for (; at < all.Length; at += step * 2) { Native.mg_sound_mix(p + at, step, Rate); if (done != null && done()) { at += step * 2; break; } }
            Array.Resize(ref all, at);
            return all;
        }
        internal static byte[] Wav(float[] samples)
        {
            using var stream = new MemoryStream();
            using var w = new BinaryWriter(stream);
            int size = samples.Length * 2;
            w.Write(0x46464952); w.Write(36 + size); w.Write(0x45564157); w.Write(0x20746D66); w.Write(16); w.Write((short)1); w.Write((short)2); w.Write(Rate); w.Write(Rate * 4); w.Write((short)4); w.Write((short)16); w.Write(0x61746164); w.Write(size);
            foreach (float s in samples) w.Write((short)Mathf.RoundToInt(Mathf.Clamp(s, -1, 1) * 32767));
            w.Flush();
            return stream.ToArray();
        }
        internal static string Sound(string name) { string to = Target("Sounds", name, "wav"); File.WriteAllBytes(to, Wav(SoundSamples(name))); return to; }
        internal static string Music(string name, float seconds = 60) { string to = Target("Music", name, "wav"); File.WriteAllBytes(to, Wav(MusicSamples(name, seconds))); return to; }
    }
}
