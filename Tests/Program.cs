using System.Numerics;
using MeGUI;

int checks = 0, bad = 0;
void Check(bool ok, string what) { checks++; if (!ok) { bad++; Console.WriteLine("  FAILED " + what); } }
string folder = Path.Combine(Path.GetTempPath(), "megui-apps-" + Guid.NewGuid().ToString("N"));
Store.Folder = folder;
unsafe { if (Native.mg_embed_init(null) == 0) throw new Exception("MeGUI does not start"); }
Native.mg_sound_external(1); // silent
Check(Ui.Presets.Count == 200 && Ui.Presets.All(p => p.Text.StartsWith("megui form 1")), "presets: " + Ui.Presets.Count);
Check(Ui.Themes.Count >= 54 && Ui.ParseTheme("mine", Ui.ThemeText) && Ui.Themes.Contains("mine"), "themes: a new one is in the list");
foreach (string file in Directory.GetFiles(Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "../../../../../Apps")), "*.megui", SearchOption.AllDirectories).Where(f => !f.Contains(Path.DirectorySeparatorChar + "bin" + Path.DirectorySeparatorChar)))
    foreach (System.Text.RegularExpressions.Match m in System.Text.RegularExpressions.Regex.Matches(File.ReadAllText(file), "\\btheme=(\"([^\"]*)\"|(\\S+))"))
        Check(Ui.Themes.Contains(m.Groups[2].Value + m.Groups[3].Value), Path.GetFileName(file) + " has a theme that exists: " + m.Value);

