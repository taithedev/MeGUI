using MeGUI;

public sealed class SettingsPage(MyApp app) : Page(app, "settings")
{
    private readonly string[] _music = ["None", .. Ui.Soundtracks.Select(s => s.Name)];

    public override void Fill()
    {
        Set("me", Data.Me);
        Form.Items(In("theme"), Ui.Themes); Set("theme", Data.Theme);
        Form.Items(In("music"), _music); Set("music", Data.Music == "" ? "None" : Data.Music);
        Form.Set(In("sounds"), Data.Sounds);
        foreach (string page in Form.Pages) Form.SetProperty(page + "/", "theme", Data.Theme);
        Ui.UiSounds(Data.Sounds ? .5f : 0);
        Ui.Soundtrack(Data.Music, .4f);
    }
    public override void Frame()
    {
        if (Event("me")) { Data.Me = Text("me"); App.Changed(); }
        if (Event("theme")) { Data.Theme = Text("theme"); App.Changed(); }
        if (Event("sounds")) { Data.Sounds = Form.On(In("sounds")); App.Changed(); }
        if (Event("music")) { Data.Music = Text("music") is "None" ? "" : Text("music"); App.Changed(); }
        if (Event("forget")) App.Forget();
    }
}
