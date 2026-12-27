using System.Diagnostics;
using MeGUI;

/// <summary>A timer that rings, and a stopwatch with laps.</summary>
public sealed class TimerApp : FormApp
{
    /// <summary>The time in seconds. Tests bring their own.</summary>
    public Func<double> Clock { get; set; } = () => Stopwatch.GetTimestamp() / (double)Stopwatch.Frequency;

    private double _all = 300, _left = 300, _end; // timer
    private double _sum, _from;                   // stopwatch
    private readonly List<double> _laps = [];
    public bool Running { get; private set; }
    public bool Watching { get; private set; }

    public TimerApp() : base("Timer.megui") { }
    protected override void Fill() { Laps(); Buttons(); Show(); }

    protected override void Frame()
    {
        if (!Running && (Form.Event("minutes") || Form.Event("seconds"))) { _all = _left = Form.Number("minutes") * 60 + Form.Number("seconds"); Show(); }
        if (Form.Event("start") && (Running || _left > 0)) { if (Running) _left = _end - Clock(); else _end = Clock() + _left; Running = !Running; Buttons(); }
        if (Form.Event("reset")) { Running = false; _left = _all; Buttons(); Show(); }
        if (Running)
        {
            _left = Math.Max(0, _end - Clock());
            if (_left <= 0) { Running = false; _left = _all; Ui.Sound("alarm"); Ui.Notify(Level.Success, "Time is up", "", 10); Buttons(); }
            Show();
        }
        if (Form.Event("go")) { if (Watching) _sum += Clock() - _from; else _from = Clock(); Watching = !Watching; Buttons(); }
        if (Form.Event("lap") && Seconds > 0) { _laps.Add(Seconds); Laps(); }
        if (Form.Event("clear")) { Watching = false; _sum = 0; _laps.Clear(); Laps(); Buttons(); }
        Form.Set("watch", Say(Seconds, true));
    }
    private double Seconds => _sum + (Watching ? Clock() - _from : 0);
    private static string Say(double s, bool tenths = false)
    {
        var t = TimeSpan.FromSeconds(tenths ? Math.Floor(s * 10) / 10 : Math.Ceiling(s));
        return (t.TotalHours >= 1 ? $"{(int)t.TotalHours}:{t.Minutes:00}" : $"{t.Minutes}") + $":{t.Seconds:00}" + (tenths ? $".{t.Milliseconds / 100}" : "");
    }
    private void Show() { Form.Set("left", Say(_left)); Form.Set("round", _all > 0 ? (float)(_left / _all * 100) : 0); }
    private void Buttons()
    {
        foreach (var (name, on) in new[] { ("start", Running), ("go", Watching) }) { Form.SetProperty(name, "text", on ? "Stop" : "Start"); Form.SetProperty(name, "icon", on ? "pause" : "play"); }
        Form.Enable("minutes", !Running); Form.Enable("seconds", !Running);
    }
    private void Laps() => Form.Items("laps", new[] { "Lap|Time|In all" }.Concat(_laps.Select((l, k) => $"{k + 1}|{Say(l - (k > 0 ? _laps[k - 1] : 0), true)}|{Say(l, true)}").Reverse()));
}
