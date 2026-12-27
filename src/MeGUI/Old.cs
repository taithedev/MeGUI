// What the source uses and .NET before version 8 does not have. Not part of the build for .NET 8 and newer.
global using DateOnly = System.DateTime;

namespace System.Runtime.CompilerServices
{
#if NETFRAMEWORK || NETSTANDARD
    [AttributeUsage(AttributeTargets.Method)]
    internal sealed class ModuleInitializerAttribute : Attribute { }
#endif
}

namespace MeGUI
{
    using System.Runtime.InteropServices;

    /// <summary>Loads the native library of the current processor before the first call needs it.</summary>
    internal static class OldLoader
    {
        [DllImport("kernel32", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern nint LoadLibraryW(string path);

        internal static void Load()
        {
            // Elsewhere, .NET Core and Mono find it by themselves.
            if (Environment.OSVersion.Platform != PlatformID.Win32NT) return;
            string cpu = RuntimeInformation.ProcessArchitecture.ToString().ToLowerInvariant();
            foreach (string folder in new[] { AppDomain.CurrentDomain.BaseDirectory, Path.GetDirectoryName(typeof(Ui).Assembly.Location) ?? "" })
                foreach (string file in new[] { Path.Combine(folder, "runtimes", "win-" + cpu, "native", "megui_native.dll"), Path.Combine(folder, "megui_native.dll") })
                    if (folder.Length > 0 && File.Exists(file) && LoadLibraryW(file) != 0) return; // later calls find it by its name
        }
    }

    internal static unsafe class Marshal
    {
        public static string? PtrToStringUTF8(nint p)
        {
            if (p == 0) return null;
            int n = 0;
            while (((byte*)p)[n] != 0) n++;
            return n == 0 ? "" : System.Text.Encoding.UTF8.GetString((byte*)p, n);
        }
        public static nint AllocHGlobal(int size) => System.Runtime.InteropServices.Marshal.AllocHGlobal(size);
        public static void FreeHGlobal(nint p) => System.Runtime.InteropServices.Marshal.FreeHGlobal(p);
    }
    internal static class Enum
    {
        public static T[] GetValues<T>() where T : struct => (T[])System.Enum.GetValues(typeof(T));
        public static string[] GetNames<T>() where T : struct => System.Enum.GetNames(typeof(T));
    }
    internal static class CollectionsMarshal { public static T[] AsSpan<T>(List<T> list) => [.. list]; }
}
