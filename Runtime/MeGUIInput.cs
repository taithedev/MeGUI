// Mouse and keyboard for the frame, from the old Input Manager or the Input System package.
#nullable enable
using System.Collections.Generic;
using UnityEngine;
#if !ENABLE_LEGACY_INPUT_MANAGER && MEGUI_INPUT_SYSTEM
using UnityEngine.InputSystem;
using UnityEngine.InputSystem.Controls;
#endif

namespace MeGUI
{
    internal sealed class MeGUIInput
    {
        private int _mods;
        private readonly HashSet<int> _down = new();

        private void SendKey(int key, bool down, int mods)
        {
            if (key == 0) return;
            Native.mg_input_key(key, down ? 1 : 0, mods);
            if (down) _down.Add(key); else _down.Remove(key);
        }
        /// <summary>Somebody else has the keyboard now.</summary>
        public void LostKeys()
        {
            foreach (int key in _down) Native.mg_input_key(key, 0, 0);
            _down.Clear();
        }
        /// <summary>The program lost the focus, so nobody will tell when a key goes up.</summary>
        public void Lost()
        {
            LostKeys();
            for (int i = 0; i < 3; i++) Native.mg_input_button(i, 0);
        }
        public static int ModsOf(Event e) => (e.shift ? 1 : 0) | (e.control ? 2 : 0) | (e.alt ? 4 : 0) | (e.command ? 8 : 0);
        /// <summary>A key event of IMGUI. Text comes in events of its own, without a key.</summary>
        public void KeyEvent(Event e)
        {
            _mods = ModsOf(e);
            if (e.type == EventType.KeyDown)
            {
                SendKey(KeyOf(e.keyCode), true, _mods);
                char c = e.character;
                if (char.IsHighSurrogate(c)) _high = c;
                else if (char.IsLowSurrogate(c)) { if (_high != 0) Native.mg_input_char((uint)char.ConvertToUtf32(_high, c)); _high = '\0'; }
                else if (c >= 32 && c != 127 && (_mods & 10) == 0 || c >= 128) Native.mg_input_char(c);
            }
            else if (e.type == EventType.KeyUp) SendKey(KeyOf(e.keyCode), false, _mods);
        }
        private char _high;

#if ENABLE_LEGACY_INPUT_MANAGER
        public void OnGUI(Event e)
        {
            if (e.isKey) KeyEvent(e);
            else if (e.type == EventType.ScrollWheel) Native.mg_input_scroll(-e.delta.x / 3, -e.delta.y / 3);
        }
        /// <summary>In pixels of the screen, from the bottom left as everywhere in Unity.</summary>
        internal static Vector2 Mouse => Input.mousePosition;
        /// <summary>The left button: it went down in this frame, or it is down.</summary>
        internal static bool Down(bool now) => now ? Input.GetMouseButtonDown(0) : Input.GetMouseButton(0);
        public void Send(float scale, Vector2 at, bool mouse = true, bool keys = true)
        {
            Native.mg_input_mouse(at.x / scale, at.y / scale);
            for (int i = 0; i < 3; i++) { if (mouse && Input.GetMouseButtonDown(i)) Native.mg_input_button(i, 1); if (Input.GetMouseButtonUp(i)) Native.mg_input_button(i, 0); }
        }
#elif MEGUI_INPUT_SYSTEM
        private Keyboard? _keyboard;
        private int _repeat;
        private float _next;
        public void OnGUI(Event e) { }
        private readonly System.Text.StringBuilder _typed = new(); // it comes at any time, also while something else is being drawn
        private void Typed(char c) { if (c >= 32 && c != 127) _typed.Append(c); }
        internal static bool Down(bool now) => UnityEngine.InputSystem.Mouse.current?.leftButton is { } b && (now ? b.wasPressedThisFrame : b.isPressed);
        internal static Vector2 Mouse => UnityEngine.InputSystem.Mouse.current?.position.ReadValue() ?? new Vector2(-10, -10);
        public void Send(float scale, Vector2 at, bool mine = true, bool keys = true)
        {
            UnityEngine.InputSystem.Mouse? mouse = UnityEngine.InputSystem.Mouse.current;
            if (mouse != null)
            {
                Vector2 wheel = mine ? mouse.scroll.ReadValue() : Vector2.zero;
                Native.mg_input_mouse(at.x / scale, at.y / scale);
                Button(mouse.leftButton, 0, mine); Button(mouse.rightButton, 1, mine); Button(mouse.middleButton, 2, mine);
                if (wheel != Vector2.zero) { float n = Mathf.Max(Mathf.Abs(wheel.x), Mathf.Abs(wheel.y)) >= 60 ? 120 : 1; Native.mg_input_scroll(wheel.x / n, wheel.y / n); }
            }
            Gamepad? pad = Gamepad.current;
            if (pad != null && keys)
            {
                uint b = 0;
                void Bit(ButtonControl c, int bit) { if (c.isPressed) b |= (uint)bit; }
                Bit(pad.buttonSouth, Native.PadAccept); Bit(pad.buttonEast, Native.PadBack); Bit(pad.leftShoulder, Native.PadPrevious); Bit(pad.rightShoulder, Native.PadNext);
                Bit(pad.dpad.up, Native.PadUp); Bit(pad.dpad.right, Native.PadRight); Bit(pad.dpad.down, Native.PadDown); Bit(pad.dpad.left, Native.PadLeft);
                Vector2 s = pad.leftStick.ReadValue();
                Native.mg_input_gamepad(b, s.x, -s.y);
            }
            Keyboard? k = Keyboard.current;
            if (k != _keyboard) { if (_keyboard != null) _keyboard.onTextInput -= Typed; if (k != null) k.onTextInput += Typed; _keyboard = k; }
            if (k == null || !keys) { _typed.Clear(); _repeat = 0; if (_down.Count > 0) LostKeys(); return; }
            for (int i = 0; i < _typed.Length; i++)
                if (char.IsHighSurrogate(_typed[i]) && i + 1 < _typed.Length) { Native.mg_input_char((uint)char.ConvertToUtf32(_typed[i], _typed[i + 1])); i++; }
                else Native.mg_input_char(_typed[i]);
            _typed.Clear();
            _mods = (k.shiftKey.isPressed ? 1 : 0) | (k.ctrlKey.isPressed ? 2 : 0) | (k.altKey.isPressed ? 4 : 0) | (k.leftMetaKey.isPressed || k.rightMetaKey.isPressed ? 8 : 0);
            foreach (KeyControl c in k.allKeys)
            {
                if (c == null || !(c.wasPressedThisFrame || c.wasReleasedThisFrame)) continue;
                int key = KeyOf(c.keyCode);
                if (key == 0) continue;
                if (c.wasPressedThisFrame) { SendKey(key, true, _mods); _repeat = key; _next = Time.unscaledTime + .45f; }
                if (c.wasReleasedThisFrame) { SendKey(key, false, _mods); if (_repeat == key) _repeat = 0; }
            }
            if (_repeat != 0 && Time.unscaledTime >= _next) { Native.mg_input_key(_repeat, 1, _mods); _next = Time.unscaledTime + .035f; }
        }
        private static void Button(ButtonControl c, int i, bool mine) { if (mine && c.wasPressedThisFrame) Native.mg_input_button(i, 1); if (c.wasReleasedThisFrame) Native.mg_input_button(i, 0); }
        private static int KeyOf(Key k)
        {
            if (k >= Key.A && k <= Key.Z) return 65 + (k - Key.A);
            if (k >= Key.Digit1 && k <= Key.Digit9) return 49 + (k - Key.Digit1);
            if (k >= Key.F1 && k <= Key.F12) return 290 + (k - Key.F1);
            if (k >= Key.Numpad0 && k <= Key.Numpad9) return 320 + (k - Key.Numpad0);
            return k switch
            {
                Key.Digit0 => 48, Key.Space => 32, Key.Quote => 39, Key.Comma => 44, Key.Minus => 45, Key.Period => 46, Key.Slash => 47, Key.Semicolon => 59, Key.Equals => 61, Key.LeftBracket => 91, Key.Backslash => 92,
                Key.RightBracket => 93, Key.Backquote => 96, Key.Escape => 256, Key.Enter => 257, Key.Tab => 258, Key.Backspace => 259, Key.Insert => 260, Key.Delete => 261, Key.RightArrow => 262, Key.LeftArrow => 263,
                Key.DownArrow => 264, Key.UpArrow => 265, Key.PageUp => 266, Key.PageDown => 267, Key.Home => 268, Key.End => 269, Key.NumpadPeriod => 330, Key.NumpadDivide => 331, Key.NumpadMultiply => 332,
                Key.NumpadMinus => 333, Key.NumpadPlus => 334, Key.NumpadEnter => 335, Key.LeftShift => 340, Key.LeftCtrl => 341, Key.LeftAlt => 342, Key.LeftMeta => 343, Key.RightShift => 344, Key.RightCtrl => 345,
                Key.RightAlt => 346, Key.RightMeta => 347, _ => 0
            };
        }
#else
        public void OnGUI(Event e) { }
        internal static Vector2 Mouse => new Vector2(-10, -10);
        internal static bool Down(bool now) => false;
        public void Send(float scale, Vector2 at, bool mouse = true, bool keys = true) { }
#endif

