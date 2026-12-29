// Headless tests for the .NET layer. The core has its own suite on the cpp branch.
using System.Numerics;
using MeGUI;
#if !NET8_0_OR_GREATER
using DateOnly = System.DateTime;
#endif

int failed = 0, checks = 0;
void Check(bool ok, string what) { checks++; if (!ok) { failed++; Console.WriteLine("  FAILED " + what); } }

unsafe { Check(Native.mg_embed_init(null) == 1, "starts without a window"); }
Check(Ui.Version == "1.14.0", "version");
Check(Ui.Themes.Count == 316 && Ui.Themes.Contains("violet"), "theme names");
Check(Ui.Icons.Count() >= 200 && Ui.Icons.Contains("home"), "icon names");

bool toggle = false; float slider = 5; string text = "h\u00e9llo \u20ac"; var color = new Vector4(1, 0, 0, 1); var pick = Fruit.Banana; int combo = 1, key = 0; uint mask = 3;
Vector4 rToggle = default, rText = default;
void Frame()
{
    Native.mg_frame_begin(800, 600, 1, 1 / 60f);
    using (Ui.Window("W", 500, 500))
    using (Ui.Content())
    using (Ui.Card("Card \u00e4", "home"))
    {
        Ui.Item("mark", 0, 10, out rToggle);
        Ui.Toggle("Toggle", ref toggle);
        Ui.Slider("Slider", ref slider, 0, 10);
        Ui.Item("mark2", 0, 10, out rText);
        Ui.Input("Text", ref text);
        Ui.Color("Color", ref color);
        Ui.Combo("Fruit", ref pick);
        Ui.Combo("Items", ref combo, "a", "b", "c");
        Ui.MultiCombo("Many", ref mask, "a", "b", "c");
        Ui.Keybind("Key", ref key);
        Ui.PlotLine("p", [1, 2, 3]);
        Ui.PlotLine("empty", []);
        using (var t = Ui.Table("t", 0, "A", "B")) { Ui.TableRow(); Ui.Cell("1"); Ui.Cell("ok", Level.Success); }
        using var closed = Ui.Popup("never");
        Check(!closed, "closed popup reports closed");
    }
    Native.mg_frame_end();
}
void Run(int n) { for (int i = 0; i < n; i++) Frame(); }
void Click(float x, float y) { Native.mg_input_mouse(x, y); Run(1); Native.mg_input_button(0, 1); Run(1); Native.mg_input_button(0, 0); Run(1); }

