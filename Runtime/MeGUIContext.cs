// The one MeGUI that runs, used by the game or by the designer window.
#nullable enable
using System;
using System.Runtime.InteropServices;
using AOT;
using UnityEngine;

namespace MeGUI
{
    internal static unsafe class MeGUIContext
    {
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate nint GetText();
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void SetText(nint text);
        private static readonly GetText _get = Get; // kept, so they are not collected
        private static readonly SetText _set = Set;
        private static nint _clip;
        public static object? Owner { get; private set; }

        /// <summary>False when somebody else uses it.</summary>
        public static bool Acquire(object owner)
        {
            if (Owner != null) return Owner == owner;
            Native.mg_embed_shutdown(); // one that an earlier play mode or reload of the scripts left behind
            Ui.Forget();
            if (Native.mg_embed_init(0) == 0) { Debug.LogError("MeGUI: " + Ui.Str(Native.mg_error())); return false; }
            Native.mg_clipboard_hooks(Marshal.GetFunctionPointerForDelegate(_get), Marshal.GetFunctionPointerForDelegate(_set));
            Owner = owner;
            return true;
        }
        public static void Release(object owner)
        {
            if (Owner != owner) return;
            Owner = null;
            Native.mg_embed_shutdown();
            Ui.Forget();
            if (_clip != 0) { Marshal.FreeHGlobal(_clip); _clip = 0; }
        }

        [MonoPInvokeCallback(typeof(GetText))]
        internal static nint Get()
        {
            try
            {
                byte[] text = System.Text.Encoding.UTF8.GetBytes(GUIUtility.systemCopyBuffer ?? "");
                if (_clip != 0) Marshal.FreeHGlobal(_clip);
                _clip = Marshal.AllocHGlobal(text.Length + 1);
                Marshal.Copy(text, 0, _clip, text.Length);
                ((byte*)_clip)[text.Length] = 0;
                return _clip;
            }
            catch (Exception) { return 0; } // an exception must not cross native code
        }
        [MonoPInvokeCallback(typeof(SetText))]
        private static void Set(nint text) { try { GUIUtility.systemCopyBuffer = Ui.Str(text); } catch (Exception) { } }
    }
}
