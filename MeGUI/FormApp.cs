#nullable enable
using System;
using System.IO;
using System.Text.Json;

namespace MeGUI;

/// <summary>A program with a form. Put your data into the form in <see cref="Fill"/>, and react to the user in <see cref="Frame"/>.</summary>
public abstract class FormApp
{
    public Form Form { get; }
    private bool _filled;
    protected FormApp(string file) => Form = Form.Load(file);

    /// <summary>Puts the data into the controls: at the start, and after you changed the form in the designer.</summary>
    protected virtual void Fill() { }
    /// <summary>Runs with every frame. Ask here what the user did: <c>if (Form.Event("save")) ...</c></summary>
    protected abstract void Frame();
    /// <summary>The window was closed.</summary>
    protected virtual void Closed() { }

    public void Run(AppFlags flags = AppFlags.Borderless)
    {
        try { Form.Run(Step, flags); } finally { Closed(); }
    }
    /// <summary>One frame, after the form was drawn.</summary>
    public void Step()
    {
        if (!_filled || Form.Changed) { _filled = true; Fill(); }
        Frame();
    }
}

/// <summary>Keeps data of the program as a JSON file in the user's own folder.</summary>
public static class Store
{
    /// <summary>Where the files are. %APPDATA% unless you change it.</summary>
    public static string Folder { get; set; } = Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData, Environment.SpecialFolderOption.Create);
    private static readonly JsonSerializerOptions Options = new() { WriteIndented = true };
    private static string File(string app) => Path.Combine(Folder, app, "data.json");

    /// <summary>What was saved, or something new. A file that cannot be read is kept as data.broken.json.</summary>
    public static T Load<T>(string app) where T : new()
    {
        string f = File(app);
        try { return System.IO.File.Exists(f) ? JsonSerializer.Deserialize<T>(System.IO.File.ReadAllText(f)) ?? new T() : new T(); }
        catch (JsonException) { System.IO.File.Copy(f, Path.ChangeExtension(f, "broken.json"), true); return new T(); }
    }
    /// <summary>The old file stays until the new one is complete, so nothing is lost when the computer stops in between.</summary>
    public static void Save<T>(string app, T data)
    {
        string f = File(app);
        Directory.CreateDirectory(Path.GetDirectoryName(f)!);
        System.IO.File.WriteAllText(f + ".new", JsonSerializer.Serialize(data, Options));
        System.IO.File.Move(f + ".new", f, true);
    }
}
