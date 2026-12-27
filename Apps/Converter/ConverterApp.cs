using System.Globalization;
using MeGUI;

/// <summary>Turns one unit into another.</summary>
public sealed class ConverterApp : FormApp
{
    // one of them is this many of the base unit; temperatures have a start of their own
    private static readonly (string Kind, (string Unit, double Size, double Start)[] Units)[] All =
    [
        ("Length", [("m", 1, 0), ("km", 1000, 0), ("cm", .01, 0), ("mm", .001, 0), ("mile", 1609.344, 0), ("yard", .9144, 0), ("foot", .3048, 0), ("inch", .0254, 0), ("sea mile", 1852, 0)]),
        ("Weight", [("kg", 1, 0), ("g", .001, 0), ("t", 1000, 0), ("pound", .45359237, 0), ("ounce", .028349523125, 0)]),
        ("Temperature", [("°C", 1, 273.15), ("°F", 5 / 9.0, 459.67 * 5 / 9), ("K", 1, 0)]),
        ("Speed", [("km/h", 1 / 3.6, 0), ("m/s", 1, 0), ("mph", .44704, 0), ("knot", 1852 / 3600.0, 0)]),
        ("Volume", [("l", 1, 0), ("ml", .001, 0), ("m³", 1000, 0), ("US gallon", 3.785411784, 0), ("US cup", .2365882365, 0), ("UK pint", .56826125, 0)]),
        ("Area", [("m²", 1, 0), ("km²", 1e6, 0), ("hectare", 1e4, 0), ("acre", 4046.8564224, 0), ("square foot", .09290304, 0)]),
        ("Data", [("MB", 1e6, 0), ("byte", 1, 0), ("KB", 1e3, 0), ("GB", 1e9, 0), ("TB", 1e12, 0), ("KiB", 1024, 0), ("MiB", 1048576, 0), ("GiB", 1073741824, 0)]),
        ("Time", [("minute", 60, 0), ("second", 1, 0), ("hour", 3600, 0), ("day", 86400, 0), ("week", 604800, 0), ("year", 31557600, 0)]),
    ];
    private int _kind, _from, _to = 6;
    public ConverterApp() : base("Converter.megui") { }
    protected override void Fill() { Form.Items("kind", All.Select(a => a.Kind)); Form.Set("kind", _kind); Units(); }

    protected override void Frame()
    {
        if (Form.Event("kind")) { _kind = (int)Form.Number("kind"); _from = 0; _to = 1; Units(); }
        if (Form.Event("from")) _from = (int)Form.Number("from");
        if (Form.Event("to")) _to = (int)Form.Number("to");
        if (Form.Event("swap")) { (_from, _to) = (_to, _from); Units(); }
        if (Form.Events.Any()) Show();
    }
    private void Units() { foreach (string c in new[] { "from", "to" }) Form.Items(c, All[_kind].Units.Select(u => u.Unit)); Form.Set("from", _from); Form.Set("to", _to); Show(); }
    private static string Say(double v) => v.ToString("G9", CultureInfo.CurrentCulture);
    public static double Convert(int kind, int from, int to, double v) { var (a, b) = (All[kind].Units[from], All[kind].Units[to]); return from == to ? v : (v * a.Size + a.Start - b.Start) / b.Size; }
    private void Show()
    {
        bool ok = double.TryParse(Form.Text("value"), NumberStyles.Float, CultureInfo.CurrentCulture, out double v) || double.TryParse(Form.Text("value"), NumberStyles.Float, CultureInfo.InvariantCulture, out v);
        Form.Set("result", ok ? $"{Say(Convert(_kind, _from, _to, v))} {All[_kind].Units[_to].Unit}" : "Type a number");
        Form.Items("all", new[] { "Unit|Value" }.Concat(All[_kind].Units.Select((u, k) => $"{u.Unit}|{(ok ? Say(Convert(_kind, _from, k, v)) : "")}")));
    }
}
