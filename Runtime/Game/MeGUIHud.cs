#nullable enable
using System;
using System.Collections.Generic;
using UnityEngine;

namespace MeGUI
{
    /// <summary>What a player sees all the time: bars, points, a goal, a row of items and a crosshair. It lets every click through to the game.</summary>
    [AddComponentMenu("MeGUI/Game/HUD")]
    public sealed class MeGUIHud : MeGUIBehaviour
    {
        [Serializable] public sealed class Bar
        {
            public string name = "Health";
            [MeGUIName(MeGUIList.Icons)] public string icon = "heart";
            public Color color = new(.94f, .34f, .36f);
            public float value = 100, most = 100;
        }
        [Serializable] public sealed class Slot
        {
            [MeGUIName(MeGUIList.Icons), Tooltip("Empty: nothing in it.")] public string icon = "";
            [Tooltip("1 and less shows no number.")] public int count;
        }
        public List<Bar> bars = new() { new Bar(), new Bar { name = "Energy", icon = "zap", color = new Color(.25f, .62f, 1) } };
        [Header("Top right")] public string pointsName = "Points";
        public int points;
        [Tooltip("What to do now. Empty shows nothing.")] public string goal = "";
        [Header("Row of items, chosen with 1 to 9")] public List<Slot> slots = new();
        public int selected;
        [Header("More")] public bool crosshair;
        [Range(.5f, 3)] public float size = 1;
        [Tooltip("Hidden while the game is paused with Time.timeScale = 0.")] public bool hideWhenPaused = true;

        /// <summary>Another item was chosen with the keys.</summary>
        public event Action<int>? Selected;

        public Bar? Find(string name) => bars.Find(b => b.name == name);
        /// <summary>Changes a bar, for example <c>hud.Set("Health", 40)</c>.</summary>
        public void Set(string name, float value) { Bar? b = Find(name); if (b != null) b.value = Mathf.Clamp(value, 0, b.most); else Debug.LogWarning($"MeGUI: the HUD has no bar \"{name}\".", this); }
        // For UnityEvents
        public void SetHealth(float value) => Set("Health", value);
        public void AddPoints(int more) => points += more;
        public void SetGoal(string text) => goal = text;

        protected override void OnUI()
        {
            if (hideWhenPaused && Time.timeScale == 0) return;
            Vector2 view = MeGUIScreen.Size;
            float s = size, edge = 24 * s;
            for (int i = 0; i < bars.Count; i++)
            {
                Bar b = bars[i];
                float part = b.most > 0 ? Mathf.Clamp01(b.value / b.most) : 0, x = edge, y = view.y - edge - (bars.Count - i) * 30 * s, w = 240 * s, h = 20 * s;
                string id = "hud bar " + i;
                float now = Ui.Animate(id, part, .18f), lost = Mathf.Max(now, Ui.Animate(id + " lost", part, .9f)); // what was lost stays for a moment
                uint color = Ui.Rgba(b.color);
                Native.mg_draw_rect(x, y, w, h, h / 2, 0x00000090);
                if (lost > .001f) Native.mg_draw_rect(x, y, Mathf.Max(h, w * lost), h, h / 2, 0xFFFFFF60);
                if (now > .001f) Native.mg_draw_rect(x, y, Mathf.Max(h, w * now), h, h / 2, color);
                if (b.icon.Length > 0) Native.mg_draw_icon(x + 5 * s, y + 3 * s, 14 * s, 0xFFFFFFFF, b.icon);
                string text = Mathf.CeilToInt(b.value).ToString();
                Native.mg_draw_text(x + w - Native.mg_text_width(text, 12 * s, 1) - 9 * s, y + 3 * s, 12 * s, 1, 0xFFFFFFFF, text);
            }
            float top = edge;
            if (pointsName.Length > 0)
            {
                string number = Mathf.RoundToInt(Ui.Animate("hud points", points, .4f)).ToString("N0");
                Right(view.x - edge, top, 12 * s, false, 0xFFFFFFB0, pointsName); Right(view.x - edge, top + 16 * s, 26 * s, true, 0xFFFFFFFF, number);
                top += 60 * s;
            }
            if (goal.Length > 0)
            {
                float w = Native.mg_text_width(goal, 14 * s, 1) + 44 * s;
                Native.mg_draw_rect(view.x - edge - w, top, w, 34 * s, 10 * s, 0x00000090);
                Native.mg_draw_icon(view.x - edge - w + 10 * s, top + 9 * s, 16 * s, Ui.ThemeColor(ThemeColor.Accent), "target");
                Native.mg_draw_text(view.x - edge - w + 34 * s, top + 9 * s, 14 * s, 1, 0xFFFFFFFF, goal);
            }
            if (slots.Count > 0)
            {
                float cell = 54 * s, gap = 8 * s, x = (view.x - slots.Count * cell - (slots.Count - 1) * gap) / 2, y = view.y - edge - cell;
                for (int i = 0; i < slots.Count; i++, x += cell + gap)
                {
                    if (i < 9 && !MeGUIScreen.WantsKeyboard && Ui.Shortcut(KeyCode.Alpha1 + i) && selected != i) { selected = i; Selected?.Invoke(i); }
                    bool on = i == selected;
                    if (on) Native.mg_draw_rect(x - 2 * s, y - 2 * s, cell + 4 * s, cell + 4 * s, 13 * s, Ui.ThemeColor(ThemeColor.Accent));
                    Native.mg_draw_rect(x, y, cell, cell, 11 * s, on ? 0x10141CFFu : 0x00000090u);
                    if (i < 9) Native.mg_draw_text(x + 6 * s, y + 4 * s, 10 * s, 0, 0xFFFFFF80, (i + 1).ToString());
                    if (slots[i].icon.Length > 0) Native.mg_draw_icon(x + 14 * s, y + 14 * s, 26 * s, 0xFFFFFFFF, slots[i].icon);
                    if (slots[i].count > 1) Right(x + cell - 6 * s, y + cell - 17 * s, 11 * s, true, 0xFFFFFFFF, slots[i].count.ToString());
                }
            }
            if (crosshair)
            {
                float x = view.x / 2, y = view.y / 2;
                Native.mg_draw_circle(x, y, 3.2f * s, 0x00000080); Native.mg_draw_circle(x, y, 2.2f * s, 0xFFFFFFE0);
            }
        }
        private static void Right(float x, float y, float size, bool bold, uint color, string text) => Native.mg_draw_text(x - Native.mg_text_width(text, size, bold ? 1 : 0), y, size, bold ? 1 : 0, color, text);
    }
}
