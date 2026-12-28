#nullable enable
using System;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Events;

namespace MeGUI
{
    /// <summary>A bag with items that opens with a key. The items are assets: Create > MeGUI > Item.</summary>
    [AddComponentMenu("MeGUI/Game/Inventory")]
    public sealed class MeGUIInventory : MeGUIBehaviour
    {
        [Serializable] public sealed class Place { public MeGUIItem? item; public int count; }
        [Serializable] public sealed class ItemEvent : UnityEvent<MeGUIItem> { }
        public string title = "Bag";
        public KeyCode key = KeyCode.I;
        [Min(1)] public int places = 24;
        [Range(2, 10)] public int columns = 6;
        [Tooltip("What is in it at the start.")] public List<Place> items = new();
        [Tooltip("The game stands still while it is open.")] public bool pause = true;
        [Tooltip("Somebody used an item.")] public ItemEvent used = new();

        public bool Open { get; private set; }
        /// <summary>Something was added, removed or used.</summary>
        public event Action? Changed;
        private int _selected;
        private float _speed = 1;

        /// <summary>Puts items into the bag. Returns how many did not fit.</summary>
        public int Add(MeGUIItem item, int count = 1)
        {
            if (item == null) throw new ArgumentNullException(nameof(item));
            int before = count, most = Mathf.Max(1, item.stack);
            foreach (Place p in items) if (p.item == item && count > 0) { int n = Mathf.Clamp(most - p.count, 0, count); p.count += n; count -= n; }
            for (int i = 0; i < places && count > 0; i++)
            {
                if (i >= items.Count) items.Add(new Place());
                if (items[i].item != null) continue;
                items[i].item = item; items[i].count = Mathf.Min(most, count); count -= items[i].count;
            }
            if (count != before) Changed?.Invoke();
            return count;
        }
        public int Count(MeGUIItem item) { int n = 0; foreach (Place p in items) if (p.item == item) n += p.count; return n; }
        /// <summary>Takes items out. False when there are not enough, and then none is taken.</summary>
        public bool Remove(MeGUIItem item, int count = 1)
        {
            if (count < 1 || Count(item) < count) return false;
            for (int i = items.Count - 1; i >= 0 && count > 0; i--) if (items[i].item == item) { int n = Mathf.Min(items[i].count, count); items[i].count -= n; count -= n; if (items[i].count == 0) items[i].item = null; }
            Changed?.Invoke();
            return true;
        }
        public void Give(MeGUIItem item) => Add(item); // for UnityEvents
        public void Show(bool open)
        {
            if (Open == open) return;
            Open = open;
            if (!pause) return;
            if (open) { _speed = Time.timeScale; Time.timeScale = 0; } else Time.timeScale = _speed;
        }
        protected override void OnDisable() { Show(false); base.OnDisable(); }

        protected override void OnUI()
        {
            if (!MeGUIScreen.WantsKeyboard && key != KeyCode.None && Ui.Shortcut(key)) Show(!Open);
            else if (Open && Ui.Shortcut(KeyCode.Escape)) Show(false);
            if (!Open) return;
            var icons = new string[places]; var counts = new int[places]; // empty places too
            for (int i = 0; i < places; i++) { Place? p = i < items.Count ? items[i] : null; icons[i] = p?.item != null ? p.item.icon : ""; counts[i] = p?.item != null ? p.count : 0; }
            int rows = (places + columns - 1) / columns;
            using (Ui.Window(title + "##inventory", 70 * columns + 22, Mathf.Min(MeGUIScreen.Size.y - 40, 70 * rows + 215), WindowFlags.NoControls | WindowFlags.NoResize))
            {
                using (Ui.Header()) { Ui.Title(title, $"{items.FindAll(p => p.item != null).Count} of {places}"); Ui.HeaderRight(); if (Ui.IconButton("close", "x", "Close")) Show(false); }
                using (Ui.Content())
                {
                    _selected = Mathf.Clamp(_selected, 0, places - 1);
                    Ui.Slots("", icons, ref _selected, columns, counts);
                    Place? now = _selected < items.Count ? items[_selected] : null;
                    if (now?.item == null) { Ui.Muted("Choose something."); return; }
                    MeGUIItem item = now.item;
                    using (Ui.Card(item.Title, item.icon))
                    {
                        if (item.about.Length > 0) Ui.Text(item.about);
                        if (item.use.Length > 0 && Ui.Button(item.use, ButtonStyle.Accent))
                        {
                            if (item.usedUp && --now.count <= 0) { now.item = null; now.count = 0; }
                            used.Invoke(item);
                            Changed?.Invoke();
                        }
                    }
                }
            }
        }
    }
}
