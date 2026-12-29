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
        public event Action SaveWanted, Clicked, ScriptWanted;
        public event Action<string, string, string> FunctionWanted; // of a control: its name, what it gives, its label
        public event Action<string> RepairWanted; // the file has a program in it. This is the form for it
        public event Action<int, bool, bool> KeyWanted; // a key for the editor, with Ctrl and Shift

        readonly string exe;
        readonly Label message = new Label { Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleCenter, ForeColor = Color.Gray, Visible = false };
        readonly Button repair = new Button { AutoSize = true, FlatStyle = FlatStyle.System, Font = SystemFonts.MessageBoxFont, Padding = new Padding(8, 3, 8, 3), Anchor = AnchorStyles.None, Margin = new Padding(8) };
        readonly Label trouble = new Label { AutoSize = true, Anchor = AnchorStyles.None, TextAlign = ContentAlignment.MiddleCenter, Font = SystemFonts.MessageBoxFont, Margin = new Padding(8) };
        readonly TableLayoutPanel offer = new TableLayoutPanel { Dock = DockStyle.Fill, Visible = false, ColumnCount = 1, RowCount = 4 };
        string taken = "";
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
            offer.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            offer.RowStyles.Add(new RowStyle(SizeType.Percent, 50)); offer.RowStyles.Add(new RowStyle()); offer.RowStyles.Add(new RowStyle()); offer.RowStyles.Add(new RowStyle(SizeType.Percent, 50));
            offer.Controls.Add(trouble, 0, 1); offer.Controls.Add(repair, 0, 2);
            repair.Click += (s, e) => RepairWanted?.Invoke(taken);
            Controls.Add(offer);
        }

        public bool Running => child != IntPtr.Zero;

        public void Open(string name, string text)
        {
            this.name = name; this.text = text;
            if (process == null) { if (IsHandleCreated) Start(); } else { Send("name", name); Send("text", text); }
        }
        public void Theme(string theme) { this.theme = theme; BackColor = theme == "light" ? Color.FromArgb(244, 245, 248) : Color.FromArgb(14, 16, 22); trouble.ForeColor = theme == "light" ? Color.FromArgb(40, 42, 50) : Color.FromArgb(214, 217, 226); Send("theme", theme); }

        protected override void OnHandleCreated(EventArgs e) { base.OnHandleCreated(e); if (process == null && !closing) Start(); }

        void Start()
        {
            message.Visible = offer.Visible = false;
            var info = new ProcessStartInfo(exe, "--inside " + Handle.ToInt64()) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardInput = true, RedirectStandardOutput = true, StandardOutputEncoding = new UTF8Encoding(false), WorkingDirectory = Path.GetTempPath() };
            Process p;
            try { p = Process.Start(info); } catch (Exception e) { Tell("The designer could not be started.\n" + e.Message); return; }
            process = p;
            input = new StreamWriter(p.StandardInput.BaseStream, new UTF8Encoding(false)) { NewLine = "\n", AutoFlush = true };
            Send("theme", theme); Send("name", name); Send("text", text);
            var reader = new Thread(() =>
            {
                try { for (string l; (l = p.StandardOutput.ReadLine()) != null;) { string line = l; Post(() => { if (process == p) Hear(line); }); } } catch (Exception) { }
                Post(() => { if (process == p) { Drop(); if (!closing && !message.Visible && !offer.Visible) Tell("The designer stopped. Your form is still here.\nClick to start it again."); } });
            }) { IsBackground = true, Name = "MeGUI designer" };
            reader.Start();
        }
        void Post(Action a) { try { if (IsHandleCreated && !IsDisposed) BeginInvoke(a); } catch (InvalidOperationException) { } }
        void Drop() { child = IntPtr.Zero; process = null; input = null; }
        void Tell(string s) { message.Text = s; message.Visible = true; }
        void Offer(string s, string button, string form) { Quit(); trouble.Text = s; repair.Text = button; taken = form; offer.Visible = true; }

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
                case "scripts": ScriptWanted?.Invoke(); break;
                case "function": { var p = rest.Split(new[] { '\n' }, 3); FunctionWanted?.Invoke(p[0], p.Length > 1 ? p[1] : "click", p.Length > 2 ? p[2] : ""); break; }
                case "code": Offer(name + ".megui has a program in it, not a form.\n\nThe form is inside of that program. It can be taken out again.\nThe program is kept in a file beside it, and what the form does gets a script of its own.", "Make it a form again", rest); break;
                case "none": Offer(name + ".megui has something else in it, not a form.\n\nIt can become an empty form. What is in it now is kept in a file beside it.", "Make it an empty form", "megui form 1\nform title=\"" + name.Replace("\\", "").Replace("\"", "") + "\" size=420,300\n"); break;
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
