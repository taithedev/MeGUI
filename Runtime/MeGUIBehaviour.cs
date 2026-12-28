#nullable enable
using UnityEngine;

namespace MeGUI
{
    /// <summary>Put your interface into <see cref="OnUI"/>. It is called once a frame, after every Update.</summary>
    public abstract class MeGUIBehaviour : MonoBehaviour
    {
        [Tooltip("The object in the world that shows it. Empty: the Surface or Panel on this object or on one above it, and without one the screen.")] public MeGUISurface? showOn;
        private MeGUISurface? _on;

        protected abstract void OnUI();
        /// <summary>If you override these two, call them with base.</summary>
        protected virtual void OnEnable()
        {
            _on = showOn != null ? showOn : GetComponentInParent<MeGUISurface>();
            if (_on != null) _on.OnUI += OnUI; else MeGUIScreen.OnUI += OnUI;
        }
        protected virtual void OnDisable()
        {
            if (_on is not null) _on.OnUI -= OnUI; else MeGUIScreen.OnUI -= OnUI;
            _on = null;
        }
    }
}
