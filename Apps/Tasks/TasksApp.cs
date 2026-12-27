using MeGUI;

/// <summary>Things to do. They stay until they are deleted.</summary>
public sealed class TasksApp : FormApp
{
    public sealed class Task { public string What { get; set; } = ""; public bool Done { get; set; } }
    public sealed class Data { public List<Task> Tasks { get; set; } = []; }

    private readonly Data _data = Store.Load<Data>("MeGUI Tasks");
    private List<Task> _shown = [];

    public TasksApp() : base("Tasks.megui") { }
    protected override void Fill() => List();

    protected override void Frame()
    {
        if (Form.Event("add") && Form.Text("what").Trim() is { Length: > 0 } what)
        {
            _data.Tasks.Add(new Task { What = what });
            Form.Set("what", "");
            Changed();
        }
        if (Form.Event("show")) List();
        if (Chosen is { } t)
        {
            if (Form.Event("done")) { t.Done = !t.Done; if (t.Done) Ui.Sound("success", .6f); Changed(); }
            if (Form.Event("delete")) { _data.Tasks.Remove(t); Changed(); }
        }
        if (Form.Event("list")) Buttons();
    }
    private Task? Chosen => (int)Form.Number("list") is var k && k >= 0 && k < _shown.Count ? _shown[k] : null;
    private void Changed() { Store.Save("MeGUI Tasks", _data); List(); }
    private void List()
    {
        int show = (int)Form.Number("show"), at = (int)Form.Number("list"); // bit 0: open ones, bit 1: done ones
        _shown = [.. _data.Tasks.Where(t => (show & (t.Done ? 2 : 1)) != 0)];
        Form.Items("list", _shown.Select(t => (t.Done ? "Done: " : "") + Form.Line(t.What)));
        Form.Set("list", Math.Clamp(at, 0, Math.Max(0, _shown.Count - 1)));
        Form.Set("progress", _data.Tasks.Count == 0 ? 0 : (float)_data.Tasks.Count(t => t.Done) / _data.Tasks.Count);
        Buttons();
    }
    private void Buttons()
    {
        Form.Enable("done", Chosen != null); Form.Enable("delete", Chosen != null);
        Form.SetProperty("done", "text", Chosen is { Done: true } ? "Not done yet" : "Done");
    }
}
