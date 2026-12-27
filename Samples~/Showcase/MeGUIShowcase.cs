using System.Collections.Generic;
using MeGUI;
using UnityEngine;

/// <summary>Put this on any object and press Play. F1 shows and hides it.</summary>
public class MeGUIShowcase : MeGUIBehaviour
{
    [Tooltip("Optional: a form made with MeGUI Creator, such as \"Sign in\".")]
    public MeGUIForm form;

    enum Page { Controls, Data, Form, Look }
    enum Quality { Low, Medium, High }

    Page _page;
    Quality _quality = Quality.High;
    bool _open = true, _shadows = true, _music = true;
    float _volume = .7f, _speed = 1;
    int _theme;
    string _name = "Avery";
    Color _color = new Color(.35f, .6f, 1);
    readonly List<float> _frames = new List<float>();
    Form _form;

    void Start() { if (form != null) _form = form.Open(); }

    void Update()
    {
        _frames.Add(Time.unscaledDeltaTime * 1000);
        if (_frames.Count > 120) _frames.RemoveAt(0);
        if (!MeGUIScreen.WantsMouse) transform.Rotate(0, 30 * _speed * Time.deltaTime, 0); // the game goes on behind it
    }

    protected override void OnUI()
    {
        if (Ui.Shortcut(KeyCode.F1)) _open = !_open;
        if (!_open) return;
        using var window = Ui.Window("MeGUI for Unity", 760, 480);
        using (Ui.Sidebar())
        {
            Ui.Brand("MeGUI", "Unity", "box");
            Ui.Nav("Controls", "sliders", ref _page, Page.Controls);
            Ui.Nav("Data", "chart", ref _page, Page.Data);
            if (_form != null) Ui.Nav("Form", "edit", ref _page, Page.Form);
            Ui.Nav("Look", "palette", ref _page, Page.Look);
        }
        using (Ui.Header()) Ui.Title(_page.ToString(), $"{Ui.Fps:0} frames per second");
        using (Ui.Content())
            switch (_page)
            {
                case Page.Controls: Controls(); break;
                case Page.Data: Data(); break;
                case Page.Form: ShowForm(); break;
                case Page.Look: Look(); break;
            }
    }

    void Controls()
    {
        using var columns = Ui.Columns(2);
        using (Ui.Card("Video", "monitor"))
        {
            Ui.Combo("Quality", ref _quality);
            Ui.Toggle("Shadows", ref _shadows);
            Ui.Slider("Turning speed", ref _speed, 0, 4, "%.1f");
            if (Ui.Color("Cube", ref _color) && TryGetComponent(out Renderer r)) r.material.color = _color;
        }
        Ui.NextColumn();
        using (Ui.Card("Sound", "volume"))
        {
            Ui.Toggle("Music", ref _music);
            using (Ui.Disabled(!_music)) Ui.Slider("Volume", ref _volume, 0, 1);
        }
        using (Ui.Card("Player", "user"))
        {
            Ui.Input("Name", ref _name);
            if (Ui.Button("Save", ButtonStyle.Accent, "check")) Ui.Notify(Level.Success, "Saved", $"See you soon, {_name}.");
        }
    }

    void Data()
    {
        using (Ui.Row(3))
        {
            Ui.Stat("Frame", $"{Time.unscaledDeltaTime * 1000:0.0} ms");
            Ui.Stat("Shapes", Ui.Primitives.ToString("N0"));
            Ui.Stat("Draw calls", Ui.DrawCalls.ToString());
        }
        using (Ui.Card("Milliseconds per frame", "activity")) Ui.PlotLine("frames", _frames.ToArray(), 0, 0, 180);
    }

    void ShowForm()
    {
        using (Ui.Card("Made with MeGUI Creator", "edit")) _form.Show();
        if (_form.Event("ok")) Ui.Notify(Level.Info, "Hello", _form.Text("user"));
    }

    void Look()
    {
        using (Ui.Card("Theme", "palette"))
            for (int i = 0; i < Ui.Themes.Count; i++)
                if (Ui.Selectable(Ui.Themes[i], i == _theme)) { _theme = i; Ui.Theme(Ui.Themes[i]); }
    }
}
