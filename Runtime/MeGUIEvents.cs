#nullable enable
using System;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Events;

namespace MeGUI
{
    /// <summary>What the controls of a form do, chosen in the Inspector like on a Button of Unity. No script is needed.</summary>
    [AddComponentMenu("MeGUI/Form Events"), RequireComponent(typeof(MeGUIView))]
    public sealed class MeGUIEvents : MonoBehaviour
    {
        [Serializable] public sealed class Number : UnityEvent<float> { }
        [Serializable] public sealed class Switch : UnityEvent<bool> { }
        [Serializable] public sealed class Words : UnityEvent<string> { }
        [Serializable] public sealed class Entry
        {
            [Tooltip("The name of the control in MeGUI Creator. With pages: \"menu/play\", or \"play\" for any page.")] public string control = "";
            [Tooltip("Somebody clicked or changed it.")] public UnityEvent used = new();
            [Tooltip("The same, with its number: sliders, lists.")] public Number number = new();
            [Tooltip("The same, with on or off: switches.")] public Switch on = new();
            [Tooltip("The same, with its text.")] public Words text = new();
        }
        public List<Entry> entries = new();

        private MeGUIView? _view;
        private void OnEnable() { _view = GetComponent<MeGUIView>(); _view.Used += Run; }
        private void OnDisable() { if (_view != null) _view.Used -= Run; }
        private void Run(Form form, string control)
        {
            foreach (Entry e in entries.ToArray())
                if (MeGUIView.Means(e.control, control)) { e.used.Invoke(); e.number.Invoke(form.Number(control)); e.on.Invoke(form.On(control)); e.text.Invoke(form.Text(control)); }
        }
    }
}
