package megui;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static megui.Native.*;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

/**
 * A user interface from a file. Draw it in the designer, then ask for its controls by name.
 *
 * <pre>{@code
 * Form form = Form.load("login.megui");
 * form.run(() -> { if (form.event("ok")) signIn(form.text("user")); });
 * }</pre>
 */
public final class Form {
    public record Rect(double x, double y, double width, double height) {}
    /** Somebody in a shared form, and what they are editing. */
    public record Member(String name, String doing) {}
    /** Whether the form is shared, see {@link #host}. */
    public enum Sharing { OFF, CONNECTING, HOSTING, JOINED }

    private final String name;
    private final MemorySegment id;

    private Form(String name, int ok) {
        if (ok == 0) throw new IllegalArgumentException(UI.text(mg_error()));
        this.name = name;
        byte[] text = UI.bytes(name);
        this.id = Arena.ofAuto().allocate(text.length + 1L);
        UI.put(id, 0, text);
    }
    /** Reads a file made with the designer. */
    public static Form load(String path) { return new Form(path, mg_form_load(UI.c(path), UI.c(path))); }
    /** Reads the text of such a file. */
    public static Form parse(String name, String source) { return new Form(name, mg_form_parse(UI.c(name), UI.c(source))); }

    /** Takes the form out of a program in any language, or draws what that program asks for. */
    public static Form fromCode(String name, String code) { return new Form(name, mg_form_from_code(UI.c(name), UI.c(code))); }

