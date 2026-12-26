// Run it:            dotnet run --project examples/Showcase
// Render to a file:  dotnet run --project examples/Showcase -- --shot out.png --theme violet --page 1
using System.Numerics;
using MeGUI;

string Arg(string name, string fallback) { int i = Array.IndexOf(args, name); return i >= 0 && i + 1 < args.Length ? args[i + 1] : fallback; }
string shot = Arg("--shot", ""), theme = Arg("--theme", "lunar"), back = Arg("--back", "aurora");
var page = (Page)int.Parse(Arg("--page", "0"));
int frame = 0, tab = 0, themeIndex = Math.Max(0, Ui.Themes.ToList().IndexOf(theme)), key = 'V';
bool music = true, voice = true, spatial = true, captions = false, hints = true;
float master = 82, tracks = 45, effects = 70, near = 20, far = 160, slots = 3;
uint channels = 0b101;
var quality = Quality.High;
var accent = new Vector4(.66f, .44f, .91f, 1);
string find = "", name = "taithedev", token = "", script = "using MeGUI;\n\n// Every frame, describe what you want to see\nUi.Run(\"Demo\", 640, 480, () =>\n{\n    using var window = Ui.Window(\"Demo\");\n    using (Ui.Content())\n    using (Ui.Card(\"Sound\", \"volume\"))\n        Ui.Slider(\"Volume\", ref volume, 0, 100);\n});\n";
float[] load = Enumerable.Range(0, 90).Select(i => 48 + 14 * MathF.Sin(i * .13f) + 6 * MathF.Sin(i * .41f) + i * .22f).ToArray();
float[] builds = [42, 58, 51, 73, 66, 88, 79, 94, 71, 84, 97, 90];
var servers = new List<(string Name, string Region, int Load)> { ("atlas-01", "Frankfurt", 62), ("atlas-02", "Virginia", 88), ("nova-01", "Tokyo", 34), ("nova-02", "Sydney", 47) };

Ui.Run("MeGUI for C#", 1100, 760, () =>
{
    if (frame == 0) { Ui.Theme(theme); Ui.Bloom(.6f); Ui.PageMotion(Motion.Up); }
    if (shot != "" && frame == 60) Ui.Screenshot(shot);
    if (shot != "" && frame == 61) Ui.Quit();
    frame++;

    Ui.Background(back);
    using var window = Ui.Window("Showcase", 940, 640);
    using (Ui.Sidebar())
    {
        Ui.Brand("NOVA", "MeGUI for C#", "planet");
        Ui.NavGroup("Settings");
        Ui.Nav("Audio", "volume", ref page, Page.Audio);
        Ui.Nav("Profile", "user", ref page, Page.Profile);
        Ui.NavGroup("Workspace");
        Ui.Nav("Dashboard", "chart", ref page, Page.Dashboard);
        Ui.Nav("Editor", "code", ref page, Page.Editor);
        Ui.Nav("Themes", "palette", ref page, Page.Themes);
        Ui.SidebarBottom();
        Ui.Profile("taithedev", "Pro plan");
    }
    using (Ui.Header())
    {
        if (page == Page.Audio) Ui.Tabs("device", ref tab, "Output", "Input", "Mixer");
        else Ui.Title(page.ToString());
        Ui.HeaderRight();
        Ui.Search("search", ref find, "Search settings");
        if (Ui.WindowControls()) Ui.Quit();
    }
    Ui.Filter(find);
    using (Ui.Content())
        switch (page)
        {
            case Page.Audio: Audio(); break;
            case Page.Profile: Profile(); break;
            case Page.Dashboard: Dashboard(); break;
            case Page.Editor: Ui.TextArea("code", ref script, 0, TextFlags.Code | TextFlags.LineNumbers); break;
            case Page.Themes: Themes(); break;
        }
    Ui.Filter("");
    Ui.Footer("Nova Studio", $"Draw calls: {Ui.DrawCalls}  |  Primitives: {Ui.Primitives}");
}, shot != "" ? AppFlags.Hidden : AppFlags.None);

