#nullable enable
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Numerics;
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Text;

namespace MeGUI;

[Flags]
public enum AppFlags
{
    None = 0,
    /// <summary>No system title bar, with rounded see-through corners. Drag the header to move.</summary>
    Borderless = Native.AppBorderless | Native.AppTransparent,
    FixedSize = Native.AppFixedSize,
    NoVsync = Native.AppNoVsync,
    /// <summary>Render off-screen.</summary>
    Hidden = Native.AppHidden,
    /// <summary>Sleep while nothing on screen changes.</summary>
    PowerSave = Native.AppPowerSave,
    /// <summary>Panels and floating windows cannot leave the app window.</summary>
    SingleWindow = Native.AppSingleWindow,
    /// <summary>Gamepads do not move the focus.</summary>
    NoGamepad = Native.AppNoGamepad,
    /// <summary>A borderless window with square corners.</summary>
    Square = Native.AppSquare,
}

[Flags]
public enum WindowFlags { None = 0, Fill = 1, NoMove = 2, NoResize = 4, NoShadow = 8, /// <summary>Liquid glass with any theme.</summary>
    Glass = 16, /// <summary>No buttons to minimize and close, as on a panel in a game.</summary>
    NoControls = 32 }
/// <summary>How the numbers of a chart are drawn.</summary>
public enum Series { Line, Area, Bars, Scatter }
[Flags]
public enum ChartFlags { None = 0, /// <summary>No panning or zooming.</summary>
    Fixed = 1, NoLegend = 2 }
/// <summary>What part of a canvas is visible: the point in its top left corner, and the zoom.</summary>
public struct CanvasView { public float X, Y, Zoom; public CanvasView() => Zoom = 1; }
public enum SidebarStyle { Full, Stacked, Icons }
public enum ButtonStyle { Default, Accent, Ghost, Danger, Glass }
/// <summary>A form or block that is built in, see <see cref="Ui.Presets"/>.</summary>
public sealed class Preset
{
    public string Name { get; }
    public string Group { get; }
    public string About { get; }
    /// <summary>A whole form, or a block to put into one.</summary>
    public bool Whole { get; }
    internal Preset(string name, string group, string about, bool whole) { Name = name; Group = group; About = about; Whole = whole; }
    /// <summary>Its form, for <see cref="Form.Parse"/> or <see cref="Form.Insert"/>.</summary>
    public string Text => Marshal.PtrToStringUTF8(Native.mg_preset_text(Name)) ?? "";
}
/// <summary>A solid body, see <see cref="Ui.Model"/>.</summary>
public enum ModelShape { Sphere, Cube, Gem, Pyramid, Torus, Cylinder, Knot, Wave }
public enum ModelStyle { Wire, Dots, Both, Bold }
/// <summary>What was done with a music player.</summary>
public enum PlayerAction { None, Play, Back, Next, Seek }
/// <summary>The shape that is left of the controls, see <see cref="Ui.Mask"/>.</summary>
public enum MaskShape { None, Round, Ellipse, Diamond, Hexagon, Star, Heart, Slant, Arch, Ticket }
[Flags]
public enum Sides { None = 0, Left = 1, Top = 2, Right = 4, Bottom = 8, All = 15 }
public enum MicrophoneState { Off, Starts, On, /// <summary>The system or the person does not allow it.</summary>
    Refused, Missing }
public enum VoiceStyle { Ring, Orb, Bars, Line }
public enum HealthStyle { Auto, Accent, Accent2, Parts }
public enum LevelsStyle { Bars, Mirror, Line, Dots }
public enum ThemeColor { Background, Background2, Window, Sidebar, Card, Field, Border, Text, TextDim, TextFaint, Accent, Accent2, OnAccent, Danger, Success, Warning, Shadow }
/// <summary>A size of the theme. See MG_METRIC_ in megui.h for what each one does.</summary>
public enum Metric { WindowRadius, CardRadius, FieldRadius, FontSize, RowHeight, Padding, Gap, Glass, Glow, Solid, Smoothing, BorderWidth, Shadow, PopupRadius, ButtonRadius, SwitchRadius, CheckRadius, KnobRadius, KnobSize, TrackHeight, Scrollbar, HeaderHeight, IconStroke, MotionSpeed, Bounce, Liquid, GlassBlur, GlassRefraction, GlassDispersion, GlassHighlight, GlassDepth, GlassLight }
/// <summary>What people do in the UI, see <see cref="Ui.UiSounds"/>.</summary>
public enum SoundEvent { None = -1, Hover, Type, Slide, Click, Tab, On, Off, Open, Close, Info, Success, Warning, Error }
public enum Wave { Sine, Triangle, Square, Saw, Noise }
public enum Level { Info, Success, Warning, Error }
/// <summary>Whether somebody is there, for <see cref="Ui.Avatar"/> and <see cref="Ui.Person"/>.</summary>
public enum Presence { Nothing, Online, Away, Busy }
/// <summary>What a placeholder stands for, see <see cref="Ui.Skeleton"/>.</summary>
public enum SkeletonKind { Text, Block, Person }
/// <summary>Whether a form is shared, see <see cref="Form.Host"/>.</summary>
public enum Sharing { Off, Connecting, Hosting, Joined }
/// <summary>Where a dock panel goes the first time. Below is under the panel before it, Outside is a separate window.</summary>
public enum DockSide { Center, Left, Right, Top, Bottom, Below, Float, Outside }
public enum Ease { Linear, In, Out, InOut, Back, Elastic, Bounce }
/// <summary>How something enters.</summary>
public enum Motion { Fade, Up, Down, Left, Right, Zoom, Pop, Drop, Bounce, Elastic, Shrink, Rise, Glide }
/// <summary>Parts of the controls in <see cref="Ui.Look"/>.</summary>
[Flags]
public enum LookParts { All = 0, Theme = 1, Accent = 2, Colors = 4, Size = 8, Shape = 16, Glass = 32, Motion = 64, Sound = 128, Share = 256 }
[Flags]
public enum TextFlags { None = 0, Password = 1, ReadOnly = 2, LineNumbers = 4, Code = 8 }
[Flags]
public enum ItemState { None = 0, Hovered = 1, Held = 2, Clicked = 4, RightClicked = 8 }
[Flags]
public enum Mods { None = 0, Shift = 1, Ctrl = 2, Alt = 4, Super = 8 }

/// <summary>A part of the page. Dispose it, normally with <c>using</c>, to close that part.</summary>
public readonly struct Scope : IDisposable
{
    internal enum Kind : byte { None, Window, Sidebar, Header, Content, Columns, Row, Card, Panel, Scroll, Split, Tree, Table, Log, Settings, Popup, Modal, Disabled, Id, Dock, DockPanel, Menu, Motion, Group, Chart, Cell, Submenu, Palette, Glass, Style, Fold, Mask }
    private readonly Kind _kind;
    private readonly int _count;
    internal Scope(int styles) { _kind = Kind.Style; _count = styles; Open = true; }
    /// <summary>False when a popup, tree branch or similar part is closed. Skip its contents then.</summary>
    public bool Open { get; }
    internal Scope(Kind kind, bool open = true) { _kind = kind; Open = open; }

    public void Dispose()
    {
        switch (_kind)
        {
            case Kind.Window: Native.mg_window_end(); break;
            case Kind.Sidebar: Native.mg_sidebar_end(); break;
            case Kind.Header: Native.mg_header_end(); break;
            case Kind.Content: Native.mg_content_end(); break;
            case Kind.Columns: Native.mg_columns_end(); break;
            case Kind.Row: Native.mg_row_end(); break;
            case Kind.Card: Native.mg_card_end(); break;
            case Kind.Panel: Native.mg_panel_end(); break;
            case Kind.Scroll: Native.mg_scroll_end(); break;
            case Kind.Split: Native.mg_split_end(); break;
            case Kind.Table: Native.mg_table_end(); break;
            case Kind.Log: Native.mg_log_end(); break;
            case Kind.Disabled: Native.mg_disabled_end(); break;
            case Kind.Id: Native.mg_pop_id(); break;
            case Kind.Dock: Native.mg_dock_end(); break;
            case Kind.Motion: Native.mg_motion_end(); break;
            case Kind.Glass: Native.mg_glass_end(); break;
            case Kind.Style: Native.mg_style_pop(_count); break;
            case Kind.Group: Native.mg_group_end(); break;
            case Kind.Mask: Native.mg_mask_end(); break;
            case Kind.Fold: if (Open) Native.mg_fold_end(); break;
            case Kind.Chart: Native.mg_chart_end(); break;
            case Kind.Cell when Open: Native.mg_table_cell_end(); break;
            case Kind.Submenu when Open: Native.mg_submenu_end(); break;
            case Kind.Palette when Open: Native.mg_palette_end(); break;
            case Kind.DockPanel when Open: Native.mg_dock_panel_end(); break;
            case Kind.Menu when Open: Native.mg_menu_end(); break;
            case Kind.Tree when Open: Native.mg_tree_end(); break;
            case Kind.Settings when Open: Native.mg_settings_end(); break;
            case Kind.Popup when Open: Native.mg_popup_end(); break;
            case Kind.Modal when Open: Native.mg_modal_end(); break;
        }
    }
    public static implicit operator bool(Scope s) => s.Open;
}