    public String name() { return name; }
    /** Opens the app window and calls the function until it is closed. Saving the file in the designer changes the running program at once. */
    public void run(Runnable frame) { app().run(() -> { live(); window(); frame.run(); }); }
    /** An app window of the right size, for options: {@code form.app().powerSave().run(() -> { form.window(); ... })} */
    public UI.App app() { return UI.app(title(), (int) width(), (int) height()); }
    /** The form as a window that fills the app. Returns how many controls reported something. */
    public int window() { return mg_form_window(id, MG_WINDOW_FILL); }
    /** The form in a window that floats inside the app. */
    public int floatingWindow() { return mg_form_window(id, 0); }
    /** The form inside the current window. */
    public int show() { return mg_form_show(id); }
    /** Takes over changes of the file. Call it every frame; {@link #run} does. */
    public boolean live() { return mg_form_live(id) != 0; }
    /** The size of its window. */
    public double width() { return size(0); }
    public double height() { return size(1); }
    private double size(int part) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment s = arena.allocate(8, 4);
            mg_form_size(id, s, s.asSlice(4));
            return s.get(JAVA_FLOAT, part * 4L);
        }
    }
    public String title() { return UI.text(mg_form_title(id)); }
    /** The names of all its controls. */
    public List<String> controls() {
        List<String> all = new ArrayList<>();
        for (String s; !(s = UI.text(mg_form_control(id, all.size()))).isEmpty();) all.add(s);
        return all;
    }
    /** What an event of the control is about: click, switch, number, range, choice, choices, text, date, color, or "" when it has none. */
    public String gives(String control) { return UI.text(mg_form_gives(id, UI.c(control))); }
    /** Whether the control was clicked, or changed by the user, in this frame. */
    public boolean event(String control) { return mg_form_event(id, UI.c(control)) != 0; }
    /** The names of all controls with an event in this frame. */
    public List<String> events() {
        List<String> all = new ArrayList<>();
        for (String s; !(s = UI.text(mg_form_event_name(id, all.size()))).isEmpty();) all.add(s);
        return all;
    }
    public boolean on(String control) { return number(control) != 0; }
    /** Choices count from 0. */
    public float number(String control) { return number(control, 0); }
    /** One number of a range (0 and 1), a date (0 to 2) or a color (0 to 3). */
    public float number(String control, int part) { return mg_form_number(id, UI.c(control), part); }
    /** What is typed or chosen, or the label of the control. */
    public String text(String control) { return UI.text(mg_form_text(id, UI.c(control))); }
    /** False when there is no such control, or no such choice. */
    public boolean set(String control, String text) { return mg_form_set_text(id, UI.c(control), UI.c(text)) != 0; }
    public boolean set(String control, boolean on) { return set(control, on ? 1 : 0); }
    public boolean set(String control, double value) { return set(control, 0, value); }
    public boolean set(String control, int part, double value) { return mg_form_set_number(id, UI.c(control), part, (float) value) != 0; }
    /** A property as it is in the file: text, items, enabled, max ... */
    public String property(String control, String property) { return UI.text(mg_form_get(id, UI.c(control), UI.c(property))); }
    public boolean setProperty(String control, String property, Object value) { return mg_form_set(id, UI.c(control), UI.c(property), UI.c(value)) != 0; }
    public boolean enable(String control, boolean on) { return setProperty(control, "enabled", on); }
    public boolean visible(String control, boolean on) { return setProperty(control, "visible", on); }
    /** Where the control was drawn. Empty when it is not visible. */
    public Optional<Rect> rect(String control) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment r = arena.allocate(16, 4);
            if (mg_form_rect(id, UI.c(control), r) == 0) return Optional.empty();
            return Optional.of(new Rect(r.get(JAVA_FLOAT, 0), r.get(JAVA_FLOAT, 4), r.get(JAVA_FLOAT, 8), r.get(JAVA_FLOAT, 12)));
        }
    }
    /** The lines of a list, drop-down, table or chart. In a table the cells are separated by |, and the first line is the header. */
    public boolean items(String control, List<?> lines) { return setProperty(control, "items", String.join("\n", lines.stream().map(String::valueOf).toList())); }
    /** Text from outside as one line or cell: without line breaks, | and ##, which mean something there. */
    public static String line(String text) { return text.replace("\r\n", " ").replace('\n', ' ').replace('\r', ' ').replace('|', '/').replace("##", "# #"); }
    /** Puts the controls of another form or of a preset into this one, inside of the card or tabs {@code into}, "" for the form itself. Returns how many. */
    public int insert(String text, String into, double x, double y) { return mg_form_insert(id, UI.c(text), UI.c(into), (float) x, (float) y); }
    /** The names of the animations made in MeGUI Hub. */
    public List<String> animations() {
        List<String> all = new ArrayList<>();
        for (String s; !(s = UI.text(mg_form_animation(id, all.size()))).isEmpty();) all.add(s);
        return all;
    }
    /** Plays an animation from its start. False when there is none with this name. */
    public boolean play(String animation) { return mg_form_play(id, UI.c(animation)) != 0; }
    /** Plays it backwards, from where it is. */
    public boolean playBack(String animation) { return mg_form_play_back(id, UI.c(animation)) != 0; }
    /** Everything goes back to how it was. "" stops all. */
    public boolean stop(String animation) { return mg_form_stop(id, UI.c(animation)) != 0; }
    /** The animation stands still at that time. */
    public boolean seek(String animation, double seconds) { return mg_form_seek(id, UI.c(animation), (float) seconds) != 0; }
    /** "" asks for any. */
    public boolean playing(String animation) { return mg_form_playing(id, UI.c(animation)) != 0; }
    /** The page that is shown, when the file is a project with pages. A control of a page is called "page/control". */
    public String page() { return UI.text(mg_project_now(id)); }
    public List<String> pages() {
        List<String> all = new ArrayList<>();
        for (int i = 0, n = mg_project_page_count(id); i < n; i++) all.add(UI.text(mg_project_page(id, i)));
        return all;
    }
    /** Shows a page. Controls with the property {@code goes} do this by themselves. */
    public boolean go(String page) { return mg_project_go(id, UI.c(page)) != 0; }
    public boolean back() { return mg_project_back(id) != 0; }
    public boolean save(String path) { return mg_form_save(id, UI.c(path)) != 0; }
    /** The text of the file. */
    public String source() { return UI.text(mg_form_source(id)); }
    /** How much one sees of the whole form, from 0 to 1. Controls have the property {@code opacity}, from 0 to 100. */
    public boolean opacity(double opacity) { return setProperty("", "opacity", Math.round(opacity * 100)); }
    /** Lets up to 3 others (4 with MeGUI Pro) work on this form. Returns the invitation for them. What is sent is not encrypted: use it in networks you trust. */
    public String host(String yourName) { return host(yourName, 0, false); }
    /** Port 0 is automatic. {@code thisComputer}: only programs on this computer can join. */
    public String host(String yourName, int port, boolean thisComputer) {
        if (mg_collab_host(id, UI.c(yourName), port, thisComputer ? MG_COLLAB_THIS_COMPUTER : 0) == 0) throw new IllegalStateException(UI.text(mg_error()));
        return UI.text(mg_collab_invitation(id));
    }
    /** Replaces this form by the one of the host as soon as it is connected, see {@link #sharing}. False when that is no invitation. */
    public boolean join(String invitation, String yourName) { return mg_collab_join(id, UI.c(invitation), UI.c(yourName)) != 0; }
    /** When the host leaves it ends for everybody. All keep the form. */
    public void leave() { mg_collab_leave(id); }
    public Sharing sharing() { return Sharing.values()[mg_collab_state(id)]; }
    /** Why sharing ended or did not work. */
    public String sharingMessage() { return UI.text(mg_collab_message(id)); }
    /** Everybody in the form, you too. */
    public List<Member> members() {
        List<Member> all = new ArrayList<>();
        for (int i = 0, n = mg_collab_count(id); i < n; i++) all.add(new Member(UI.text(mg_collab_member(id, i)), UI.text(mg_collab_doing(id, i))));
        return all;
    }
    /** The designer for this form, as a window that fills the app. True when the user saved. */
    public boolean designer() { return mg_designer(id, MG_WINDOW_FILL) != 0; }
}
