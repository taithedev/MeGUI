#nullable enable
using System;
using System.Collections.Generic;
using UnityEngine;

namespace MeGUI
{
    /// <summary>
    /// Shows an interface on an object in the scene: a terminal, a door panel, a television. Put it on a Quad (3D Object > Quad) or on any object with a mesh, and a form on the same object.
    /// There can be any number of them, each with its own form, mouse and keyboard, next to the interface on the screen. For panels that are bent or turn to the player see <see cref="MeGUIPanel"/>.
    /// The mouse works on it. When the game holds the mouse in the middle, as shooters do, what you look at is where it points.
    /// </summary>
    [RequireComponent(typeof(Renderer)), AddComponentMenu("MeGUI/Surface")]
    public sealed class MeGUISurface : MonoBehaviour
    {
        [Tooltip("In pixels. The quad should have the same proportions."), Min(64)] public int width = 1024;
        [Min(64)] public int height = 640;
        [Tooltip("Size of everything on it."), Range(.5f, 4)] public float scale = 1;
        [Tooltip("In meters. From farther away it does not react.")] public float reach = 5;
        [Tooltip("Empty: the main camera.")] public Camera? view;
        [Tooltip("How much it shines."), Range(0, 4)] public float brightness = 1;
        [Tooltip("Only the windows are seen, and the world behind them. For name tags, and for windows that float in the air.")] public bool transparent;
        [Tooltip("It is seen through walls.")] public bool alwaysInFront;
        [Tooltip("What stops the pointer, such as walls. It needs colliders.")] public LayerMask blockedBy;
        [Tooltip("How often it is drawn while nobody uses it. 0 is every frame. Fewer is faster when there are many."), Range(0, 60)] public int timesPerSecond;
        [Tooltip("It also runs while no camera sees it.")] public bool always;
        [Tooltip("The object keeps its material, and gets the picture as the main texture. For shaders of your own, and for the High Definition pipeline.")] public bool keepMaterial;

        private Action? _ui;
        /// <summary>Called for every frame of this surface. A <see cref="MeGUIBehaviour"/> on the same object, or on one below it, does it by itself.</summary>
        public event Action OnUI { add { _ui += value; _own = true; } remove => _ui -= value; }
        /// <summary>The surface that is being built now, or null when it is the screen.</summary>
        public static MeGUISurface? Current { get; private set; }
        /// <summary>The surface with the pointer on it, or null.</summary>
        public static MeGUISurface? Pointed { get; internal set; }
        /// <summary>The pointer is over something on it.</summary>
        public bool WantsMouse { get; private set; }
        /// <summary>Somebody types in one of its text boxes.</summary>
        public bool WantsKeyboard { get; private set; }
        /// <summary>The picture, for a material of your own.</summary>
        public RenderTexture? Texture => _texture;
        /// <summary>How visible it is, from 0 to 1. For transparent ones.</summary>
        public float Opacity { get => _opacity; set { _opacity = Mathf.Clamp01(value); if (_material != null && _material.HasProperty(Alpha)) _material.SetFloat(Alpha, transparent ? _opacity : 1); } }

        internal static readonly List<MeGUISurface> All = new();
        private static readonly int Alpha = Shader.PropertyToID("_Alpha"), Shine = Shader.PropertyToID("_Brightness");
        private static int _last;
        private RenderTexture? _texture;
        private Material? _material;
        private Renderer _shown = null!;
        private MeGUIRenderer? _renderer;
        private MeGUIPanel? _panel;
        private bool _own, _drawn, _blur, _held, _hand, _asleep;
        private float _waited, _opacity = 1;
        private Vector2 _at = Away;
        private int _id;
        internal readonly MeGUIInput Input = new();
        internal static readonly Vector2 Away = new(-1e5f, -1e5f);
        /// <summary>False: nobody has put anything onto it, so it shows what would be on the screen.</summary>
        internal bool Own => _own;

