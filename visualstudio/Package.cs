// Opens .megui files in the MeGUI designer, as a document window of Visual Studio.
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;
using Microsoft.VisualStudio;
using Microsoft.VisualStudio.OLE.Interop;
using Microsoft.VisualStudio.PlatformUI;
using Microsoft.VisualStudio.Shell;
using Microsoft.VisualStudio.Shell.Interop;
using IOleProvider = Microsoft.VisualStudio.OLE.Interop.IServiceProvider;

[assembly: System.Reflection.AssemblyTitle("MeGUI Designer")]
[assembly: System.Reflection.AssemblyVersion("1.12.0.0")]
[assembly: ComVisible(false)]

namespace MeGUI.VisualStudio
{
    // MeGUI.VisualStudio.pkgdef registers both of these by their numbers
    [Guid("6d2f0c41-7a53-4b0e-9d1c-3f8f0e52a911")]
    public sealed class MeGUIPackage : Package // loaded when the first form is opened, not before
    {
        protected override void Initialize()
        {
            base.Initialize();
            RegisterEditorFactory(new Factory());
        }
    }

    [Guid("a0b1d4c7-5e0d-4d3c-8f8e-6b4c1f7a2d10")]
    public sealed class Factory : IVsEditorFactory
    {
        ServiceProvider services;
        public int SetSite(IOleProvider p) { services = new ServiceProvider(p); return VSConstants.S_OK; }
        public int Close() { return VSConstants.S_OK; }
        public int MapLogicalView(ref Guid view, out string physical)
        {
            physical = null;
            return view == VSConstants.LOGVIEWID_Primary || view == VSConstants.LOGVIEWID_Designer ? VSConstants.S_OK : VSConstants.E_NOTIMPL;
        }
        public int CreateEditorInstance(uint flags, string file, string physical, IVsHierarchy hierarchy, uint item, IntPtr existing, out IntPtr view, out IntPtr data, out string caption, out Guid command, out int cancelled)
        {
            view = data = IntPtr.Zero; caption = ""; command = typeof(Factory).GUID; cancelled = 0;
            if (existing != IntPtr.Zero) return VSConstants.VS_E_INCOMPATIBLEDOCDATA; // it is open as text already
            var pane = new Pane(services);
            view = Marshal.GetIUnknownForObject(pane);
            data = Marshal.GetIUnknownForObject(pane);
            return VSConstants.S_OK;
        }
    }

    // The window and the document in one: the designer always has the whole form as text.
    [ComVisible(true)]
    public sealed class Pane : WindowPane, IVsPersistDocData, IPersistFileFormat, IVsFileChangeEvents, IVsDocDataFileChangeControl
    {
        readonly DesignerHost host;
        readonly ServiceProvider services;
        string file = "", text = "", saved = "";
        bool dirty, unicodeMark;
        uint watch;
        int ignore;

        public Pane(ServiceProvider services) : base(null)
        {
            this.services = services;
            host = new DesignerHost(Path.Combine(Path.GetDirectoryName(typeof(Pane).Assembly.Location), "megui_designer.exe"));
            host.Theme(ThemeNow());
            host.FormChanged += t => { ThreadHelper.ThrowIfNotOnUIThread(); text = t; SetDirty(true); };
            host.SaveWanted += () => { ThreadHelper.ThrowIfNotOnUIThread(); Command("File.SaveSelectedItems"); };
            host.Clicked += () => { ThreadHelper.ThrowIfNotOnUIThread(); (GetService(typeof(SVsWindowFrame)) as IVsWindowFrame)?.Show(); };
            host.KeyWanted += (key, ctrl, shift) => { ThreadHelper.ThrowIfNotOnUIThread(); Command(key == 116 ? (ctrl ? "Debug.StartWithoutDebugging" : shift ? "Debug.StopDebugging" : "Debug.Start") : key == 118 ? "View.ViewCode" : "Build.BuildSolution"); };
            VSColorTheme.ThemeChanged += OnTheme;
        }
        static string ThemeNow()
        {
            var c = VSColorTheme.GetThemedColor(EnvironmentColors.ToolWindowBackgroundColorKey);
            return c.R + c.G + c.B > 382 ? "light" : "dark";
        }
        void OnTheme(ThemeChangedEventArgs e) { host.Theme(ThemeNow()); }
        void Command(string name)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            var dte = services.GetService(typeof(EnvDTE.DTE)) as EnvDTE.DTE;
            try { dte?.ExecuteCommand(name); } catch (COMException) { } // not possible right now
        }

