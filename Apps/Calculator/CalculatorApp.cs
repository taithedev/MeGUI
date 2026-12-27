using System.Globalization;
using MeGUI;

/// <summary>Works out what is typed, or put together with the buttons.</summary>
public sealed class CalculatorApp : FormApp
{
    private static readonly Dictionary<string, string> Keys = new() { ["open"] = "(", ["close"] = ")", ["divide"] = "/", ["times"] = "*", ["minus"] = "-", ["plus"] = "+", ["point"] = ".", ["percent"] = "%" };
    private readonly List<(string Sum, string Result)> _history = [];

    public CalculatorApp() : base("Calculator.megui") { for (int k = 0; k < 10; k++) Keys["n" + k] = k.ToString(); }
    protected override void Fill() { Show(); History(); }

    protected override void Frame()
    {
        foreach (string e in Form.Events.ToArray())
            if (Keys.TryGetValue(e, out string? k)) { Form.Set("sum", Form.Text("sum") + k); Show(); }
        if (Form.Event("clear")) { Form.Set("sum", ""); Show(); }
        if (Form.Event("sum")) Show();
        if (Form.Event("equals"))
        {
            string sum = Form.Text("sum").Trim();
            if (sum != "" && Calculate(sum, out decimal v) == null) { _history.Insert(0, (sum, Say(v))); if (_history.Count > 50) _history.RemoveAt(50); Form.Set("sum", Say(v)); History(); }
            Show();
        }
        if (Form.Event("history") && (int)Form.Number("history") is var h && h < _history.Count) { Form.Set("sum", _history[h].Sum); Show(); }
    }
    private void Show() { string sum = Form.Text("sum"); Form.Set("result", sum.Trim() == "" ? "0" : Calculate(sum, out decimal v) ?? Say(v)); }
    private void History() { if (_history.Count > 0) Form.Items("history", _history.Select(h => Form.Line($"{h.Sum} = {h.Result}"))); }
    private static string Say(decimal v) => v.ToString("0.############", CultureInfo.InvariantCulture);

    /// <summary>Returns what is wrong, or null. Knows + - * / % ( ) and the usual order.</summary>
    public static string? Calculate(string sum, out decimal value)
    {
        value = 0;
        int p = 0, deep = 0;
        try { value = Add(); return p < sum.Length ? "What is " + sum[p] + "?" : null; }
        catch (FormatException) { return "Not complete"; }
        catch (DivideByZeroException) { return "Not by 0"; }
        catch (OverflowException) { return "Too large"; }

        char Next() { while (p < sum.Length && sum[p] == ' ') p++; return p < sum.Length ? sum[p] : '\0'; }
        decimal Add() { decimal v = Times(); while (Next() is '+' or '-') { bool plus = sum[p++] == '+'; decimal w = Times(); v = plus ? v + w : v - w; } return v; }
        decimal Times() { decimal v = One(); while (Next() is '*' or '/') { bool times = sum[p++] == '*'; decimal w = One(); v = times ? v * w : v / w; } return v; }
        decimal One()
        {
            if (++deep > 200) throw new FormatException();
            decimal v;
            char c = Next();
            if (c == '-') { p++; v = -One(); }
            else if (c == '+') { p++; v = One(); }
            else if (c == '(') { p++; v = Add(); if (Next() != ')') throw new FormatException(); p++; }
            else { int a = p; while (p < sum.Length && (char.IsAsciiDigit(sum[p]) || sum[p] == '.')) p++; v = decimal.Parse(sum[a..p], NumberStyles.AllowDecimalPoint, CultureInfo.InvariantCulture); }
            while (Next() == '%') { p++; v /= 100; }
            deep--;
            return v;
        }
    }
}
