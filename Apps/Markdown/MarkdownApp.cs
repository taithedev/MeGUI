using MeGUI;

/// <summary>Markdown on the left, how it looks on the right.</summary>
public sealed class MarkdownApp : FormApp
{
    public sealed class Data { public string Path { get; set; } = ""; public string Text { get; set; } = "# Hello\n\nWrite **here** and look *there*.\n\n- One\n- Two\n"; }
    private const int MostBytes = 60000; // of a text area
    private readonly Data _data = Store.Load<Data>("MeGUI Markdown");
    private bool _new; // not saved in its file yet

    public MarkdownApp() : base("Markdown.megui") { }
    protected override void Fill() { Form.Set("path", _data.Path); Form.Set("text", _data.Text); Show(); }

    protected override void Frame()
    {
        if (Form.Event("text")) { _data.Text = Form.Text("text"); _new = true; Show(); }
        if (Form.Event("path")) _data.Path = Form.Text("path").Trim().Trim('"');
        if (Form.Event("open")) Try("open", () =>
        {
            if (new FileInfo(_data.Path).Length > MostBytes) throw new IOException("It is larger than 60 KB.");
            _data.Text = File.ReadAllText(_data.Path).ReplaceLineEndings("\n");
            _new = false;
            Form.Set("text", _data.Text); Show();
        });
        if (Form.Event("save") || Ui.Shortcut('S', Mods.Ctrl)) Try("save", () => { File.WriteAllText(_data.Path, _data.Text); _new = false; Show(); Ui.Notify(Level.Success, "Saved", _data.Path, 3); });
    }
    /// <summary>What was not saved is there again next time.</summary>
    protected override void Closed() => Store.Save("MeGUI Markdown", _data);
    private void Try(string what, Action act)
    {
        if (_data.Path == "") { Ui.Notify(Level.Info, "Type the path of the file first"); return; }
        try { act(); }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException or ArgumentException or NotSupportedException) { Ui.Notify(Level.Error, $"Could not {what} it", e.Message, 6); }
    }
    private void Show()
    {
        Form.SetProperty("look", "text", _data.Text);
        int words = _data.Text.Split((char[]?)null, StringSplitOptions.RemoveEmptyEntries).Count(w => w.Any(char.IsLetterOrDigit));
        Form.Set("status", $"{words} words, {_data.Text.Length} characters{(_new ? ", not saved in the file yet" : "")}");
    }
}
