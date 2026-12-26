using MeGUI;
bool on = true; float v = .6f; int n = 0;
Ui.Run("t", 460, 380, () => { using var w = Ui.Window("Hello"); using (Ui.Content()) using (Ui.Card("Sound", "volume", ref on)) Ui.Slider("Volume", ref v, 0, 1); if (++n > 5) Ui.Quit(); }, AppFlags.Hidden);
Console.WriteLine($"{Ui.Version}, {Native.mg_icon_count()} icons, {n} frames, from {string.Join(' ', Directory.GetFiles(AppContext.BaseDirectory, "megui_native*", SearchOption.AllDirectories).Select(p => Path.GetRelativePath(AppContext.BaseDirectory, p)))}");
