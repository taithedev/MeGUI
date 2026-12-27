using MeGUI;

public sealed class PeoplePage(MyApp app) : Page(app, "people")
{
    public override void Fill() => Form.Items(In("list"), new[] { "Name|Email" }.Concat(Data.People.Select(p => Form.Line(p.Name) + "|" + Form.Line(p.Email))));

    public override void Frame()
    {
        if (Event("add"))
        {
            string name = Text("name").Trim(), email = Text("email").Trim();
            if (name == "" || !email.Contains('@')) { Ui.Notify(Level.Warning, "A name and an email address are needed"); return; }
            Data.People.Add(new Data.Person(name, email));
            Set("name", ""); Set("email", "");
            App.Changed();
        }
        int k = (int)Form.Number(In("list"));
        if (Event("delete") && k >= 0 && k < Data.People.Count) { Data.People.RemoveAt(k); App.Changed(); }
    }
}
