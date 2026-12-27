using System.Collections.Generic;
using System.Linq;
using MeGUI;
using UnityEngine;

/// <summary>
/// A main menu, a pause menu with Escape, and settings that work and stay after the game was closed.
/// Put it on an object, drag "Game menu.megui" onto File, and press Play. How it looks is in the form: double-click it.
/// </summary>
[UIForm("Game menu")]
public class GameMenu : MeGUIView
{
    [Tooltip("Music of the menu. The built-in ones are in Ui.Soundtracks.")] public string menuMusic = "dream";
    [Tooltip("Music while you play.")] public string gameMusic = "adventure";

    /// <summary>How fast the mouse turns the camera, from the settings.</summary>
    public static float MouseSpeed { get; private set; } = 1;
    /// <summary>True while the menu is open. The game should not react then.</summary>
    public static bool Open { get; private set; }

    bool _playing;
    List<Resolution> _sizes = new List<Resolution>();

    protected override void OnEnable() { base.OnEnable(); Show("menu"); }
    protected override void OnDisable() { base.OnDisable(); Time.timeScale = 1; Open = false; }

    protected override void OnUI()
    {
        if (Ui.Shortcut(KeyCode.Escape))
        {
            if (!Open) Show("pause");
            else if (Form.Page == "pause") Hide();
            else if (Form.Page != "menu") Form.Back();
        }
        if (Open) base.OnUI();
    }

    void Show(string page) { Open = true; Time.timeScale = 0; Form.Go(page); Music(); }
    void Hide() { Open = false; Time.timeScale = 1; Music(); }
    void Music() => Ui.Soundtrack(Open && !_playing ? menuMusic : gameMusic, PlayerPrefs.GetFloat("menu.music", 40) / 100);

    [UIEvent("menu/play")] void Play() { _playing = true; Hide(); }       // load your scene here
    [UIEvent("pause/resume")] void Resume() => Hide();
    [UIEvent("pause/leave")] void Leave() { _playing = false; Show("menu"); }
    [UIEvent("menu/quit")] void Quit()
    {
#if UNITY_EDITOR
        UnityEditor.EditorApplication.isPlaying = false;
#else
        Application.Quit();
#endif
    }

    // ---- settings ----

    void Start() => Apply();

    [UIPage("settings")] void Fill()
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
    [UIEvent("settings/volume")] void Volume(float value) => Keep("menu.volume", value);
    [UIEvent("settings/music")] void MusicVolume(float value) => Keep("menu.music", value);
    [UIEvent("settings/mouse")] void Mouse(float value) => Keep("menu.mouse", value);
    [UIEvent("settings/quality")] void Quality(int index, string choice) { QualitySettings.SetQualityLevel(index); Keep("menu.quality", index); }
    [UIEvent("settings/vsync")] void VSync(bool on) => Keep("menu.vsync", on ? 1 : 0);
    [UIEvent("settings/full")] void Full(bool on) => Screen.fullScreen = on;
    [UIEvent("settings/resolution")] void Size(int index, string choice) => Screen.SetResolution(_sizes[index].width, _sizes[index].height, Screen.fullScreen);
    [UIEvent("settings/reset")] void Reset_()
    {
        foreach (string key in new[] { "menu.volume", "menu.music", "menu.mouse", "menu.quality", "menu.vsync" }) PlayerPrefs.DeleteKey(key);
        Apply();
        Fill();
    }

    void Keep(string key, float value) { PlayerPrefs.SetFloat(key, value); Apply(); }
    void Apply()
    {
        AudioListener.volume = PlayerPrefs.GetFloat("menu.volume", 80) / 100;
        Ui.UiSounds(AudioListener.volume * .5f);
        MouseSpeed = PlayerPrefs.GetFloat("menu.mouse", 1);
        if (PlayerPrefs.HasKey("menu.quality")) QualitySettings.SetQualityLevel((int)PlayerPrefs.GetFloat("menu.quality"));
        if (PlayerPrefs.HasKey("menu.vsync")) QualitySettings.vSyncCount = (int)PlayerPrefs.GetFloat("menu.vsync");
        Music();
    }
}
