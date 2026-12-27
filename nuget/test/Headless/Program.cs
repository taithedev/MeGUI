using System;
using MeGUI;

// Written for C# 7.3, which is what projects for .NET Framework use by default.
static class Program
{
    static unsafe int Main()
    {
        if (Native.mg_embed_init(null) != 1) return 1;
        bool on = true; float value = 1; int pick = 0;
        for (int i = 0; i < 5; i++)
        {
            Native.mg_frame_begin(800, 600, 1, 1 / 60f);
            using (Ui.Window("Window", 500, 400)) using (Ui.Content())
            {
                Ui.Toggle("On", ref on); Ui.Slider("Value", ref value, 0, 2); Ui.Combo("Pick", ref pick, "a", "\u00fc");
                Ui.PlotLine("plot", new float[] { 1, 2, 3 }); Ui.Stat("Stat", "1");
            }
            Native.mg_frame_end();
        }
        Console.WriteLine(Ui.Version + ", " + Ui.Primitives + " shapes, " + IntPtr.Size * 8 + " bit, " + System.Runtime.InteropServices.RuntimeInformation.FrameworkDescription);
        return Ui.Primitives > 20 ? 0 : 1;
    }
}
