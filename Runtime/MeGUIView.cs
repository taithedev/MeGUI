// A form in the scene, and the functions that run when somebody uses it.
#nullable enable
using System;
using System.Collections.Generic;
using System.Reflection;
using UnityEngine;
using UnityEngine.Scripting;

namespace MeGUI
{
    /// <summary>
    /// This function runs when somebody clicks or changes the control. Any number of functions, also in different scripts, can have the same control.
    /// What it takes decides what it gets: <c>bool on</c>, <c>string text</c>, <c>float value</c>, <c>float low, float high</c>, <c>int index, string choice</c>,
    /// <c>Color color</c>, <c>int year, int month, int day</c>, <c>MeGUIView view</c>, or nothing.
    /// </summary>
    [AttributeUsage(AttributeTargets.Method, AllowMultiple = true)]
    public sealed class UIEventAttribute : PreserveAttribute
    {
        public string Control { get; }
        public UIEventAttribute(string control) => Control = control;
    }

    /// <summary>The form a script belongs to, by the name of its file. The editor finds the scripts of a form with it.</summary>
    [AttributeUsage(AttributeTargets.Class)]
    public sealed class UIFormAttribute : Attribute
    {
        public string Form { get; }
        public UIFormAttribute(string form) => Form = form;
    }

    /// <summary>Shows a form and calls the functions marked with <see cref="UIEventAttribute"/>, in this script and in every <see cref="MeGUIFunctions"/>.</summary>
    [AddComponentMenu("MeGUI/Form")]
    public class MeGUIView : MeGUIBehaviour
    {
        [Tooltip("The form made with the designer.")] public MeGUIForm? file;

        private sealed class Handler { public object Target = null!; public string Control = ""; public MethodInfo Method = null!; }
        private readonly List<Handler> _handlers = new();
        private readonly List<string> _events = new();
        private Form? _form;
        private bool _checked;

        /// <summary>The form, to read and change its controls.</summary>
        public Form Form => _form ??= Load();
        protected virtual Form Load() => file != null ? file.Open() : throw new InvalidOperationException($"Drag a .megui file onto \"File\" of {GetType().Name} on \"{name}\".");
        /// <summary>Called every frame before the form is drawn, for what changes all the time.</summary>
        protected virtual void OnFrame() { }

        /// <summary>Adds the functions of any object. <see cref="MeGUIFunctions"/> does it by itself.</summary>
        public void Add(object script)
        {
            if (script == null) throw new ArgumentNullException(nameof(script));
            if (_handlers.Exists(h => ReferenceEquals(h.Target, script))) return;
            for (Type? t = script.GetType(); t != null && t != typeof(MeGUIView) && t != typeof(MonoBehaviour) && t != typeof(object); t = t.BaseType)
                foreach (MethodInfo m in t.GetMethods(BindingFlags.Instance | BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.DeclaredOnly))
                    foreach (UIEventAttribute e in m.GetCustomAttributes(typeof(UIEventAttribute), false))
                        _handlers.Add(new Handler { Target = script, Control = e.Control, Method = m });
            _checked = false;
        }
        public void Remove(object script) => _handlers.RemoveAll(h => ReferenceEquals(h.Target, script));

        protected override void OnEnable() { Add(this); base.OnEnable(); }
        protected override void OnDisable() { base.OnDisable(); Remove(this); }

        protected override void OnUI()
        {
            Form form;
            try { form = Form; } catch (Exception e) { Debug.LogError("MeGUI: " + e.Message, this); enabled = false; return; } // once, not every frame
            if (!_checked) Check(form);
            OnFrame();
            form.Window();
            Send(form);
        }
        internal void Send(Form form)
        {
            _events.Clear();
            _events.AddRange(form.Events);
            foreach (string control in _events)
                foreach (Handler h in _handlers.ToArray()) // a function may add or remove scripts
                {
                    if (h.Control != control || (h.Target is UnityEngine.Object o && o == null)) continue;
                    try { h.Method.Invoke(h.Method.IsStatic ? null : h.Target, Arguments(form, control, h.Method)); }
                    catch (TargetInvocationException e) { Debug.LogException(e.InnerException ?? e, h.Target as UnityEngine.Object); } // the others still get it
                    catch (ArgumentException e) { Debug.LogError($"MeGUI: {h.Method.DeclaringType?.Name}.{h.Method.Name}: {e.Message}", h.Target as UnityEngine.Object); }
                }
        }
        private object[] Arguments(Form form, string control, MethodInfo method)
        {
            ParameterInfo[] want = method.GetParameters();
            var give = new object[want.Length];
            int part = 0;
            for (int i = 0; i < want.Length; i++)
            {
                Type t = want[i].ParameterType;
                give[i] = t == typeof(bool) ? form.On(control) : t == typeof(string) ? form.Text(control) : t == typeof(float) ? form.Number(control, part++) : t == typeof(int) ? Mathf.RoundToInt(form.Number(control, part++))
                    : t == typeof(Color) ? new Color(form.Number(control), form.Number(control, 1), form.Number(control, 2), form.Number(control, 3)) : t == typeof(Form) ? form : t.IsInstanceOfType(this) ? this
                    : throw new ArgumentException($"a function for a control cannot take a {t.Name}");
            }
            return give;
        }
        private void Check(Form form) // a control that was renamed would be silent
        {
            _checked = true;
            foreach (Handler h in _handlers)
                if (form.Gives(h.Control).Length == 0)
                    Debug.LogWarning($"MeGUI: {h.Method.DeclaringType?.Name}.{h.Method.Name} waits for \"{h.Control}\", but the form \"{form.Title}\" has no such control that people can use.", h.Target as UnityEngine.Object);
        }
    }

    /// <summary>A script with functions for a form. A form can have as many of them as you like, on any object.</summary>
    public abstract class MeGUIFunctions : MonoBehaviour
    {
        [Tooltip("Empty: the form on this object, on one above it, or the only one in the scene.")] public MeGUIView? view;
        /// <summary>The form, to read and change its controls.</summary>
        protected Form Form => view != null ? view.Form : throw new InvalidOperationException($"{GetType().Name} on \"{name}\" has no form. Drag an object with a MeGUIView onto \"View\".");

        /// <summary>If you override these two, call them with base.</summary>
        protected virtual void OnEnable()
        {
            if (view == null) view = GetComponentInParent<MeGUIView>();
            if (view == null)
            {
#if UNITY_2023_1_OR_NEWER
                view = FindAnyObjectByType<MeGUIView>();
#else
                view = FindObjectOfType<MeGUIView>();
#endif
            }
            if (view == null) Debug.LogError($"MeGUI: {GetType().Name} on \"{name}\" found no form. Drag an object with a MeGUIView onto \"View\".", this);
            else view.Add(this);
        }
        protected virtual void OnDisable() { if (view != null) view.Remove(this); }
    }
}
