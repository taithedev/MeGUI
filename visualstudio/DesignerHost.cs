// Shows megui_designer.exe inside a window of this program. It runs as a program of its own, so it cannot take the editor down with it.
using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows.Forms;

namespace MeGUI.VisualStudio
{
    public sealed class DesignerHost : Control
    {
        public event Action<string> FormChanged;    // the text of the form after a change
        public event Action SaveWanted, Clicked;
        public event Action<int, bool, bool> KeyWanted; // a key for the editor, with Ctrl and Shift

        readonly string exe;
        readonly Label message = new Label { Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleCenter, ForeColor = Color.Gray, Visible = false };
        Process process;
        StreamWriter input;
        IntPtr child;
        string name = "form", text = "", theme = "dark";
        bool closing;

        public DesignerHost(string exe)
        {
            this.exe = exe;
            SetStyle(ControlStyles.Selectable | ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint, true);
            message.Click += (s, e) => { if (process == null) Start(); };
            Controls.Add(message);
        }

        public bool Running => child != IntPtr.Zero;

        public void Open(string name, string text)
        {
            this.name = name; this.text = text;
            if (process == null) { if (IsHandleCreated) Start(); } else { Send("name", name); Send("text", text); }
        }
        public void Theme(string theme) { this.theme = theme; BackColor = theme == "light" ? Color.FromArgb(244, 245, 248) : Color.FromArgb(14, 16, 22); Send("theme", theme); }

        protected override void OnHandleCreated(EventArgs e) { base.OnHandleCreated(e); if (process == null && !closing) Start(); }

        void Start()
        {
            message.Visible = false;
            var info = new ProcessStartInfo(exe, "--inside " + Handle.ToInt64()) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardInput = true, RedirectStandardOutput = true, StandardOutputEncoding = new UTF8Encoding(false), WorkingDirectory = Path.GetTempPath() };
            Process p;
            try { p = Process.Start(info); } catch (Exception e) { Tell("The designer could not be started.\n" + e.Message); return; }
            process = p;
            input = new StreamWriter(p.StandardInput.BaseStream, new UTF8Encoding(false)) { NewLine = "\n", AutoFlush = true };
            Send("theme", theme); Send("name", name); Send("text", text);
            var reader = new Thread(() =>
            {
                try { for (string l; (l = p.StandardOutput.ReadLine()) != null;) { string line = l; Post(() => { if (process == p) Hear(line); }); } } catch (Exception) { }
                Post(() => { if (process == p) { Drop(); if (!closing && !message.Visible) Tell("The designer stopped. Your form is still here.\nClick to start it again."); } });
            }) { IsBackground = true, Name = "MeGUI designer" };
            reader.Start();
        }
        void Post(Action a) { try { if (IsHandleCreated && !IsDisposed) BeginInvoke(a); } catch (InvalidOperationException) { } }
        void Drop() { child = IntPtr.Zero; process = null; input = null; }
        void Tell(string s) { message.Text = s; message.Visible = true; }

        void Hear(string line)
        {
            int space = line.IndexOf(' ');
            string word = space < 0 ? line : line.Substring(0, space), rest = space < 0 ? "" : Unescape(line.Substring(space + 1));
            switch (word)
            {
                case "ready": child = new IntPtr(long.Parse(rest)); Fit(); if (Focused) SetFocus(child); break;
                case "text": text = rest; FormChanged?.Invoke(rest); break;
                case "save": SaveWanted?.Invoke(); break;
                case "focus": Clicked?.Invoke(); break;
                case "bad": Tell("This file is not a MeGUI form.\n" + rest + "\n\nRight-click it and choose Open With to repair it as text."); Quit(); break;
                case "key": { var p = rest.Split(' '); KeyWanted?.Invoke(int.Parse(p[0]), Array.IndexOf(p, "ctrl") > 0, Array.IndexOf(p, "shift") > 0); break; }
            }
        }
        void Send(string word, string s)
        {
            if (input == null) return;
            try { input.WriteLine(word + " " + s.Replace("\\", "\\\\").Replace("\r", "").Replace("\n", "\\n")); } catch (IOException) { } catch (ObjectDisposedException) { }
        }
        static string Unescape(string s)
        {
            var o = new StringBuilder(s.Length);
            for (int i = 0; i < s.Length; i++) if (s[i] == '\\' && i + 1 < s.Length) { i++; o.Append(s[i] == 'n' ? '\n' : s[i]); } else o.Append(s[i]);
            return o.ToString();
        }

        void Fit() { if (child != IntPtr.Zero && ClientSize.Width > 0 && ClientSize.Height > 0) SetWindowPos(child, IntPtr.Zero, 0, 0, ClientSize.Width, ClientSize.Height, 0x4000 | 0x0010 | 0x0004); } // without waiting for it
        protected override void OnResize(EventArgs e) { base.OnResize(e); Fit(); }
        protected override void OnGotFocus(EventArgs e) { base.OnGotFocus(e); if (child != IntPtr.Zero) SetFocus(child); }

        void Quit()
        {
            Process p = process; StreamWriter w = input;
            Drop();
            if (p == null) return;
            ThreadPool.QueueUserWorkItem(_ => { try { w.Close(); } catch (Exception) { } try { if (!p.WaitForExit(1500)) p.Kill(); p.Dispose(); } catch (Exception) { } }); // it ends when nobody talks to it any more
        }
        protected override void Dispose(bool disposing) { closing = true; if (disposing) Quit(); base.Dispose(disposing); }

        [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr w, IntPtr after, int x, int y, int cx, int cy, uint flags);
        [DllImport("user32.dll")] static extern IntPtr SetFocus(IntPtr w);
    }
}
