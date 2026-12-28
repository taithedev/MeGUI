#nullable enable
using UnityEngine;

namespace MeGUI
{
    /// <summary>A name over a head, with an icon and a bar: for players, enemies, shops and things to pick up. Use the prefab "3D name tag" and make it a child of what it belongs to.</summary>
    [AddComponentMenu("MeGUI/Game/Name tag")]
    public sealed class MeGUITag : MeGUIBehaviour
    {
        public string title = "Name";
        [Tooltip("A smaller line below. Empty: none.")] public string line = "";
        [MeGUIName(MeGUIList.Icons)] public string icon = "";
        public Color color = Color.white;
        [Header("Bar")] public bool bar;
        public Color barColor = new(.94f, .34f, .36f);
        public float value = 100, most = 100;
        [Tooltip("How dark it is behind the text."), Range(0, 1)] public float dark = .55f;

        /// <summary>For UnityEvents: how full the bar is.</summary>
        public void Set(float value) => this.value = Mathf.Clamp(value, 0, most);

        protected override void OnUI()
        {
            Vector2 view = MeGUIScreen.Size;
            bool more = line.Length > 0, some = icon.Length > 0;
            float high = 34 + (more ? 18 : 0) + (bar ? 16 : 0), fit = Mathf.Min(1, (view.y - 4) / high); // all of it always fits into the panel
            float text = Mathf.Max(Native.mg_text_width(title, 18, 1), more ? Native.mg_text_width(line, 12, 0) : 0), wide = text + (some ? 28 : 0) + 28;
            if (bar) wide = Mathf.Max(wide, 130);
            fit = Mathf.Min(fit, (view.x - 4) / wide);
            float w = wide * fit, h = high * fit, x = (view.x - w) / 2, y = view.y - h - 2; // it stands on the lower edge, above the head
            Native.mg_draw_rect(x, y, w, h, Mathf.Min(12 * fit, h / 2), (uint)Mathf.RoundToInt(dark * 255));
            float left = x + (w - (text + (some ? 28 : 0)) * fit) / 2, top = y + 6 * fit;
            if (some) { Native.mg_draw_icon(left, top + 1 * fit, 20 * fit, Ui.Rgba(color), icon); left += 28 * fit; }
            Native.mg_draw_text(left, top, 18 * fit, 1, Ui.Rgba(color), title); top += 24 * fit;
            if (more) { Native.mg_draw_text(left, top, 12 * fit, 0, 0xFFFFFFB0, line); top += 18 * fit; }
            if (!bar) return;
            float part = Ui.Animate("tag", most > 0 ? Mathf.Clamp01(value / most) : 0, .2f), bw = w - 24 * fit, bh = 7 * fit;
            Native.mg_draw_rect(x + 12 * fit, top + 2 * fit, bw, bh, bh / 2, 0xFFFFFF38);
            if (part > .001f) Native.mg_draw_rect(x + 12 * fit, top + 2 * fit, Mathf.Max(bh, bw * part), bh, bh / 2, Ui.Rgba(barColor));
        }
    }
}