/// <summary>MeGUI for .NET. Call everything from one thread, inside the frame callback of <see cref="Run"/>.</summary>
public static unsafe class Ui
{
    // Runs before any other code here, also when Native is used directly.
#pragma warning disable CA2255
    [ModuleInitializer]
#pragma warning restore CA2255
#if NET8_0_OR_GREATER
    internal static void RegisterLibrary() => NativeLibrary.SetDllImportResolver(typeof(Ui).Assembly, Resolve);

    /// <summary>Finds the library beside the app or in runtimes/, which also covers plain project references.</summary>
    private static nint Resolve(string name, Assembly assembly, DllImportSearchPath? path)
    {
        if (name != "megui_native") return 0;
        string os = OperatingSystem.IsWindows() ? "win" : OperatingSystem.IsMacOS() ? "osx" : "linux";
        string file = OperatingSystem.IsWindows() ? "megui_native.dll" : OperatingSystem.IsMacOS() ? "libmegui_native.dylib" : "libmegui_native.so";
        string rid = $"{os}-{RuntimeInformation.ProcessArchitecture.ToString().ToLowerInvariant()}";
        foreach (string p in new[] { Path.Combine(AppContext.BaseDirectory, file), Path.Combine(AppContext.BaseDirectory, "runtimes", rid, "native", file), Path.Combine(AppContext.BaseDirectory, "runtimes", os, "native", file) }) // the library for Macs holds both kinds
            if (File.Exists(p) && NativeLibrary.TryLoad(p, out nint h)) return h;
        return Inside.Library(); // 0: the system searches
    }
#else
    internal static void RegisterLibrary() => OldLoader.Load();
#endif

    private static string Str(nint p) => Marshal.PtrToStringUTF8(p) ?? "";

    // ---- app ----------------------------------------------------------------

    /// <summary>Opens a window and calls <paramref name="frame"/> until it is closed.</summary>
    public static void Run(string title, int width, int height, Action frame, AppFlags flags = AppFlags.Borderless)
    {
        if (Native.mg_app_open(title, width, height, (uint)flags) == 0) throw new InvalidOperationException("MeGUI: " + Str(Native.mg_error()));
        try { while (Native.mg_app_begin() != 0) { frame(); Native.mg_app_end(); } }
        finally { Native.mg_app_close(); }
    }
    public static void Quit() => Native.mg_app_quit();
    public static string Version => Str(Native.mg_version());
    public static float Time => Native.mg_time();
    public static float Fps => Native.mg_fps();
    public static int DrawCalls => Native.mg_stat_draw_calls();
    public static int Primitives => Native.mg_stat_primitives();

    // ---- structure ------------------------------------------------------------

    /// <summary>A window that fills the app.</summary>
    public static Scope Window(string title) => Window(title, 0, 0, WindowFlags.Fill);
    /// <summary>A floating window.</summary>
    public static Scope Window(string title, float width, float height, WindowFlags flags = WindowFlags.None) => new(Scope.Kind.Window, Native.mg_window_begin(title, width, height, (uint)flags) != 0);
    public static void WindowPosition(float x, float y) => Native.mg_window_position(x, y);
    /// <summary>Minimize and close buttons. True when close was clicked.</summary>
    public static bool WindowControls() => Native.mg_window_controls() != 0;
    public static Scope Sidebar(SidebarStyle style = SidebarStyle.Full, float width = 0) { Native.mg_sidebar_begin((int)style, width); return new(Scope.Kind.Sidebar); }
    public static void SidebarBottom() => Native.mg_sidebar_bottom();
    public static void Brand(string title, string subtitle = "", string icon = "") => Native.mg_brand(title, subtitle, icon);
    public static void NavGroup(string label) => Native.mg_nav_group(label);
    public static bool Nav(string label, string icon, ref int current, int value) { fixed (int* p = &current) return Native.mg_nav_item(label, icon, p, value) != 0; }
    public static bool Nav<T>(string label, string icon, ref T current, T value) where T : struct, System.Enum
    {
        int c = Convert.ToInt32(current);
        bool r = Nav(label, icon, ref c, Convert.ToInt32(value));
        if (r) current = value;
        return r;
    }
    public static bool Profile(string name, string detail = "") => Native.mg_profile(name, detail) != 0;
    public static Scope Header() { Native.mg_header_begin(); return new(Scope.Kind.Header); }
    /// <summary>Aligns what follows in the header to the right.</summary>
    public static void HeaderRight() => Native.mg_header_right();
    public static void Title(string title, string subtitle = "") => Native.mg_title(title, subtitle);
    public static bool Tabs(string id, ref int current, params string[] items) { fixed (int* p = &current) return Native.mg_tabs(id, items, items.Length, p) != 0; }
    /// <summary>Floats over the bottom of the window, on glass. Call it after the content.</summary>
    public static bool TabBar(string id, ref int current, params (string Name, string Icon)[] items) { fixed (int* p = &current) return Native.mg_tab_bar(id, Array.ConvertAll(items, q => q.Name), Array.ConvertAll(items, q => q.Icon), items.Length, p) != 0; }
    public static bool IconButton(string id, string icon, string tooltip = "") => Native.mg_icon_button(id, icon, tooltip) != 0;
    public static void Footer(string left, string right = "") => Native.mg_footer(left, right);
    /// <summary>The scrolling page area.</summary>
    public static Scope Content() { Native.mg_content_begin(); return new(Scope.Kind.Content); }
    public static Scope Columns(int count) { Native.mg_columns_begin(count); return new(Scope.Kind.Columns); }
    public static void NextColumn() => Native.mg_column_next();
    /// <summary>The next items share one line equally.</summary>
    public static Scope Row(int count) { Native.mg_row_begin(count); return new(Scope.Kind.Row); }
    public static Scope Card(string title, string icon = "") { Native.mg_card_begin(title, icon); return new(Scope.Kind.Card); }
    /// <summary>A card with a switch in its header. Its controls dim while it is off.</summary>
    public static Scope Card(string title, string icon, ref bool enabled) { int v = enabled ? 1 : 0; Native.mg_card_toggle_begin(title, icon, &v); enabled = v != 0; return new(Scope.Kind.Card); }
    /// <summary>A card with a fixed height that scrolls. Height 0 fills the space left.</summary>
    public static Scope Panel(string title, string icon = "", float height = 0) { Native.mg_panel_begin(title, icon, height); return new(Scope.Kind.Panel); }
    public static Scope Scroll(string id, float height = 0) { Native.mg_scroll_begin(id, height); return new(Scope.Kind.Scroll); }
    /// <summary>Two panes with a draggable divider. Call <see cref="SplitNext"/> between them.</summary>
    public static Scope Split(string id, ref float ratio, bool vertical = false, float height = 0) { float r = ratio; Native.mg_split_begin(id, vertical ? 1 : 0, &r, height); ratio = r; return new(Scope.Kind.Split); }
    public static void SplitNext() => Native.mg_split_next();

    // ---- controls -----------------------------------------------------------------

