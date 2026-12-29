// Draws a finished frame with Unity's own graphics, so it works with every graphics API and render pipeline.
#nullable enable
using System;
using Unity.Collections;
using Unity.Collections.LowLevel.Unsafe;
using UnityEngine;
using UnityEngine.Experimental.Rendering;
using UnityEngine.Rendering;

namespace MeGUI
{
    /// <summary>The letters and icons that were drawn already. Everybody who draws has the same ones.</summary>
    internal sealed unsafe class MeGUILetters : IDisposable
    {
        internal Texture2D? Texture;
        public void Dispose() { if (Texture != null) MeGUIRenderer.Kill(Texture); Texture = null; }
        internal void Take(DrawList* list)
        {
            if (Texture == null) { Texture = new Texture2D(list->AtlasSize, list->AtlasSize, GraphicsFormat.R8_UNorm, TextureCreationFlags.None) { name = "MeGUI text", hideFlags = HideFlags.HideAndDontSave, filterMode = FilterMode.Point, wrapMode = TextureWrapMode.Clamp }; Copy(list, 0, list->AtlasSize); }
            else if (list->AtlasRows > 0) Copy(list, list->AtlasFirstRow, list->AtlasRows);
        }
        private void Copy(DrawList* list, int first, int rows)
        {
            byte* to = (byte*)Texture!.GetRawTextureData<byte>().GetUnsafePtr();
            long at = (long)first * list->AtlasSize;
            UnsafeUtility.MemCpy(to + at, list->Atlas + at, (long)rows * list->AtlasSize);
            Texture.Apply(false);
        }
    }

    internal sealed unsafe class MeGUIRenderer : IDisposable
    {
        private const int Shapes = 0, Post = 1, Add = 2, Light = 3, Copy = 4, Screen = 5, Bloom = 6, FirstPack = 1000;
        private static readonly int Instances = Shader.PropertyToID("_MeGUIInstances"), First = Shader.PropertyToID("_MeGUIFirst"), View = Shader.PropertyToID("uView"), Time = Shader.PropertyToID("uTime"),
            Emit = Shader.PropertyToID("uEmit"), Atlas = Shader.PropertyToID("uAtlas"), Tex = Shader.PropertyToID("uTex"), Blur = Shader.PropertyToID("uBlur"), Sharp = Shader.PropertyToID("uSharp"),
            Src = Shader.PropertyToID("uSrc"), Lit = Shader.PropertyToID("uLit"), Size = Shader.PropertyToID("uSize"), How = Shader.PropertyToID("uHow"), Linear = Shader.PropertyToID("_MeGUILinear"), Clear = Shader.PropertyToID("_MeGUIClear");

        private readonly Material _material;
        private readonly Material?[] _packs = new Material?[16]; // most of the backgrounds, loaded when one of them is shown
        private readonly MaterialPropertyBlock _block = new();
        private readonly CommandBuffer _commands = new() { name = "MeGUI" };
        private readonly MeGUILetters _letters;
        private readonly bool _mine;
        private ComputeBuffer? _instances;
        private RenderTexture? _canvas, _sharp, _soft, _soft2;
        private readonly RenderTexture?[] _bloom = new RenderTexture?[Bloom];

        /// <summary>The finished picture, in the colors of the screen.</summary>
        public RenderTexture? Canvas => _canvas;
        /// <summary>Why MeGUI cannot draw here, or null.</summary>
        public static string? Problem => SystemInfo.graphicsDeviceType == GraphicsDeviceType.Null ? "there is no graphics device"
            : SystemInfo.graphicsShaderLevel < 45 || !SystemInfo.supportsComputeShaders ? $"it needs Direct3D 11, Vulkan, Metal or OpenGL 4.5, and this is {SystemInfo.graphicsDeviceType}" : null;

