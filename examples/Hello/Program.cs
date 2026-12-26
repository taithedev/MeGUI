using MeGUI;

bool enabled = true;
float volume = 0.6f;
string name = "";

Ui.Run("Hello MeGUI", 460, 380, () =>
{
    using var window = Ui.Window("Hello");
    using (Ui.Header())
    {
        Ui.Title("Hello MeGUI", "Your first window");
        Ui.HeaderRight();
        Ui.WindowControls();
    }
    using (Ui.Content())
    {
        using (Ui.Card("Sound", "volume", ref enabled))
            Ui.Slider("Volume", ref volume, 0, 1);

        using (Ui.Card("Profile", "user"))
        {
            Ui.Input("Name", ref name, "Type your name");
            if (Ui.Button("Say hello", ButtonStyle.Accent))
                Ui.Notify(Level.Success, "Hello!", name == "" ? "Nice to meet you." : name);
        }
    }
});
