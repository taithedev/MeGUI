#nullable enable
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Numerics;
using System.Runtime.InteropServices;

namespace MeGUI;

/// <summary>A user interface from a file. Draw it in the designer, then ask for its controls by name.</summary>
/// <example><code>
/// var form = Form.Load("login.megui");
/// form.Run(() => { if (form.Event("ok")) SignIn(form.Text("user")); });
/// </code></example>
public sealed unsafe class Form
{
    /// <summary>The name of the form in the C API.</summary>
    public string Name { get; }
    private Form(string name) => Name = name;
    private static string Str(nint p) => Marshal.PtrToStringUTF8(p) ?? "";
    private static Form Make(string name, int ok) => ok != 0 ? new(name) : throw new FormatException(Str(Native.mg_error()));

    /// <summary>Reads a file made with the designer.</summary>
    public static Form Load(string path) { Inside.Form(path); return Make(path, Native.mg_form_load(path, path)); }
    /// <summary>Reads the text of such a file.</summary>
    /// <summary>Takes the form out of a program in any language, or draws what that program asks for.</summary>
    public static Form FromCode(string name, string code) => Make(name, Native.mg_form_from_code(name, code));
    public static Form Parse(string name, string source) => Make(name, Native.mg_form_parse(name, source));

    /// <summary>Opens the app window for the form and calls <paramref name="frame"/> until it is closed. Saving the file in the designer changes the running program at once.</summary>
    public void Run(Action frame, AppFlags flags = AppFlags.Borderless)
    {
        Vector2 size = Size;
        Ui.Run(Title, (int)size.X, (int)size.Y, () => { Live(); Window(); frame(); }, flags);
    }
    /// <summary>The form as a window. Returns how many controls reported something.</summary>
    public int Window(WindowFlags flags = WindowFlags.Fill) => Native.mg_form_window(Name, (uint)flags);
    /// <summary>The form inside the current window.</summary>
    public int Show() => Native.mg_form_show(Name);
    /// <summary>Takes over changes of the file. Call it every frame; <see cref="Run"/> does.</summary>
    public bool Live() => Changed = Native.mg_form_live(Name) != 0;
    /// <summary>The file was changed in this frame, so what the code put into the form is gone.</summary>
    public bool Changed { get; private set; }
    /// <summary>The size of its window.</summary>
    public Vector2 Size { get { float w = 0, h = 0; Native.mg_form_size(Name, &w, &h); return new(w, h); } }
    public string Title => Str(Native.mg_form_title(Name));

    /// <summary>Whether the control was clicked, or changed by the user, in this frame.</summary>
    public bool Event(string control) => Native.mg_form_event(Name, control) != 0;
    /// <summary>The names of all controls with an event in this frame.</summary>
    public IEnumerable<string> Events { get { for (int i = 0; EventName(i) is { Length: > 0 } name; i++) yield return name; } }
    /// <summary>The names of all its controls.</summary>
    public IEnumerable<string> Controls { get { for (int i = 0; Str(Native.mg_form_control(Name, i)) is { Length: > 0 } name; i++) yield return name; } }
    /// <summary>What an event of the control is about: click, switch, number, range, choice, choices, text, date, color, or "" when it has none.</summary>
    public string Gives(string control) => Str(Native.mg_form_gives(Name, control));
    private string EventName(int index) => Str(Native.mg_form_event_name(Name, index));
    public bool On(string control) => Number(control) != 0;
    /// <summary>Choices count from 0. <paramref name="part"/>: 0 and 1 of a range, 0 to 2 of a date, 0 to 3 of a color.</summary>
    public float Number(string control, int part = 0) => Native.mg_form_number(Name, control, part);
    /// <summary>What is typed or chosen, or the label of the control.</summary>
    public string Text(string control) => Str(Native.mg_form_text(Name, control));
    /// <summary>False when there is no such control, or no such choice.</summary>
    public bool Set(string control, string text) => Native.mg_form_set_text(Name, control, text) != 0;
    public bool Set(string control, float value, int part = 0) => Native.mg_form_set_number(Name, control, part, value) != 0;
    public bool Set(string control, bool on) => Set(control, on ? 1f : 0f);
    /// <summary>A property as it is in the file: text, items, enabled, max ...</summary>
    public string Property(string control, string property) => Str(Native.mg_form_get(Name, control, property));
    public bool SetProperty(string control, string property, string value) => Native.mg_form_set(Name, control, property, value) != 0;
    public bool Enable(string control, bool on = true) => SetProperty(control, "enabled", on ? "true" : "false");
    public bool Visible(string control, bool on = true) => SetProperty(control, "visible", on ? "true" : "false");
    /// <summary>Where the control was drawn: x, y, width, height. False when it is not visible.</summary>
    public bool Rect(string control, out Vector4 rect) { fixed (Vector4* p = &rect) { *p = default; return Native.mg_form_rect(Name, control, (float*)p) != 0; } }
    /// <summary>The lines of a list, drop-down, table or chart. In a table the cells are separated by |, and the first line is the header.</summary>
    public bool Items(string control, IEnumerable<string> lines) => SetProperty(control, "items", string.Join("\n", lines));
    /// <summary>Text from outside as one line or cell: without line breaks, | and ##, which mean something there.</summary>
    public static string Line(string text) => text.Replace("\r\n", " ").Replace('\n', ' ').Replace('\r', ' ').Replace('|', '/').Replace("##", "# #");