    public static bool Button(string label, ButtonStyle style = ButtonStyle.Default, string icon = "") => Native.mg_button_ex(label, icon, (int)style) != 0;
    public static bool Toggle(string label, ref bool value) { int v = value ? 1 : 0; bool r = Native.mg_toggle(label, &v) != 0; value = v != 0; return r; }
    public static bool Checkbox(string label, ref bool value) { int v = value ? 1 : 0; bool r = Native.mg_checkbox(label, &v) != 0; value = v != 0; return r; }
    public static bool Radio(string label, ref int current, int value) { fixed (int* p = &current) return Native.mg_radio(label, p, value) != 0; }
    /// <param name="format">C format with one number, such as "%.0f%%".</param>
    public static bool Slider(string label, ref float value, float min, float max, string format = "%.2f") { fixed (float* p = &value) return Native.mg_slider_float(label, p, min, max, format) != 0; }
    public static bool Slider(string label, ref int value, int min, int max, string format = "%d") { fixed (int* p = &value) return Native.mg_slider_int(label, p, min, max, format) != 0; }
    public static bool Range(string label, ref float low, ref float high, float min, float max, string format = "%.0f") { fixed (float* a = &low, b = &high) return Native.mg_range(label, a, b, min, max, format) != 0; }
    public static bool Number(string label, ref float value, float step = 1, float min = -1e9f, float max = 1e9f, string format = "%.0f") { fixed (float* p = &value) return Native.mg_number(label, p, step, min, max, format) != 0; }
    public static bool Combo(string label, ref int current, params string[] items) { fixed (int* p = &current) return Native.mg_combo(label, p, items, items.Length) != 0; }
    /// <summary>Picks a value of an enum by name.</summary>
    public static bool Combo<T>(string label, ref T current) where T : struct, System.Enum
    {
        int i = Array.IndexOf(EnumCache<T>.Values, current);
        bool r = Combo(label, ref i, EnumCache<T>.Names);
        if (r) current = EnumCache<T>.Values[i];
        return r;
    }
    private static class EnumCache<T> where T : struct, System.Enum { public static readonly T[] Values = Enum.GetValues<T>(); public static readonly string[] Names = Enum.GetNames<T>(); }
    /// <summary>Any of up to 32 items, one bit each.</summary>
    public static bool MultiCombo(string label, ref uint mask, params string[] items) { fixed (uint* p = &mask) return Native.mg_multi_combo(label, p, items, items.Length) != 0; }
    /// <summary>Small switches that wrap, up to 32. One bit of the mask for each.</summary>
    public static bool Chips(string label, ref uint mask, params string[] items) { fixed (uint* p = &mask) return Native.mg_chips(label, items, items.Length, p) != 0; }
    /// <summary>A large switch with an icon, for a row of them.</summary>
    public static bool Tile(string label, string icon, ref bool value, string detail = "") { int v = value ? 1 : 0; bool r = Native.mg_tile(label, detail, icon, &v) != 0; value = v != 0; return r; }
    /// <summary>Stars.</summary>
    public static bool Rating(string label, ref int value, int most = 5) { fixed (int* p = &value) return Native.mg_rating(label, p, most) != 0; }
    /// <summary>One of a few choices, side by side, up to 12.</summary>
    public static bool Segmented(string label, ref int index, params string[] items) { fixed (int* p = &index) return Native.mg_segmented(label, items, items.Length, p) != 0; }
    /// <summary>A code of digits, one box for each.</summary>
    public static bool Pin(string label, ref string code, int digits = 6, TextFlags flags = TextFlags.None) => Edit(ref code, 64, (b, n) => Native.mg_pin(label, (byte*)b, n, digits, (uint)flags));
    /// <summary>A password with a button that shows it, and how good it is.</summary>
    public static bool Password(string label, ref string password, string hint = "") => Edit(ref password, 512, (b, n) => Native.mg_password(label, (byte*)b, n, hint));
    /// <summary>0 is empty, 1 is easy to guess, 4 is very good.</summary>
    public static int PasswordStrength(string password) => Native.mg_password_strength(password);
    /// <summary>A time, with hours from 0 to 23.</summary>
    public static bool Clock(string label, ref int hour, ref int minute) { fixed (int* h = &hour, m = &minute) return Native.mg_clock(label, h, m) != 0; }
    /// <summary>Like a date, but the month is always open.</summary>
    public static bool Calendar(string label, ref int year, ref int month, ref int day) { fixed (int* y = &year, m = &month, d = &day) return Native.mg_calendar(label, y, m, d) != 0; }
    /// <summary>From -1 to 1, up is 1. It goes back to 0 when it is let go.</summary>
    public static bool Joystick(string label, ref Vector2 at, float size = 0) { fixed (Vector2* p = &at) return Native.mg_joystick(label, (float*)p, (float*)p + 1, size) != 0; }
    /// <summary>A button that has to be held, for what cannot be undone. True when it was held long enough.</summary>
    public static bool Hold(string label, string icon = "", float seconds = 1, bool accent = false) => Native.mg_hold(label, icon, seconds, accent ? 1 : 0) != 0;
    /// <summary>A message in a chat.</summary>
    public static void Bubble(string text, bool mine, string name = "", string time = "") => Native.mg_bubble(text, name, time, mine ? 1 : 0);
    /// <summary>Days, hours, minutes and seconds that are left.</summary>
    public static void Countdown(string label, float seconds) => Native.mg_countdown(label, seconds);
    /// <summary>A line that runs through, in pixels a second. It waits while the mouse is on it.</summary>
    public static void Ticker(string id, string text, float speed = 50) => Native.mg_ticker(id, text, speed);
    /// <summary>What happened, one below the other: "Title | detail | time". current is the one that is going on, -1 for none.</summary>
    public static void Activity(string id, int current, params string[] items) => Native.mg_activity(id, items, items.Length, current);
    /// <summary>A plan to choose. With a badge it stands out, and an item that begins with - is not in it. True when its button was clicked.</summary>
    public static bool Price(string label, string price, string per, string button, string badge, params string[] items) => Native.mg_price(label, price, per, badge, items, items.Length, button) != 0;
    /// <summary>A QR code for up to 666 bytes.</summary>
    public static void Qr(string label, string text, float size = 0) => Native.mg_qr(label, text, size);
    /// <summary>Questions that open. open is which one, -1 for none.</summary>
    public static bool Faq(string label, string[] questions, string[] answers, ref int open) { fixed (int* p = &open) return Native.mg_faq(label, questions, answers, Math.Min(questions.Length, answers.Length), p) != 0; }
    /// <summary>A bar that shows what was lost, and beats when little is left.</summary>
    public static void Health(string label, float value, float most = 100, string icon = "heart", HealthStyle style = HealthStyle.Auto) => Native.mg_health(label, icon, value, most, (int)style);
    /// <summary>An inventory. An empty icon is an empty place, and counts may be null.</summary>
    public static bool Slots(string label, string[] icons, ref int selected, int columns = 0, int[]? counts = null)
    {
        if (counts != null && counts.Length < icons.Length) throw new ArgumentException("one count for each icon", nameof(counts));
        fixed (int* c = counts, p = &selected) return Native.mg_slots(label, icons, c, icons.Length, columns, p) != 0;
    }
    // ---- since 1.14 ---------------------------------------------------------

    /// <summary>A number between - and +.</summary>
    public static bool Stepper(string label, ref float value, float min = 0, float max = 100, float step = 1, string format = "%.0f") { fixed (float* p = &value) return Native.mg_stepper(label, p, min, max, step, format) != 0; }
    /// <summary>A heart that pops. A count below 0 shows no number.</summary>
    public static bool Like(string label, ref bool on, int count = -1, string icon = "heart") { int v = on ? 1 : 0; bool did = Native.mg_like(label, icon, &v, count) != 0; on = v != 0; return did; }
    /// <summary>One of several colors, each 0xRRGGBBAA.</summary>
    public static bool Swatches(string label, uint[] colors, ref int index) { fixed (uint* c = colors) fixed (int* p = &index) return Native.mg_swatches(label, c, colors.Length, p) != 0; }
    /// <summary>A direction: 0 is north, 90 is east. With Shift in steps of 15.</summary>
    public static bool Compass(string label, ref float degrees, float size = 0) { fixed (float* p = &degrees) return Native.mg_compass(label, p, size) != 0; }
    public static void Battery(string label, float percent, bool charging = false) => Native.mg_battery(label, percent, charging ? 1 : 0);
    /// <summary>The buttons and the time of a song, in seconds. You play it.</summary>
    public static PlayerAction Player(string id, string title, string artist, ref float position, float length, ref bool playing)
    {
        int v = playing ? 1 : 0;
        fixed (float* p = &position) { var did = (PlayerAction)Native.mg_player(id, title, artist, p, length, &v); playing = v != 0; return did; }
    }
    public static void Quote(string text, string who = "") => Native.mg_quote(text, who);
    /// <summary>Colored code with a button that copies it. True when it was copied.</summary>
    public static bool CodeBox(string label, string code) => Native.mg_code_box(label, code) != 0;
    /// <summary>Cards to swipe through, each "icon | title | text".</summary>
    public static bool Carousel(string label, string[] cards, ref int index, float height = 0) { fixed (int* p = &index) return Native.mg_carousel(label, cards, cards.Length, p, height) != 0; }
    /// <summary>A drum to turn, as on phones.</summary>
    public static bool Wheel(string label, string[] items, ref int index, float height = 0) { fixed (int* p = &index) return Native.mg_wheel(label, items, items.Length, p, height) != 0; }
    /// <summary>A number with its history. A change that begins with - is red.</summary>
    public static void Trend(string label, string value, string change, Floats history) { fixed (float* p = history) Native.mg_trend(label, value, change, p, history.Length); }
    /// <summary>A solid body to turn with the mouse. True when somebody turned it.</summary>
    public static bool Model(string label, ModelShape shape, ref float turn, ModelStyle style = ModelStyle.Wire, float height = 0) { fixed (float* p = &turn) return Native.mg_model(label, (int)shape, (int)style, p, height) != 0; }
    /// <summary>What is drawn inside is cut to a shape, fades out at some sides, or both. Round goes from 0 to 100.</summary>
    public static Scope Mask(MaskShape shape, float round = 0, Sides fade = Sides.None, float fadePercent = 20) { Native.mg_mask_begin((int)shape, round, (int)fade, fadePercent); return new(Scope.Kind.Mask); }

