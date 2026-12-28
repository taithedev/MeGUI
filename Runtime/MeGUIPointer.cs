#nullable enable
using System.Collections.Generic;
using UnityEngine;
#if MEGUI_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif

namespace MeGUI
{
    /// <summary>
    /// A laser or a finger that uses interfaces in the world, for VR and for hands. Put it on the hand: it points along the blue arrow.
    /// While one points at a surface, it is used there instead of the mouse.
    /// </summary>
    [AddComponentMenu("MeGUI/Pointer")]
    public sealed class MeGUIPointer : MonoBehaviour
    {
        [Tooltip("In meters.")] public float reach = 10;
        [Tooltip("In meters. Above 0 it is a fingertip: it presses what it is this close to."), Min(0)] public float touch;
        [Tooltip("Optional: it is drawn from the hand to what it points at, and hidden when there is nothing.")] public LineRenderer? line;
#if MEGUI_INPUT_SYSTEM
        [Tooltip("The button that presses, such as the trigger.")] public InputActionProperty press;
#endif
        /// <summary>Set it from your own script when the button goes down and up.</summary>
        public bool Pressed { get; set; }
        /// <summary>Scrolls for one frame. 1 is one step of a mouse wheel.</summary>
        public Vector2 Scroll { get; set; }
        /// <summary>What it points at now, or null.</summary>
        public MeGUISurface? On { get; internal set; }

        internal static readonly List<MeGUIPointer> All = new();
        internal bool Was; // it was pressed in the last frame
        internal const float Behind = .1f; // a fingertip may be a little inside of the panel
        internal Ray Ray => touch > 0 ? new Ray(transform.position - transform.forward * Behind, transform.forward) : new Ray(transform.position, transform.forward);
        internal bool Down(float distance)
        {
            if (touch > 0) return distance <= Behind + touch;
#if MEGUI_INPUT_SYSTEM
            if (press.action != null && press.action.IsPressed()) return true;
#endif
            return Pressed;
        }
        internal void Show(MeGUISurface? on, float distance)
        {
            On = on;
            if (line == null) return;
            line.enabled = on != null;
            if (on == null) return;
            line.useWorldSpace = true; line.positionCount = 2;
            line.SetPosition(0, transform.position); line.SetPosition(1, Ray.GetPoint(distance));
        }

        private void OnEnable()
        {
            All.Add(this);
#if MEGUI_INPUT_SYSTEM
            if (press.reference == null) press.action?.Enable(); // one of an asset is switched on by whoever owns it
#endif
        }
        private void OnDisable() { All.Remove(this); Show(null, 0); }
        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.SubsystemRegistration)] private static void Restart() => All.Clear();
    }
}
