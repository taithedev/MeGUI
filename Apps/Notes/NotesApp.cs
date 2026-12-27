using MeGUI;

/// <summary>Notes that save themselves.</summary>
public sealed class NotesApp : FormApp
{
    public sealed class Note { public string Title { get; set; } = ""; public string Text { get; set; } = ""; public DateTime Changed { get; set; } = DateTime.Now; }
    public sealed class Data { public List<Note> Notes { get; set; } = []; }

    private readonly Data _data = Store.Load<Data>("MeGUI Notes");
    private List<Note> _shown = [];
    private Note? _open;
    private DateTime? _save; // when to write the file

    public NotesApp() : base("Notes.megui") { if (_data.Notes.Count == 0) _data.Notes.Add(new Note { Title = "Welcome", Text = "Write here. Everything is saved by itself." }); }

    protected override void Fill() { List(); Open(_open ?? _shown.FirstOrDefault()); }

    protected override void Frame()
    {
        if (Form.Event("find")) List();
        if (Form.Event("list") && (int)Form.Number("list") is var k && k >= 0 && k < _shown.Count) Open(_shown[k]);
        if (Form.Event("new")) { var n = new Note { Title = "New note" }; _data.Notes.Add(n); Form.Set("find", ""); Open(n); List(); Later(); }
        if (Form.Event("delete") && _open != null) { _data.Notes.Remove(_open); _open = null; List(); Open(_shown.FirstOrDefault()); Later(); }
        if (_open != null && (Form.Event("title") || Form.Event("text"))) { _open.Title = Form.Text("title"); _open.Text = Form.Text("text"); _open.Changed = DateTime.Now; List(); Later(); }
        if (_save <= DateTime.Now) Write();
    }
    protected override void Closed() { if (_save != null) Write(); }

    private void Later() { _save = DateTime.Now.AddSeconds(1); Form.Set("status", "Saving..."); }
    private void Write() { _save = null; Store.Save("MeGUI Notes", _data); Form.Set("status", $"Saved. {_data.Notes.Count} notes"); }
    private void Open(Note? n)
    {
        _open = n;
        Form.Set("title", n?.Title ?? ""); Form.Set("text", n?.Text ?? "");
        foreach (string c in new[] { "title", "text", "delete" }) Form.Enable(c, n != null);
        Form.Set("list", _shown.IndexOf(n!));
    }
    private void List()
    {
        string find = Form.Text("find").Trim();
        _shown = [.. _data.Notes.Where(n => (n.Title + "\n" + n.Text).Contains(find, StringComparison.CurrentCultureIgnoreCase)).OrderByDescending(n => n.Changed)];
        Form.Items("list", _shown.Select(n => n.Title.Trim() == "" ? "Without a title" : Form.Line(n.Title)));
        Form.Set("list", _shown.IndexOf(_open!));
    }
}
