using MeGUI;

/// <summary>Plays the songs and places that MeGUI makes itself. No sound files are needed.</summary>
public sealed class MusicApp : FormApp
{
    private readonly IReadOnlyList<(string Name, string Group, string About)> _songs = Ui.Soundtracks;
    private int _now;
    private DateTime _since;
    public bool Playing { get; private set; }
    public string Now => _songs[_now].Name;

    public MusicApp() : base("Music.megui") { }
    protected override void Fill() { Form.Items("list", _songs.Select(s => $"{Say(s.Name)} ({s.Group})")); Show(); }

    protected override void Frame()
    {
        if (Form.Event("list")) Play((int)Form.Number("list"));
        if (Form.Event("play")) { if (Playing) Stop(); else Play(_now); }
        if (Form.Event("next")) Play(_now + 1);
        if (Form.Event("before")) Play(_now - 1);
        if (Form.Event("volume") && Playing) Ui.Soundtrack(Now, Volume);
        if (Playing && Form.On("change") && DateTime.Now - _since > TimeSpan.FromMinutes(3)) Play(Random.Shared.Next(_songs.Count));
    }
    protected override void Closed() => Ui.Soundtrack("");
    private static string Say(string name) => char.ToUpperInvariant(name[0]) + name[1..];
    private float Volume => Form.Number("volume") / 100;
    private void Play(int song) { _now = (song + _songs.Count) % _songs.Count; _since = DateTime.Now; Playing = Ui.Soundtrack(Now, Volume); Show(); }
    private void Stop() { Ui.Soundtrack(""); Playing = false; Show(); }
    private void Show()
    {
        Form.Set("list", _now);
        Form.Set("name", Say(Now)); Form.Set("about", _songs[_now].About);
        Form.SetProperty("play", "text", Playing ? "Pause" : "Play"); Form.SetProperty("play", "icon", Playing ? "pause" : "play");
    }
}
