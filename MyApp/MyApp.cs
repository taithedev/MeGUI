using MeGUI;

/// <summary>Your program. The form with its pages is MyApp.megui; what each page does is in Pages.</summary>
public sealed class MyApp : FormApp
{
    public Data Data { get; private set; } = Store.Load<Data>("MyApp");
    private readonly Page[] _pages;

    public MyApp() : base("MyApp.megui") => _pages = [new HomePage(this), new PeoplePage(this), new SettingsPage(this)];

    protected override void Fill() { foreach (Page p in _pages) p.Fill(); }
    protected override void Frame() { foreach (Page p in _pages) p.Frame(); }

    /// <summary>Call it after you changed something in <see cref="Data"/>.</summary>
    public void Changed() { Store.Save("MyApp", Data); Fill(); }
    public void Forget() { Data = new Data(); Changed(); }
}

/// <summary>What the program remembers.</summary>
public sealed class Data
{
    public sealed record Person(string Name, string Email);
    public string Me { get; set; } = "";
    public string Theme { get; set; } = "graphite";
    public string Music { get; set; } = "";
    public bool Sounds { get; set; } = true;
    public int Clicks { get; set; }
    public List<Person> People { get; set; } = [];
}

/// <summary>One page. Inside of it, controls have their short names.</summary>
public abstract class Page(MyApp app, string name)
{
    protected MyApp App { get; } = app;
    protected Data Data => App.Data;
    protected Form Form => App.Form;
    protected string In(string control) => name + "/" + control;
    protected bool Event(string control) => Form.Event(In(control));
    protected string Text(string control) => Form.Text(In(control));
    protected void Set(string control, string text) => Form.Set(In(control), text);
    public virtual void Fill() { }
    public abstract void Frame();
}