    /// <summary>Nothing listens before this or <see cref="MicrophoneButton"/>. Nothing is stored or sent.</summary>
    public static bool Microphone(bool on) => Native.mg_microphone(on ? 1 : 0) != 0;
    public static MicrophoneState MicrophoneState => (MicrophoneState)Native.mg_microphone_state();
    /// <summary>0 to 1, as loud as people hear it.</summary>
    public static float MicrophoneLevel => Native.mg_microphone_level();
    /// <summary>True while somebody speaks, also in the short pauses between words.</summary>
    public static bool MicrophoneSpeaking => Native.mg_microphone_speaking() != 0;
    /// <summary>From which level on it counts as speaking, and how much louder it is made.</summary>
    public static void MicrophoneTune(float gate = .16f, float gain = 1) => Native.mg_microphone_tune(gate, gain);
    /// <summary>What was heard since the last call: one channel, 48000 samples in a second. Returns how many there are.</summary>
    public static int MicrophoneRead(FloatSpan samples) { fixed (float* p = samples) return Native.mg_microphone_read(p, samples.Length); }
    public static void MicrophoneSpectrum(FloatSpan bands) { fixed (float* p = bands) Native.mg_microphone_spectrum(p, bands.Length); }
    /// <summary>Switches the microphone, fills with the voice, and says why when it cannot listen.</summary>
    public static bool MicrophoneButton(string label, ref bool on, bool round = false) { int v = on ? 1 : 0; bool did = Native.mg_microphone_button(label, &v, round ? 1 : 0) != 0; on = v != 0; return did; }
    /// <summary>Shows who speaks. The level goes from 0 to 1, below 0 it is the microphone of this computer. True while they speak.</summary>
    public static bool Voice(string label, string detail = "", float level = -1, VoiceStyle style = VoiceStyle.Ring, float height = 0) => Native.mg_voice(label, detail, level, (int)style, height) != 0;

    /// <summary>"Nature", "Work" and so on. "Yours" for themes the program added.</summary>
    public static string ThemeGroup(string theme) => Str(Native.mg_theme_group(theme));
    /// <summary>What backgrounds that react to music hear, 0 to 1. Below 0 they listen by themselves.</summary>
    public static void BackgroundMusic(float level) => Native.mg_background_music(level);
    /// <summary>How bright things bleed: "soft", "dreamy", "neon" ... see <see cref="BloomPresets"/>.</summary>
    public static bool BloomPreset(string name) => Native.mg_bloom_preset(name) != 0;
    public static IReadOnlyList<string> BloomPresets { get { var all = new string[Native.mg_bloom_preset_count()]; for (int i = 0; i < all.Length; i++) all[i] = Str(Native.mg_bloom_preset_name(i)); return all; } }
    /// <summary>What glass looks like: "clear", "frosted", "crystal" ... see <see cref="GlassPresets"/>.</summary>
    public static bool GlassPreset(string name) => Native.mg_glass_preset(name) != 0;
    public static IReadOnlyList<string> GlassPresets { get { var all = new string[Native.mg_glass_preset_count()]; for (int i = 0; i < all.Length; i++) all[i] = Str(Native.mg_glass_preset_name(i)); return all; } }

    /// <summary>Several qualities of one thing. most 0 is the largest one.</summary>
    public static void Radar(string label, string[] names, Floats values, float most = 0, float height = 0) { fixed (float* p = values) Native.mg_radar(label, names, p, Math.Min(names.Length, values.Length), most, height); }
    /// <summary>Vertical sliders side by side. A double click goes to the middle.</summary>
    public static bool Equalizer(string label, float[] values, string[] names, float min = -12, float max = 12, float height = 0) { fixed (float* p = values) return Native.mg_equalizer(label, p, names, Math.Min(names.Length, values.Length), min, max, height) != 0; }
    /// <summary>Moving bars for what MeGUI plays right now.</summary>
    public static void Levels(string label, float height = 0, LevelsStyle style = LevelsStyle.Bars) => Native.mg_levels(label, null, 0, height, (int)style);
    /// <summary>Moving bars for levels of your own, from 0 to 1.</summary>
    public static void Levels(string label, Floats levels, float height = 0, LevelsStyle style = LevelsStyle.Bars) { fixed (float* p = levels) Native.mg_levels(label, p, levels.Length, height, (int)style); }
    /// <summary>A field that opens all icons, with a search.</summary>
    public static bool IconPicker(string label, ref string icon) => Edit(ref icon, 64, (b, n) => Native.mg_icon_picker(label, (byte*)b, n));
    /// <summary>A key code, or -(button + 1) for a mouse button. 0 is none.</summary>
    public static bool Keybind(string label, ref int key) { fixed (int* p = &key) return Native.mg_keybind(label, p) != 0; }
    /// <summary>Red, green, blue and alpha from 0 to 1.</summary>
    public static bool Color(string label, ref Vector4 rgba) { fixed (Vector4* p = &rgba) return Native.mg_color(label, (float*)p) != 0; }
    public static bool Selectable(string label, bool selected, string icon = "") => Native.mg_selectable(label, icon, selected ? 1 : 0) != 0;
    public static bool Search(string id, ref string text, string hint = "Search") => Edit(ref text, 512, (b, n) => Native.mg_search(id, (byte*)b, n, hint));
    public static bool Input(string label, ref string text, string hint = "", TextFlags flags = TextFlags.None) => Edit(ref text, 4096, (b, n) => Native.mg_input_text(label, (byte*)b, n, hint, (uint)flags));
    public static bool TextArea(string id, ref string text, float height = 0, TextFlags flags = TextFlags.None) => Edit(ref text, 65536, (b, n) => Native.mg_text_area(id, (byte*)b, n, height, (uint)flags));

    private static byte[] _buffer = new byte[8192]; // reused by every text control
    private static bool Edit(ref string text, int room, Func<nint, int, int> call)
    {
        text ??= "";
        int need = Encoding.UTF8.GetMaxByteCount(text.Length) + room;
        if (_buffer.Length < need) _buffer = new byte[need * 2];
        int n = Encoding.UTF8.GetBytes(text, 0, text.Length, _buffer, 0);
        _buffer[n] = 0;
        fixed (byte* p = _buffer)
        {
            if (call((nint)p, n + room) == 0) return false;
            text = Str((nint)p);
            return true;
        }
    }

    // ---- text and feedback -----------------------------------------------------------

    public static void Text(string text) => Native.mg_text(text);
    public static void Muted(string text) => Native.mg_text_muted(text);
    /// <param name="rgba">0xRRGGBBAA</param>
    public static void Text(string text, uint rgba) => Native.mg_text_colored(text, rgba);
    public static void Heading(string text) => Native.mg_heading(text);
    public static void Badge(string label, string value, Level level = Level.Info) => Native.mg_badge(label, value, (int)level);
    public static void Separator() => Native.mg_separator();
    public static void Space(float height) => Native.mg_space(height);
    /// <summary>Small text under the next toggle, checkbox or slider.</summary>
    public static void Describe(string text) => Native.mg_describe(text);
    /// <summary>Tooltip for the previous item.</summary>
    public static void Tooltip(string text) => Native.mg_tooltip(text);
    public static void Progress(string label, float fraction) => Native.mg_progress(label, fraction);
    public static void Spinner(float size = 22) => Native.mg_spinner(size);
    public static void Notify(Level level, string title, string text = "", float seconds = 4) => Native.mg_notify((int)level, title, text, seconds);
    /// <summary>A full-window loading screen. A negative fraction means unknown.</summary>
    public static void Loading(string title, string status = "", float fraction = -1) => Native.mg_loading(title, status, fraction);

    // ---- data ----------------------------------------------------------------------------

    /// <summary>A tree branch. Check <see cref="Scope.Open"/> before adding children.</summary>
    public static Scope Tree(string label, string icon, ref int selected, int value) { fixed (int* p = &selected) return new(Scope.Kind.Tree, Native.mg_tree_begin(label, icon, p, value) != 0); }
    public static bool Leaf(string label, string icon, ref int selected, int value) { fixed (int* p = &selected) return Native.mg_tree_leaf(label, icon, p, value) != 0; }
    public static Scope Table(string id, float height, params string[] headers) { Native.mg_table_begin(id, headers, headers.Length, height); return new(Scope.Kind.Table); }
    /// <summary>The column the user sorted by, or -1. Sort your data, then add rows.</summary>
    public static (int Column, bool Descending) TableSort() { int c, d; Native.mg_table_sort(&c, &d); return (c, d != 0); }
    public static bool TableRow(bool selected = false) => Native.mg_table_row(selected ? 1 : 0) != 0;
    public static void Cell(string text) => Native.mg_table_cell(text);
    public static void Cell(string text, Level level) => Native.mg_table_cell_badge(text, (int)level);
    public static Scope Log(string id, float height = 0) { Native.mg_log_begin(id, height); return new(Scope.Kind.Log); }
    public static void LogLine(Level level, string time, string text) => Native.mg_log_line((int)level, time, text);
    public static void Stat(string label, string value, string change = "", Level level = Level.Success, Floats history = default!) { fixed (float* p = history) Native.mg_stat(label, value, change, (int)level, p, p == null ? 0 : history.Length); }
    /// <summary>Equal min and max fit the data.</summary>
    public static void PlotLine(string id, Floats values, float min = 0, float max = 0, float height = 130) { fixed (float* p = values) Native.mg_plot_line(id, p, values.Length, min, max, height); }
    public static void PlotBars(string id, Floats values, float min = 0, float max = 0, float height = 130) { fixed (float* p = values) Native.mg_plot_bars(id, p, values.Length, min, max, height); }
    public static void Gauge(string label, string value, float fraction) => Native.mg_gauge(label, value, fraction);

