#nullable enable
using System;
using System.Collections;
using UnityEngine;

namespace MeGUI
{
    /// <summary>MeGUI over the game. Use <see cref="MeGUIBehaviour"/>, or add your own function to <see cref="OnUI"/>.</summary>
    public static class MeGUIScreen
    {
        private static Action? _ui;
        /// <summary>Called once a frame, after every Update and LateUpdate.</summary>
        public static event Action OnUI
        {
            add { _ui += value; MeGUIHost.Wake(); }
            remove => _ui -= value;
        }
        /// <summary>Size of everything. 0 is automatic: 1 on a normal screen, more on a dense one.</summary>
        public static float Scale { get; set; }
        /// <summary>False hides everything and gives all input to the game.</summary>
        public static bool Visible { get; set; } = true;
        /// <summary>The mouse is over MeGUI: do not shoot, select or move the camera.</summary>
        public static bool WantsMouse { get; internal set; }
        /// <summary>Somebody types in a text box.</summary>
        public static bool WantsKeyboard { get; internal set; }

        /// <summary>What would be on the screen is drawn onto this texture instead. For objects in the scene use <see cref="MeGUISurface"/>.</summary>
        public static RenderTexture? Target { get; set; }
        /// <summary>Where the pointer is on <see cref="Target"/>, in its pixels from the top left. null = beside it.</summary>
        public static Func<Vector2?>? Pointer { get; set; }

        /// <summary>How big the page is, in the units of MeGUI. For what you place yourself.</summary>
        public static Vector2 Size { get; internal set; } = new(1280, 720);