        public MeGUIRenderer(MeGUILetters? letters = null)
        {
            _mine = letters == null; _letters = letters ?? new MeGUILetters();
            Shader shader = Resources.Load<Shader>("MeGUI");
            if (shader == null || !shader.isSupported) throw new InvalidOperationException("MeGUI: the shader is missing or does not run here");
            _material = new Material(shader) { hideFlags = HideFlags.HideAndDontSave };
        }
        public void Dispose()
        {
            Kill(_material); foreach (Material? pack in _packs) if (pack != null) Kill(pack);
            if (_mine) _letters.Dispose();
            _instances?.Release(); _instances = null;
            _commands.Release();
            Free(ref _canvas); Free(ref _sharp); Free(ref _soft); Free(ref _soft2);
            for (int i = 0; i < Bloom; i++) Free(ref _bloom[i]);
        }
        internal static void Kill(UnityEngine.Object o) { if (Application.isPlaying) UnityEngine.Object.Destroy(o); else UnityEngine.Object.DestroyImmediate(o); }
        private static void Free(ref RenderTexture? t) { if (t != null) { t.Release(); Kill(t); } t = null; }
        private static RenderTexture Ensure(ref RenderTexture? t, int w, int h, RenderTextureFormat format = RenderTextureFormat.ARGB32)
        {
            if (t != null && t.width == w && t.height == h) { if (!t.IsCreated()) t.Create(); return t; }
            Free(ref t);
            t = new RenderTexture(w, h, 0, format, RenderTextureReadWrite.Linear) { name = "MeGUI", hideFlags = HideFlags.HideAndDontSave, filterMode = FilterMode.Bilinear, wrapMode = TextureWrapMode.Clamp, useMipMap = false };
            t.Create();
            return t;
        }

        /// <summary>Draws the last frame into <see cref="Canvas"/>, over the picture behind it or a color.</summary>
        public bool Render(Texture? behind, bool upsideDown, Color color)
        {
            DrawList* list = Native.mg_draw_data();
            if (list == null || list->Width <= 0 || list->Height <= 0) return false;
            int w = list->Width, h = list->Height;
            RenderTexture canvas = Ensure(ref _canvas, w, h);
            Upload(list);
            CommandBuffer c = _commands;
            c.Clear();
            if (behind != null) { _block.Clear(); _block.SetVector(How, new Vector4(0, 1, upsideDown ? 1 : 0, 0)); Pass(c, behind, null, canvas, Copy); }
            else { c.SetRenderTarget(canvas); c.ClearRenderTarget(false, true, color); }
            if (list->InstanceCount > 0)
            {
                Draw(c, list, canvas, w, h, false);
                if (list->Bloom > 0) Glow(c, list, canvas, w, h);
            }
            Graphics.ExecuteCommandBuffer(c);
            return true;
        }
        /// <summary>Puts the picture onto a texture, or onto the screen.</summary>
        public void Present(RenderTexture? target, bool transparent = false)
        {
            bool linear = QualitySettings.activeColorSpace == ColorSpace.Linear && (target == null || target.sRGB);
            _material.SetInt(Linear, linear ? 1 : 0); _material.SetInt(Clear, transparent ? 1 : 0);
            RenderTexture? before = RenderTexture.active;
            Graphics.Blit(_canvas, target, _material, Screen);
            if (target != null) RenderTexture.active = before; // the game goes on drawing where it did
        }

        private void Upload(DrawList* list)
        {
            _letters.Take(list);
            if (list->InstanceCount == 0) return;
            if (list->InstanceSize != sizeof(Instance)) throw new InvalidOperationException("MeGUI: the native library is another version than the package");
            if (_instances == null || _instances.count < list->InstanceCount) { _instances?.Release(); _instances = new ComputeBuffer(list->InstanceCount + 2048, sizeof(Instance), ComputeBufferType.Structured); }
            var data = NativeArrayUnsafeUtility.ConvertExistingDataToNativeArray<Instance>(list->Instances, list->InstanceCount, Allocator.None);
#if ENABLE_UNITY_COLLECTIONS_CHECKS
            NativeArrayUnsafeUtility.SetAtomicSafetyHandle(ref data, AtomicSafetyHandle.GetTempUnsafePtrSliceHandle());
#endif
            _instances.SetData(data);
        }
        private struct Instance { public fixed float Data[25]; }

