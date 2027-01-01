// Elements without a form and without a window: only the button is seen, and the game around it.
#nullable enable
using System;
using UnityEngine;
using UnityEngine.Events;

namespace MeGUI
{
    public static unsafe partial class Ui
    {
        private const float Edge = 8; // room for the shadow and the focus ring, which would be cut off

        /// <summary>A place for elements without a form or window: nothing is drawn behind them, and the game gets every click beside it.</summary>
        /// <param name="id">A name of its own for each place.</param>
        /// <param name="x">From the left edge.</param><param name="y">From the top edge.</param>
        /// <param name="height">Room for what is in it. What is lower is not seen.</param>
        /// <example><code>using (Ui.Free("shop", 20, 20, 160)) if (Ui.Button("Shop")) Open();</code></example>
        public static Scope Free(string id, float x, float y, float width, float height = 44)
        {
            // The library places a window only once, so another place is another window.
            int left = Mathf.RoundToInt(x), top = Mathf.RoundToInt(y), w = Mathf.Max(1, Mathf.RoundToInt(width)), h = Mathf.Max(1, Mathf.RoundToInt(height));
            Native.mg_style_color((int)MeGUI.ThemeColor.Window, 0); Native.mg_style_color((int)MeGUI.ThemeColor.Border, 0);
            Native.mg_style_metric((int)Metric.Glass, 0); Native.mg_style_metric((int)Metric.Liquid, 0); Native.mg_style_metric((int)Metric.Padding, Edge);
            WindowPosition(left - Edge, top - Edge);
            Scope scope = Window($"{id}##free {left} {top} {w} {h}", w + 2 * Edge, h + 2 * Edge, WindowFlags.NoMove | WindowFlags.NoResize | WindowFlags.NoShadow | WindowFlags.NoControls);
            Native.mg_style_pop(5);
            return scope;
        }
        /// <summary>The same at an edge, a corner or the middle of the screen. <paramref name="offset"/> goes inwards from there; in the middle it goes right and down.</summary>
        public static Scope Free(string id, TextAnchor at, Vector2 offset, float width, float height = 44)
        {
            Vector2 all = MeGUIScreen.Size;
            int column = (int)at % 3, row = (int)at / 3;
            return Free(id, column == 0 ? offset.x : column == 1 ? (all.x - width) / 2 + offset.x : all.x - width - offset.x, row == 0 ? offset.y : row == 1 ? (all.y - height) / 2 + offset.y : all.y - height - offset.y, width, height);
        }
    }

    /// <summary>One element on the screen, or on a Surface, set up in the Inspector. It needs no form and no script.</summary>
    [AddComponentMenu("MeGUI/Element")]
    public sealed class MeGUIElement : MeGUIBehaviour
    {
        public enum Kind { Button, Switch, Slider, TextBox, Text }
        public Kind kind;
        public string text = "Button";
        [MeGUIName(MeGUIList.Icons), Tooltip("Only for a button.")] public string icon = "";
        [Tooltip("Only for a button.")] public ButtonStyle style = ButtonStyle.Accent;

        [Header("Place")] public TextAnchor anchor = TextAnchor.MiddleCenter;
        [Tooltip("Inwards from the edge or corner. In the middle: right and down.")] public Vector2 offset;
        [Min(1)] public float width = 200;
        [Min(0), Tooltip("0 is automatic. More for a theme with very high controls.")] public float height;

        [Header("Value")] public bool on;
        public float value = .5f, least, most = 1;
        [Tooltip("What is in the text box.")] public string written = "";

        [Header("When it is used")] public UnityEvent clicked = new();
        public MeGUIEvents.Switch switched = new();
        public MeGUIEvents.Number moved = new();
        public MeGUIEvents.Words typed = new();

        private static int _count;
        private readonly string _id = "element " + ++_count;
        private float Height => height > 0 ? height : kind switch { Kind.Slider => 44, Kind.TextBox => 58, Kind.Text => 24, _ => 36 };

        protected override void OnUI()
        {
            bool click = false, turn = false, move = false, type = false;
            using (Ui.Free(_id, anchor, offset, width, Height))
                switch (kind)
                {
                    case Kind.Button: click = Ui.Button(text, style, icon); break;
                    case Kind.Switch: turn = Ui.Toggle(text, ref on); break;
                    case Kind.Slider: move = Ui.Slider(text, ref value, least, most); break;
                    case Kind.TextBox: type = Ui.Input(text, ref written); break;
                    default: Ui.Text(text); break;
                }
            if (click) clicked.Invoke();
            if (turn) switched.Invoke(on);
            if (move) moved.Invoke(value);
            if (type) typed.Invoke(written);
        }
    }
}
