using System.Security.Cryptography;
using MeGUI;

/// <summary>Makes passwords with the random numbers the system uses for its own secrets. Nothing is saved or sent.</summary>
public sealed class PasswordsApp : FormApp
{
    private static readonly (string Control, string Signs)[] Kinds = [("small", "abcdefghijklmnopqrstuvwxyz"), ("capital", "ABCDEFGHIJKLMNOPQRSTUVWXYZ"), ("digits", "0123456789"), ("signs", "!#$%&*+-=?@_~.,:;")];
    public PasswordsApp() : base("Passwords.megui") { }
    protected override void Fill() => Make();

    protected override void Frame()
    {
        if (Form.Event("copy") && Form.Text("password") is { Length: > 0 } p) { Ui.Clipboard = p; Ui.Notify(Level.Success, "Copied", "Anything you copy next takes its place.", 3); }
        else if (Form.Events.Any(e => e is not "copy" and not "password")) Make();
    }
    private void Make()
    {
        var sets = Kinds.Where(k => Form.On(k.Control)).Select(k => Form.On("clear") ? string.Concat(k.Signs.Except("lI1O0o")) : k.Signs).ToArray();
        int length = (int)MathF.Round(Form.Number("length"));
        string password = Password(sets, length);
        double bits = sets.Length == 0 ? 0 : length * Math.Log2(sets.Sum(s => s.Length));
        Form.Set("password", password);
        Form.Set("strength", (float)Math.Min(1, bits / 100));
        Form.Set("says", sets.Length == 0 ? "Choose at least one kind of character" : bits < 50 ? "Weak: make it longer" : bits < 75 ? "Good for things that lock after a few tries" : "Very strong");
        Form.Enable("copy", password != "");
    }
    /// <summary>At least one of each kind, and all in a random order.</summary>
    public static string Password(string[] sets, int length)
    {
        if (sets.Length == 0) return "";
        char[] p = new char[Math.Max(length, sets.Length)];
        string all = string.Concat(sets);
        for (int k = 0; k < p.Length; k++) { string from = k < sets.Length ? sets[k] : all; p[k] = from[RandomNumberGenerator.GetInt32(from.Length)]; }
        RandomNumberGenerator.Shuffle(p.AsSpan());
        return new string(p);
    }
}