try
{
    var notes = new Person(new NotesApp());
    Check(notes.Text("title") == "Welcome", "notes: starts with one");
    notes.Click("new"); notes.Click("title"); notes.Key(269); notes.Key(65, 2); notes.Type("Shopping | ## list"); notes.Click("text"); notes.Type("Milk"); notes.Key(257); notes.Type("Brötchen");
    Check(notes.Form.Text("text") == "Milk\nBrötchen" && notes.Form.Property("list", "items") == "Shopping / # # list\nWelcome", "notes: writes " + notes.Form.Property("list", "items"));
    notes.Click("find"); notes.Type("milk"); Check(notes.Form.Property("list", "items").Split('\n').Length == 1, "notes: finds");
    notes.Close(); notes = new Person(new NotesApp()); Check(notes.Text("title") == "Shopping | ## list" && notes.Text("text") == "Milk\nBrötchen", "notes: keeps them");
    notes.Row("list", 1); Check(notes.Text("title") == "Welcome", "notes: opens another"); notes.Click("delete"); notes.Click("delete"); Check(notes.Text("title") == "" && notes.Form.Property("title", "enabled") == "false", "notes: all deleted");

    var tasks = new Person(new TasksApp());
    foreach (string t in new[] { "One", "Two", "Three" }) { tasks.Click("what"); tasks.Type(t); if (t == "Two") tasks.Click("add"); else tasks.Key(257); }
    Check(tasks.Form.Property("list", "items") == "One\nTwo\nThree", "tasks: adds " + tasks.Form.Property("list", "items").Replace('\n', ','));
    tasks.Row("list", 1); tasks.Click("done"); Check(tasks.Form.Property("list", "items") == "One\nThree" && Math.Abs(tasks.Form.Number("progress") - 1 / 3f) < .01f, "tasks: done"); tasks.Click("delete");
    tasks = new Person(new TasksApp()); Check(tasks.Form.Property("list", "items").Split('\n').Length == 1, "tasks: keeps them");

    foreach (var (sum, want) in new[] { ("1+2*3", 7m), ("(1+2)*3", 9m), ("0.1+0.2", .3m), ("-2*-(3-1)", 4m), ("200*10%", 20m), ("7/2/2", 1.75m), (" 5 - 3 - 1 ", 1m), ("--2", 2m) }) Check(CalculatorApp.Calculate(sum, out decimal v) == null && v == want, sum + " = " + v);
    foreach (string sum in new[] { "", "1+", "(1", "1)", "1..2", "2 2", "a", "1/0", "99999999999999999999999999999*99", "1,5", new string('(', 100000), new string('-', 100000) + "1" }) Check(CalculatorApp.Calculate(sum, out _) != null, "wrong: " + sum[..Math.Min(20, sum.Length)]);
    var calc = new Person(new CalculatorApp());
    foreach (string b in "n1 n2 point n5 times open n4 minus n2 close".Split(' ')) calc.Click(b);
    Check(calc.Text("sum") == "12.5*(4-2)" && calc.Text("result") == "25", "calculator: buttons " + calc.Text("sum")); calc.Click("equals"); Check(calc.Text("sum") == "25" && calc.Form.Property("history", "items") == "12.5*(4-2) = 25", "calculator: equals"); calc.Click("clear"); calc.Click("sum"); calc.Type("7*6"); calc.Key(257); Check(calc.Text("sum") == "42", "calculator: typed"); calc.Row("history", 1); Check(calc.Text("sum") == "12.5*(4-2)", "calculator: again");

    var music = new Person(new MusicApp()); var player = (MusicApp)music.App;
    music.Click("play"); string first = Ui_Now(); Check(player.Playing && first == player.Now, "music: plays " + first); music.Click("next"); Check(Ui_Now() != first && music.Form.Property("play", "text") == "Pause", "music: next"); music.Row("list", 4); Check(Ui_Now() == Ui.Soundtracks[4].Name, "music: chosen " + Ui_Now()); music.Click("play"); Check(!player.Playing && Ui_Now() == "", "music: stops"); music.Close();

    double time = 100; var app = new TimerApp { Clock = () => time }; var timer = new Person(app);
    timer.Form.Set("minutes", 1); timer.Form.Set("seconds", 0); timer.Click("reset"); Check(timer.Text("left") == "5:00", "timer: starts at 5");
    timer.Click("minutes", .93f); Check(timer.Text("left") == "2:00", "timer: one more minute " + timer.Text("left")); timer.Click("start"); time += 30.5; timer.Frames(2); Check(app.Running && timer.Text("left") == "1:30", "timer: runs " + timer.Text("left")); timer.Click("start"); time += 500; timer.Frames(2); Check(!app.Running && timer.Text("left") == "1:30", "timer: waits"); timer.Click("start"); time += 89; timer.Frames(2); Check(timer.Text("left") == "0:01", "timer: last second"); time += 2; timer.Frames(2); Check(!app.Running && timer.Text("left") == "2:00", "timer: rings");
    timer.Click("tabs", .75f, 14); timer.Click("go"); time += 61.25; timer.Click("lap"); time += 3600; timer.Click("lap"); timer.Click("go"); time += 9; timer.Frames(2); Check(timer.Text("watch") == "1:01:01.2" && timer.Form.Property("laps", "items").Split('\n')[^1] == "1|1:01.2|1:01.2" && !app.Watching, "stopwatch: " + timer.Text("watch") + " " + timer.Form.Property("laps", "items")); timer.Click("clear"); Check(timer.Text("watch") == "0:00.0", "stopwatch: clear");

    var budget = new Person(new BudgetApp()); decimal Left() => ((BudgetApp)budget.App).Left;
    budget.Form.Set("amount", 1000); budget.Click("earned"); budget.Click("what"); budget.Type("Rent | flat"); budget.Form.Set("amount", 400.25f); budget.Click("spent"); Check(Left() == 599.75m && budget.Form.Property("list", "items").Contains("Rent / flat") && budget.Form.Property("groups", "items") == "Home = 400.25", "budget: " + Left()); budget.Form.Set("amount", 0); budget.Click("spent"); Check(Left() == 599.75m, "budget: nothing for nothing"); budget = new Person(new BudgetApp()); Check(Left() == 599.75m, "budget: keeps it"); budget.Form.Set("list", 0); budget.Click("delete"); Check(Left() == 1000, "budget: deletes the newest");

    var pass = new Person(new PasswordsApp()); string p1 = pass.Text("password"); Check(p1.Length == 20 && p1.Any(char.IsUpper) && p1.Any(char.IsLower) && p1.Any(char.IsDigit) && p1.Any(c => !char.IsLetterOrDigit(c)) && !p1.Any("lI1O0o".Contains), "passwords: " + p1.Length);
    pass.Click("again"); Check(pass.Text("password") != p1, "passwords: another"); pass.Click("copy"); Check(Ui.Clipboard == pass.Text("password"), "passwords: copies the one that is shown"); foreach (string c in new[] { "small", "capital", "signs" }) pass.Click(c, .95f); Check(pass.Text("password").All(char.IsDigit) && pass.Text("password").Length == 20, "passwords: digits only"); pass.Click("digits", .95f); Check(pass.Text("password") == "" && pass.Form.Property("copy", "enabled") == "false", "passwords: none");
    var many = Enumerable.Range(0, 3000).Select(_ => PasswordsApp.Password(["ab", "12"], 8)).ToList(); Check(many.All(s => s.Any("ab".Contains) && s.Any("12".Contains)) && many.Select(s => s[0]).Distinct().Count() == 4 && many.Count(s => char.IsDigit(s[0])) is > 1300 and < 1700, "passwords: even");

    foreach (var (k, a, b, v, want) in new[] { (0, 4, 1, 26.2, 42.1648128), (2, 0, 1, 100, 212), (2, 1, 0, -40, -40), (2, 0, 2, 0, 273.15), (1, 3, 1, 1, 453.59237), (6, 3, 7, 1, .931322574615479) }) Check(Math.Abs(ConverterApp.Convert(k, a, b, v) - want) < 1e-9 * Math.Max(1, want), $"converter {k} {a} {b} = {ConverterApp.Convert(k, a, b, v)}");
    var conv = new Person(new ConverterApp()); Check(conv.Text("result").StartsWith("3") && conv.Text("result").EndsWith("foot"), "converter: " + conv.Text("result")); conv.Click("value"); conv.Type("x"); Check(conv.Text("result") == "Type a number", "converter: no number"); conv.Key(259); conv.Click("swap"); Check(conv.Text("result").EndsWith(" m") && conv.Text("from") == "foot", "converter: swap " + conv.Text("result"));

    var board = new Person(new BoardApp()); board.Click("what"); board.Type("Build it"); board.Key(257); board.Click("right"); board.Click("right"); board.Click("up"); Check(board.Form.Property("done", "items") == "Build it\nLook around" && board.Form.Property("right", "enabled") == "false", "board: moves " + board.Form.Property("done", "items")); board.Row("todo", 0); board.Click("delete"); board = new Person(new BoardApp()); Check(board.Form.Property("todo", "items") == "" && board.Form.Property("done", "items") == "Build it\nLook around", "board: keeps it"); board.Row("done", 1); board.Click("left"); Check(board.Form.Property("doing", "items").EndsWith("Look around"), "board: left");

    string file = Path.Combine(folder, "a b.md"); var md = new Person(new MarkdownApp()); md.Click("save"); md.Click("path"); md.Type(file); md.Click("open"); Check(md.Text("text").StartsWith("# Hello"), "markdown: a missing file changes nothing"); md.Click("text"); md.Type("Zebra "); md.Click("save"); Check(File.ReadAllText(file) == md.Text("text") && md.Text("text").Contains("Zebra") && md.Form.Property("look", "text") == md.Text("text"), "markdown: saves"); File.WriteAllText(file, "Two words\r\n"); md.Click("open"); Check(md.Text("text") == "Two words\n" && md.Text("status").StartsWith("2 words"), "markdown: opens " + md.Text("status")); File.WriteAllText(file, new string('x', 70000)); md.Click("open"); Check(md.Text("text") == "Two words\n", "markdown: too large"); md.Close(); Check(new Person(new MarkdownApp()).Text("text") == "Two words\n", "markdown: is there again");

    var my = new Person(new MyApp()); my.Click("click"); my.Click("click"); Check(my.Text("home/clicks") == "2", "starter: clicks " + my.Text("home/clicks")); my.Click("go_people"); Check(my.Form.Page == "people", "starter: page " + my.Form.Page); my.Click("name"); my.Type("Ada"); my.Click("add"); Check(!my.Form.Property("people/list", "items").Contains("Ada"), "starter: needs an address"); my.Click("email"); my.Type("ada@example.com"); my.Click("add"); Check(my.Form.Property("people/list", "items") == "Name|Email\nAda|ada@example.com" && my.Text("home/count") == "1", "starter: person"); my.Click("go_settings"); my.Click("me"); my.Type("Sam"); my.Click("go_home"); Check(my.Text("home/hello") == "Welcome, Sam", "starter: name"); my = new Person(new MyApp()); Check(my.Text("home/clicks") == "2" && my.Text("home/hello") == "Welcome, Sam", "starter: keeps it"); my.Click("go_settings"); my.Click("forget"); Check(my.Text("home/clicks") == "0", "starter: forgets");

    // every new control, and what a click, a key or a held button does to the value in C#
    {
        int view = 0, hour = 7, minute = 30, year = 2026, month = 12, day = 24, open = -1, slot = 0, erased = 0, bought = 0; string code = "", pass2 = ""; Vector2 stick = default; float[] bands = [0, 0, 0]; string what = "";
        void Frame()
        {
            Native.mg_frame_begin(500, 600, 1, 1 / 60f); using (Ui.Window("Controls"))
            {
                switch (what)
                {
                    case "segmented": Ui.Segmented("View", ref view, "Day", "Week", "Month"); break;
                    case "pin": Ui.Pin("Code", ref code, 4); break;
                    case "password": Ui.Password("Password", ref pass2); break;
                    case "clock": Ui.Clock("Time", ref hour, ref minute); break;
                    case "calendar": Ui.Calendar("Day", ref year, ref month, ref day); break;
                    case "joystick": Ui.Joystick("Move", ref stick); break;
                    case "hold": if (Ui.Hold("Delete", "trash", .5f)) erased++; break;
                    case "price": if (Ui.Price("Pro", "$20", "a month", "Take it", "", "5 people", "-Calls")) bought++; break;
                    case "faq": Ui.Faq("Questions", ["One?", "Two?"], ["Yes", "No"], ref open); break;
                    case "slots": Ui.Slots("Bag", ["heart", "", "star"], ref slot, 3, [1, 0, 7]); break;
                    case "equalizer": Ui.Equalizer("Sound", bands, ["Low", "Mid", "High"]); break;
                    case "shows": Ui.Bubble("Hello", true, "Ada", "10:24"); Ui.Countdown("Left", 90061); Ui.Ticker("news", "News"); Ui.Activity("log", 1, "Ordered | by card | 9:02", "Sent"); Ui.Qr("Link", "https://example.com"); Ui.Health("Health", 20); Ui.Radar("Hero", ["A", "B", "C"], [1f, 2f, 3f]); Ui.Levels("Now", 60, LevelsStyle.Dots); Ui.Levels("Mine", [0f, .5f, 1f]); break;
                }
            } Native.mg_frame_end();
        }
        void Run(int n) { for (int k = 0; k < n; k++) Frame(); }
        // clicks on a grid of places, until something happened
        bool Find(string control, Func<bool> done, int held = 1) { what = control; Native.mg_input_mouse(-10, -10); Run(30); for (int y = 34; y < 420; y += 14) for (int x = 24; x < 490; x += 34) { Native.mg_input_mouse(x, y); Run(1); Native.mg_input_button(0, 1); Run(held); if (done()) { Native.mg_input_button(0, 0); Run(20); return true; } Native.mg_input_button(0, 0); Run(1); if (done()) return true; } return false; }
        void Keys(string t) { foreach (char c in t) { Native.mg_input_char(c); Run(1); } Run(2); }
        Check(Find("segmented", () => view == 2), "segmented: " + view);
        what = "pin"; Native.mg_input_mouse(-10, -10); Run(30); for (int y = 34; y < 200 && code == ""; y += 14) { Native.mg_input_mouse(40, y); Run(1); Native.mg_input_button(0, 1); Run(1); Native.mg_input_button(0, 0); Run(1); Keys("12x34"); } Check(code == "1234", "pin: " + code);
        what = "password"; Native.mg_input_mouse(-10, -10); Run(30); for (int y = 34; y < 200 && pass2 == ""; y += 14) { Native.mg_input_mouse(40, y); Run(1); Native.mg_input_button(0, 1); Run(1); Native.mg_input_button(0, 0); Run(1); Keys("pässword"); } Check(pass2 == "pässword" && Ui.PasswordStrength("") == 0 && Ui.PasswordStrength("1234") == 1 && Ui.PasswordStrength("Tr4in-over-hill-91!") == 4, "password: " + pass2.Length);
        Check(Find("calendar", () => day != 24) && month is >= 1 and <= 12, "calendar: " + day);
        Check(Find("joystick", () => stick != default) && Math.Abs(stick.X) <= 1, "joystick"); Run(40); Check(stick == default, "joystick: goes back " + stick);
        Check(Find("hold", () => erased > 0, 45) && erased == 1, "hold: " + erased); Check(Find("price", () => bought > 0) && bought == 1, "price: " + bought);
        Check(Find("faq", () => open >= 0), "faq"); Check(Find("slots", () => slot == 2), "slots: " + slot); Check(Find("equalizer", () => bands.Any(b => b != 0)) && bands.All(b => b is >= -12 and <= 12), "equalizer");
        what = "clock"; Run(30); Check(hour == 7 && minute == 30, "clock"); what = "shows"; Run(60); bool thrown = false; try { Ui.Slots("Bag", ["a", "b"], ref slot, 2, [1]); } catch (ArgumentException) { thrown = true; } Check(thrown, "slots: too few counts");
        Native.mg_input_mouse(-10, -10);
    }

    File.WriteAllText(Path.Combine(folder, "MeGUI Tasks", "data.json"), "{ broken"); Check(new Person(new TasksApp()).Form.Property("list", "items") == "" && File.Exists(Path.Combine(folder, "MeGUI Tasks", "data.broken.json")), "a broken file is kept aside");
}
catch (Exception e) { bad++; Console.WriteLine("  FAILED " + e); }
Native.mg_embed_shutdown();
if (Directory.Exists(folder)) Directory.Delete(folder, true);
Console.WriteLine($"{checks} checks, {bad} failed");
return bad == 0 ? 0 : 1;

