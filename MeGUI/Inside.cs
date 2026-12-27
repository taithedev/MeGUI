#nullable enable
using System;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;

namespace MeGUI;

/// <summary>Gets the native library and the forms out of the program they are in.</summary>
internal static class Inside
{
    private static readonly Assembly Me = typeof(Inside).Assembly;

    /// <summary>Windows can only load a library from a file, so it is written once for each version, in the user's own local folder.</summary>
    public static nint Library()
    {
        using Stream? s = Me.GetManifestResourceStream("megui_native");
        if (s == null) return 0;
        byte[] all = new byte[s.Length];
        s.ReadExactly(all);
        string folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData, Environment.SpecialFolderOption.Create), "Temp", "ui-" + Convert.ToHexString(SHA256.HashData(all))[..16]);
        string file = Path.Combine(folder, "ui.dll");
        Directory.CreateDirectory(folder);
        if (!Same(file, all)) // also when somebody changed it
        {
            string next = Path.Combine(folder, Guid.NewGuid().ToString("N") + ".dll");
            File.WriteAllBytes(next, all);
            try { File.Move(next, file, true); }
            catch (Exception e) when (e is IOException or UnauthorizedAccessException) { file = next; }
        }
        return NativeLibrary.Load(file);
    }
    private static bool Same(string file, byte[] all)
    {
        try { return File.Exists(file) && new FileInfo(file).Length == all.Length && File.ReadAllBytes(file).AsSpan().SequenceEqual(all); }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException) { return false; }
    }

    /// <summary>Tells MeGUI about the form with this file name, if it is inside of the program.</summary>
    public static void Form(string path)
    {
        string name = Path.GetFileName(path);
        using Stream? s = Me.GetManifestResourceStream("form:" + name);
        if (s == null) return;
        using var r = new StreamReader(s);
        string? project = Me.GetCustomAttributes<AssemblyMetadataAttribute>().FirstOrDefault(a => a.Key == "MeGUI.Source")?.Value;
        string? source = project == null || !Directory.Exists(project) ? null : Directory.EnumerateFiles(project, name, SearchOption.AllDirectories).FirstOrDefault(f => !f.Contains($"{Path.DirectorySeparatorChar}bin{Path.DirectorySeparatorChar}") && !f.Contains($"{Path.DirectorySeparatorChar}obj{Path.DirectorySeparatorChar}"));
        Native.mg_form_embed(name, r.ReadToEnd(), source);
    }
}
