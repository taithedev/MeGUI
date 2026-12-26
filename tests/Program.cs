// Headless tests for the .NET layer. The core has its own suite on the cpp branch.
using System.Numerics;
using MeGUI;

int failed = 0, checks = 0;
void Check(bool ok, string what) { checks++; if (!ok) { failed++; Console.WriteLine("  FAILED " + what); } }

unsafe { Check(Native.mg_embed_init(null) == 1, "starts without a window"); }
Check(Ui.Version == "1.3.0", "version");
Check(Ui.Themes.Count == 10 && Ui.Themes.Contains("violet"), "theme names");
Check(Ui.Icons.Count() >= 70 && Ui.Icons.Contains("home"), "icon names");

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
unsafe { DrawList* d = Native.mg_draw_data(); Check(d->InstanceCount > 20 && d->InstanceSize == 80 && d->Commands[0].Count > 0 && d->Bloom == 1, "draw data"); }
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
    Check(o.X == 916 && o.PixelWidth == (int)o.Width && System.Runtime.InteropServices.Marshal.PtrToStringUTF8((nint)o.Title) == "Side, More", "its place and title");
}
Native.mg_embed_shutdown();
Console.WriteLine($"{checks} checks, {failed} failed");
return failed == 0 ? 0 : 1;

enum Fruit { Apple, Banana, Cherry }
