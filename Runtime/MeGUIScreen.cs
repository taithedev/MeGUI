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

        /// <summary>Everything is drawn onto this texture instead of the screen. <see cref="MeGUISurface"/> does it for an object in the scene.</summary>
        public static RenderTexture? Target { get; set; }
        /// <summary>Where the pointer is on <see cref="Target"/>, in its pixels from the top left. null = beside it.</summary>
        public static Func<Vector2?>? Pointer { get; set; }

        /// <summary>How big the page is, in the units of MeGUI. For what you place yourself.</summary>
        public static Vector2 Size { get; internal set; } = new(1280, 720);

        internal static bool Wanted => Visible && _ui != null;
        internal static void Call()
        {
            foreach (Delegate d in _ui!.GetInvocationList())
                try { ((Action)d)(); } catch (Exception e) { Debug.LogException(e, d.Target as UnityEngine.Object); }
        }
        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.SubsystemRegistration)]
        private static void Reset() { _ui = null; Target = null; Pointer = null; Scale = 0; Visible = true; WantsMouse = WantsKeyboard = false; } // for play mode without a reload of the scripts
    }

    [DefaultExecutionOrder(32000), AddComponentMenu("")]
    internal sealed class MeGUIHost : MonoBehaviour
    {
        private static MeGUIHost? _host;
        private MeGUIRenderer? _renderer;
        private RenderTexture? _screen;
        private readonly MeGUIInput _input = new();
        private bool _drawn;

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
            _renderer = new MeGUIRenderer();
            StartCoroutine(Present());
        }
        private void OnDestroy()
        {
            _renderer?.Dispose();
            if (_screen != null) { _screen.Release(); Destroy(_screen); }
            MeGUIContext.Release(this);
            if (_host == this) _host = null;
        }
        private void OnGUI() => _input.OnGUI(Event.current);
        private void OnApplicationFocus(bool focus) { if (!focus) _input.Lost(); }

        private void LateUpdate()
        {
            _drawn = false;
            if (!MeGUIScreen.Wanted) { MeGUIScreen.WantsMouse = MeGUIScreen.WantsKeyboard = false; _input.Lost(); return; }
            RenderTexture? to = MeGUIScreen.Target;
            int w = to != null ? to.width : Screen.width, h = to != null ? to.height : Screen.height;
            float scale = MeGUIScreen.Scale > 0 ? MeGUIScreen.Scale : to != null ? 1 : Screen.dpi > 0 && !Application.isEditor ? Mathf.Clamp(Mathf.Round(Screen.dpi / 96f * 4) / 4, 1, 4) : 1;
            Vector2 mouse = MeGUIInput.Mouse;
            _input.Send(scale, to == null ? new Vector2(mouse.x, h - mouse.y) : MeGUIScreen.Pointer?.Invoke() ?? new Vector2(-10, -10));
            MeGUIScreen.Size = new Vector2(w / scale, h / scale);
            Native.mg_frame_begin(w / scale, h / scale, scale, Time.unscaledDeltaTime);
            MeGUIScreen.Call();
            Native.mg_frame_end();
            MeGUIScreen.WantsMouse = Native.mg_wants_mouse() != 0;
            MeGUIScreen.WantsKeyboard = Native.mg_wants_keyboard() != 0;
            _drawn = true;
        }
        private IEnumerator Present()
        {
            var wait = new WaitForEndOfFrame();
            for (;;)
            {
                yield return wait;
                if (!_drawn) continue;
                if (MeGUIScreen.Target != null) { if (_renderer!.Render(null, false, Color.black)) _renderer.Present(MeGUIScreen.Target); continue; }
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