Run(30);
Check(!toggle && slider == 5 && text == "h\u00e9llo \u20ac" && color == new Vector4(1, 0, 0, 1) && pick == Fruit.Banana, "drawing changes nothing");
Check(Ui.Primitives > 100, "something was drawn");
Click(rToggle.X + 20, rToggle.Y + 10 + 5 + 14); Check(toggle, "toggle writes back to a bool");
Click(rText.X + rText.Z - 20, rText.Y + 10 + 5 + 37);
foreach (char c in "\u00fc!") Native.mg_input_char(c);
Run(1);
Check(text == "h\u00e9llo \u20ac\u00fc!", "typed text round-trips as UTF-8, got " + text);
string path = Path.GetTempFileName();
Check(Ui.SaveState(path), "saves state");
toggle = false; slider = 1; pick = Fruit.Apple; Check(Ui.LoadState(path), "loads state"); Run(2);
Check(toggle && slider == 5 && pick == Fruit.Banana, "state comes back into the variables");
File.Delete(path);
int shown = 0, rows = 0; bool open = true; float value = 0, target = 1;
void Docked()
{
    shown = rows = 0;
    Native.mg_frame_begin(800, 600, 1, 1 / 60f);
    Ui.Bloom(1); Ui.PageMotion(Motion.Up);
    using (Ui.Window("Docked", 600, 560))
    using (Ui.Content())
    {
        using (Ui.Dock("d", 200))
        {
            using (var p = Ui.DockPanel("A", "cube")) if (p) shown++;
            using (var p = Ui.DockPanel("Behind")) if (p) shown += 100;
            using (var p = Ui.DockPanel("B", "", ref open, DockSide.Left, .3f)) if (p) shown++;
        }
        Ui.List("l", 100, 1_000_000, 20, i => { rows++; Ui.Item(i.ToString(), 0, 20, out _); });
        value = Ui.Animate("v", target, .2f, Ease.InOut);
        using (Ui.Enter("m", Motion.Zoom)) using (Ui.Group(4, 0, .9f, .5f)) Ui.Text("x");
        Ui.Button("Go"); Ui.Effect("shine"); Ui.DragSource("t", 1, "x");
        Check(!Ui.DropTarget("t", out _), "nothing dropped");
        Ui.TextEffect("Hello", "wave");
        using (var m = Ui.Menu("File")) Check(!m, "menu starts closed");
    }
    Native.mg_frame_end();
}
for (int i = 0; i < 60; i++) Docked();
Check(shown == 2 && open && rows is > 4 and < 12, $"docks and lists draw what is visible, got {shown} {rows}");
target = 2; Docked(); Check(value is > 1 and < 2, "animations start from the last value");
for (int i = 0; i < 60; i++) Docked();
Check(value == 2 && Ui.Keyframes([new(0, 1), new(1, 3)], .5f, Ease.Linear) == 2, "animations arrive");
unsafe { DrawList* d = Native.mg_draw_data(); Check(d->InstanceCount > 20 && d->InstanceSize == 100 && d->Commands[0].Count > 0 && d->Bloom == 1, "draw data"); }
unsafe
{
    float* desk = stackalloc float[] { 0, 0, 1920, 1080 };
    for (int i = 0; i < 5; i++)
    {
        Native.mg_outside_frame(100, 50, desk, 1);
        Native.mg_frame_begin(800, 600, 1, 1 / 60f);
        using (Ui.Window("Host", 600, 560))
        using (Ui.Dock("o", 200))
        {
            using (var p = Ui.DockPanel("Side", "", DockSide.Outside)) if (p) Ui.Text("x");
            using (var p = Ui.DockPanel("More", "", DockSide.Below, 0.4f)) if (p) Ui.Text("y");
        }
        Native.mg_frame_end();
    }
    Outside o = default;
    Check(Native.mg_outside_count() == 1 && Native.mg_outside_get(0, &o) == 1, "a separate window");
    Check(o.X == 916 && o.PixelWidth == (int)o.Width && new string((sbyte*)o.Title) == "Side, More", "its place and title");
}
{
    var at = new System.Numerics.Vector2(5, 6); var points = new List<System.Numerics.Vector2> { new(0, 0), new(1, 1) }; var view = new CanvasView(); var day = new DateOnly(2026, 12, 31); var v3 = new System.Numerics.Vector3(1, 2, 3);
    float time = 1, a = 1, b = 3, k = 2, knob = .5f; bool on2 = false, look = true; string city = "Rome"; var chosen = new bool[3]; int ran = 0; System.Numerics.Vector4 under = default;
    void Tools()
    {
        Native.mg_frame_begin(800, 600, 1, 1 / 60f);
        using (Ui.Window("Tools", 600, 560)) using (Ui.Content())
        {
            Ui.Toggle("On", ref on2); Ui.Item("under", 0, 1, out under);
            using (Ui.Chart("c", 120)) { Ui.AxisX("Day"); Ui.Plot(Series.Area, "A", [1, 4, 2]); Ui.Plot(Series.Scatter, "B", [0, 2], [3, 1], 0xFF0000FF); }
            Ui.Rings("r", 100, ("A", 1.2f), ("B", .5f));
            int bar = 1, stars = 3; uint kinds = 5; bool tile = true; string icon = "home";
            Check(!Ui.Chips("Chips", ref kinds, "A", "B", "C") && !Ui.Tile("Wi-Fi", "wifi", ref tile, "Home") && !Ui.Rating("Stars", ref stars) && !Ui.IconPicker("Icon", ref icon) && !Ui.TabBar("bar", ref bar, ("Home", "home"), ("You", "user")), "new controls stay as they are");
            Check(kinds == 5 && tile && stars == 3 && icon == "home" && bar == 1, "new controls keep their values");
            Ui.Donut("d", 100, ("X", 1), ("Y", 2)); Ui.Heatmap("h", [0, 1, 2, 3], 2, 40);
            using (Ui.Table("t", 0, "A", "B")) for (int i = 0; i < 3; i++) { Ui.MultiSelect("t", Ui.TableRow(chosen[i]), i, chosen); Ui.Cell("x"); using var c = Ui.CellControl(); if (c) Ui.Knob("##k", ref knob, 0, 1); }
            bool made = Ui.Nodes("n", 200, () => { Check(!Ui.Node(1, "One", "cube", ref at, 150, () => Ui.NodeOutput(10, "Out")), "not deleted"); Check(!Ui.NodeLink(1, 10, 20), "not removed"); }, out _, out _); Check(!made, "nothing connected");
            Ui.Canvas("v", 100, ref view, () => { Ui.CanvasItem(10, 10, 80); Ui.Text("x"); Ui.CanvasPoint(1, 1); Ui.CanvasMouse(); });
            Ui.Curve("Curve", points, 80); Ui.Timeline("tl", ref time, 10, 100, () => { Ui.Track("T"); Ui.Clip("C", ref a, ref b); Ui.TrackKey("k", ref k); });
            Ui.Vector("V", ref v3); Ui.SliderVertical("S", ref knob, 0, 1, 100); Ui.Date("D", ref day); Ui.InputSuggest("City", ref city, "", "Rome", "Oslo");
            Check(Ui.Markdown("# Hi\n[a](b)") is null, "no link clicked"); Ui.ThemeEditor(); Ui.Look(); Ui.LookButton(LookParts.Theme | LookParts.Colors);
            Check(Ui.LookApply("megui-look 1\ntheme nord") && Ui.LookText.Contains("theme nord"), "a look as text"); Ui.LookReset(); Check(Ui.LookText == "", "the look is back");
        }
        using (var p = Ui.Palette()) if (p) { if (Ui.Command("Alpha")) ran++; if (Ui.Command("Beta")) ran += 10; }
        Ui.Inspector(ref look);
        Native.mg_frame_end();
    }
    look = false;
    for (int i = 0; i < 5; i++) Tools();
    Native.mg_input_mouse(under.X + under.Z - 15, under.Y - 24); Tools(); Native.mg_input_button(0, 1); Tools(); Native.mg_input_button(0, 0); Tools();
    Check(on2 && Ui.CanUndo && Ui.Undo(), "undo has a step"); Tools(); Check(!on2 && Ui.CanRedo, "undo reaches the control");
    Check(at.X == 5 && points.Count == 2 && day.Day == 31 && time == 1 && a == 1 && b == 3 && v3.Z == 3 && view.Zoom == 1 && Math.Abs(Ui.CurveAt(points, .5f) - .5f) < .01f, "nothing changes on its own");
    Ui.OpenPalette(); for (int i = 0; i < 3; i++) Tools();
    foreach (char c in "bet") Native.mg_input_char(c); Tools(); Native.mg_input_key(257, 1, 0); for (int i = 0; i < 3; i++) Tools();
    Check(ran == 10, "command palette");
}
// styles, glass and sound
{
    string file = Path.GetTempFileName();
    Native.mg_frame_begin(800, 600, 1, 1 / 60f);
    using (Ui.Window("Glass", 500, 500, WindowFlags.Glass))
    using (Ui.Content())
    {
        Ui.ThemeColor(ThemeColor.Accent, 0x112233FF); Ui.ThemeMetric(Metric.GlassLight, 45);
        float before = Ui.ThemeMetric(Metric.ButtonRadius);
        using (Ui.Style(ThemeColor.Accent, 0xFF8800FF))
        using (Ui.Style(Metric.ButtonRadius, 3)) { Check(Ui.ThemeColor(ThemeColor.Accent) == 0xFF8800FF && Ui.ThemeMetric(Metric.ButtonRadius) == 3, "own style"); Ui.Button("Styled", ButtonStyle.Glass); }
        Check(Ui.ThemeColor(ThemeColor.Accent) == 0x112233FF && Ui.ThemeMetric(Metric.ButtonRadius) == before && Ui.ThemeMetric(Metric.GlassLight) == 45, "style is taken back");
        Check(Ui.AddTheme("mine") && Ui.SaveTheme(file) && Ui.Theme("liquid") && Ui.ThemeMetric(Metric.Liquid) == 1 && Ui.LoadTheme(file) && Ui.ThemeColor(ThemeColor.Accent) == 0x112233FF, "theme file");
        Ui.Corners(12, 0, 12, 0);
        using (Ui.Glass("bar", 48)) Ui.Button("In glass");
        Ui.DrawGlass(10, 10, 80, 40, 20, 0xFFFFFF20); Ui.DrawGlassPair(new(10, 10, 40, 40), new(55, 10, 40, 40), 20, 16, 0); Ui.DrawRim(10, 10, 80, 40, 20, 1);

        var samples = new float[4800]; for (int i = 0; i < samples.Length; i++) samples[i] = .5f; var mix = new float[9600];
        Ui.ExternalSound(true); Ui.UiSounds(1);
        Check(Ui.Play("no such sound") == 0 && Ui.CreateSound("mine", samples) && Ui.CreateTone("beep", Wave.Triangle, 440, 880, .1f) && !Ui.LoadSound("bad", new byte[] { 1, 2, 3 }), "making sounds");
        int voice = Ui.PlayLoop("mine", pan: -1); Ui.SoundMix(mix, 48000);
        var spectrum = new float[16]; Ui.SoundSpectrum(spectrum);
        Check(voice > 0 && Ui.IsPlaying(voice) && mix[2000] > .1f && Math.Abs(mix[2001]) < .01f && Ui.SoundLevel.Left > Ui.SoundLevel.Right, "playing");
        Ui.SetSound(voice, .5f); Ui.StopSound(); Ui.SoundMix(mix, 48000); Check(!Ui.IsPlaying(voice), "stopping");
        Ui.UiSound(SoundEvent.Click, "beep"); Ui.UiSound(SoundEvent.Click, null); Ui.Visualizer("v");
    }
    Native.mg_frame_end();
    File.Delete(file);
}
{ // forms
    var form = Form.Parse("t", "megui form 1\nform title=T size=300,200\ntoggle on at=0,0 size=300,0 text=On\ninput name at=0,40 size=300,0 value=Ada\ncombo pick at=0,110 size=300,0 items=\"x\\ny\" value=1\nrange span at=0,150 size=300,0 value=20,80\n");
    var events = new List<string>();
    void Draw() { Native.mg_frame_begin(800, 600, 1, 1 / 60f); using (Ui.Window("Form", 500, 500)) using (Ui.Content()) form.Show(); Native.mg_frame_end(); events.AddRange(form.Events); }
    for (int i = 0; i < 30; i++) Draw();
    Check(form.Rect("on", out var at) && !form.Rect("no", out _), "where it is");
    Native.mg_input_mouse(at.X + at.Z - 12, at.Y + at.W / 2); Draw(); Native.mg_input_button(0, 1); Draw(); Native.mg_input_button(0, 0); Draw();
    Check(form.Controls.First() == "on" && form.Gives("on") == "switch" && form.Gives("pick") == "choice" && form.Gives("name") == "text" && form.Gives("nobody") == "", "controls of a form");
    Check(events.SequenceEqual(new[] { "on" }) && form.On("on") && form.Event("on"), "form event");
    Check(form.Text("name") == "Ada" && form.Text("pick") == "y" && form.Number("pick") == 1 && form.Number("span", 1) == 80, "form values");
    Check(form.Set("pick", "x") && form.Set("on", false) && form.Set("name", "Eve") && !form.Set("no", 1) && !form.On("on") && form.Number("pick") == 0 && form.Text("name") == "Eve", "setting form values");
    Check(form.Enable("on", false) && form.Property("on", "enabled") == "false" && form.SetProperty("on", "text", "Off") && !form.SetProperty("on", "nothing", "1") && form.Source.Contains("text=Off") && form.Title == "T" && form.Size.X >= 300, "form properties");
    Native.mg_frame_begin(1200, 800, 1, 1 / 60f); form.Designer(); Native.mg_frame_end();
    string message = ""; try { Form.Parse("bad", "nothing"); } catch (FormatException e) { message = e.Message; } Check(message.Contains("Line 1"), "a wrong form says why");
}
{ // parts of pages
    bool noticed = true, fold = false; int stage = 1, leafed = 3, inside = 0; float see = .5f, atX = 0, atY = 0; string behind = "galaxy"; var none = true;
    void Draw() { Native.mg_frame_begin(800, 900, 1, 1 / 60f); Ui.WindowOpacity(.5f); using (Ui.Window("Parts", 600, 880)) using (Ui.Content()) {
        Ui.Alert("Careful", "Text", Level.Warning, ref noticed); Ui.Alert("Saved"); Ui.Item("at", 0, 1, out var at); atX = at.X + 60; atY = at.Y + 26;
        using (var more = Ui.Fold("More", ref fold, "layers")) if (more.Open) { inside++; Ui.Text("inside"); }
        none &= !Ui.Avatar("Ada Lovelace", 0, Presence.Online) && Ui.Avatars("team", new[] { "Ada", "Grace", "Alan" }, 30, 2) == -1 && !Ui.Steps("s", ref stage, "One", "Two", "Three") && Ui.Breadcrumbs("b", "Home", "Here") == -1 && !Ui.Pages("p", ref leafed, 20);
        Ui.Person("Ada", "Host", Presence.Away); Ui.KeyCaps("Ctrl+K", "Find"); Ui.Skeleton(SkeletonKind.Person); Ui.Empty("inbox", "Nothing", "Later"); none &= !Ui.Opacity("Opacity", ref see) && !Ui.BackgroundPicker("Background", ref behind);
    } Native.mg_frame_end(); }
    for (int i = 0; i < 30; i++) Draw();
    Native.mg_input_mouse(atX, atY); Draw(); Native.mg_input_button(0, 1); Draw(); Native.mg_input_button(0, 0); for (int i = 0; i < 30; i++) Draw();
    Check(fold && inside > 0, "fold opens"); Check(none && noticed && stage == 1 && leafed == 3 && see == .5f && behind == "galaxy", "parts change nothing by themselves");
    Check(Ui.Backgrounds.Count == 182 && Ui.Backgrounds.Contains("plasma") && Ui.BackgroundGroup("ocean") == "Nature" && Ui.BackgroundGroup("nope") == "", "backgrounds");
}
{ // working together
    Form a = Form.Parse("a", "megui form 1\nform title=T size=300,200\nbutton a at=0,0 size=100,30 text=A\n"), b = Form.Parse("b", "megui form 1\nform title=Mine\n");
    Check(a.Opacity(.6f) && a.Property("", "opacity") == "60" && a.SetProperty("a", "opacity", "40") && a.Property("a", "opacity") == "40", "opacity");
    Check(!b.Join("nonsense", "Grace") && a.Sharing == Sharing.Off && a.Members.Count == 0, "no invitation");
    bool Until(Func<bool> ok) { for (int i = 0; i < 4000; i++) { Native.mg_frame_begin(800, 600, 1, 1 / 60f); Native.mg_frame_end(); if (ok()) return true; Thread.Sleep(1); } return false; }
    Check(b.Join(a.Host("Ada", thisComputer: true), "Grace") && Until(() => b.Sharing == Sharing.Joined && a.Members.Count == 2 && b.Title == "T"), "joining: " + b.SharingMessage);
    Check(a.Sharing == Sharing.Hosting && b.Members[0].Name == "Ada" && a.Members[1].Name == "Grace", "members");
    Check(b.SetProperty("a", "text", "Changed") && Until(() => a.Property("a", "text") == "Changed"), "a change arrives");
    a.Leave(); Check(Until(() => b.Sharing == Sharing.Off) && b.Title == "T", "leaving");
}
{ // the controls of 1.13
    int part = 1, asked = -1, slot = 1, hour = 9, minute = 30, year = 2026, month = 12, day = 24; string code = "12", secret = "abc"; Vector2 stick = default; float[] bands = { 3, 0 }; bool none = true;
    for (int i = 0; i < 30; i++)
    {
        Native.mg_frame_begin(800, 900, 1, 1 / 60f);
        using (Ui.Window("New", 600, 880)) using (Ui.Content())
        {
            none &= !Ui.Segmented("Size", ref part, "S", "M", "L") && !Ui.Pin("Code", ref code, 4) && !Ui.Password("Password", ref secret) && !Ui.Clock("Time", ref hour, ref minute) && !Ui.Calendar("Day", ref year, ref month, ref day)
                && !Ui.Joystick("Move", ref stick) && !Ui.Hold("Delete", "trash") && !Ui.Price("Plus", "$4", "a month", "Choose", "Popular", "All themes", "-Support") && !Ui.Faq("Help", new[] { "How?", "Why?" }, new[] { "Like this", "Because" }, ref asked)
                && !Ui.Slots("Bag", new[] { "sword", "", "heart" }, ref slot, 0, new[] { 1, 0, 5 }) && !Ui.Equalizer("Sound", bands, new[] { "60", "1k" });
            Ui.Bubble("Hello", true, "Nova", "10:02"); Ui.Countdown("Starts", 3700); Ui.Ticker("news", "Hello"); Ui.Activity("log", 0, "Built | all | now"); Ui.Qr("Link", "https://example.com"); Ui.Health("Life", 20);
            {
                float n = 3, way = 90, turn = 20, at = 5; bool on = true, plays = true, mic = false; int one = 1;
                Check(!Ui.Stepper("Count", ref n, 0, 9) && !Ui.Like("Like", ref on, 4) && !Ui.Swatches("Color", new uint[] { 0xFF0000FF, 0x00FF00FF }, ref one) && !Ui.Compass("Way", ref way) && Ui.Player("song", "Title", "Artist", ref at, 60, ref plays) == PlayerAction.None && !Ui.CodeBox("Code", "int x;"), "new controls are quiet");
                Check(!Ui.Carousel("Cards", new[] { "star | A | B", "heart | C | D" }, ref one) && !Ui.Wheel("Wheel", new[] { "a", "b", "c" }, ref one) && !Ui.Model("Body", ModelShape.Gem, ref turn, ModelStyle.Both) && !Ui.MicrophoneButton("Mic", ref mic) && !Ui.Voice("Ada", "", 0, VoiceStyle.Orb), "more of them");
                Check(n == 3 && way == 90 && turn == 20 && one == 1 && on && plays && !mic, "and change nothing");
                Ui.Battery("Power", 40, true); Ui.Quote("Well said", "Ada"); Ui.Quote("Alone"); Ui.Trend("Sales", "12", "-3%", new float[] { 1, 3, 2 });
                using (Ui.Mask(MaskShape.Star, 20, Sides.Left | Sides.Bottom)) Ui.Button("Cut");
            }
            Ui.Radar("Skills", new[] { "Speed", "Power", "Luck" }, new float[] { 3, 5, 2 }); Ui.Levels("Now"); Ui.Levels("Level", new float[] { .2f, .9f }, 0, LevelsStyle.Dots);
        }
        Native.mg_frame_end();
    }
    Check(none && part == 1 && asked == -1 && slot == 1 && hour == 9 && day == 24 && code == "12" && secret == "abc" && bands[0] == 3, "the new controls change nothing by themselves");
    Check(Ui.PasswordStrength("") == 0 && Ui.PasswordStrength("abc") < Ui.PasswordStrength("Correct-horse-7-battery"), "password strength");
    Check(Ui.MicrophoneState == MicrophoneState.Off && Ui.MicrophoneLevel == 0 && !Ui.MicrophoneSpeaking && Ui.MicrophoneRead(new float[64]) == 0, "nothing listens");
    Check(Ui.BloomPresets.Contains("neon") && Ui.BloomPreset("neon") && !Ui.BloomPreset("nope") && Ui.BloomPreset("none") && Ui.GlassPresets.Contains("ice") && Ui.ThemeGroup("violet") != "", "presets of light and glass");
    Check(Form.FromCode("code", "using MeGUI;\nvar form = Form.Parse(\"form\", @\"megui form 1\nform title=A size=300,200\nbutton go at=0,0 size=90,34 text=Go\n\");\n").Controls.Contains("go"), "a form out of its program");
    Check(Ui.SoundPacks.Contains("arcade") && Ui.SoundPack("arcade") && Ui.SoundPack("usual") && !Ui.SoundPack("nope") && Ui.Soundtracks.Count == 43 && Ui.Soundtrack(Ui.Soundtracks[0].Name) && Ui.Soundtrack("") && Ui.Sounds.Any(s => s.Name == "success"), "sound packs and soundtracks");
    Check(!Ui.OpenLink("file:///nope") && Ui.ParseTheme("mine", Ui.ThemeText) && Ui.Themes.Contains("mine"), "links and themes");
    Check(Ui.Presets.Count == 200 && Ui.Presets.Count(p => p.Whole) == 119, "presets");
    var form = Form.Parse("preset", Ui.Presets.First(p => p.Whole).Text); int before = form.Controls.Count(), added = form.Insert(Ui.Presets.First(p => !p.Whole).Text, "", 10, 10);
    Check(added > 0 && form.Controls.Count() == before + added && !form.Animations.Any() && !form.Playing() && !form.Play("nope"), "insert");
    var shop = Form.Parse("shop", "megui project 1\nproject title=Shop start=home\n==== home\nmegui form 1\nform title=Home size=300,200\nlist l at=0,0 size=100,90 items=a\n==== cart\nmegui form 1\nform title=Cart size=300,200\n");
    Check(shop.Pages.SequenceEqual(new[] { "home", "cart" }) && shop.Items("home/l", new[] { "one", Form.Line("a|b\nc##d") }) && shop.Property("home/l", "items") == "one\na/b c# #d", "pages and items");
    Check(shop.Go("cart") && shop.Page == "cart" && shop.Back() && shop.Page == "home" && !shop.Go("nope"), "going from page to page");
}
Native.mg_embed_shutdown();
Console.WriteLine($"{checks} checks, {failed} failed on {System.Runtime.InteropServices.RuntimeInformation.FrameworkDescription}");
return failed == 0 ? 0 : 1;

enum Fruit { Apple, Banana, Cherry }
