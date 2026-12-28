#nullable enable
using UnityEngine;

namespace MeGUI
{
    /// <summary>The look and sound of everything in the scene, without a line of code: theme, background, sounds and music.</summary>
    [AddComponentMenu("MeGUI/Look"), DefaultExecutionOrder(-1000)] // before all others, so that they already have the look in their first frame
    public sealed class MeGUILook : MeGUIBehaviour
    {
        [Tooltip("A theme asset. Empty: the built-in theme with the name below.")] public MeGUITheme? theme;
        [MeGUIName(MeGUIList.Themes), Tooltip("One of the built-in themes.")] public string builtInTheme = "";
        [MeGUIName(MeGUIList.Backgrounds), Tooltip("It moves behind the windows. Empty: the game stays visible.")] public string background = "";
        [Tooltip("Size of everything. 0 is automatic."), Range(0, 3)] public float scale;
        [Header("Sound")]
        [Range(0, 1), Tooltip("How loud the controls are. 0 is silent.")] public float controls = .5f;
        [MeGUIName(MeGUIList.SoundPacks)] public string soundPack = "usual";
        [MeGUIName(MeGUIList.Soundtracks), Tooltip("Music without a file.")] public string music = "";
        [Range(0, 1)] public float musicVolume = .4f;

        private (MeGUITheme?, int, string, float, string, string, float, float)? _now;
        protected override void OnEnable() { _now = null; base.OnEnable(); }
        protected override void OnDisable() { base.OnDisable(); if (music.Length > 0 && MeGUIContext.Owner != null) Ui.Soundtrack("", 0); }
        protected override void OnUI()
        {
            var want = (theme, theme != null ? theme.Version : 0, builtInTheme, controls, soundPack, music, musicVolume, scale);
            if (!want.Equals(_now)) // only when something was changed
            {
                _now = want;
                if (theme != null) { if (!theme.Use()) Debug.LogWarning($"MeGUI: the theme \"{theme.name}\" is empty. Choose what it starts from in the Inspector.", theme); }
                else if (builtInTheme.Length > 0 && !Ui.Theme(builtInTheme)) Debug.LogWarning($"MeGUI: there is no theme \"{builtInTheme}\".", this);
                Ui.UiSounds(controls);
                if (soundPack.Length > 0) Ui.SoundPack(soundPack);
                Ui.Soundtrack(music, musicVolume);
                if (scale > 0) { if (MeGUISurface.Current is { } on) on.scale = Mathf.Max(.5f, scale); else MeGUIScreen.Scale = Mathf.Max(.5f, scale); }
            }
            if (background.Length > 0) Ui.Background(background);
        }
    }

    public enum MeGUIList { Themes, Backgrounds, SoundPacks, Soundtracks, Icons, Sounds }
    /// <summary>The Inspector offers the names that MeGUI knows for this text.</summary>
    public sealed class MeGUINameAttribute : PropertyAttribute
    {
        public MeGUIList List { get; }
        public MeGUINameAttribute(MeGUIList list) => List = list;
    }
}