    // ---- popups ------------------------------------------------------------------------------

    /// <summary>A gear on the previous toggle, checkbox or card that opens more options.</summary>
    public static Scope Settings() => new(Scope.Kind.Settings, Native.mg_settings_begin() != 0);
    public static void OpenPopup(string id) => Native.mg_popup_open(id);
    public static Scope Popup(string id, float width = 200) => new(Scope.Kind.Popup, Native.mg_popup_begin(id, width) != 0);
    public static void OpenModal(string id) => Native.mg_modal_open(id);
    public static Scope Modal(string id, string title, float width = 380) => new(Scope.Kind.Modal, Native.mg_modal_begin(id, title, width) != 0);
    /// <summary>Closes the popup or modal this is called in.</summary>
    public static void ClosePopup() => Native.mg_popup_close();
    /// <summary>A right-click menu for the previous item.</summary>
    public static Scope ContextMenu(string id, float width = 190) { if (Native.mg_item_right_clicked() != 0) OpenPopup(id); return Popup(id, width); }

    // ---- docking, menus, drag and drop, long lists ---------------------------------------------------

    /// <summary>An area with panels that people drag to rearrange. Height 0 fills the space left.</summary>
    public static Scope Dock(string id, float height = 0) { Native.mg_dock_begin(id, height); return new(Scope.Kind.Dock); }
    /// <summary>Check <see cref="Scope.Open"/> before drawing. Side and size only matter the first time.</summary>
    public static Scope DockPanel(string title, string icon = "", DockSide side = DockSide.Center, float size = 0) => new(Scope.Kind.DockPanel, Native.mg_dock_panel_begin(title, icon, null, (int)side, size) != 0);
    /// <summary>A panel with a close button.</summary>
    public static Scope DockPanel(string title, string icon, ref bool open, DockSide side = DockSide.Center, float size = 0) { int v = open ? 1 : 0; bool r = Native.mg_dock_panel_begin(title, icon, &v, (int)side, size) != 0; open = v != 0; return new(Scope.Kind.DockPanel, r); }
    /// <summary>Brings a panel's tab to the front.</summary>
    public static void DockShow(string dock, string panel) => Native.mg_dock_show(dock, panel);
    /// <summary>Goes back to the starting layout.</summary>
    public static void DockReset(string dock) => Native.mg_dock_reset(dock);
    /// <summary>A button that opens a menu. Fits in a header.</summary>
    public static Scope Menu(string label) => new(Scope.Kind.Menu, Native.mg_menu_begin(label) != 0);
    /// <param name="shortcut">Only shown. Use <see cref="Shortcut"/> to react to it.</param>
    public static bool MenuItem(string label, string icon = "", string shortcut = "") => Native.mg_menu_item(label, icon, shortcut) != 0;
    /// <summary>Lets people drag the previous item. True while they do.</summary>
    public static bool DragSource(string type, int payload, string label) => Native.mg_drag_source(type, payload, label) != 0;
    /// <summary>Lets the previous item accept a drag of this type. True when something was dropped.</summary>
    public static bool DropTarget(string type, out int payload) { int p = 0; bool r = Native.mg_drop_target(type, &p) != 0; payload = p; return r; }
    /// <summary>Calls <paramref name="row"/> only for the rows on screen, so a million cost the same as twenty.</summary>
    public static void List(string id, float height, int count, float rowHeight, Action<int> row)
    {
        int first, last;
        Native.mg_list_begin(id, height, count, rowHeight, &first, &last);
        try { for (int i = first; i < last; i++) row(i); }
        finally { Native.mg_list_end(); }
    }

    // ---- number fields, dates, suggestions ------------------------------------------------------------

    /// <summary>1 to 4 numbers, such as a position. Drag sideways, or click to type.</summary>
    public static bool Vector(string label, FloatSpan values, float step = .1f, string format = "%.2f") { fixed (float* p = values) return Native.mg_vector(label, p, Math.Min(values.Length, 4), step, format) != 0; }
    public static bool Vector(string label, ref Vector2 value, float step = .1f, string format = "%.2f") { fixed (Vector2* p = &value) return Native.mg_vector(label, (float*)p, 2, step, format) != 0; }
    public static bool Vector(string label, ref Vector3 value, float step = .1f, string format = "%.2f") { fixed (Vector3* p = &value) return Native.mg_vector(label, (float*)p, 3, step, format) != 0; }
    public static bool Vector(string label, ref Vector4 value, float step = .1f, string format = "%.2f") { fixed (Vector4* p = &value) return Native.mg_vector(label, (float*)p, 4, step, format) != 0; }
    public static bool Knob(string label, ref float value, float min, float max, string format = "%.2f") { fixed (float* p = &value) return Native.mg_knob(label, p, min, max, format) != 0; }
    public static bool SliderVertical(string label, ref float value, float min, float max, float height = 160, string format = "%.2f") { fixed (float* p = &value) return Native.mg_slider_vertical(label, p, min, max, height, format) != 0; }
    public static bool Date(string label, ref DateOnly value)
    {
        int y = value.Year, m = value.Month, d = value.Day;
        if (Native.mg_date(label, &y, &m, &d) == 0) return false;
        value = new DateOnly(y, m, d);
        return true;
    }
    /// <summary>A text field that offers matching items while people type.</summary>
    public static bool InputSuggest(string label, ref string text, string hint, params string[] items) => Edit(ref text, 4096, (b, n) => Native.mg_input_suggest(label, (byte*)b, n, hint, items, items.Length));

    // ---- parts of pages ---------------------------------------------------------------------------------

    /// <summary>A message on the page.</summary>
    public static void Alert(string title, string text = "", Level level = Level.Info) => Native.mg_alert(title, text, (int)level, null);
    /// <summary>A message with a button that closes it. True when it was closed now.</summary>
    public static bool Alert(string title, string text, Level level, ref bool open) { int v = open ? 1 : 0; bool r = Native.mg_alert(title, text, (int)level, &v) != 0; open = v != 0; return r; }
    /// <summary>A round picture with the first letters. Size 0 is the usual one. True when clicked.</summary>
    public static bool Avatar(string name, float size = 0, Presence presence = Presence.Nothing) => Native.mg_avatar(name, size, (int)presence) != 0;
    /// <summary>Several that overlap, the rest as +3. <paramref name="most"/> 0 shows all. Returns the one that was clicked, or -1.</summary>
    public static int Avatars(string id, string[] names, float size = 0, int most = 0) => Native.mg_avatars(id, names, names.Length, size, most);
    /// <summary>A picture with two lines.</summary>
    public static void Person(string name, string detail = "", Presence presence = Presence.Nothing) => Native.mg_person(name, detail, (int)presence);
    /// <summary>Where somebody is in a process. <paramref name="current"/> = the number of items: all done.</summary>
    public static bool Steps(string id, ref int current, params string[] items) { fixed (int* p = &current) return Native.mg_steps(id, items, items.Length, p) != 0; }
    /// <summary>The way to this page. Returns the one that was clicked, or -1.</summary>
    public static int Breadcrumbs(string id, params string[] items) => Native.mg_breadcrumbs(id, items, items.Length);
    /// <summary>Page numbers from 1 to <paramref name="count"/>.</summary>
    public static bool Pages(string id, ref int page, int count) { fixed (int* p = &page) return Native.mg_pages(id, p, count) != 0; }
    /// <summary>"Ctrl+K" drawn as keys, with a label.</summary>
    public static void KeyCaps(string keys, string label = "") => Native.mg_key_caps(keys, label);
    /// <summary>Holds the place of something that is still loading. Width 0 fills, height 0 is the usual one.</summary>
    public static void Skeleton(SkeletonKind kind = SkeletonKind.Text, float width = 0, float height = 0) => Native.mg_skeleton((int)kind, width, height);
    /// <summary>For a page or list with nothing in it. Height 0 is automatic.</summary>
    public static void Empty(string icon, string title, string text = "", float height = 0) => Native.mg_empty(icon, title, text, height);
    /// <summary>A line that opens and closes what follows: <c>using (var more = Ui.Fold("More", ref open)) if (more.Open) { ... }</c></summary>
    public static Scope Fold(string label, ref bool open, string icon = "") { int v = open ? 1 : 0; bool r = Native.mg_fold_begin(label, icon, &v) != 0; open = v != 0; return new(Scope.Kind.Fold, r); }
    /// <summary>A slider from 0 to 1 that shows how much one can see through.</summary>
    public static bool Opacity(string label, ref float value) { fixed (float* p = &value) return Native.mg_opacity(label, p) != 0; }

