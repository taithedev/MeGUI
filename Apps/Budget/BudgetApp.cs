using System.Globalization;
using MeGUI;

/// <summary>What was earned and spent, and on what.</summary>
public sealed class BudgetApp : FormApp
{
    public sealed class Entry { public DateTime Date { get; set; } public string What { get; set; } = ""; public string Group { get; set; } = ""; public decimal Amount { get; set; } }
    public sealed class Data { public List<Entry> Entries { get; set; } = []; }

    private readonly Data _data = Store.Load<Data>("MeGUI Budget");
    public decimal Left => _data.Entries.Sum(e => e.Amount);

    public BudgetApp() : base("Budget.megui") { }
    protected override void Fill() => Show();

    protected override void Frame()
    {
        if (Form.Event("spent")) Add(-1);
        if (Form.Event("earned")) Add(1);
        int k = _data.Entries.Count - 1 - (int)Form.Number("list"); // the newest is on top
        if (Form.Event("delete") && k >= 0 && k < _data.Entries.Count) { _data.Entries.RemoveAt(k); Changed(); }
    }
    private void Add(int sign)
    {
        decimal amount = Math.Round((decimal)Form.Number("amount"), 2);
        if (amount <= 0) { Ui.Notify(Level.Warning, "The amount is missing"); return; }
        string what = Form.Text("what").Trim(), group = Form.Text("group");
        _data.Entries.Add(new Entry { Date = DateTime.Today, What = what == "" ? group : what, Group = group, Amount = sign * amount });
        Form.Set("what", "");
        Changed();
    }
    private void Changed() { Store.Save("MeGUI Budget", _data); Show(); }
    private static string Money(decimal v) => v.ToString("N2", CultureInfo.CurrentCulture);
    private void Show()
    {
        Form.Set("left", Money(Left)); Form.Set("in", Money(_data.Entries.Where(e => e.Amount > 0).Sum(e => e.Amount))); Form.Set("out", Money(-_data.Entries.Where(e => e.Amount < 0).Sum(e => e.Amount)));
        Form.Items("list", new[] { "Date|What|Group|Amount" }.Concat(_data.Entries.AsEnumerable().Reverse().Select(e => $"{e.Date:d}|{Form.Line(e.What)}|{Form.Line(e.Group)}|{Money(e.Amount)}")));
        var groups = _data.Entries.Where(e => e.Amount < 0).GroupBy(e => e.Group).Select(g => (g.Key, Sum: -g.Sum(e => e.Amount))).OrderByDescending(g => g.Sum).ToList();
        Form.Items("groups", groups.Count == 0 ? ["Nothing yet = 1"] : groups.Select(g => $"{Form.Line(g.Key)} = {g.Sum.ToString(CultureInfo.InvariantCulture)}"));
        Form.Enable("delete", _data.Entries.Count > 0);
    }
}