        private void OnEnable()
        {
            _shown = GetComponent<Renderer>();
            _panel = GetComponent<MeGUIPanel>();
            _own = _own || _panel != null || GetComponentInChildren<MeGUIBehaviour>(true) != null;
            _id = ++_last; _drawn = false; _waited = 0; _at = Away; _held = _blur = false;
            Fit();
            All.Add(this);
            MeGUIHost.Wake();
        }
        private void OnDisable()
        {
            All.Remove(this);
            if (Pointed == this) Pointed = null;
            WantsMouse = WantsKeyboard = false;
            _renderer?.Dispose(); _renderer = null;
            if (MeGUIContext.Owner is MeGUIHost) NativeSurfaces.mg_surface_free(_id);
            if (_texture != null) { _texture.Release(); Destroy(_texture); _texture = null; }
            if (_material != null) Destroy(_material);
        }
        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.SubsystemRegistration)]
        private static void Restart() { All.Clear(); Current = Pointed = null; _last = 0; }

        /// <summary>The texture and the material, new ones when the size was changed.</summary>
        internal void Fit()
        {
            if (_panel != null) _panel.Give(this);
            int w = Mathf.Clamp(width, 64, 8192), h = Mathf.Clamp(height, 64, 8192);
            if (_texture == null || _texture.width != w || _texture.height != h)
            {
                if (_texture != null) { _texture.Release(); Destroy(_texture); }
                _texture = new RenderTexture(w, h, 0, RenderTextureFormat.ARGB32) { name = "MeGUI surface", useMipMap = true, autoGenerateMips = true, filterMode = FilterMode.Trilinear, anisoLevel = 8 };
                _texture.Create();
                _drawn = false;
            }
            if (_material == null)
            {
                Shader screen = Resources.Load<Shader>("MeGUISurface");
                if (!keepMaterial && screen != null) _shown.sharedMaterial = _material = new Material(screen) { name = "MeGUI surface" };
                else _material = _shown.material; // a copy of its own
                if (!keepMaterial) Dress(_material, transparent, alwaysInFront);
                Opacity = _opacity;
            }
            if (_material.mainTexture != _texture) _material.mainTexture = _texture;
            if (_material.HasProperty(Shine)) _material.SetFloat(Shine, brightness);
        }
        internal static void Dress(Material m, bool transparent, bool front)
        {
            m.SetInt("_Src", (int)UnityEngine.Rendering.BlendMode.One);
            m.SetInt("_Dst", (int)(transparent ? UnityEngine.Rendering.BlendMode.OneMinusSrcAlpha : UnityEngine.Rendering.BlendMode.Zero));
            m.SetInt("_Write", transparent ? 0 : 1);
            m.SetInt("_Test", (int)(front ? UnityEngine.Rendering.CompareFunction.Always : UnityEngine.Rendering.CompareFunction.LessEqual));
            m.SetOverrideTag("RenderType", transparent ? "Transparent" : "Opaque");
            m.renderQueue = front ? 3900 : transparent ? 3000 : 2000;
        }

        // ---- one frame, called by the host ----

        /// <summary>Whether somebody can see it, and it is its turn.</summary>
        internal bool Due(float dt, bool used)
        {
            _waited += dt;
            if (_drawn && !always && !_shown.isVisible) return false;
            return !_drawn || used || timesPerSecond <= 0 || _waited >= 1f / timesPerSecond;
        }
        internal bool Seen => always || !_drawn || _shown.isVisible;
        internal void Sleep()
        {
            if (_asleep) return;
            _asleep = true; if (WantsKeyboard) _blur = true;
            WantsMouse = WantsKeyboard = false; With(Input.Lost);
        }
        /// <summary>The next click was somewhere else.</summary>
        internal void Leave() => _blur = true;

        internal void Frame(MeGUILetters letters, Vector2? at, bool keys, MeGUIPointer? hand, bool down)
        {
            Fit(); _asleep = false;
            if (_renderer == null) _renderer = new MeGUIRenderer(letters);
            NativeSurfaces.mg_surface(_id);
            Current = this;
            Vector2 size = MeGUIScreen.Size;
            RenderTexture? active = RenderTexture.active;
            try
            {
                float s = Mathf.Max(.1f, scale);
                _at = at ?? Away;
                if (hand != null)
                {
                    Input.Send(s, _at, false, keys);
                    if (hand.Scroll != Vector2.zero) Native.mg_input_scroll(hand.Scroll.x, hand.Scroll.y);
                }
                else Input.Send(s, _at, at.HasValue && !_hand, keys);
                bool press = hand != null && down;
                if (press != _hand) { _hand = press; Native.mg_input_button(0, press ? 1 : 0); }
                if (_held) { _held = false; Native.mg_input_button(0, 0); }
                if (_blur) { _blur = false; _held = true; Native.mg_input_mouse(Away.x, Away.y); Native.mg_input_button(0, 1); } // a click beside everything closes lists and leaves text boxes
                MeGUIScreen.Size = new Vector2(_texture!.width / s, _texture.height / s);
                Native.mg_frame_begin(MeGUIScreen.Size.x, MeGUIScreen.Size.y, s, _waited);
                _waited = 0;
                MeGUIScreen.Call(_ui);
                Native.mg_frame_end();
                WantsMouse = at.HasValue && Native.mg_wants_mouse() != 0;
                WantsKeyboard = !_held && Native.mg_wants_keyboard() != 0;
                if (_renderer.Render(null, false, transparent ? Color.clear : Color.black)) _renderer.Present(_texture, transparent);
                _drawn = true;
            }
            finally
            {
                Current = null; MeGUIScreen.Size = size; RenderTexture.active = active;
                NativeSurfaces.mg_surface(0);
            }
        }
        /// <summary>Sends something to this surface instead of the screen.</summary>
        internal void With(Action what) { if (NativeSurfaces.mg_surface(_id) == 0) return; try { what(); } finally { NativeSurfaces.mg_surface(0); } }

        // ---- where a ray meets it ----

        /// <summary>The ray of the mouse, or of the middle of the screen while the game holds the mouse.</summary>
        internal Ray? Mouse()
        {
            Camera? c = view != null ? view : Camera.main;
            if (c == null) return null;
            Vector2 at = Cursor.lockState == CursorLockMode.Locked ? new Vector2(c.pixelRect.center.x, c.pixelRect.center.y) : MeGUIInput.Mouse;
            return c.ScreenPointToRay(at);
        }
        internal Vector2? Point() => Mouse() is { } ray ? Hit(ray) : null;
        /// <summary>Where a ray meets it, in its pixels from the top left, or null. For VR it is easier to put a <see cref="MeGUIPointer"/> onto the hand.</summary>
        public Vector2? Hit(Ray ray) => Hit(ray, out _);
        /// <summary>The same, with how far away that is in meters.</summary>
        public Vector2? Hit(Ray ray, out float distance) => Meet(ray, false, reach, out distance);
        internal Vector2? Meet(Ray ray, bool beside, float reach, out float distance)
        {
            distance = 0;
            Vector3 from = transform.InverseTransformPoint(ray.origin), way = transform.InverseTransformVector(ray.direction); // t is in meters, as the direction is one meter long
            if (_panel == null) TryGetComponent(out _panel);
            Vector2? uv = _panel != null ? _panel.Meet(from, way, beside, out distance) : MeGUIShape.IsQuad(gameObject, out Mesh? mesh) ? MeGUIShape.Flat(from, way, Vector2.one, beside, out distance) : MeGUIShape.Triangles(mesh, from, way, out distance);
            if (uv == null || (distance > reach && !beside)) return null;
            return new Vector2(uv.Value.x * width, (1 - uv.Value.y) * height);
        }
        /// <summary>Something else is in front of it.</summary>
        internal bool Blocked(Ray ray, float distance)
        {
#if MEGUI_PHYSICS
            if (blockedBy == 0) return false;
            foreach (RaycastHit hit in Physics.RaycastAll(ray, distance - .005f, blockedBy, QueryTriggerInteraction.Ignore)) if (!hit.transform.IsChildOf(transform)) return true;
#endif
            return false;
        }
    }
}
