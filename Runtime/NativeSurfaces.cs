#nullable enable
using System.Runtime.InteropServices;

namespace MeGUI
{
    /// <summary>Several interfaces at once: 0 is the screen, every <see cref="MeGUISurface"/> has a number of its own.</summary>
    internal static class NativeSurfaces
    {
        private const string Lib = "megui_native";
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] internal static extern int mg_surface(int id);
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] internal static extern int mg_surface_now();
        [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] internal static extern void mg_surface_free(int id);
    }
}
