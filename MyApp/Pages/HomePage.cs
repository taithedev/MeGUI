public sealed class HomePage(MyApp app) : Page(app, "home")
{
    public override void Fill()
    {
        Set("hello", Data.Me == "" ? "Welcome" : "Welcome, " + Data.Me);
        Set("count", Data.People.Count.ToString());
        Set("clicks", Data.Clicks.ToString());
    }
    public override void Frame()
    {
        if (Event("click")) { Data.Clicks++; App.Changed(); }
    }
}
