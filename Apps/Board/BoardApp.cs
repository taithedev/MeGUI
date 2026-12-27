using MeGUI;

/// <summary>Cards in three columns.</summary>
public sealed class BoardApp : FormApp
{
    public sealed class Data { public List<List<string>> Columns { get; set; } = [["Click a card"], ["Move it with the arrows"], ["Look around"]]; }
    private static readonly string[] Names = ["todo", "doing", "done"];
    private readonly Data _data = Store.Load<Data>("MeGUI Board");
    private int _column, _card = -1;

    public BoardApp() : base("Board.megui") { while (_data.Columns.Count < 3) _data.Columns.Add([]); }
    protected override void Fill() => Show();

    protected override void Frame()
    {
        for (int c = 0; c < 3; c++) if (Form.Event(Names[c])) { _column = c; _card = (int)Form.Number(Names[c]); Show(); }
        if (Form.Event("add") && Form.Text("what").Trim() is { Length: > 0 } what) { _data.Columns[0].Add(what); (_column, _card) = (0, _data.Columns[0].Count - 1); Form.Set("what", ""); Changed(); }
        if (_card < 0 || _card >= _data.Columns[_column].Count) return;
        List<string> here = _data.Columns[_column];
        if (Form.Event("left") && _column > 0) To(_column - 1, int.MaxValue);
        else if (Form.Event("right") && _column < 2) To(_column + 1, int.MaxValue);
        else if (Form.Event("up") && _card > 0) To(_column, _card - 1);
        else if (Form.Event("down") && _card < here.Count - 1) To(_column, _card + 1);
        else if (Form.Event("delete")) { here.RemoveAt(_card); _card = Math.Min(_card, here.Count - 1); Changed(); }
    }
    private void To(int column, int place)
    {
        string card = _data.Columns[_column][_card];
        _data.Columns[_column].RemoveAt(_card);
        _column = column; _card = Math.Min(place, _data.Columns[column].Count);
        _data.Columns[column].Insert(_card, card);
        Changed();
    }
    private void Changed() { Store.Save("MeGUI Board", _data); Show(); }
    private void Show()
    {
        for (int c = 0; c < 3; c++) { Form.Items(Names[c], _data.Columns[c].Select(Form.Line)); Form.Set(Names[c], c == _column ? _card : -1); }
        bool any = _card >= 0;
        Form.Enable("left", any && _column > 0); Form.Enable("right", any && _column < 2); Form.Enable("delete", any);
        Form.Enable("up", any && _card > 0); Form.Enable("down", any && _card < _data.Columns[_column].Count - 1);
    }
}