    // ---- charts, and tables with controls ---------------------------------------------------------------

    /// <summary>Axes, a legend and a tooltip around the series that follow. Drag to pan, wheel to zoom (with Ctrl on pages that scroll), double-click to fit.</summary>
    public static Scope Chart(string id, float height = 220, ChartFlags flags = ChartFlags.None) { Native.mg_chart_begin(id, height, (uint)flags); return new(Scope.Kind.Chart); }
    /// <summary>Equal min and max fit the data. An empty format is automatic.</summary>
    public static void AxisX(string label, float min = 0, float max = 0, string format = "") => Native.mg_chart_axis(0, label, min, max, format);
    public static void AxisY(string label, float min = 0, float max = 0, string format = "") => Native.mg_chart_axis(1, label, min, max, format);
    /// <summary>The values are at x = 0, 1, 2 and so on.</summary>
    /// <param name="rgba">0 picks a color.</param>
    public static void Plot(Series kind, string name, Floats y, uint rgba = 0) { if (rgba != 0) Native.mg_chart_color(rgba); fixed (float* p = y) Native.mg_chart_series((int)kind, name, null, p, y.Length); }
    public static void Plot(Series kind, string name, Floats x, Floats y, uint rgba = 0) { if (rgba != 0) Native.mg_chart_color(rgba); fixed (float* a = x, b = y) Native.mg_chart_series((int)kind, name, a, b, Math.Min(x.Length, y.Length)); }
    /// <summary>Rings like those of a fitness watch, up to 6. 1 is a full round, more than 1 goes around again.</summary>
    public static void Rings(string id, float height, params (string Name, float Value)[] parts) { fixed (float* p = Array.ConvertAll(parts, q => q.Value)) Native.mg_rings(id, Array.ConvertAll(parts, q => q.Name), p, parts.Length, height); }
    public static void Donut(string id, float height, params (string Name, float Value)[] parts) { fixed (float* p = Array.ConvertAll(parts, q => q.Value)) Native.mg_donut(id, Array.ConvertAll(parts, q => q.Name), p, parts.Length, height); }
    /// <param name="values">Row by row.</param>
    public static void Heatmap(string id, Floats values, int columns, float height = 0, float min = 0, float max = 0) { fixed (float* p = values) Native.mg_heatmap(id, p, columns > 0 ? values.Length / columns : 0, columns, min, max, height); }
    /// <summary>A table cell with a control in it. Check <see cref="Scope.Open"/> before adding the control.</summary>
    public static Scope CellControl() => new(Scope.Kind.Cell, Native.mg_table_cell_begin() != 0);
    /// <summary>For the rows that follow.</summary>
    public static void TableRowHeight(float height) => Native.mg_table_row_height(height);
    /// <summary>Ctrl+click, Shift+click and Ctrl+A for any list or table. Call it for each item; <paramref name="clicked"/> is what the row returned.</summary>
    public static bool MultiSelect(string id, bool clicked, int index, BoolSpan selected) { fixed (bool* p = selected) return Native.mg_multi_select(id, clicked ? 1 : 0, index, (byte*)p, selected.Length) != 0; }

    // ---- canvas, nodes, curves, timeline ------------------------------------------------------------------

    /// <summary>An endless area people pan and zoom. Any control works inside, see <see cref="CanvasItem"/>. Height 0 fills the space left.</summary>
    public static void Canvas(string id, float height, ref CanvasView view, Action build)
    {
        CanvasView v = view;
        Native.mg_canvas_begin(id, height, &v.X, &v.Y, &v.Zoom);
        try { build(); }
        finally { Native.mg_canvas_end(); }
        view = v;
    }
    /// <summary>Places what follows on the canvas.</summary>
    public static void CanvasItem(float x, float y, float width) => Native.mg_canvas_item(x, y, width);
    /// <summary>Turns a canvas position into one for the Native.mg_draw_ functions.</summary>
    public static Vector2 CanvasPoint(float x, float y) { Vector2 p; Native.mg_canvas_point(x, y, &p.X, &p.Y); return p; }
    public static Vector2 CanvasMouse() { Vector2 p; Native.mg_canvas_mouse(&p.X, &p.Y); return p; }
    /// <summary>A node editor: add each <see cref="Node"/>, then each <see cref="NodeLink"/>. True when the user connected two pins.</summary>
    public static bool Nodes(string id, float height, Action build, out int from, out int to)
    {
        int a = 0, b = 0, made = 0;
        Native.mg_nodes_begin(id, height);
        try { build(); }
        finally { made = Native.mg_nodes_end(&a, &b); }
        from = a; to = b;
        return made != 0;
    }
    /// <summary>Pins and any controls. True when the user deleted it: remove it from your list.</summary>
    public static bool Node(int node, string title, string icon, ref Vector2 position, float width, Action build)
    {
        fixed (Vector2* p = &position) Native.mg_node_begin(node, title, icon, &p->X, &p->Y, width);
        bool gone = false;
        try { build(); }
        finally { gone = Native.mg_node_end() != 0; }
        return gone;
    }
    /// <param name="rgba">0 is the accent.</param>
    public static void NodeInput(int pin, string label, uint rgba = 0) => Native.mg_node_input(pin, label, rgba);
    public static void NodeOutput(int pin, string label, uint rgba = 0) => Native.mg_node_output(pin, label, rgba);
    /// <summary>True when the user removed it: remove it from your list.</summary>
    public static bool NodeLink(int link, int from, int to) => Native.mg_node_link(link, from, to) != 0;
    public static bool NodeSelected(int node) => Native.mg_node_selected(node) != 0;
    /// <summary>Right after <see cref="Nodes"/>: shows every node.</summary>
    public static void NodesFit() => Native.mg_nodes_fit();
    /// <summary>Points from 0 to 1, sorted by X. Double-click adds one, right-click removes one.</summary>
    public static bool Curve(string label, List<Vector2> points, float height = 150)
    {
        int n = points.Count, room = Math.Max(32, n + 1);
        var buffer = new Vector2[room];
        points.CopyTo(buffer);
        int changed;
        fixed (Vector2* p = buffer) changed = Native.mg_curve(label, (float*)p, &n, room, height);
        if (changed == 0) return false;
        points.Clear();
        for (int i = 0; i < n; i++) points.Add(buffer[i]);
        return true;
    }
    public static float CurveAt(List<Vector2> points, float x) { fixed (Vector2* p = CollectionsMarshal.AsSpan(points)) return Native.mg_curve_at((float*)p, points.Count, x); }
    /// <summary>Length is in seconds. Add tracks with clips and keys. True when the user moved the time.</summary>
    public static bool Timeline(string id, ref float time, float length, float height, Action build)
    {
        int changed;
        fixed (float* p = &time) changed = Native.mg_timeline_begin(id, p, length, height);
        try { build(); }
        finally { Native.mg_timeline_end(); }
        return changed != 0;
    }
    public static void Track(string label, string icon = "") => Native.mg_timeline_track(label, icon);
    public static bool Clip(string label, ref float start, ref float end, uint rgba = 0) { fixed (float* a = &start, b = &end) return Native.mg_timeline_clip(label, a, b, rgba) != 0; }
    public static bool TrackKey(string id, ref float time) { fixed (float* p = &time) return Native.mg_timeline_key(id, p) != 0; }

    // ---- commands, undo, Markdown, developer tools ------------------------------------------------------------

    /// <summary>A menu inside a menu or popup.</summary>
    public static Scope Submenu(string label, string icon = "") => new(Scope.Kind.Submenu, Native.mg_submenu_begin(label, icon) != 0);
    public static bool MenuCheck(string label, ref bool value, string shortcut = "") { int v = value ? 1 : 0; bool r = Native.mg_menu_check(label, &v, shortcut) != 0; value = v != 0; return r; }
    /// <summary>A searchable list of everything your app can do. Ctrl+K opens it. Use it every frame, outside windows, and add commands while it is open.</summary>
    public static Scope Palette(string hint = "") => new(Scope.Kind.Palette, Native.mg_palette_begin(hint) != 0);
    /// <summary>True when it was chosen: run it.</summary>
    public static bool Command(string label, string icon = "", string shortcut = "") => Native.mg_palette_item(label, icon, shortcut) != 0;
    public static void OpenPalette() => Native.mg_palette_open();
    /// <summary>Takes back the last drag, click or stretch of typing. The control then reports a change. False if there was nothing to undo.</summary>
    public static bool Undo() => Native.mg_undo() != 0;
    public static bool Redo() => Native.mg_redo() != 0;
    public static bool CanUndo => Native.mg_can_undo() != 0;
    public static bool CanRedo => Native.mg_can_redo() != 0;
    /// <summary>Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z for every control. Call it every frame.</summary>
    public static void UndoKeys() => Native.mg_undo_keys();
    /// <summary>Returns the address of a link that was clicked, or null.</summary>
    public static string? Markdown(string text) => Marshal.PtrToStringUTF8(Native.mg_markdown(text));
    /// <summary>A window with speed, shapes and a picker for controls. Call it outside other windows.</summary>
    public static void Inspector(ref bool open) { int v = open ? 1 : 0; Native.mg_inspector(&v); open = v != 0; }
    /// <summary>Controls for every color and size of the theme, and a button that copies them as code.</summary>
    public static bool ThemeEditor() => Native.mg_theme_editor() != 0;