        /// <summary>The key codes of GLFW, which MeGUI uses everywhere.</summary>
        internal static int KeyOf(KeyCode k)
        {
            if (k >= KeyCode.A && k <= KeyCode.Z) return 65 + (k - KeyCode.A);
            if (k >= KeyCode.Alpha0 && k <= KeyCode.Alpha9) return 48 + (k - KeyCode.Alpha0);
            if (k >= KeyCode.F1 && k <= KeyCode.F15) return 290 + (k - KeyCode.F1);
            if (k >= KeyCode.Keypad0 && k <= KeyCode.Keypad9) return 320 + (k - KeyCode.Keypad0);
            return k switch
            {
                KeyCode.Space => 32, KeyCode.Quote => 39, KeyCode.Comma => 44, KeyCode.Minus => 45, KeyCode.Period => 46, KeyCode.Slash => 47, KeyCode.Semicolon => 59, KeyCode.Equals => 61, KeyCode.LeftBracket => 91,
                KeyCode.Backslash => 92, KeyCode.RightBracket => 93, KeyCode.BackQuote => 96, KeyCode.Escape => 256, KeyCode.Return => 257, KeyCode.Tab => 258, KeyCode.Backspace => 259, KeyCode.Insert => 260,
                KeyCode.Delete => 261, KeyCode.RightArrow => 262, KeyCode.LeftArrow => 263, KeyCode.DownArrow => 264, KeyCode.UpArrow => 265, KeyCode.PageUp => 266, KeyCode.PageDown => 267, KeyCode.Home => 268,
                KeyCode.End => 269, KeyCode.KeypadPeriod => 330, KeyCode.KeypadDivide => 331, KeyCode.KeypadMultiply => 332, KeyCode.KeypadMinus => 333, KeyCode.KeypadPlus => 334, KeyCode.KeypadEnter => 335,
                KeyCode.LeftShift => 340, KeyCode.LeftControl => 341, KeyCode.LeftAlt => 342, KeyCode.LeftCommand => 343, KeyCode.RightShift => 344, KeyCode.RightControl => 345, KeyCode.RightAlt => 346, KeyCode.RightCommand => 347,
                _ => 0
            };
        }
    }
}