        internal static bool Wanted => Visible && _ui != null;
        /// <summary>What is being built now is on an object or a texture, not on the screen.</summary>
        internal static bool OnObject => MeGUISurface.Current != null || OnTarget;
        internal static bool OnTarget;
        internal static void Call() => Call(_ui);
        internal static void Call(Action? ui)
        {
            if (ui == null) return;
            foreach (Delegate d in ui.GetInvocationList())
                try { ((Action)d)(); } catch (Exception e) { Debug.LogException(e, d.Target as UnityEngine.Object); }
        }
        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.SubsystemRegistration)]
        private static void Reset() { _ui = null; Target = null; Pointer = null; Scale = 0; Visible = true; WantsMouse = WantsKeyboard = OnTarget = false; } // for play mode without a reload of the scripts
    }

    [DefaultExecutionOrder(32000), AddComponentMenu("")]
    internal sealed class MeGUIHost : MonoBehaviour
    {
        private static MeGUIHost? _host;
        private MeGUIRenderer? _renderer;
        private RenderTexture? _screen;
        private readonly MeGUIInput _input = new();
        private bool _drawn, _mouse, _keyboard;
        private readonly MeGUILetters _letters = new();
        private RenderTexture? _to;
        // Objects in the world
        private MeGUISurface? _used, _held;  // the one that was clicked last, and the one that is being dragged on
        private Vector2 _heldAt;
        private MeGUIPointer? _holder;
        private bool _byHand, _screenKeys = true;

        internal static void Wake()
        {
            if (_host != null || !Application.isPlaying) return;
            var o = new GameObject("MeGUI") { hideFlags = HideFlags.HideAndDontSave };
            DontDestroyOnLoad(o);
            _host = o.AddComponent<MeGUIHost>();
        }
        private void Awake()
        {
            string? problem = MeGUIRenderer.Problem;
            if (problem != null) { Debug.LogError("MeGUI cannot draw: " + problem); enabled = false; return; }
            if (!MeGUIContext.Acquire(this)) { enabled = false; return; }
            _renderer = new MeGUIRenderer(_letters);
            StartCoroutine(Present());
        }
        private void OnDestroy()
        {
            _renderer?.Dispose(); _letters.Dispose();
            if (_screen != null) { _screen.Release(); Destroy(_screen); }
            MeGUIContext.Release(this);
            if (_host == this) _host = null;
        }
        private void OnGUI()
        {
            Event e = Event.current;
            if (_renderer == null || (!e.isKey && e.type != EventType.ScrollWheel)) return;
            if (!e.isKey) { if (MeGUISurface.Pointed is { Own: true } on) on.With(() => on.Input.OnGUI(e)); else _input.OnGUI(e); return; }
            if (_used != null) { MeGUISurface to = _used; to.With(() => to.Input.OnGUI(e)); }
            if (_screenKeys) _input.OnGUI(e);
        }
        private void OnApplicationFocus(bool focus)
        {
            if (focus || _renderer == null) return;
            _input.Lost();
            foreach (MeGUISurface s in MeGUISurface.All) s.With(s.Input.Lost);
        }

        /// <summary>Everything in the world. It is drawn before the cameras, so it is never a frame late.</summary>
        private void World()
        {
            // Who points at what: a hand, or else the mouse
            MeGUISurface? on = null; MeGUIPointer? hand = null; Vector2 at = default; bool pressed = false;
            foreach (MeGUIPointer p in MeGUIPointer.All)
            {
                MeGUISurface? its = null; float distance = float.MaxValue; Vector2 place = default;
                foreach (MeGUISurface s in MeGUISurface.All)
                    if (s.Meet(p.Ray, false, p.touch > 0 ? MeGUIPointer.Behind + Mathf.Max(.05f, p.touch * 4) : p.reach, out float d) is { } q && d < distance && !s.Blocked(p.Ray, d)) { its = s; distance = d; place = q; }
                p.Show(its, distance);
                bool down = p.Down(distance), now = down && !p.Was;
                p.Was = down;
                if (its == null || (hand != null && !(now && !pressed))) continue; // the one that presses is the one that counts
                on = its; hand = p; at = place; pressed = now;
            }
            if (hand == null)
            {
                float near = float.MaxValue;
                if (Cursor.lockState == CursorLockMode.Locked || !_mouse || _to != null) // the screen is in front of the world
                    foreach (MeGUISurface s in MeGUISurface.All)
                        if (s.Mouse() is { } ray && s.Hit(ray, out float d) is { } q && d < near && !s.Blocked(ray, d)) { on = s; near = d; at = q; }
                pressed = MeGUIInput.Down(true);
            }
            // What is dragged stays held beside the panel
            if (_held != null)
            {
                float d = float.MaxValue;
                Ray? ray = !_byHand ? _held.Mouse() : _holder != null ? _holder.Ray : null;
                Vector2? q = ray is { } r ? _held.Meet(r, true, float.MaxValue, out d) : null;
                if (_held.isActiveAndEnabled && (_byHand ? _holder != null && _holder.isActiveAndEnabled && _holder.Down(q.HasValue ? d : float.MaxValue) : MeGUIInput.Down(false)))
                {
                    if (q.HasValue) _heldAt = q.Value;
                    on = _held; hand = _holder; at = _heldAt; pressed = false;
                }
                else _held = null;
            }
            if (pressed)
            {
                if (_used != null && _used != on) _used.Leave();
                _used = on != null && on.Own ? on : null;
                _held = on; _holder = hand; _byHand = hand != null; _heldAt = at;
            }
            if (_used != null && !_used.isActiveAndEnabled) _used = null;
            MeGUISurface.Pointed = on;

            bool keys = _used == null || !_used.WantsKeyboard; // a text box in the world has the keyboard for itself
            if (_screenKeys && !keys) _input.LostKeys();
            _screenKeys = keys;
            float dt = Time.unscaledDeltaTime;
            for (int i = 0; i < MeGUISurface.All.Count; i++) // a click may add or remove some
            {
                MeGUISurface s = MeGUISurface.All[i];
                if (!s.Own) continue;
                bool here = s == on;
                if (!s.Due(dt, here || s == _used)) { if (!s.Seen) { if (s == _used) _used = null; s.Sleep(); } continue; }
                try { s.Frame(_letters, here ? at : null, s == _used, here ? hand : null, _held != null && _byHand); } catch (Exception e) { Debug.LogException(e, s); s.enabled = false; }
            }
        }

        private void LateUpdate()
        {
            _drawn = false;
            if (MeGUISurface.All.Count > 0 || MeGUIPointer.All.Count > 0) World();
            Page();
            MeGUIScreen.WantsMouse = _mouse; MeGUIScreen.WantsKeyboard = _keyboard;
            foreach (MeGUISurface s in MeGUISurface.All) { MeGUIScreen.WantsMouse |= s.WantsMouse; MeGUIScreen.WantsKeyboard |= s.WantsKeyboard; }
        }
        private void Page() // what is on the screen
        {
            if (!MeGUIScreen.Wanted) { if (_mouse || _keyboard) _input.Lost(); _mouse = _keyboard = false; return; }
            MeGUISurface? on = null;
            foreach (MeGUISurface s in MeGUISurface.All) if (!s.Own && on == null) { on = s; s.Fit(); } // one that has nothing of its own shows it
            RenderTexture? to = _to = MeGUIScreen.Target != null ? MeGUIScreen.Target : on != null ? on.Texture : null;
            if (MeGUIScreen.Target != null) on = null;
            int w = to != null ? to.width : Screen.width, h = to != null ? to.height : Screen.height;
            float scale = on != null ? on.scale : MeGUIScreen.Scale > 0 ? MeGUIScreen.Scale : to != null ? 1 : Screen.dpi > 0 && !Application.isEditor ? Mathf.Clamp(Mathf.Round(Screen.dpi / 96f * 4) / 4, 1, 4) : 1;
            Vector2 mouse = MeGUIInput.Mouse;
            _input.Send(scale, to == null ? new Vector2(mouse.x, h - mouse.y) : MeGUIScreen.Pointer != null ? MeGUIScreen.Pointer() ?? new Vector2(-10, -10) : on != null && MeGUISurface.Pointed == on ? on.Point() ?? new Vector2(-10, -10) : new Vector2(-10, -10), true, _screenKeys);
            MeGUIScreen.Size = new Vector2(w / scale, h / scale);
            Native.mg_frame_begin(w / scale, h / scale, scale, Time.unscaledDeltaTime);
            MeGUIScreen.OnTarget = to != null;
            try { MeGUIScreen.Call(); } finally { MeGUIScreen.OnTarget = false; }
            Native.mg_frame_end();
            _mouse = Native.mg_wants_mouse() != 0;
            _keyboard = Native.mg_wants_keyboard() != 0;
            _drawn = true;
        }
        private IEnumerator Present()
        {
            var wait = new WaitForEndOfFrame();
            for (;;)
            {
                yield return wait;
                if (!_drawn) continue;
                if (_to != null) { if (_renderer!.Render(null, false, Color.black)) _renderer.Present(_to); continue; }
                if (_screen == null || _screen.width != Screen.width || _screen.height != Screen.height)
                {
                    if (_screen != null) { _screen.Release(); Destroy(_screen); }
                    _screen = new RenderTexture(Screen.width, Screen.height, 0, RenderTextureFormat.ARGB32, RenderTextureReadWrite.Linear) { name = "MeGUI screen", hideFlags = HideFlags.HideAndDontSave };
                }
                ScreenCapture.CaptureScreenshotIntoRenderTexture(_screen);
                if (_renderer!.Render(_screen, SystemInfo.graphicsUVStartsAtTop, Color.clear)) _renderer.Present(null);
            }
        }
    }
}