    // ---- animation and effects -----------------------------------------------------------------------

    /// <summary>Follows the target smoothly. Call it every frame with the same id.</summary>
    public static float Animate(string id, float target, float seconds = .25f, Ease ease = Ease.Out) => Native.mg_animate(id, target, seconds, (int)ease);
    public static uint AnimateColor(string id, uint target, float seconds = .25f, Ease ease = Ease.Out) => Native.mg_animate_color(id, target, seconds, (int)ease);
    public static float Spring(string id, float target, float stiffness = 200, float damping = 18) => Native.mg_spring(id, target, stiffness, damping);
    public static float Eased(Ease ease, float t) => Native.mg_ease((int)ease, t);
    /// <summary>0 to 1, again and again.</summary>
    public static float Loop(float seconds) => Native.mg_loop(seconds);
    /// <summary>0 to 1 and back.</summary>
    public static float Pulse(float seconds) => Native.mg_pulse(seconds);
    /// <param name="keys">X is the time and Y the value, sorted by time.</param>
    public static float Keyframes(Points keys, float time, Ease ease = Ease.InOut) { fixed (Vector2* p = keys) return Native.mg_keyframes((float*)p, keys.Length, time, (int)ease); }
    /// <summary>What follows enters like this when it first appears, or appears again.</summary>
    public static Scope Enter(string id, Motion motion, float seconds = .35f, float delay = 0) { Native.mg_motion_begin(id, (int)motion, seconds, delay); return new(Scope.Kind.Motion); }
    public static void Replay(string id) => Native.mg_motion_replay(id);
    /// <summary>Cards enter one after another on every page change. Seconds 0 turns it off.</summary>
    public static void PageMotion(Motion motion, float seconds = .4f, float stagger = .05f) => Native.mg_page_motion((int)motion, seconds, stagger);
    /// <summary>Moves, scales and fades what follows. Clicks still use the unmoved place.</summary>
    public static Scope Group(float x, float y, float scale = 1, float opacity = 1) { Native.mg_group_begin(x, y, scale, opacity); return new(Scope.Kind.Group); }
    /// <summary>Makes accent colors and effects glow. Strength 0 is off and 1 is strong.</summary>
    public static void Bloom(float strength, float radius = .6f) => Native.mg_bloom(strength, radius);
    /// <summary>On the previous item or card: glow, edge, shine, pulse or ripple.</summary>
    public static void Effect(string effect, float strength = 1) => Native.mg_item_effect(effect, strength);
    /// <summary>Plays confetti, sparks or ring once, at the mouse.</summary>
    public static void Burst(string kind) { float x, y; Native.mg_mouse(&x, &y); Native.mg_burst(kind, x, y); }
    public static void Burst(string kind, float x, float y) => Native.mg_burst(kind, x, y);
    /// <summary>shimmer, wave, rainbow, type or gradient. Size 0 is normal.</summary>
    public static void TextEffect(string text, string effect, float size = 0) => Native.mg_text_effect(text, effect, size);
    /// <summary>Adds a background of your own: vec3 effect(vec2 uv, float aspect, float time). See mg_effect_register in megui.h.</summary>
    public static void RegisterEffect(string name, string shader) { if (Native.mg_effect_register(name, shader) == 0) throw new ArgumentException(Str(Native.mg_error()), nameof(shader)); }

    // ---- look and utilities ----------------------------------------------------------------------

    public static bool Theme(string name) => Native.mg_theme(name) != 0;
    public static IReadOnlyList<string> Themes => themes.Length == Native.mg_theme_count() ? themes : themes = Enumerable.Range(0, Native.mg_theme_count()).Select(i => Str(Native.mg_theme_name(i))).ToArray(); // a new list only when themes were added
    private static string[] themes = Array.Empty<string>();
    public static IEnumerable<string> Icons => Enumerable.Range(0, Native.mg_icon_count()).Select(i => Str(Native.mg_icon_name(i)));
    /// <param name="rgba">0xRRGGBBAA</param>
    /// <param name="gradientEnd">0 uses the same color.</param>
    public static void Accent(uint rgba, uint gradientEnd = 0) => Native.mg_accent(rgba, gradientEnd == 0 ? rgba : gradientEnd);
    /// <summary>Changes the theme until the next change.</summary>
    public static void ThemeColor(ThemeColor slot, uint rgba) => Native.mg_theme_color((int)slot, rgba);
    public static void ThemeMetric(Metric slot, float value) => Native.mg_theme_metric((int)slot, value);
    public static uint ThemeColor(ThemeColor slot) => Native.mg_theme_color_get((int)slot);
    public static float ThemeMetric(Metric slot) => Native.mg_theme_metric_get((int)slot);
    /// <summary>Changes the look of only what follows, until it is disposed.</summary>
    public static Scope Style(ThemeColor slot, uint rgba) { Native.mg_style_color((int)slot, rgba); return new(1); }
    public static Scope Style(Metric slot, float value) { Native.mg_style_metric((int)slot, value); return new(1); }
    /// <summary>Keeps the current look as a theme with this name.</summary>
    public static bool AddTheme(string name) => Native.mg_theme_add(name) != 0;
    /// <summary>Controls with which the people who use your program change its look: a theme, colors, size, corners and more. What they choose stays on top of your own theme.</summary>
    /// <returns>True when something changed.</returns>
    public static bool Look(LookParts parts = LookParts.All) => Native.mg_look((uint)parts) != 0;
    /// <summary>A small palette button that shows these controls in a popup.</summary>
    public static bool LookButton(LookParts parts = LookParts.All) => Native.mg_look_button((uint)parts) != 0;
    /// <summary>Call it once before the app starts: restores what the user chose, and saves each change. <c>Ui.LookFile(Ui.UserFile("My app", "look.txt"))</c></summary>
    public static void LookFile(string path) => Native.mg_look_file(path);
    /// <summary>Offers only these themes.</summary>
    public static void LookThemes(params string[] names) => Native.mg_look_themes(names, names.Length);
    /// <summary>What the user chose as text, to store it yourself. Empty when nothing was changed.</summary>
    public static string LookText => Str(Native.mg_look_text());
    public static bool LookApply(string text) => Native.mg_look_apply(text) != 0;
    /// <summary>Back to the look of the program.</summary>
    public static void LookReset() => Native.mg_look_reset();
    /// <summary>A path in the settings folder of the current user. The folder is made if needed.</summary>
    public static string UserFile(string app, string name) => Str(Native.mg_user_file(app, name));
    /// <summary>Writes the look to a small text file.</summary>
    public static bool SaveTheme(string path) => Native.mg_theme_save(path) != 0;
    public static bool LoadTheme(string path) => Native.mg_theme_load(path) != 0;
    /// <summary>The radii of the next window, card, button or shape.</summary>
    public static void Corners(float topLeft, float topRight, float bottomRight, float bottomLeft) => Native.mg_corners(topLeft, topRight, bottomRight, bottomLeft);

    /// <summary>A sheet of liquid glass. With a height, its controls stand in one line, like a toolbar.</summary>
    public static Scope Glass(string id, float height = 0) { Native.mg_glass_begin(id, height); return new(Scope.Kind.Glass); }
    public static void DrawGlass(float x, float y, float width, float height, float radius, uint tint) => Native.mg_draw_glass(x, y, width, height, radius, tint);
    /// <summary>Two shapes (x, y, width, height) that flow together like drops when they are closer than blend.</summary>
    public static void DrawGlassPair(Vector4 a, Vector4 b, float radius, float blend, uint tint) => Native.mg_draw_glass_pair((float*)&a, (float*)&b, radius, blend, tint);
    public static void DrawRim(float x, float y, float width, float height, float radius, float strength) => Native.mg_draw_rim(x, y, width, height, radius, strength);

    // ---- sound -------------------------------------------------------------------------------------

