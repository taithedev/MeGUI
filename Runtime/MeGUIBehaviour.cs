using UnityEngine;

namespace MeGUI
{
    /// <summary>Put your interface into <see cref="OnUI"/>. It is called once a frame, after every Update.</summary>
    public abstract class MeGUIBehaviour : MonoBehaviour
    {
        protected abstract void OnUI();
        /// <summary>If you override these two, call them with base.</summary>
        protected virtual void OnEnable() => MeGUIScreen.OnUI += OnUI;
        protected virtual void OnDisable() => MeGUIScreen.OnUI -= OnUI;
    }
}
