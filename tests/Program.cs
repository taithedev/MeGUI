// Headless tests for the .NET layer. The core has its own suite on the cpp branch.
using System.Numerics;
using MeGUI;

int failed = 0, checks = 0;
void Check(bool ok, string what) { checks++; if (!ok) { failed++; Console.WriteLine("  FAILED " + what); } }

unsafe { Check(Native.mg_embed_init(null) == 1, "starts without a window"); }
Check(Ui.Version == "1.0.0", "version");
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
Native.mg_embed_shutdown();
Console.WriteLine($"{checks} checks, {failed} failed");
return failed == 0 ? 0 : 1;

enum Fruit { Apple, Banana, Cherry }