    /// <summary>The page that is shown. A control of a page is called "page/control".</summary>
    public string Page => Str(Native.mg_project_now(Name));
    public IReadOnlyList<string> Pages { get { var all = new string[Native.mg_project_page_count(Name)]; for (int i = 0; i < all.Length; i++) all[i] = Str(Native.mg_project_page(Name, i)); return all; } }
    /// <summary>Controls with the property goes do this by themselves.</summary>
    public bool Go(string page) => Native.mg_project_go(Name, page) != 0;
    public bool Back() => Native.mg_project_back(Name) != 0;

    /// <summary>Puts the controls of another form or of a preset into this one, inside of the card or tabs <paramref name="into"/>, "" for the form itself. Returns how many.</summary>
    public int Insert(string source, string into = "", float x = 0, float y = 0) => Native.mg_form_insert(Name, source, into, x, y);
    /// <summary>The names of the animations made in MeGUI Hub.</summary>
    public IEnumerable<string> Animations { get { for (int i = 0; Str(Native.mg_form_animation(Name, i)) is { Length: > 0 } name; i++) yield return name; } }
    /// <summary>Plays an animation from its start, or backwards from where it is. False when there is none with this name.</summary>
    public bool Play(string animation, bool back = false) => (back ? Native.mg_form_play_back(Name, animation) : Native.mg_form_play(Name, animation)) != 0;
    /// <summary>Everything goes back to how it was. "" stops all.</summary>
    public bool Stop(string animation = "") => Native.mg_form_stop(Name, animation) != 0;
    /// <summary>The animation stands still at that time.</summary>
    public bool Seek(string animation, float seconds) => Native.mg_form_seek(Name, animation, seconds) != 0;
    public bool Playing(string animation = "") => Native.mg_form_playing(Name, animation) != 0;

    public bool Save(string path) => Native.mg_form_save(Name, path) != 0;
    /// <summary>The text of the file.</summary>
    public string Source => Str(Native.mg_form_source(Name));
    /// <summary>How much one sees of the whole form, from 0 to 1. Controls have the property <c>opacity</c>, from 0 to 100.</summary>
    public bool Opacity(float opacity) => SetProperty("", "opacity", ((int)(opacity * 100 + .5f)).ToString());

    /// <summary>Lets up to 3 others (4 with MeGUI Pro) work on this form. Returns the invitation for them, or throws. What is sent is not encrypted: use it in networks you trust.</summary>
    /// <param name="yourName">What the others see.</param><param name="port">0 is automatic.</param><param name="thisComputer">Only programs on this computer can join.</param>
    public string Host(string yourName, int port = 0, bool thisComputer = false)
    {
        if (Native.mg_collab_host(Name, yourName, port, thisComputer ? 1u : 0u) == 0) throw new InvalidOperationException(Str(Native.mg_error()));
        return Str(Native.mg_collab_invitation(Name));
    }
    /// <summary>Replaces this form by the one of the host as soon as it is connected, see <see cref="Sharing"/>. False when that is no invitation.</summary>
    public bool Join(string invitation, string yourName) => Native.mg_collab_join(Name, invitation, yourName) != 0;
    /// <summary>When the host leaves it ends for everybody. All keep the form.</summary>
    public void Leave() => Native.mg_collab_leave(Name);
    public Sharing Sharing => (Sharing)Native.mg_collab_state(Name);
    /// <summary>Why sharing ended or did not work.</summary>
    public string SharingMessage => Str(Native.mg_collab_message(Name));
    /// <summary>The name of everybody in the form, you too, and what they are editing.</summary>
    public IReadOnlyList<(string Name, string Doing)> Members { get { var all = new (string, string)[Native.mg_collab_count(Name)]; for (int i = 0; i < all.Length; i++) all[i] = (Str(Native.mg_collab_member(Name, i)), Str(Native.mg_collab_doing(Name, i))); return all; } }
    /// <summary>The designer for this form, as a window. True when the user saved.</summary>
    public bool Designer(WindowFlags flags = WindowFlags.Fill) => Native.mg_designer(Name, (uint)flags) != 0;
}