void Audio()
{
    using var columns = Ui.Columns(2);
    using (Ui.Card("Volume", "volume"))
    {
        Ui.Slider("Master", ref master, 0, 100, "%.0f%%");
        Ui.Slider("Effects", ref effects, 0, 100, "%.0f%%");
        Ui.Describe("Best with headphones.");
        Ui.Toggle("Spatial sound", ref spatial);
        Ui.Toggle("Captions", ref captions);
    }
    using (Ui.Card("Music", "star", ref music))
    {
        Ui.Slider("Tracks", ref tracks, 0, 100, "%.0f%%");
        Ui.Combo("Quality", ref quality);
    }
    Ui.NextColumn();
    using (Ui.Card("Voice chat", "users", ref voice))
    {
        Ui.MultiCombo("Channels", ref channels, "Team", "Party", "Nearby", "Guild");
        Ui.Range("Hearing distance", ref near, ref far, 0, 200, "%.0fm");
        Ui.Keybind("Push to talk", ref key);
        Ui.Checkbox("Show hints", ref hints);
        using (var more = Ui.Settings()) if (more) Ui.Slider("Hint size", ref effects, 0, 100, "%.0f");
    }
    using (Ui.Card("Actions", "zap"))
    {
        using (Ui.Row(2))
        {
            if (Ui.Button("Save", ButtonStyle.Accent, "save")) Ui.Notify(Level.Success, "Saved", "Your changes are live.");
            Ui.Effect("shine");
            if (Ui.Button("Reset", ButtonStyle.Danger, "refresh")) Ui.OpenModal("reset");
        }
        Ui.Badge("Service", "Online", Level.Success);
    }
    using var modal = Ui.Modal("reset", "Reset audio settings?");
    if (!modal) return;
    Ui.Muted("Every slider goes back to its default.");
    using (Ui.Row(2))
    {
        if (Ui.Button("Cancel")) Ui.ClosePopup();
        if (Ui.Button("Reset", ButtonStyle.Danger)) { (master, tracks, effects) = (80, 50, 70); Ui.ClosePopup(); }
    }
}
void Profile()
{
    using (Ui.Card("Account", "user"))
    {
        Ui.Input("Display name", ref name, "Your name");
        Ui.Input("Access token", ref token, "Paste your token", TextFlags.Password);
        Ui.Number("Save slots", ref slots, 1, 1, 9);
        Ui.Color("Name color", ref accent);
    }
}
void Dashboard()
{
    using (Ui.Row(3))
    {
        Ui.Stat("Active sessions", "12,480", "+8.2%", Level.Success, load);
        Ui.Stat("Median latency", "31 ms", "-4 ms", Level.Success, load.AsSpan(20, 50));
        Ui.Stat("Error rate", "0.42%", "+0.1%", Level.Warning, builds);
    }
    using var columns = Ui.Columns(2);
    using (Ui.Card("Requests per second", "chart")) Ui.PlotLine("rps", load, height: 150);
    using (Ui.Card("Servers", "cpu"))
    using (Ui.Table("servers", 0, "Name", "Region", "Status"))
    {
        var (column, descending) = Ui.TableSort();
        var rows = column switch { 0 => servers.OrderBy(s => s.Name), 1 => servers.OrderBy(s => s.Region), 2 => servers.OrderBy(s => s.Load), _ => servers.AsEnumerable() };
        foreach (var s in descending ? rows.Reverse() : rows)
        {
            Ui.TableRow();
            Ui.Cell(s.Name);
            Ui.Cell(s.Region);
            Ui.Cell(s.Load > 80 ? "Busy" : "Healthy", s.Load > 80 ? Level.Warning : Level.Success);
        }
    }
    Ui.NextColumn();
    using (Ui.Card("Builds this week", "bars")) Ui.PlotBars("builds", builds, height: 150);
    using (Ui.Card("Capacity", "layers"))
    using (Ui.Row(2)) { Ui.Gauge("CPU", "62%", .62f); Ui.Gauge("Memory", "48%", .48f); }
}
void Themes()
{
    using (Ui.Card("Theme", "palette"))
        for (int i = 0; i < Ui.Themes.Count; i++)
            if (Ui.Selectable(Ui.Themes[i], i == themeIndex, i == themeIndex ? "check" : "diamond")) { themeIndex = i; Ui.Theme(Ui.Themes[i]); }
}

enum Page { Audio, Profile, Dashboard, Editor, Themes }
enum Quality { Low, Medium, High, Lossless }