static string Ui_Now() => System.Runtime.InteropServices.Marshal.PtrToStringUTF8(Native.mg_soundtrack_now()) ?? "";

/// <summary>Somebody who uses an app with mouse and keyboard.</summary>
sealed class Person
{
    public FormApp App { get; }
    public Form Form => App.Form;
    public Person(FormApp app) { App = app; Native.mg_input_mouse(-10, -10); Frames(60); }
    public void Frames(int n) { for (int k = 0; k < n; k++) { Vector2 s = Form.Size; Native.mg_frame_begin(s.X, s.Y, 1, 1 / 60f); Form.Window(); App.Step(); Native.mg_frame_end(); } }
    private string Full(string c) => c.Contains('/') || Form.Pages.Count == 0 ? c : Form.Page + "/" + c;
    public string Text(string c) => Form.Text(c);
    /// <summary>x: how far to the right, from 0 to 1. y: pixels from the top, or the middle.</summary>
    public void Click(string c, float x = .5f, float y = -1)
    {
        if (!Form.Rect(Full(c), out Vector4 r)) throw new Exception(c + " is not visible");
        Native.mg_input_mouse(r.X + r.Z * x, y < 0 ? r.Y + r.W / 2 : r.Y + y); Frames(2);
        Native.mg_input_button(0, 1); Frames(1); Native.mg_input_button(0, 0); Frames(30);
    }
    public void Row(string list, int row) => Click(list, .3f, 16 + 34 * row);
    public void Type(string text) { foreach (var r in text.EnumerateRunes()) { Native.mg_input_char((uint)r.Value); Frames(1); } Frames(2); }
    public void Key(int key, int mods = 0) { Native.mg_input_key(key, 1, mods); Frames(1); Native.mg_input_key(key, 0, 0); Frames(2); }
    public void Close() => typeof(FormApp).GetMethod("Closed", System.Reflection.BindingFlags.NonPublic | System.Reflection.BindingFlags.Instance)!.Invoke(App, null);
}
