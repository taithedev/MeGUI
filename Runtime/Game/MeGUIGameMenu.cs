#nullable enable
using System.Collections.Generic;
using System.Linq;
using UnityEngine;
using UnityEngine.Events;

namespace MeGUI
{
    /// <summary>
    /// A main menu, a pause menu with Escape, and settings that work and stay after the game was closed. How it looks is in its form:
    /// copy "Main menu.megui" into Assets, change it in MeGUI Creator and drag it onto File. A page or control you do not want can be deleted there.
    /// </summary>
    [AddComponentMenu("MeGUI/Game/Main menu")]
    public class MeGUIGameMenu : MeGUIView
    {
        [Tooltip("Written at the top of the main menu.")] public string title = "";
        [Tooltip("Loaded by Play. Empty: the menu closes and this scene goes on.")] public string scene = "";
        [Tooltip("Shown while the scene loads. Can be empty.")] public MeGUILoading? loading;
        [Tooltip("Start with the main menu. Off: only Escape opens the pause menu.")] public bool openAtStart = true;
        [Tooltip("Escape opens the pause menu.")] public bool escape = true;
        [MeGUIName(MeGUIList.Soundtracks)] public string menuMusic = "dream";
        [MeGUIName(MeGUIList.Soundtracks)] public string gameMusic = "";
        [Tooltip("Play was pressed.")] public UnityEvent played = new();
        [Tooltip("To the main menu was pressed.")] public UnityEvent left = new();

        /// <summary>How fast the mouse turns the camera, from the settings.</summary>
        public static float MouseSpeed { get; private set; } = 1;
        /// <summary>True while the menu is open. The game should not react then.</summary>
        public static bool Open { get; private set; }

        private bool _playing;
        private float _speed = 1;
        private List<Resolution> _sizes = new();

        protected override void OnEnable() { base.OnEnable(); if (openAtStart && !_playing) Show("menu"); }
        protected override void OnDisable() { base.OnDisable(); Hide(); }
        private void Start() { if (title.Length > 0) Form.Set("menu/title", title); Apply(); }

        protected override void OnUI()
        {
            if (escape && Ui.Shortcut(KeyCode.Escape))
            {
                if (!Open) { if (Time.timeScale > 0) Show("pause"); } // something else has stopped the game, such as an inventory
                else if (Form.Page == "pause") Hide();
                else if (Form.Page != "menu") Form.Back();
            }
            if (Open) base.OnUI();
        }
        public void Show(string page) { if (!Open) _speed = Time.timeScale > 0 ? Time.timeScale : 1; Open = true; Time.timeScale = 0; Form.Go(page); Music(); }
        public void Hide() { if (!Open) return; Open = false; Time.timeScale = _speed; Music(); }
        private void Music()
        {
            string want = Open && !_playing ? menuMusic : gameMusic;
            if ((menuMusic.Length > 0 || gameMusic.Length > 0) && MeGUIContext.Owner != null) Ui.Soundtrack(want, PlayerPrefs.GetFloat("menu.music", 40) / 100);
        }

        [UIEvent("menu/play")] private void Play()
        {
            _playing = true; Hide(); played.Invoke();
            if (scene.Length == 0) return;
            if (loading != null) loading.Load(scene); else UnityEngine.SceneManagement.SceneManager.LoadScene(scene);
        }
        [UIEvent("pause/resume")] private void Resume() => Hide();
        [UIEvent("pause/leave")] private void Leave() { _playing = false; Show("menu"); left.Invoke(); }
        [UIEvent("menu/quit")] private void Quit()
        {
#if UNITY_EDITOR
            UnityEditor.EditorApplication.isPlaying = false;
#else
            Application.Quit();
#endif
        }

        [UIPage("settings")] private void Fill()
        {
            _sizes = Screen.resolutions.GroupBy(r => (r.width, r.height)).Select(g => g.Last()).Reverse().ToList();
            Form.Items("settings/resolution", _sizes.Select(r => $"{r.width} x {r.height}"));
            Form.Set("settings/resolution", Mathf.Max(0, _sizes.FindIndex(r => r.width == Screen.width && r.height == Screen.height)));
            Form.Items("settings/quality", QualitySettings.names);
            Form.Set("settings/quality", QualitySettings.GetQualityLevel());
            Form.Set("settings/volume", PlayerPrefs.GetFloat("menu.volume", 80));
            Form.Set("settings/music", PlayerPrefs.GetFloat("menu.music", 40));
            Form.Set("settings/mouse", PlayerPrefs.GetFloat("menu.mouse", 1));
            Form.Set("settings/full", Screen.fullScreen);
            Form.Set("settings/vsync", QualitySettings.vSyncCount > 0);
        }
        [UIEvent("settings/volume")] private void Volume(float value) => Keep("menu.volume", value);
        [UIEvent("settings/music")] private void MusicVolume(float value) => Keep("menu.music", value);
        [UIEvent("settings/mouse")] private void Mouse(float value) => Keep("menu.mouse", value);
        [UIEvent("settings/quality")] private void Quality(float index) => Keep("menu.quality", index);
        [UIEvent("settings/vsync")] private void VSync(bool on) => Keep("menu.vsync", on ? 1 : 0);
        [UIEvent("settings/full")] private void Full(bool on) => Screen.fullScreen = on;
        [UIEvent("settings/resolution")] private void Size(int index) { if (index >= 0 && index < _sizes.Count) Screen.SetResolution(_sizes[index].width, _sizes[index].height, Screen.fullScreen); }
        [UIEvent("settings/reset")] private void AsItWas()
        {
            foreach (string key in new[] { "menu.volume", "menu.music", "menu.mouse", "menu.quality", "menu.vsync" }) PlayerPrefs.DeleteKey(key);
            Apply();
            Fill();
        }
        private void Keep(string key, float value) { PlayerPrefs.SetFloat(key, value); Apply(); }
        private void Apply()
        {
            AudioListener.volume = PlayerPrefs.GetFloat("menu.volume", 80) / 100;
            if (MeGUIContext.Owner != null) Native.mg_sound_volume(AudioListener.volume);
            MouseSpeed = PlayerPrefs.GetFloat("menu.mouse", 1);
            if (PlayerPrefs.HasKey("menu.quality")) QualitySettings.SetQualityLevel((int)PlayerPrefs.GetFloat("menu.quality"));
            if (PlayerPrefs.HasKey("menu.vsync")) QualitySettings.vSyncCount = (int)PlayerPrefs.GetFloat("menu.vsync");
            Music();
        }
        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.SubsystemRegistration)] private static void Forget() { Open = false; MouseSpeed = 1; }
    }
}