    /// <summary>The controls play sounds. 0 is off, which is how it starts.</summary>
    public static void UiSounds(float volume) => Native.mg_ui_sounds(volume);
    /// <summary>Another sound for something people do. Empty is silence, null the usual one.</summary>
    public static void UiSound(SoundEvent e, string? sound) => Native.mg_ui_sound((int)e, sound);
    /// <summary>What happened in the last frame, for your own audio engine.</summary>
    public static SoundEvent UiEvent => (SoundEvent)Native.mg_ui_event();
    /// <summary>Plays a built-in sound or one of your own. Pan is -1 (left) to 1 (right). Returns its number, or 0 if there is no such sound.</summary>
    public static int Play(string sound, float volume = 1, float pitch = 1, float pan = 0) => Native.mg_sound_play(sound, volume, pitch, pan);
    public static int PlayLoop(string sound, float volume = 1, float pitch = 1, float pan = 0) => Native.mg_sound_loop(sound, volume, pitch, pan);
    public static void SetSound(int number, float volume, float pitch = 1, float pan = 0) => Native.mg_sound_set(number, volume, pitch, pan);
    /// <summary>Number 0 stops everything.</summary>
    public static void StopSound(int number = 0, float fadeSeconds = 0) => Native.mg_sound_stop(number, fadeSeconds);
    public static bool IsPlaying(int number = 0) => Native.mg_sound_playing(number) != 0;
    public static void SoundVolume(float volume) => Native.mg_sound_volume(volume);
    /// <summary>A WAV file.</summary>
    public static bool LoadSound(string name, string path) => Native.mg_sound_load(name, path) != 0;
    public static bool LoadSound(string name, Bytes wav) { fixed (byte* p = wav) return Native.mg_sound_load_memory(name, p, wav.Length) != 0; }
    /// <summary>Samples from -1 to 1. With 2 channels: left, right, left, right.</summary>
    public static bool CreateSound(string name, Floats samples, int channels = 1, int rate = 48000) { if (channels <= 0) throw new ArgumentOutOfRangeException(nameof(channels)); fixed (float* p = samples) return Native.mg_sound_create(name, p, samples.Length / channels, channels, rate) != 0; }
    /// <summary>A tone that slides from one pitch to another and fades away.</summary>
    public static bool CreateTone(string name, Wave wave, float fromHz, float toHz, float seconds, float volume = 1) => Native.mg_sound_tone(name, (int)wave, fromHz, toHz, seconds, volume) != 0;
    public static (float Left, float Right) SoundLevel { get { float l, r; Native.mg_sound_level(&l, &r); return (l, r); } }
    /// <summary>Fills the bands from low to high, each 0 to 1.</summary>
    public static void SoundSpectrum(FloatSpan bands) { fixed (float* p = bands) Native.mg_sound_spectrum(p, bands.Length); }
    /// <summary>Bars that move with the sound.</summary>
    public static void Visualizer(string id, int bands = 32, float height = 64) => Native.mg_visualizer(id, bands, height);
    /// <summary>Hands the sound to your own engine instead of the system's output. Then call <see cref="SoundMix"/> from its audio thread.</summary>
    public static void ExternalSound(bool enabled) => Native.mg_sound_external(enabled ? 1 : 0);
    public static void SoundMix(FloatSpan stereo, int rate) { fixed (float* p = stereo) Native.mg_sound_mix(p, stereo.Length / 2, rate); }

    public static void Zoom(float factor) => Native.mg_zoom(factor);
    /// <summary>none, aurora, silk, eclipse, waves, grid, nebula, stars, particles, fireflies, snow, rain, confetti, lights, or a registered name.</summary>
    public static void Background(string effect) => Native.mg_background(effect);
    public static void WindowEffect(string effect, float opacity = 1) => Native.mg_window_effect(effect, opacity);
    /// <summary>How much one sees of the next window and everything in it, from 0 to 1.</summary>
    public static void WindowOpacity(float opacity) => Native.mg_window_opacity(opacity);
    /// <summary>The names of all backgrounds that are built in.</summary>
    public static IReadOnlyList<string> Backgrounds { get { var all = new string[Native.mg_background_count()]; for (int i = 0; i < all.Length; i++) all[i] = Str(Native.mg_background_name(i)); return all; } }
    /// <summary>Classic, Space, Nature, Pattern, Tech, Soft, World, Energy or Abstract. Empty when it is not built in.</summary>
    public static string BackgroundGroup(string name) => Str(Native.mg_background_group(name));
    /// <summary>A field that opens a gallery with moving pictures of all of them.</summary>
    public static bool BackgroundPicker(string label, ref string name) => Edit(ref name, 128, (b, n) => Native.mg_background_picker(label, (byte*)b, n));
    public static void Animations(bool enabled) => Native.mg_animations(enabled ? 1 : 0);
    public static Scope Disabled(bool disabled = true) { Native.mg_disabled_begin(disabled ? 1 : 0); return new(Scope.Kind.Disabled); }
    public static Scope Id(string id) { Native.mg_push_id(id); return new(Scope.Kind.Id); }
    /// <summary>Hides controls whose label does not contain the text. Empty turns it off.</summary>
    public static void Filter(string text) => Native.mg_filter(text);
    public static bool ItemHovered => Native.mg_item_hovered() != 0;
    /// <summary>The text in the clipboard.</summary>
    public static string Clipboard { get => Str(Native.mg_clipboard_get()); set => Native.mg_clipboard_set(value); }
    /// <summary>In the browser. Only https:// and http://</summary>
    public static bool OpenLink(string address) => Native.mg_open_link(address) != 0;
    /// <summary>A sound that is built in, such as success, pop or coin.</summary>
    public static int Sound(string name, float volume = 1, float pitch = 1, float pan = 0) => Native.mg_sound_play(name, volume, pitch, pan);
    /// <summary>Other sounds for all controls: usual, soft, wood, mechanical, glass, bubbles, arcade, messages only, none.</summary>
    public static bool SoundPack(string name) => Native.mg_ui_sound_pack(name) != 0;
    public static IReadOnlyList<string> SoundPacks { get { var all = new List<string>(); while (Str(Native.mg_ui_sound_pack_name(all.Count)) is { Length: > 0 } n) all.Add(n); return all; } }
    /// <summary>The sounds that are there without a file.</summary>
    public static IReadOnlyList<(string Name, string Group)> Sounds { get { var all = new (string, string)[Native.mg_sound_preset_count()]; for (int i = 0; i < all.Length; i++) all[i] = (Str(Native.mg_sound_preset(i)), Str(Native.mg_sound_preset_group(i))); return all; } }
    /// <summary>The forms and blocks that are built in.</summary>
    public static IReadOnlyList<Preset> Presets { get { var all = new Preset[Native.mg_preset_count()]; for (int i = 0; i < all.Length; i++) { string n = Str(Native.mg_preset_name(i)); all[i] = new(n, Str(Native.mg_preset_group(n)), Str(Native.mg_preset_about(n)), Native.mg_preset_whole(n) != 0); } return all; } }
    /// <summary>The theme that is used now, as the text of a theme file.</summary>
    public static string ThemeText => Str(Native.mg_theme_text());
    /// <summary>Adds the text of a theme file to the themes.</summary>
    public static bool ParseTheme(string name, string text) => Native.mg_theme_parse(name, text) != 0;
    /// <summary>Music or the sound of a place, over and over. "" is silence.</summary>
    public static bool Soundtrack(string name, float volume = .5f) => Native.mg_soundtrack(name, volume) != 0;
    public static IReadOnlyList<(string Name, string Group, string About)> Soundtracks { get { var all = new (string, string, string)[Native.mg_soundtrack_count()]; for (int i = 0; i < all.Length; i++) all[i] = (Str(Native.mg_soundtrack_name(i)), Str(Native.mg_soundtrack_group(i)), Str(Native.mg_soundtrack_about(i))); return all; } }
    public static bool Shortcut(int key, Mods mods = Mods.None) => Native.mg_shortcut(key, (int)mods) != 0;
    public static string KeyName(int key) => Str(Native.mg_key_name(key));
    /// <summary>Saves every control's value. Passwords are left out.</summary>
    public static bool SaveState(string path) => Native.mg_state_save(path) != 0;
    /// <summary>Controls take their value the next time they are shown.</summary>
    public static bool LoadState(string path) => Native.mg_state_load(path) != 0;
    /// <summary>Writes the frame that ends next to a PNG file.</summary>
    public static bool Screenshot(string path) => Native.mg_screenshot(path) != 0;
    public static void RegisterIcon(string name, string svgPath) => Native.mg_icon_register(name, svgPath);
    public static bool Font(string regularPath, string boldPath = "") => Native.mg_font(regularPath, boldPath) != 0;
    public static bool FontFallback(string path) => Native.mg_font_fallback(path) != 0;
    public static uint CreateTexture(Bytes rgba, int width, int height)
    {
        if (rgba.Length < (long)width * height * 4) throw new ArgumentException("Needs width * height * 4 bytes.", nameof(rgba));
        fixed (byte* p = rgba) return Native.mg_texture_create(p, width, height);
    }
    public static void DestroyTexture(uint texture) => Native.mg_texture_destroy(texture);
    public static void Image(uint texture, float width, float height) => Native.mg_image(texture, width, height);
    /// <summary>Reserves space for a widget you draw yourself with the Native.mg_draw_ functions.</summary>
    public static ItemState Item(string id, float width, float height, out Vector4 rect) { fixed (Vector4* p = &rect) return (ItemState)Native.mg_item(id, width, height, (float*)p); }
}