        private Material? Pack(int index)
        {
            if (index >= _packs.Length) return null;
            if (_packs[index] == null && Resources.Load<Shader>("MeGUIPack" + index) is { } shader && shader.isSupported) _packs[index] = new Material(shader) { hideFlags = HideFlags.HideAndDontSave };
            return _packs[index];
        }
        private void Draw(CommandBuffer c, DrawList* list, RenderTexture target, int w, int h, bool glow)
        {
            Texture behind = Texture2D.blackTexture, sharp = Texture2D.blackTexture;
            c.SetRenderTarget(target);
            for (int i = 0; i < list->CommandCount; i++)
            {
                DrawCommand* d = &list->Commands[i];
                if (d->Blur != 0 && !glow) { Soften(c, target, w, h); behind = _soft!; sharp = _sharp!; c.SetRenderTarget(target); }
                Texture? texture = d->Texture > 0 && d->Texture <= Ui.Textures.Count ? Ui.Textures[(int)d->Texture - 1] : null;
                Material? own = d->Effect >= FirstPack ? Pack(d->Effect - FirstPack) : d->Effect > 0 ? Ui.EffectOf(d->Effect) : null;
                _block.Clear();
                _block.SetBuffer(Instances, _instances);
                _block.SetInteger(First, d->First);
                _block.SetVector(View, new Vector4(w, h)); _block.SetFloat(Time, list->Time); _block.SetFloat(Emit, glow ? 1 : 0);
                _block.SetTexture(Atlas, _letters.Texture); _block.SetTexture(Tex, texture != null ? texture : Texture2D.whiteTexture);
                _block.SetTexture(Blur, behind); _block.SetTexture(Sharp, sharp);
                c.DrawProcedural(Matrix4x4.identity, own != null ? own : _material, Shapes, MeshTopology.Triangles, 6, d->Count, _block);
            }
        }
        // The glass looks at a copy of what is behind it, and at a small blurred one.
        private void Soften(CommandBuffer c, RenderTexture target, int w, int h)
        {
            int qw = Math.Max(1, w / 4), qh = Math.Max(1, h / 4);
            c.CopyTexture(target, Ensure(ref _sharp, w, h));
            RenderTexture a = Ensure(ref _soft, qw, qh), b = Ensure(ref _soft2, qw, qh);
            PostPass(c, _sharp!, null, a, Post, 0, 0, 0, 1);
            PostPass(c, a, null, b, Post, 1, 1, 0, 1); PostPass(c, b, null, a, Post, 1, 0, 1, 1);
            PostPass(c, a, null, b, Post, 1, 1.7f, 0, 1); PostPass(c, b, null, a, Post, 1, 0, 1.7f, 1);
        }
        private void Glow(CommandBuffer c, DrawList* list, RenderTexture target, int w, int h)
        {
            int n = 0, bw = Math.Max(1, w / 2), bh = Math.Max(1, h / 2);
            for (; n < Bloom && Math.Min(bw, bh) >= 4; n++, bw /= 2, bh /= 2) Ensure(ref _bloom[n], bw, bh, RenderTextureFormat.ARGBHalf);
            if (n < 2) return;
            c.SetRenderTarget(_bloom[0]); c.ClearRenderTarget(false, true, UnityEngine.Color.clear);
            Draw(c, list, _bloom[0]!, w, h, true);
            for (int i = 1; i < n; i++) PostPass(c, _bloom[i - 1]!, null, _bloom[i]!, Post, 2, 0, 0, 1);
            for (int i = n - 1; i > 1; i--) PostPass(c, _bloom[i]!, null, _bloom[i - 1]!, Add, 3, 0, 0, Mathf.Lerp(.35f, 1.1f, list->BloomRadius));
            PostPass(c, _bloom[1]!, _bloom[0], target, Light, 4, 0, 0, list->Bloom);
        }
        private void PostPass(CommandBuffer c, RenderTexture from, Texture? lit, RenderTexture to, int pass, float mode, float dx, float dy, float gain)
        {
            _block.Clear();
            _block.SetVector(Size, new Vector4(1f / from.width, 1f / from.height, dx, dy)); _block.SetVector(How, new Vector4(mode, gain, 0, 0));
            Pass(c, from, lit, to, pass);
        }
        private void Pass(CommandBuffer c, Texture from, Texture? lit, RenderTexture to, int pass)
        {
            _block.SetTexture(Src, from); _block.SetTexture(Lit, lit != null ? lit : Texture2D.blackTexture);
            c.SetRenderTarget(to);
            c.DrawProcedural(Matrix4x4.identity, _material, pass, MeshTopology.Triangles, 3, 1, _block);
        }
    }
}