        public override IWin32Window Window => host;
        protected override void Dispose(bool disposing)
        {
            if (disposing) { VSColorTheme.ThemeChanged -= OnTheme; host.Dispose(); }
            base.Dispose(disposing);
        }

        void SetDirty(bool on)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            if (dirty == on) return;
            dirty = on;
            if (services.GetService(typeof(SVsRunningDocumentTable)) is IVsRunningDocumentTable table && file.Length > 0)
            {
                IntPtr data = IntPtr.Zero;
                if (ErrorHandler.Succeeded(table.FindAndLockDocument((uint)_VSRDTFLAGS.RDT_NoLock, file, out _, out _, out data, out uint cookie)) && cookie != 0) table.NotifyDocumentChanged(cookie, (uint)__VSRDTATTRIB.RDTA_DocDataIsDirty);
                if (data != IntPtr.Zero) Marshal.Release(data);
            }
        }
        int Read(string path)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            byte[] b;
            try { b = File.ReadAllBytes(path); } catch (Exception e) when (e is IOException || e is UnauthorizedAccessException) { return unchecked((int)0x80030002); }
            unicodeMark = b.Length > 2 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF;
            text = saved = new UTF8Encoding(false).GetString(b, unicodeMark ? 3 : 0, b.Length - (unicodeMark ? 3 : 0));
            Watch(path);
            file = path;
            host.Open(Path.GetFileNameWithoutExtension(path), text);
            SetDirty(false);
            return VSConstants.S_OK;
        }
        void Write(string path) { File.WriteAllText(path, text, new UTF8Encoding(unicodeMark)); }

        // ---- the file on the disk, changed by another program
        void Watch(string path)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            var changes = services.GetService(typeof(SVsFileChangeEx)) as IVsFileChangeEx;
            if (changes == null) return;
            if (watch != 0) { changes.UnadviseFileChange(watch); watch = 0; }
            if (path != null) changes.AdviseFileChange(path, (uint)(_VSFILECHANGEFLAGS.VSFILECHG_Time | _VSFILECHANGEFLAGS.VSFILECHG_Size), this, out watch);
        }
        public int FilesChanged(uint count, string[] files, uint[] how)
        {
            host.BeginInvoke((Action)(() =>
            {
                ThreadHelper.ThrowIfNotOnUIThread();
                if (ignore > 0 || file.Length == 0) return;
                string now;
                try { now = File.ReadAllText(file); } catch (Exception e) when (e is IOException || e is UnauthorizedAccessException) { return; }
                if (now == saved || now == text) return;
                if (dirty && VsShellUtilities.ShowMessageBox(services, file + "\n\nAnother program changed this form. Load it and lose your changes?", "MeGUI Designer", OLEMSGICON.OLEMSGICON_QUERY, OLEMSGBUTTON.OLEMSGBUTTON_YESNO, OLEMSGDEFBUTTON.OLEMSGDEFBUTTON_SECOND) != 6) { saved = now; return; }
                Read(file);
            }));
            return VSConstants.S_OK;
        }
        public int DirectoryChanged(string directory) { return VSConstants.S_OK; }
        public int IgnoreFileChanges(int on) { ignore = Math.Max(0, ignore + (on != 0 ? 1 : -1)); return VSConstants.S_OK; }

        // ---- the document
        int IVsPersistDocData.GetGuidEditorType(out Guid type) { type = typeof(Factory).GUID; return VSConstants.S_OK; }
        int IVsPersistDocData.IsDocDataDirty(out int on) { on = dirty ? 1 : 0; return VSConstants.S_OK; }
        int IVsPersistDocData.SetUntitledDocPath(string path) { file = path; host.Open(Path.GetFileNameWithoutExtension(path), ""); return VSConstants.S_OK; }
        int IVsPersistDocData.LoadDocData(string path) { ThreadHelper.ThrowIfNotOnUIThread(); return Read(path); }
        int IVsPersistDocData.ReloadDocData(uint flags) { ThreadHelper.ThrowIfNotOnUIThread(); return Read(file); }
        int IVsPersistDocData.IsDocDataReloadable(out int on) { on = 1; return VSConstants.S_OK; }
        int IVsPersistDocData.OnRegisterDocData(uint cookie, IVsHierarchy hierarchy, uint item) { return VSConstants.S_OK; }
        int IVsPersistDocData.RenameDocData(uint attributes, IVsHierarchy hierarchy, uint item, string path) { ThreadHelper.ThrowIfNotOnUIThread(); file = path; Watch(path); return VSConstants.S_OK; }
        int IVsPersistDocData.Close() { ThreadHelper.ThrowIfNotOnUIThread(); Watch(null); return VSConstants.S_OK; }
        int IVsPersistDocData.SaveDocData(VSSAVEFLAGS how, out string path, out int cancelled)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            path = null; cancelled = 0;
            var shell = (IVsUIShell)services.GetService(typeof(SVsUIShell));
            if (how == VSSAVEFLAGS.VSSAVE_Save || how == VSSAVEFLAGS.VSSAVE_SilentSave)
            {
                var query = (IVsQueryEditQuerySave2)services.GetService(typeof(SVsQueryEditQuerySave)); // files that source control keeps locked
                if (query != null && ErrorHandler.Succeeded(query.QuerySaveFile(file, 0, null, out uint answer)))
                {
                    if (answer == (uint)tagVSQuerySaveResult.QSR_NoSave_Cancel) { cancelled = 1; return VSConstants.S_OK; }
                    if (answer == (uint)tagVSQuerySaveResult.QSR_NoSave_Continue || answer == (uint)tagVSQuerySaveResult.QSR_NoSave_NoisyPromptRequired) return VSConstants.S_OK;
                    if (answer == (uint)tagVSQuerySaveResult.QSR_ForceSaveAs) how = VSSAVEFLAGS.VSSAVE_SaveAs;
                }
            }
            return shell.SaveDocDataToFile(how, this, file, out path, out cancelled);
        }

        int Microsoft.VisualStudio.OLE.Interop.IPersist.GetClassID(out Guid id) { id = typeof(Factory).GUID; return VSConstants.S_OK; }
        int IPersistFileFormat.GetClassID(out Guid id) { id = typeof(Factory).GUID; return VSConstants.S_OK; }
        int IPersistFileFormat.IsDirty(out int on) { on = dirty ? 1 : 0; return VSConstants.S_OK; }
        int IPersistFileFormat.InitNew(uint format) { return VSConstants.S_OK; }
        int IPersistFileFormat.Load(string path, uint mode, int readOnly) { ThreadHelper.ThrowIfNotOnUIThread(); return Read(path ?? file); }
        int IPersistFileFormat.Save(string path, int remember, uint format)
        {
            ThreadHelper.ThrowIfNotOnUIThread();
            string to = string.IsNullOrEmpty(path) ? file : path;
            ignore++;
            try { Write(to); }
            catch (Exception e) when (e is IOException || e is UnauthorizedAccessException) { VsShellUtilities.ShowMessageBox(services, e.Message, "MeGUI Designer", OLEMSGICON.OLEMSGICON_CRITICAL, OLEMSGBUTTON.OLEMSGBUTTON_OK, OLEMSGDEFBUTTON.OLEMSGDEFBUTTON_FIRST); return VSConstants.OLE_E_PROMPTSAVECANCELLED; }
            finally { ignore--; }
            if (string.IsNullOrEmpty(path) || remember != 0 || string.Equals(path, file, StringComparison.OrdinalIgnoreCase)) { saved = text; if (to != file) { file = to; Watch(to); } SetDirty(false); }
            return VSConstants.S_OK;
        }
        int IPersistFileFormat.SaveCompleted(string path) { return VSConstants.S_OK; }
        int IPersistFileFormat.GetCurFile(out string path, out uint format) { path = file; format = 0; return VSConstants.S_OK; }
        int IPersistFileFormat.GetFormatList(out string list) { list = "MeGUI form (*.megui)\n*.megui\n"; return VSConstants.S_OK; }
    }
}
