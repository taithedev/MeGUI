package megui;

import static java.lang.foreign.ValueLayout.*;
import static megui.Native.*;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.time.LocalDate;
import java.time.LocalTime;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalInt;
import java.util.Set;
import java.util.function.Consumer;
import java.util.function.IntConsumer;
import java.util.function.IntUnaryOperator;
import java.util.function.ToIntFunction;
import java.util.function.UnaryOperator;

/**
 * A modern immediate-mode GUI that looks finished by default. Use it with {@code import static megui.UI.*;}
 *
 * <pre>{@code
 * run("Hello", 460, 380, () -> window("Hello", () -> content(() -> {
 *     volume = slider("Volume", volume, 0, 1);
 * })));
 * }</pre>
 *
 * Controls return the new value. {@link #changed} tells whether the last one was changed. Colors are 0xRRGGBBAA.
 * Icons are names, listed by {@link #icons}. Call everything from one thread.
 */
public final class UI {
    private UI() {}

    public enum Level { INFO, SUCCESS, WARNING, ERROR }
    /** Whether somebody is there, for {@link #avatar} and {@link #person}. */
    public enum Presence { NOTHING, ONLINE, AWAY, BUSY }
    /** What a placeholder stands for, see {@link #skeleton}. */
    public enum Skeleton { TEXT, BLOCK, PERSON }
    /** Parts of the controls in {@link #look(LookPart...)}. */
    public enum LookPart { THEME, ACCENT, COLORS, SIZE, SHAPE, GLASS, MOTION, SOUND, SHARE }
    public enum Style { DEFAULT, ACCENT, GHOST, DANGER, GLASS }
    public enum ThemeColor { BACKGROUND, BACKGROUND2, WINDOW, SIDEBAR, CARD, FIELD, BORDER, TEXT, TEXT_DIM, TEXT_FAINT, ACCENT, ACCENT2, ON_ACCENT, DANGER, SUCCESS, WARNING, SHADOW }
    /** A size of the theme. See MG_METRIC_ in megui.h for what each one does. */
    public enum Metric { WINDOW_RADIUS, CARD_RADIUS, FIELD_RADIUS, FONT_SIZE, ROW_HEIGHT, PADDING, GAP, GLASS, GLOW, SOLID, SMOOTHING, BORDER_WIDTH, SHADOW, POPUP_RADIUS, BUTTON_RADIUS, SWITCH_RADIUS, CHECK_RADIUS, KNOB_RADIUS, KNOB_SIZE, TRACK_HEIGHT, SCROLLBAR, HEADER_HEIGHT, ICON_STROKE, MOTION_SPEED, BOUNCE, LIQUID, GLASS_BLUR, GLASS_REFRACTION, GLASS_DISPERSION, GLASS_HIGHLIGHT, GLASS_DEPTH, GLASS_LIGHT }
    /** What people do in the UI, see {@link #uiSounds}. */
    public enum SoundEvent { HOVER, TYPE, SLIDE, CLICK, TAB, ON, OFF, OPEN, CLOSE, INFO, SUCCESS, WARNING, ERROR }
    public enum Wave { SINE, TRIANGLE, SQUARE, SAW, NOISE }
    /** One change of the look. */
    public record Look(ThemeColor color, Metric metric, int rgba, double value) {}
    public record Loudness(double left, double right) {}
    public enum Sidebar { FULL, STACKED, ICONS }
    public enum Side { CENTER, LEFT, RIGHT, TOP, BOTTOM, BELOW, FLOAT, OUTSIDE }
    public enum Ease { LINEAR, IN, OUT, IN_OUT, BACK, ELASTIC, BOUNCE }
    public enum Motion { FADE, UP, DOWN, LEFT, RIGHT, ZOOM, POP, DROP, BOUNCE, ELASTIC, SHRINK, RISE, GLIDE }
    public record Range(double low, double high) {}
    /** Each from 0 to 1. */
    public record Rgba(double red, double green, double blue, double alpha) {}
    /** Column is -1 when unsorted. */
    public record Sort(int column, boolean descending) {}
    public record Item(double x, double y, double width, double height, boolean hovered, boolean held, boolean clicked, boolean rightClicked) {}
    public record Point(double x, double y) {}
    /** How the numbers of a chart are drawn. */
    public enum Series { LINE, AREA, BARS, SCATTER }
    /** What part of a canvas is visible: the point in its top left corner, and the zoom. */
    public record View(double x, double y, double zoom) { public View() { this(0, 0, 1); } }
    /** The pins people connected. */
    public record Link(int from, int to) {}
    /** Where a node is now, and whether the user deleted it. */
    public record NodeState(double x, double y, boolean deleted) {}
    public record Stats(int drawCalls, int primitives) {}

    // Arguments live in this ring for the length of one call, which avoids an allocation for each string.
    private static final MemorySegment RING = Arena.global().allocate(1 << 18, 8);
    private static final MemorySegment A = Arena.global().allocate(16, 8), B = Arena.global().allocate(16, 8);
    private static final byte[] EMPTY = {};
    private static long at;
    private static MemorySegment editor = Arena.ofAuto().allocate(1 << 13, 8);
    private static boolean running, changed;

    private static MemorySegment room(long size) {
        size = Math.max(8, size + 7 & ~7L);
        if (size > RING.byteSize() / 16) return Arena.ofAuto().allocate(size, 8);
        if (at + size > RING.byteSize()) at = 0;
        MemorySegment s = RING.asSlice(at, size);
        at += size;
        return s;
    }
    static byte[] bytes(Object text) {
        String s = String.valueOf(text);
        int end = s.indexOf('\0');
        return s.isEmpty() ? EMPTY : (end < 0 ? s : s.substring(0, end)).getBytes(StandardCharsets.UTF_8);
    }
    static void put(MemorySegment to, long offset, byte[] data) {
        MemorySegment.copy(data, 0, to, JAVA_BYTE, offset, data.length);
        to.set(JAVA_BYTE, offset + data.length, (byte) 0);
    }
    static MemorySegment c(Object text) {
        byte[] data = bytes(text);
        MemorySegment s = room(data.length + 1L);
        put(s, 0, data);
        return s;
    }
    private static MemorySegment c(List<String> items) {
        List<byte[]> all = new ArrayList<>(items.size());
        long size = items.size() * 8L;
        for (String item : items) { byte[] data = bytes(item); all.add(data); size += data.length + 1L; }
        MemorySegment s = room(size);
        long offset = items.size() * 8L;
        for (int i = 0; i < all.size(); i++) {
            put(s, offset, all.get(i));
            s.set(ADDRESS, i * 8L, s.asSlice(offset));
            offset += all.get(i).length + 1L;
        }
        return s;
    }
    private static MemorySegment c(double[] values) {
        MemorySegment s = room(values.length * 4L);
        for (int i = 0; i < values.length; i++) s.set(JAVA_FLOAT, i * 4L, (float) values[i]);
        return s;
    }
    static String text(MemorySegment s) {
        if (s.address() == 0) return "";
        MemorySegment all = s.reinterpret(Long.MAX_VALUE);
        int n = 0;
        while (all.get(JAVA_BYTE, n) != 0) n++;
        byte[] data = new byte[n];
        MemorySegment.copy(all, JAVA_BYTE, 0, data, 0, n);
        return new String(data, StandardCharsets.UTF_8);
    }
    private static float f(double v) { return (float) v; }
    private static int i(boolean v) { return v ? 1 : 0; }
    private static boolean did(int result) { return changed = result != 0; }
    private static void part(Runnable build, Runnable end) {
        try { build.run(); } finally { end.run(); }
    }
    private static <F> F need(F build) { return Objects.requireNonNull(build, "a function that draws the contents"); }

    // ---- app ------------------------------------------------------------------------

    /** Opens a window and calls the function for every frame until it is closed. */
    public static void run(String title, int width, int height, Runnable frame) { app(title, width, height).run(frame); }
    /** A window with options: {@code app("Editor", 1200, 800).systemFrame().powerSave().run(() -> ...)} */
    public static App app(String title, int width, int height) { return new App(title, width, height); }

    public static final class App {
        private final String title;
        private final int width, height;
        private int flags = MG_APP_BORDERLESS | MG_APP_TRANSPARENT;

        private App(String title, int width, int height) { this.title = title; this.width = width; this.height = height; }
        /** Uses the title bar of the system. */
        public App systemFrame() { flags &= ~(MG_APP_BORDERLESS | MG_APP_TRANSPARENT); return this; }
        public App fixedSize() { flags |= MG_APP_FIXED_SIZE; return this; }
        public App noVsync() { flags |= MG_APP_NO_VSYNC; return this; }
        /** Renders off-screen. */
        public App hidden() { flags |= MG_APP_HIDDEN; return this; }
        /** Sleeps while nothing on screen changes. */
        public App powerSave() { flags |= MG_APP_POWER_SAVE; return this; }
        /** Panels and floating windows cannot leave the app window. */
        public App singleWindow() { flags |= MG_APP_SINGLE_WINDOW; return this; }
        /** Gamepads do not move the focus. */
        public App square() { flags |= MG_APP_SQUARE; return this; }
        public App noGamepad() { flags |= MG_APP_NO_GAMEPAD; return this; }
        public void run(Runnable frame) {
            need(frame);
            start(() -> mg_app_open(c(title), width, height, flags));
            try {
                while (mg_app_begin() != 0) {
                    frame.run();
                    mg_app_end();
                }
            } finally {
                running = false;
                mg_app_close();
            }
        }
    }
    private static void start(java.util.function.IntSupplier open) {
        if (running) throw new IllegalStateException("MeGUI is already running");
        if (open.getAsInt() == 0) throw new IllegalStateException("MeGUI: " + text(mg_error()));
        running = true;
    }
    /** Runs the UI without a window, for tests. */
    public static Headless headless(double width, double height) { return new Headless(width, height); }

    public static final class Headless implements AutoCloseable {
        private final double width, height;

        private Headless(double width, double height) {
            this.width = width;
            this.height = height;
            start(() -> mg_embed_init(MemorySegment.NULL));
            mg_sound_external(1); // tests stay silent
        }
        public void frame(Runnable build) { frame(1 / 60.0, build); }
        public void frame(double seconds, Runnable build) { need(build); mg_frame_begin(f(width), f(height), 1, f(seconds)); part(build, Native::mg_frame_end); }
        public void mouse(double x, double y) { mg_input_mouse(f(x), f(y)); }
        /** 0 is left, 1 is right, 2 is middle. */
        public void mouseButton(int button, boolean down) { mg_input_button(button, i(down)); }
        public void scroll(double x, double y) { mg_input_scroll(f(x), f(y)); }
        /** GLFW key codes. Mods: 1 Shift, 2 Ctrl, 4 Alt, 8 Super. */
        public void key(int key, boolean down, int mods) { mg_input_key(key, i(down), mods); }
        public void type(String text) { text.codePoints().forEach(Native::mg_input_char); }
        /** The {@code Native.MG_PAD_*} buttons that are down, and the left stick. */
        public void gamepad(int buttons, double x, double y) { mg_input_gamepad(buttons, f(x), f(y)); }
        @Override public void close() { if (running) { running = false; mg_embed_shutdown(); } }
    }
    /** Closes the app after this frame. */
    public static void quit() { mg_app_quit(); }
    public static String version() { return text(mg_version()); }
    /** Whether the last control was changed or clicked. */
    public static boolean changed() { return changed; }

    // ---- structure --------------------------------------------------------------------

    /** Fills the app. */
    public static void window(String title, Runnable build) { window(title, 0, 0, build); }
    /** Floats inside the app, and people can move and resize it. */
    public static void window(String title, double width, double height, Runnable build) { window(title, width, height, true, true, build); }
    public static void window(String title, double width, double height, boolean move, boolean resize, Runnable build) {
        need(build);
        int open = mg_window_begin(c(title), f(width), f(height), (width > 0 ? 0 : MG_WINDOW_FILL) | (move ? 0 : MG_WINDOW_NO_MOVE) | (resize ? 0 : MG_WINDOW_NO_RESIZE));
        part(open != 0 ? build : () -> {}, Native::mg_window_end);
    }
    /** Where the next floating window first appears. */
    public static void windowPosition(double x, double y) { mg_window_position(f(x), f(y)); }
    /** Minimize and close buttons. True when close was clicked. */
    public static boolean windowControls() { return did(mg_window_controls()); }
    public static void sidebar(Runnable build) { sidebar(Sidebar.FULL, 0, build); }
    /** Width 0 is automatic. */
    public static void sidebar(Sidebar style, double width, Runnable build) { need(build); mg_sidebar_begin(style.ordinal(), f(width)); part(build, Native::mg_sidebar_end); }
    /** Pins what follows to the bottom of the sidebar. */
    public static void sidebarBottom() { mg_sidebar_bottom(); }
    public static void brand(String title, String subtitle, String icon) { mg_brand(c(title), c(subtitle), c(icon)); }
    public static void navGroup(String label) { mg_nav_group(c(label)); }

    private static <T> T choose(T current, T value, ToIntFunction<MemorySegment> call) {
        int before = i(Objects.equals(current, value));
        A.set(JAVA_INT, 0, before);
        did(call.applyAsInt(A));
        return before == 0 && A.get(JAVA_INT, 0) != 0 ? value : current;
    }
    /** A navigation entry: {@code page = nav("Home", "home", page, Page.HOME);} */
    public static <T> T nav(String label, String icon, T current, T value) { return choose(current, value, v -> mg_nav_item(c(label), c(icon), v, 1)); }
    public static boolean profile(String name, String detail) { return did(mg_profile(c(name), c(detail))); }
    public static void header(Runnable build) { need(build); mg_header_begin(); part(build, Native::mg_header_end); }
    /** Aligns what follows in the header to the right. */
    public static void headerRight() { mg_header_right(); }
    public static void title(String title) { title(title, ""); }
    public static void title(String title, String subtitle) { mg_title(c(title), c(subtitle)); }
    public static int tabs(String id, int current, List<String> items) { return whole(current, v -> mg_tabs(c(id), c(items), items.size(), v)); }
    /** Floats over the bottom of the window, on glass. Call it after the content. */
    public static int tabBar(String id, int current, List<String> items, List<String> icons) {
        if (icons.size() != items.size()) throw new IllegalArgumentException("one icon for each item");
        return whole(current, v -> mg_tab_bar(c(id), c(items), c(icons), items.size(), v));
    }
    public static boolean iconButton(String id, String icon, String tooltip) { return did(mg_icon_button(c(id), c(icon), c(tooltip))); }
    public static void footer(String left, String right) { mg_footer(c(left), c(right)); }
    /** The scrolling page area. */
    public static void content(Runnable build) { need(build); mg_content_begin(); part(build, Native::mg_content_end); }
    /** Call {@link #nextColumn} between columns. */
    public static void columns(int count, Runnable build) { need(build); mg_columns_begin(count); part(build, Native::mg_columns_end); }
    public static void nextColumn() { mg_column_next(); }
    /** The next items share one line equally. */
    public static void row(int count, Runnable build) { need(build); mg_row_begin(count); part(build, Native::mg_row_end); }
    public static void card(String title, Runnable build) { card(title, "", build); }
    public static void card(String title, String icon, Runnable build) { need(build); mg_card_begin(c(title), c(icon)); part(build, Native::mg_card_end); }
    /** A card with a switch in its header. Its controls dim while it is off. */
    public static boolean cardToggle(String title, String icon, boolean enabled, Runnable build) {
        need(build);
        A.set(JAVA_INT, 0, i(enabled));
        mg_card_toggle_begin(c(title), c(icon), A);
        boolean value = A.get(JAVA_INT, 0) != 0;
        part(build, Native::mg_card_end);
        return value;
    }
    /** A card with a fixed height that scrolls. Height 0 fills the space left. */
    public static void panel(String title, String icon, double height, Runnable build) { need(build); mg_panel_begin(c(title), c(icon), f(height)); part(build, Native::mg_panel_end); }
    public static void scroll(String id, double height, Runnable build) { need(build); mg_scroll_begin(c(id), f(height)); part(build, Native::mg_scroll_end); }
    /** Two panes with a divider. Returns the new ratio. */
    public static double split(String id, double ratio, Runnable first, Runnable second) { return split(id, ratio, false, 0, first, second); }
    public static double split(String id, double ratio, boolean stacked, double height, Runnable first, Runnable second) {
        need(first);
        need(second);
        A.set(JAVA_FLOAT, 0, f(ratio));
        mg_split_begin(c(id), i(stacked), A, f(height));
        float now = A.get(JAVA_FLOAT, 0);
        part(() -> { first.run(); mg_split_next(); second.run(); }, Native::mg_split_end);
        return now == f(ratio) ? ratio : now;
    }

    // ---- docking, menus, drag and drop, long lists ----------------------------------------

    public static void dock(String id, Runnable build) { dock(id, 0, build); }
    /** An area with panels that people drag to rearrange. Height 0 fills the space left. */
    public static void dock(String id, double height, Runnable build) { need(build); mg_dock_begin(c(id), f(height)); part(build, Native::mg_dock_end); }
    public static void dockPanel(String title, String icon, Runnable build) { dockPanel(title, icon, Side.CENTER, 0, build); }
    /** Side and size only matter the first time. */
    public static void dockPanel(String title, String icon, Side side, double size, Runnable build) {
        need(build);
        if (mg_dock_panel_begin(c(title), c(icon), MemorySegment.NULL, side.ordinal(), f(size)) != 0) part(build, Native::mg_dock_panel_end);
    }
    /** A panel with a close button. Returns whether it is still open. */
    public static boolean dockPanelClosable(String title, String icon, boolean open, Side side, double size, Runnable build) {
        need(build);
        A.set(JAVA_INT, 0, i(open));
        int visible = mg_dock_panel_begin(c(title), c(icon), A, side.ordinal(), f(size));
        boolean still = A.get(JAVA_INT, 0) != 0;
        if (visible != 0) part(build, Native::mg_dock_panel_end);
        return still;
    }
    /** Brings a panel's tab to the front. */
    public static void dockShow(String dock, String panel) { mg_dock_show(c(dock), c(panel)); }
    /** Goes back to the starting layout. */
    public static void dockReset(String dock) { mg_dock_reset(c(dock)); }
    /** A button that opens a menu. Fits in a header. */
    public static void menu(String label, Runnable build) { need(build); if (mg_menu_begin(c(label)) != 0) part(build, Native::mg_menu_end); }
    public static boolean menuItem(String label) { return menuItem(label, "", ""); }
    /** The shortcut is only shown. Use {@link #shortcut} to react to it. */
    public static boolean menuItem(String label, String icon, String shortcut) { return did(mg_menu_item(c(label), c(icon), c(shortcut))); }
    /** Lets people drag the previous item. True while they do. */
    public static boolean dragSource(String type, int payload, String label) { return mg_drag_source(c(type), payload, c(label)) != 0; }
    /** Lets the previous item accept a drag of this type. Has the payload when something was dropped. */
    public static OptionalInt dropTarget(String type) { return mg_drop_target(c(type), A) != 0 ? OptionalInt.of(A.get(JAVA_INT, 0)) : OptionalInt.empty(); }
    /** Calls the function only for the rows on screen, so a million cost the same as twenty. */
    public static void list(String id, double height, int count, double rowHeight, IntConsumer build) {
        need(build);
        mg_list_begin(c(id), f(height), count, f(rowHeight), A, B);
        int from = A.get(JAVA_INT, 0), to = B.get(JAVA_INT, 0);
        part(() -> { for (int i = from; i < to; i++) build.accept(i); }, Native::mg_list_end);
    }

    // ---- controls ----------------------------------------------------------------------------

    private static int whole(int value, ToIntFunction<MemorySegment> call) {
        A.set(JAVA_INT, 0, value);
        did(call.applyAsInt(A));
        return A.get(JAVA_INT, 0);
    }
    private static double real(double value, ToIntFunction<MemorySegment> call) {
        A.set(JAVA_FLOAT, 0, f(value));
        did(call.applyAsInt(A));
        float now = A.get(JAVA_FLOAT, 0);
        return now == f(value) ? value : now; // keep the exact number
    }
    public static boolean button(String label) { return button(label, Style.DEFAULT, ""); }
    public static boolean button(String label, Style style) { return button(label, style, ""); }
    public static boolean button(String label, Style style, String icon) { return did(mg_button_ex(c(label), c(icon), style.ordinal())); }
    /** A large switch with an icon, for a row of them. */
    public static boolean tile(String label, String detail, String icon, boolean value) { return whole(i(value), v -> mg_tile(c(label), c(detail), c(icon), v)) != 0; }
    /** Stars, up to {@code most}. */
    public static int rating(String label, int value, int most) { return whole(value, v -> mg_rating(c(label), v, most)); }
    /** A field that opens all icons, with a search. */
    public static String iconPicker(String label, String icon) { return edit(icon, 64, n -> mg_icon_picker(c(label), editor, n)); }
    public static boolean toggle(String label, boolean value) { return whole(i(value), v -> mg_toggle(c(label), v)) != 0; }
    public static boolean checkbox(String label, boolean value) { return whole(i(value), v -> mg_checkbox(c(label), v)) != 0; }
    public static <T> T radio(String label, T current, T value) { return choose(current, value, v -> mg_radio(c(label), v, 1)); }
    public static double slider(String label, double value, double min, double max) { return slider(label, value, min, max, "%.2f"); }
    /** The format is a C format with one number, such as {@code "%.0f%%"}. */
    public static double slider(String label, double value, double min, double max, String format) { return real(value, v -> mg_slider_float(c(label), v, f(min), f(max), c(format))); }
    public static int sliderInt(String label, int value, int min, int max) { return sliderInt(label, value, min, max, "%d"); }
    public static int sliderInt(String label, int value, int min, int max, String format) { return whole(value, v -> mg_slider_int(c(label), v, min, max, c(format))); }
    public static Range range(String label, Range value, double min, double max, String format) {
        A.set(JAVA_FLOAT, 0, f(value.low));
        B.set(JAVA_FLOAT, 0, f(value.high));
        did(mg_range(c(label), A, B, f(min), f(max), c(format)));
        float low = A.get(JAVA_FLOAT, 0), high = B.get(JAVA_FLOAT, 0);
        return low == f(value.low) && high == f(value.high) ? value : new Range(low, high);
    }
    public static double number(String label, double value, double step, double min, double max, String format) { return real(value, v -> mg_number(c(label), v, f(step), f(min), f(max), c(format))); }
    public static int combo(String label, int current, List<String> items) { return whole(current, v -> mg_combo(c(label), v, c(items), items.size())); }
    /** One of the values of an enum. Override {@code toString} to change the names. */
    public static <E extends Enum<E>> E combo(String label, E current) {
        E[] all = current.getDeclaringClass().getEnumConstants();
        List<String> names = new ArrayList<>(all.length);
        for (E e : all) names.add(e.toString());
        return all[combo(label, current.ordinal(), names)];
    }
    /** Any of up to 32 items, as a set of their names. */
    public static Set<String> multiCombo(String label, Set<String> chosen, List<String> items) {
        return some(chosen, items, v -> mg_multi_combo(c(label), v, c(items), items.size()));
    }
    /** Small switches that wrap, up to 32. */
    public static Set<String> chips(String label, Set<String> chosen, List<String> items) {
        return some(chosen, items, v -> mg_chips(c(label), c(items), items.size(), v));
    }
    private static Set<String> some(Set<String> chosen, List<String> items, java.util.function.ToIntFunction<MemorySegment> control) {
        if (items.size() > 32) throw new IllegalArgumentException("at most 32 items");
        int before = 0;
        for (int i = 0; i < items.size(); i++) if (chosen.contains(items.get(i))) before |= 1 << i;
        int now = whole(before, control);
        if (now == before) return chosen;
        Set<String> result = new LinkedHashSet<>();
        for (int i = 0; i < items.size(); i++) if ((now >>> i & 1) != 0) result.add(items.get(i));
        return result;
    }
    /** A key code, or -(button + 1) for a mouse button. 0 is none. */
    public static int keybind(String label, int key) { return whole(key, v -> mg_keybind(c(label), v)); }
    public static Rgba color(String label, Rgba value) {
        float[] before = {f(value.red), f(value.green), f(value.blue), f(value.alpha)};
        MemorySegment.copy(before, 0, A, JAVA_FLOAT, 0, 4);
        did(mg_color(c(label), A));
        float[] now = new float[4];
        MemorySegment.copy(A, JAVA_FLOAT, 0, now, 0, 4);
        return java.util.Arrays.equals(before, now) ? value : new Rgba(now[0], now[1], now[2], now[3]);
    }
    public static boolean selectable(String label, boolean selected) { return selectable(label, selected, ""); }
    public static boolean selectable(String label, boolean selected, String icon) { return did(mg_selectable(c(label), c(icon), i(selected))); }

    private static String edit(String text, int room, IntUnaryOperator call) {
        byte[] data = bytes(text);
        int size = Math.addExact(data.length, room);
        if (editor.byteSize() < size) editor = Arena.ofAuto().allocate(size * 2L, 8);
        put(editor, 0, data);
        return did(call.applyAsInt(size)) ? text(editor) : text;
    }
    public static String search(String id, String text, String hint) { return edit(text, 512, n -> mg_search(c(id), editor, n, c(hint))); }
    public static String input(String label, String text) { return input(label, text, ""); }
    public static String input(String label, String text, String hint) { return edit(text, 4096, n -> mg_input_text(c(label), editor, n, c(hint), 0)); }
    public static String password(String label, String text, String hint) { return edit(text, 4096, n -> mg_input_text(c(label), editor, n, c(hint), MG_TEXT_PASSWORD)); }
    /** Several lines of text. Height 0 fills the space left. */
    public static String textArea(String id, String text, double height) { return edit(text, 65536, n -> mg_text_area(c(id), editor, n, f(height), 0)); }
    /** A text area with colored code and line numbers. */
    public static String codeEditor(String id, String text, double height) { return edit(text, 65536, n -> mg_text_area(c(id), editor, n, f(height), MG_TEXT_CODE | MG_TEXT_LINE_NUMBERS)); }

    // ---- text and feedback -----------------------------------------------------------------------

    public static void text(Object text) { mg_text(c(text)); }
    public static void text(Object text, int rgba) { mg_text_colored(c(text), rgba); }
    public static void muted(Object text) { mg_text_muted(c(text)); }
    public static void heading(Object text) { mg_heading(c(text)); }
    public static void badge(String label, Object value, Level level) { mg_badge(c(label), c(value), level.ordinal()); }
    public static void separator() { mg_separator(); }
    public static void space(double height) { mg_space(f(height)); }
    /** Small text under the next toggle, checkbox or slider. */
    public static void describe(String text) { mg_describe(c(text)); }
    /** Tooltip for the previous item. */
    public static void tooltip(String text) { mg_tooltip(c(text)); }
    public static void progress(String label, double fraction) { mg_progress(c(label), f(fraction)); }
    public static void spinner(double size) { mg_spinner(f(size)); }
    /** A notification in the corner. */
    public static void toast(Level level, String title, String text) { toast(level, title, text, 4); }
    public static void toast(Level level, String title, String text, double seconds) { mg_notify(level.ordinal(), c(title), c(text), f(seconds)); }
    /** A loading screen over the whole window. A negative fraction means the progress is unknown. */
    public static void loading(String title, String status, double fraction) { mg_loading(c(title), c(status), f(fraction)); }

    // ---- data ------------------------------------------------------------------------------------------

    /** A tree branch. The function gets the selected value and returns it. */
    public static <T> T tree(String label, String icon, T selected, T value, UnaryOperator<T> build) {
        need(build);
        boolean[] open = {false};
        T now = choose(selected, value, v -> { int r = mg_tree_begin(c(label), c(icon), v, 1); open[0] = r != 0; return r; });
        if (!open[0]) return now;
        try { return build.apply(now); } finally { mg_tree_end(); }
    }
    public static <T> T leaf(String label, String icon, T selected, T value) { return choose(selected, value, v -> mg_tree_leaf(c(label), c(icon), v, 1)); }
    /** The function gets the column the user sorted by. Sort your data, then add rows. Height 0 fits the rows. */
    public static void table(String id, List<String> headers, double height, Consumer<Sort> build) {
        need(build);
        mg_table_begin(c(id), c(headers), headers.size(), f(height));
        mg_table_sort(A, B);
        Sort sort = new Sort(A.get(JAVA_INT, 0), B.get(JAVA_INT, 0) != 0);
        part(() -> build.accept(sort), Native::mg_table_end);
    }
    public static boolean tableRow() { return tableRow(false); }
    /** Starts a row. True when it was clicked. */
    public static boolean tableRow(boolean selected) { return did(mg_table_row(i(selected))); }
    public static void cell(Object text) { mg_table_cell(c(text)); }
    /** A badge. */
    public static void cell(Object text, Level level) { mg_table_cell_badge(c(text), level.ordinal()); }
    /** Add lines with {@link #logLine}. */
    public static void log(String id, double height, Runnable build) { need(build); mg_log_begin(c(id), f(height)); part(build, Native::mg_log_end); }
    public static void logLine(Level level, String time, Object text) { mg_log_line(level.ordinal(), c(time), c(text)); }
    public static void stat(String label, Object value, String change, Level level, double... history) { mg_stat(c(label), c(value), c(change), level.ordinal(), c(history), history.length); }
    public static void plotLine(String id, double[] values, double height) { plotLine(id, values, height, 0, 0); }
    /** Equal min and max fit the data. */
    public static void plotLine(String id, double[] values, double height, double min, double max) { mg_plot_line(c(id), c(values), values.length, f(min), f(max), f(height)); }
    public static void plotBars(String id, double[] values, double height) { plotBars(id, values, height, 0, 0); }
    public static void plotBars(String id, double[] values, double height, double min, double max) { mg_plot_bars(c(id), c(values), values.length, f(min), f(max), f(height)); }
    public static void gauge(String label, Object value, double fraction) { mg_gauge(c(label), c(value), f(fraction)); }

    // ---- popups --------------------------------------------------------------------------------------------

    /** A gear on the previous toggle, checkbox or card that opens more options. */
    public static void settings(Runnable build) { need(build); if (mg_settings_begin() != 0) part(build, Native::mg_settings_end); }
    public static void openPopup(String id) { mg_popup_open(c(id)); }
    public static void popup(String id, double width, Runnable build) { need(build); if (mg_popup_begin(c(id), f(width)) != 0) part(build, Native::mg_popup_end); }
    public static void openModal(String id) { mg_modal_open(c(id)); }
    public static void modal(String id, String title, Runnable build) { modal(id, title, 380, build); }
    public static void modal(String id, String title, double width, Runnable build) { need(build); if (mg_modal_begin(c(id), c(title), f(width)) != 0) part(build, Native::mg_modal_end); }
    /** Closes the popup or modal this is called in. */
    public static void closePopup() { mg_popup_close(); }
    /** A right-click menu for the previous item. */
    public static void contextMenu(String id, Runnable build) {
        if (mg_item_right_clicked() != 0) openPopup(id);
        popup(id, 190, build);
    }

    // ---- number fields, dates, suggestions -----------------------------------------------------------------------

    /** 1 to 4 numbers, such as a position. Drag sideways, or click to type. */
    public static double[] vector(String label, double[] values, double step, String format) {
        MemorySegment v = c(values);
        if (!did(mg_vector(c(label), v, Math.min(values.length, 4), f(step), c(format)))) return values;
        double[] now = values.clone();
        for (int k = 0; k < Math.min(now.length, 4); k++) if (v.get(JAVA_FLOAT, k * 4L) != f(values[k])) now[k] = v.get(JAVA_FLOAT, k * 4L);
        return now;
    }
    public static double knob(String label, double value, double min, double max, String format) { return real(value, v -> mg_knob(c(label), v, f(min), f(max), c(format))); }
    public static double sliderVertical(String label, double value, double min, double max, double height, String format) { return real(value, v -> mg_slider_vertical(c(label), v, f(min), f(max), f(height), c(format))); }
    public static LocalDate date(String label, LocalDate value) {
        MemorySegment y = room(4), m = room(4), d = room(4);
        y.set(JAVA_INT, 0, value.getYear());
        m.set(JAVA_INT, 0, value.getMonthValue());
        d.set(JAVA_INT, 0, value.getDayOfMonth());
        return did(mg_date(c(label), y, m, d)) ? LocalDate.of(y.get(JAVA_INT, 0), m.get(JAVA_INT, 0), d.get(JAVA_INT, 0)) : value;
    }
    /** A text field that offers matching items while people type. */
    public static String inputSuggest(String label, String text, String hint, List<String> items) { return edit(text, 4096, n -> mg_input_suggest(c(label), editor, n, c(hint), c(items), items.size())); }

    // ---- more controls --------------------------------------------------------------------------------------

    /** How {@link #health} looks. */
    public enum Health { AUTO, ACCENT, ACCENT2, PARTS }
    /** How {@link #levels} looks. */
    public enum Levels { BARS, MIRROR, LINE, DOTS }
    /** What was done with {@link #player}. */
    public enum PlayerAction { NONE, PLAY, BACK, NEXT, SEEK }
    /** A song: where it is in seconds, whether it plays, and what was done. */
    public record Playing(double position, boolean playing, PlayerAction action) {}
    public enum Model { SPHERE, CUBE, GEM, PYRAMID, TORUS, CYLINDER, KNOT, WAVE }
    public enum ModelStyle { WIRE, DOTS, BOTH, BOLD }
    /** The shape that is left of the controls, see {@link #mask}. */
    public enum Mask { NONE, ROUND, ELLIPSE, DIAMOND, HEXAGON, STAR, HEART, SLANT, ARCH, TICKET }
    /** A side where a mask fades out. */
    public enum Fade { LEFT, TOP, RIGHT, BOTTOM }
    public enum Microphone { OFF, STARTS, ON, REFUSED, MISSING }
    public enum Voice { RING, ORB, BARS, LINE }
    /** An icon and how many there are, for {@link #slots}. */
    public record Slot(String icon, int count) {}
    /** Music or the sound of a place. */
    public record Soundtrack(String name, String group, String about) {}
    /** A form or block that is built in. {@code whole} is a whole form, everything else is a block to put into one. */
    public record Preset(String name, String group, String about, boolean whole) {
        /** Its form, for {@link Form#parse} or {@link Form#insert}. */
        public String text() { return UI.text(mg_preset_text(c(name))); }
    }

    /** One of a few choices, side by side, up to 12. */
    public static int segmented(String label, int index, List<String> items) { return whole(index, v -> mg_segmented(c(label), c(items), items.size(), v)); }
    /** A code of digits, one box for each. It is never saved. */
    public static String pin(String label, String code, int digits) { return edit(code, 64, n -> mg_pin(c(label), editor, n, digits, 0)); }
    /** A password with a button that shows it, and how good it is. It is never saved. */
    public static String newPassword(String label, String password, String hint) { return edit(password, 512, n -> mg_password(c(label), editor, n, c(hint))); }
    /** 0 is empty, 1 is easy to guess, 4 is very good. */
    public static int passwordStrength(String password) { return mg_password_strength(c(password)); }
    public static LocalTime clock(String label, LocalTime value) {
        MemorySegment h = room(4), m = room(4);
        h.set(JAVA_INT, 0, value.getHour());
        m.set(JAVA_INT, 0, value.getMinute());
        return did(mg_clock(c(label), h, m)) ? value.withHour(h.get(JAVA_INT, 0)).withMinute(m.get(JAVA_INT, 0)) : value;
    }
    /** Like {@link #date}, but the month is always open. */
    public static LocalDate calendar(String label, LocalDate value) {
        MemorySegment y = room(4), m = room(4), d = room(4);
        y.set(JAVA_INT, 0, value.getYear());
        m.set(JAVA_INT, 0, value.getMonthValue());
        d.set(JAVA_INT, 0, value.getDayOfMonth());
        return did(mg_calendar(c(label), y, m, d)) ? LocalDate.of(y.get(JAVA_INT, 0), m.get(JAVA_INT, 0), d.get(JAVA_INT, 0)) : value;
    }
    /** From -1 to 1, up is 1. It goes back to 0 when it is let go: {@code at = joystick("Move", at);} */
    public static Point joystick(String label, Point at) {
        MemorySegment x = room(4), y = room(4);
        x.set(JAVA_FLOAT, 0, f(at.x()));
        y.set(JAVA_FLOAT, 0, f(at.y()));
        return did(mg_joystick(c(label), x, y, 0)) ? new Point(x.get(JAVA_FLOAT, 0), y.get(JAVA_FLOAT, 0)) : at;
    }
    /** A button that has to be held, for what cannot be undone. True when it was held long enough. */
    public static boolean hold(String label, String icon, double seconds) { return hold(label, icon, seconds, false); }
    public static boolean hold(String label, String icon, double seconds, boolean accent) { return mg_hold(c(label), c(icon), f(seconds), i(accent)) != 0; }
    /** A message in a chat. */
    public static void bubble(Object text, boolean mine) { bubble(text, mine, "", ""); }
    public static void bubble(Object text, boolean mine, String name, String time) { mg_bubble(c(text), c(name), c(time), i(mine)); }
    /** Days, hours, minutes and seconds that are left. */
    public static void countdown(String label, double seconds) { mg_countdown(c(label), f(seconds)); }
    /** A line that runs through, in pixels a second. It waits while the mouse is on it. */
    public static void ticker(String id, Object text, double speed) { mg_ticker(c(id), c(text), f(speed)); }
    /** What happened, one below the other: {@code "Title | detail | time"}. {@code current} is the one that is going on, -1 for none. */
    public static void activity(String id, List<String> items, int current) { mg_activity(c(id), c(items), items.size(), current); }
    /** A plan to choose. With a badge it stands out, and an item that begins with - is not in it. True when its button was clicked. */
    public static boolean price(String label, String price, String per, String badge, List<String> items, String button) { return mg_price(c(label), c(price), c(per), c(badge), c(items), items.size(), c(button)) != 0; }
    /** A QR code for up to 666 bytes. */
    public static void qr(String label, String text) { qr(label, text, 0); }
    public static void qr(String label, String text, double size) { mg_qr(c(label), c(text), f(size)); }
    /** Questions that open, with their answers. {@code open} is which one, -1 for none. */
    public static int faq(String label, Map<String, String> questions, int open) {
        List<String> asked = List.copyOf(questions.keySet()), answers = asked.stream().map(questions::get).toList();
        return whole(open, v -> mg_faq(c(label), c(asked), c(answers), asked.size(), v));
    }
    /** A bar that shows what was lost, and beats when little is left. */
    public static void health(String label, double value, double most) { health(label, "heart", value, most, Health.AUTO); }
    public static void health(String label, String icon, double value, double most, Health style) { mg_health(c(label), c(icon), f(value), f(most), style.ordinal()); }
    /** An inventory. An empty icon is an empty place. Columns 0 is the usual number, and {@code selected} -1 is none. */
    public static int slots(String label, List<Slot> items, int columns, int selected) {
        MemorySegment counts = room(items.size() * 4L);
        for (int k = 0; k < items.size(); k++) counts.set(JAVA_INT, k * 4L, items.get(k).count());
        List<String> icons = items.stream().map(Slot::icon).toList();
        return whole(selected, v -> mg_slots(c(label), c(icons), counts, icons.size(), columns, v));
    }
    // ---- since 1.14 ---------------------------------------------------------------------------

    /** A number between - and +. */
    public static double stepper(String label, double value, double min, double max, double step) { return stepper(label, value, min, max, step, "%.0f"); }
    public static double stepper(String label, double value, double min, double max, double step, String format) { return real(value, v -> mg_stepper(c(label), v, f(min), f(max), f(step), c(format))); }
    /** A heart that pops. A count below 0 shows no number. */
    public static boolean like(String label, boolean on, int count) { return like(label, "heart", on, count); }
    public static boolean like(String label, String icon, boolean on, int count) { return whole(i(on), v -> mg_like(c(label), c(icon), v, count)) != 0; }
    /** One of several colors, each 0xRRGGBBAA. */
    public static int swatches(String label, int[] colors, int index) {
        MemorySegment all = room(colors.length * 4L);
        MemorySegment.copy(colors, 0, all, JAVA_INT, 0, colors.length);
        return whole(index, v -> mg_swatches(c(label), all, colors.length, v));
    }
    /** A direction: 0 is north, 90 is east. With Shift in steps of 15. */
    public static double compass(String label, double degrees) { return compass(label, degrees, 0); }
    public static double compass(String label, double degrees, double size) { return real(degrees, v -> mg_compass(c(label), v, f(size))); }
    public static void battery(String label, double percent, boolean charging) { mg_battery(c(label), f(percent), i(charging)); }
    /** The buttons and the time of a song, in seconds. You play it. */
    public static Playing player(String id, String title, String artist, double position, double length, boolean playing) {
        A.set(JAVA_FLOAT, 0, f(position));
        B.set(JAVA_INT, 0, i(playing));
        int action = mg_player(c(id), c(title), c(artist), A, f(length), B);
        did(action);
        float now = A.get(JAVA_FLOAT, 0);
        return new Playing(now == f(position) ? position : now, B.get(JAVA_INT, 0) != 0, PlayerAction.values()[action]);
    }
    public static void quote(String text, String who) { mg_quote(c(text), who == null || who.isEmpty() ? MemorySegment.NULL : c(who)); }
    /** Colored code with a button that copies it. True when it was copied. */
    public static boolean codeBox(String label, String code) { return mg_code_box(c(label), c(code)) != 0; }
    /** Cards to swipe through, each "icon | title | text". */
    public static int carousel(String label, int index, List<String> cards, double height) { return whole(index, v -> mg_carousel(c(label), c(cards), cards.size(), v, f(height))); }
    /** A drum to turn, as on phones. */
    public static int wheel(String label, int index, List<String> items, double height) { return whole(index, v -> mg_wheel(c(label), c(items), items.size(), v, f(height))); }
    /** A number with its history. A change that begins with - is red. */
    public static void trend(String label, String value, String change, double... history) { mg_trend(c(label), c(value), c(change), c(history), history.length); }
    /** A solid body to turn with the mouse. Returns its turn in degrees. */
    public static double model(String label, Model shape, double turn) { return model(label, shape, ModelStyle.WIRE, turn, 0); }
    public static double model(String label, Model shape, ModelStyle style, double turn, double height) { return real(turn, v -> mg_model(c(label), shape.ordinal(), style.ordinal(), v, f(height))); }
    /** What is drawn inside is cut to a shape. Round goes from 0 to 100. */
    public static void mask(Mask shape, double round, Runnable build) { mask(shape, round, Set.of(), 0, build); }
    /** The same, and it fades out at some sides. */
    public static void mask(Mask shape, double round, Set<Fade> fade, double fadePercent, Runnable build) {
        need(build);
        int sides = 0;
        for (Fade side : fade) sides |= 1 << side.ordinal();
        mg_mask_begin(shape.ordinal(), f(round), sides, f(fadePercent));
        part(build, Native::mg_mask_end);
    }

    /** Nothing listens before this or {@link #microphoneButton}. Nothing is stored or sent. */
    public static boolean microphone(boolean on) { return mg_microphone(i(on)) != 0; }
    public static Microphone microphoneState() { return Microphone.values()[mg_microphone_state()]; }
    /** 0 to 1, as loud as people hear it. */
    public static double microphoneLevel() { return mg_microphone_level(); }
    /** True while somebody speaks, also in the short pauses between words. */
    public static boolean microphoneSpeaking() { return mg_microphone_speaking() != 0; }
    /** From which level on it counts as speaking (0.16), and how much louder it is made (1). */
    public static void microphoneTune(double gate, double gain) { mg_microphone_tune(f(gate), f(gain)); }
    /** What was heard since the last call: one channel, 48000 samples in a second, -1 to 1. */
    public static float[] microphoneRead(int most) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment data = arena.allocate(Math.max(1, most) * 4L, 4);
            return data.asSlice(0, mg_microphone_read(data, most) * 4L).toArray(JAVA_FLOAT);
        }
    }
    /** Switches the microphone, fills with the voice, and says why when it cannot listen. */
    public static boolean microphoneButton(String label, boolean on, boolean round) { return whole(i(on), v -> mg_microphone_button(c(label), v, i(round))) != 0; }
    /** Shows who speaks. The level goes from 0 to 1, below 0 it is the microphone of this computer. True while they speak. */
    public static boolean voice(String label, String detail, double level, Voice style, double height) { return mg_voice(c(label), c(detail), f(level), style.ordinal(), f(height)) != 0; }

    /** Nature, Work and so on. Yours for themes the program added. */
    public static String themeGroup(String theme) { return text(mg_theme_group(c(theme))); }
    /** What backgrounds that react to music hear, 0 to 1. Below 0 they listen by themselves. */
    public static void backgroundMusic(double level) { mg_background_music(f(level)); }
    /** How bright things bleed, see {@link #bloomPresets}. */
    public static boolean bloomPreset(String name) { return mg_bloom_preset(c(name)) != 0; }
    public static List<String> bloomPresets() { return java.util.stream.IntStream.range(0, mg_bloom_preset_count()).mapToObj(i -> text(mg_bloom_preset_name(i))).toList(); }
    /** What glass looks like, see {@link #glassPresets}. */
    public static boolean glassPreset(String name) { return mg_glass_preset(c(name)) != 0; }
    public static List<String> glassPresets() { return java.util.stream.IntStream.range(0, mg_glass_preset_count()).mapToObj(i -> text(mg_glass_preset_name(i))).toList(); }

    /** Several qualities of one thing. {@code most} 0 is the largest one. */
    public static void radar(String label, Map<String, ? extends Number> parts, double most, double height) {
        List<String> names = List.copyOf(parts.keySet());
        mg_radar(c(label), c(names), c(names.stream().mapToDouble(k -> parts.get(k).doubleValue()).toArray()), names.size(), f(most), f(height));
    }
    /** Vertical sliders side by side, which change {@code values}. A double click goes to the middle. */
    public static boolean equalizer(String label, List<String> names, double[] values, double min, double max, double height) {
        int count = Math.min(names.size(), values.length);
        MemorySegment now = c(values);
        if (!did(mg_equalizer(c(label), now, c(names), count, f(min), f(max), f(height)))) return false;
        for (int k = 0; k < count; k++) if (now.get(JAVA_FLOAT, k * 4L) != f(values[k])) values[k] = now.get(JAVA_FLOAT, k * 4L);
        return true;
    }
    /** Moving bars for what MeGUI plays right now. */
    public static void levels(String label, double height, Levels style) { mg_levels(c(label), MemorySegment.NULL, 0, f(height), style.ordinal()); }
    /** Moving bars for levels of your own, from 0 to 1. */
    public static void levels(String label, double[] values, double height, Levels style) { mg_levels(c(label), c(values), values.length, f(height), style.ordinal()); }

    // ---- clipboard, links, sounds and presets ---------------------------------------------------------------

    /** The text in the clipboard, or "" when there is none. */
    public static String clipboard() { return text(mg_clipboard_get()); }
    public static void clipboard(String text) { mg_clipboard_set(c(text)); }
    /** In the browser. Only https:// and http:// */
    public static boolean openLink(String address) { return mg_open_link(c(address)) != 0; }
    /** Other sounds for all controls at once, see {@link #soundPacks}. */
    public static boolean soundPack(String name) { return mg_ui_sound_pack(c(name)) != 0; }
    public static List<String> soundPacks() {
        List<String> all = new ArrayList<>();
        for (String s; !(s = text(mg_ui_sound_pack_name(all.size()))).isEmpty();) all.add(s);
        return all;
    }
    /** The sounds that are there without a file. */
    public static List<String> sounds() { return java.util.stream.IntStream.range(0, mg_sound_preset_count()).mapToObj(k -> text(mg_sound_preset(k))).toList(); }
    /** Music or the sound of a place, over and over. "" is silence. The same name again only changes the volume. */
    public static boolean soundtrack(String name, double volume) { return mg_soundtrack(c(name), f(volume)) != 0; }
    public static List<Soundtrack> soundtracks() {
        return java.util.stream.IntStream.range(0, mg_soundtrack_count()).mapToObj(k -> new Soundtrack(text(mg_soundtrack_name(k)), text(mg_soundtrack_group(k)), text(mg_soundtrack_about(k)))).toList();
    }
    /** The forms and blocks that are built in. */
    public static List<Preset> presets() {
        return java.util.stream.IntStream.range(0, mg_preset_count()).mapToObj(k -> {
            String name = text(mg_preset_name(k));
            return new Preset(name, text(mg_preset_group(c(name))), text(mg_preset_about(c(name))), mg_preset_whole(c(name)) != 0);
        }).toList();
    }
    /** The theme that is used now, as the text of a theme file. */
    public static String themeText() { return text(mg_theme_text()); }
    /** Adds the text of a theme file to the themes. */
    public static boolean parseTheme(String name, String text) { return mg_theme_parse(c(name), c(text)) != 0; }

    // ---- parts of pages -------------------------------------------------------------------------------------

    /** A message on the page. */
    public static void alert(String title, Object text, Level level) { mg_alert(c(title), c(text), level.ordinal(), MemorySegment.NULL); }
    /** A message with a button that closes it: {@code shown = alert("Careful", "...", Level.WARNING, shown);} */
    public static boolean alert(String title, Object text, Level level, boolean open) { return whole(i(open), v -> mg_alert(c(title), c(text), level.ordinal(), v)) != 0; }
    /** A round picture with the first letters. Size 0 is the usual one. True when clicked. */
    public static boolean avatar(String name, double size, Presence presence) { return did(mg_avatar(c(name), f(size), presence.ordinal())); }
    /** Several that overlap, the rest as +3. {@code most} 0 shows all. The one that was clicked. */
    public static OptionalInt avatars(String id, List<String> names, double size, int most) { return clicked(mg_avatars(c(id), c(names), names.size(), f(size), most)); }
    private static OptionalInt clicked(int index) { return index < 0 ? OptionalInt.empty() : OptionalInt.of(index); }
    /** A picture with two lines. */
    public static void person(String name, Object detail, Presence presence) { mg_person(c(name), c(detail), presence.ordinal()); }
    /** Where somebody is in a process. The number of items means all done. */
    public static int steps(String id, int current, List<String> items) { return whole(current, v -> mg_steps(c(id), c(items), items.size(), v)); }
    /** The way to this page. The one that was clicked. */
    public static OptionalInt breadcrumbs(String id, List<String> items) { return clicked(mg_breadcrumbs(c(id), c(items), items.size())); }
    /** Page numbers from 1 to {@code count}. */
    public static int pages(String id, int page, int count) { return whole(page, v -> mg_pages(c(id), v, count)); }
    /** {@code Ctrl+K} drawn as keys, with a label. */
    public static void keyCaps(String keys, String label) { mg_key_caps(c(keys), c(label)); }
    /** Holds the place of something that is still loading. Width 0 fills, height 0 is the usual one. */
    public static void skeleton(Skeleton kind, double width, double height) { mg_skeleton(kind.ordinal(), f(width), f(height)); }
    /** For a page or list with nothing in it. Height 0 is automatic. */
    public static void empty(String icon, String title, Object text, double height) { mg_empty(c(icon), c(title), c(text), f(height)); }
    /** A line that opens and closes what the function adds: {@code more = fold("More", "", more, () -> ...);} */
    public static boolean fold(String label, String icon, boolean open, Runnable build) {
        need(build);
        A.set(JAVA_INT, 0, i(open));
        boolean shown = mg_fold_begin(c(label), c(icon), A) != 0, value = A.get(JAVA_INT, 0) != 0;
        if (shown) part(build, Native::mg_fold_end);
        return value;
    }
    /** A slider from 0 to 1 that shows how much one can see through. */
    public static double opacity(String label, double value) { return real(value, v -> mg_opacity(c(label), v)); }

    // ---- charts, and tables with controls ------------------------------------------------------------------------

    public static void chart(String id, double height, Runnable build) { chart(id, height, false, true, build); }
    /** Axes, a legend and a tooltip around the {@link #series} the function adds. Drag to pan, wheel to zoom (with Ctrl on pages that scroll), double-click to fit. */
    public static void chart(String id, double height, boolean fixed, boolean legend, Runnable build) {
        need(build);
        mg_chart_begin(c(id), f(height), (fixed ? MG_CHART_FIXED : 0) | (legend ? 0 : MG_CHART_NO_LEGEND));
        part(build, Native::mg_chart_end);
    }
    public static void axisX(String label) { axisX(label, 0, 0, ""); }
    /** Equal min and max fit the data. An empty format is automatic. */
    public static void axisX(String label, double min, double max, String format) { mg_chart_axis(0, c(label), f(min), f(max), c(format)); }
    public static void axisY(String label) { axisY(label, 0, 0, ""); }
    public static void axisY(String label, double min, double max, String format) { mg_chart_axis(1, c(label), f(min), f(max), c(format)); }
    /** The values are at x = 0, 1, 2 and so on. */
    public static void series(Series kind, String name, double... y) { mg_chart_series(kind.ordinal(), c(name), MemorySegment.NULL, c(y), y.length); }
    public static void seriesXY(Series kind, String name, double[] x, double[] y) { mg_chart_series(kind.ordinal(), c(name), c(x), c(y), Math.min(x.length, y.length)); }
    /** For the next series. */
    public static void seriesColor(int rgba) { mg_chart_color(rgba); }
    /** Rings like those of a fitness watch, up to 6. 1 is a full round, more than 1 goes around again. */
    public static void rings(String id, Map<String, ? extends Number> parts, double height) {
        mg_rings(c(id), c(List.copyOf(parts.keySet())), c(parts.values().stream().mapToDouble(Number::doubleValue).toArray()), parts.size(), f(height));
    }
    /** Use a {@link java.util.LinkedHashMap} to choose the order. */
    public static void donut(String id, Map<String, ? extends Number> parts, double height) {
        mg_donut(c(id), c(List.copyOf(parts.keySet())), c(parts.values().stream().mapToDouble(Number::doubleValue).toArray()), parts.size(), f(height));
    }
    public static void heatmap(String id, double[][] rows, double height) { heatmap(id, rows, height, 0, 0); }
    /** Rows with the same length. Equal min and max fit the data. */
    public static void heatmap(String id, double[][] rows, double height, double min, double max) {
        int across = rows.length > 0 ? rows[0].length : 0;
        double[] all = new double[rows.length * across];
        for (int r = 0; r < rows.length; r++) {
            if (rows[r].length != across) throw new IllegalArgumentException("every row needs the same length");
            System.arraycopy(rows[r], 0, all, r * across, across);
        }
        mg_heatmap(c(id), c(all), rows.length, across, f(min), f(max), f(height));
    }
    /** A table cell with a control in it. */
    public static void cellControl(Runnable build) { need(build); if (mg_table_cell_begin() != 0) part(build, Native::mg_table_cell_end); }
    /** For the rows that follow. */
    public static void tableRowHeight(double height) { mg_table_row_height(f(height)); }

    private static final Map<String, Double> asked = new HashMap<>();
    /** Ctrl+click, Shift+click and Ctrl+A for any list or table. Call it for each item: {@code chosen = multiSelect("files", tableRow(chosen.contains(i)), i, chosen, files.size());} */
    public static Set<Integer> multiSelect(String id, boolean clicked, int index, Set<Integer> selected, int count) {
        double now = mg_time();
        if (!clicked && Objects.equals(asked.get(id), now)) return selected; // once a frame is enough for Ctrl+A
        asked.put(id, now);
        MemorySegment flags = room(count).fill((byte) 0);
        for (int k : selected) if (k >= 0 && k < count) flags.set(JAVA_BYTE, k, (byte) 1);
        if (!did(mg_multi_select(c(id), i(clicked), index, flags, count))) return selected;
        Set<Integer> next = new LinkedHashSet<>();
        for (int k = 0; k < count; k++) if (flags.get(JAVA_BYTE, k) != 0) next.add(k);
        return next;
    }

    // ---- canvas, nodes, curves, timeline ----------------------------------------------------------------------------

    /** An endless area people pan and zoom. Any control works inside, see {@link #canvasItem}. Returns the new view. Height 0 fills the space left. */
    public static View canvas(String id, double height, View view, Runnable build) {
        need(build);
        MemorySegment v = Arena.ofAuto().allocate(12, 4); // the core writes to it at the end
        v.set(JAVA_FLOAT, 0, f(view.x));
        v.set(JAVA_FLOAT, 4, f(view.y));
        v.set(JAVA_FLOAT, 8, f(view.zoom));
        mg_canvas_begin(c(id), f(height), v, v.asSlice(4), v.asSlice(8));
        part(build, Native::mg_canvas_end);
        return new View(v.get(JAVA_FLOAT, 0), v.get(JAVA_FLOAT, 4), v.get(JAVA_FLOAT, 8));
    }
    /** Places what follows on the canvas. */
    public static void canvasItem(double x, double y, double width) { mg_canvas_item(f(x), f(y), f(width)); }
    /** Turns a canvas position into one for the draw functions. */
    public static Point canvasPoint(double x, double y) { mg_canvas_point(f(x), f(y), A, B); return new Point(A.get(JAVA_FLOAT, 0), B.get(JAVA_FLOAT, 0)); }
    public static Point canvasMouse() { mg_canvas_mouse(A, B); return new Point(A.get(JAVA_FLOAT, 0), B.get(JAVA_FLOAT, 0)); }
    /** A node editor: add each {@link #node}, then each {@link #nodeLink}. Has the pins the user connected. */
    public static Optional<Link> nodes(String id, double height, Runnable build) {
        need(build);
        boolean[] made = {false};
        mg_nodes_begin(c(id), f(height));
        part(build, () -> made[0] = mg_nodes_end(A, B) != 0);
        return made[0] ? Optional.of(new Link(A.get(JAVA_INT, 0), B.get(JAVA_INT, 0))) : Optional.empty();
    }
    /** Pins and any controls. */
    public static NodeState node(int node, String title, String icon, double x, double y, double width, Runnable build) {
        need(build);
        A.set(JAVA_FLOAT, 0, f(x));
        B.set(JAVA_FLOAT, 0, f(y));
        mg_node_begin(node, c(title), c(icon), A, B, f(width));
        float nx = A.get(JAVA_FLOAT, 0), ny = B.get(JAVA_FLOAT, 0);
        boolean[] gone = {false};
        part(build, () -> gone[0] = mg_node_end() != 0);
        return new NodeState(nx == f(x) ? x : nx, ny == f(y) ? y : ny, gone[0]);
    }
    public static void nodeInput(int pin, String label) { nodeInput(pin, label, 0); }
    /** Color 0 is the accent. */
    public static void nodeInput(int pin, String label, int rgba) { mg_node_input(pin, c(label), rgba); }
    public static void nodeOutput(int pin, String label) { nodeOutput(pin, label, 0); }
    public static void nodeOutput(int pin, String label, int rgba) { mg_node_output(pin, c(label), rgba); }
    /** True when the user removed it: remove it from your list. */
    public static boolean nodeLink(int link, int from, int to) { return mg_node_link(link, from, to) != 0; }
    public static boolean nodeSelected(int node) { return mg_node_selected(node) != 0; }
    /** Right after {@link #nodes}: shows every node. */
    public static void nodesFit() { mg_nodes_fit(); }
    private static MemorySegment points(List<Point> points, int room) {
        MemorySegment v = room(room * 8L);
        for (int k = 0; k < points.size(); k++) { v.set(JAVA_FLOAT, k * 8L, f(points.get(k).x)); v.set(JAVA_FLOAT, k * 8L + 4, f(points.get(k).y)); }
        return v;
    }
    /** Points from 0 to 1, sorted by x. Double-click adds one, right-click removes one. */
    public static List<Point> curve(String label, List<Point> points, double height) {
        int room = Math.max(32, points.size() + 1);
        MemorySegment v = points(points, room);
        A.set(JAVA_INT, 0, points.size());
        if (!did(mg_curve(c(label), v, A, room, f(height)))) return points;
        List<Point> now = new ArrayList<>();
        for (int k = 0; k < A.get(JAVA_INT, 0); k++) now.add(new Point(v.get(JAVA_FLOAT, k * 8L), v.get(JAVA_FLOAT, k * 8L + 4)));
        return now;
    }
    public static double curveAt(List<Point> points, double x) { return mg_curve_at(points(points, points.size()), points.size(), f(x)); }
    /** Times are seconds. Add {@link #track}, {@link #clip} and {@link #trackKey}. Returns the new time. */
    public static double timeline(String id, double time, double length, double height, Runnable build) {
        need(build);
        double now = real(time, v -> mg_timeline_begin(c(id), v, f(length), f(height)));
        part(build, Native::mg_timeline_end);
        return now;
    }
    public static void track(String label, String icon) { mg_timeline_track(c(label), c(icon)); }
    /** Low is the start and high is the end. Color 0 is the accent. */
    public static Range clip(String label, Range time, int rgba) {
        A.set(JAVA_FLOAT, 0, f(time.low));
        B.set(JAVA_FLOAT, 0, f(time.high));
        return did(mg_timeline_clip(c(label), A, B, rgba)) ? new Range(A.get(JAVA_FLOAT, 0), B.get(JAVA_FLOAT, 0)) : time;
    }
    public static double trackKey(String id, double time) { return real(time, v -> mg_timeline_key(c(id), v)); }

    // ---- commands, undo, Markdown, developer tools ----------------------------------------------------------------------

    /** A menu inside a menu or popup. */
    public static void submenu(String label, String icon, Runnable build) { need(build); if (mg_submenu_begin(c(label), c(icon)) != 0) part(build, Native::mg_submenu_end); }
    public static boolean menuCheck(String label, boolean value) { return menuCheck(label, value, ""); }
    public static boolean menuCheck(String label, boolean value, String shortcut) { return whole(i(value), v -> mg_menu_check(c(label), v, c(shortcut))) != 0; }
    /** A searchable list of everything your app can do. Ctrl+K opens it. Call it every frame, outside windows, and add a {@link #command} for each entry. */
    public static void palette(String hint, Runnable build) { need(build); if (mg_palette_begin(c(hint)) != 0) part(build, Native::mg_palette_end); }
    public static boolean command(String label) { return command(label, "", ""); }
    /** True when it was chosen: run it. */
    public static boolean command(String label, String icon, String shortcut) { return mg_palette_item(c(label), c(icon), c(shortcut)) != 0; }
    public static void openPalette() { mg_palette_open(); }
    /** Takes back the last drag, click or stretch of typing. The control then reports a change. False if there was nothing to undo. */
    public static boolean undo() { return mg_undo() != 0; }
    public static boolean redo() { return mg_redo() != 0; }
    public static boolean canUndo() { return mg_can_undo() != 0; }
    public static boolean canRedo() { return mg_can_redo() != 0; }
    /** Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z for every control. Call it every frame. */
    public static void undoKeys() { mg_undo_keys(); }
    /** Has the address of a link that was clicked. */
    public static Optional<String> markdown(Object text) { MemorySegment link = mg_markdown(c(text)); return link.address() == 0 ? Optional.empty() : Optional.of(text(link)); }
    /** A window with speed, shapes and a picker for controls. Call it outside other windows. Returns whether it is still open. */
    public static boolean inspector(boolean open) { A.set(JAVA_INT, 0, i(open)); mg_inspector(A); return A.get(JAVA_INT, 0) != 0; }
    /** Controls for every color and size of the theme, and a button that copies them as code. */
    public static boolean themeEditor() { return did(mg_theme_editor()); }

    // ---- animation and effects ---------------------------------------------------------------------------------

    public static double animate(String id, double target) { return animate(id, target, .25, Ease.OUT); }
    /** Follows the target smoothly. Call it every frame with the same id. */
    public static double animate(String id, double target, double seconds, Ease ease) { return mg_animate(c(id), f(target), f(seconds), ease.ordinal()); }
    public static int animateColor(String id, int target, double seconds, Ease ease) { return mg_animate_color(c(id), target, f(seconds), ease.ordinal()); }
    public static double spring(String id, double target) { return spring(id, target, 200, 18); }
    public static double spring(String id, double target, double stiffness, double damping) { return mg_spring(c(id), f(target), f(stiffness), f(damping)); }
    public static double ease(Ease ease, double t) { return mg_ease(ease.ordinal(), f(t)); }
    /** 0 to 1, again and again. */
    public static double loop(double seconds) { return mg_loop(f(seconds)); }
    /** 0 to 1 and back. */
    public static double pulse(double seconds) { return mg_pulse(f(seconds)); }
    /** The last numbers are pairs of time and value, sorted by time. */
    public static double keyframes(double time, Ease ease, double... timesAndValues) { return mg_keyframes(c(timesAndValues), timesAndValues.length / 2, f(time), ease.ordinal()); }
    public static void motion(String id, Motion kind, Runnable build) { motion(id, kind, .35, 0, build); }
    /** What the function draws enters like this when it first appears, or appears again. */
    public static void motion(String id, Motion kind, double seconds, double delay, Runnable build) { need(build); mg_motion_begin(c(id), kind.ordinal(), f(seconds), f(delay)); part(build, Native::mg_motion_end); }
    public static void replay(String id) { mg_motion_replay(c(id)); }
    public static void pageMotion(Motion kind) { pageMotion(kind, .4, .05); }
    /** Cards enter one after another on every page change. Seconds 0 turns it off. */
    public static void pageMotion(Motion kind, double seconds, double stagger) { mg_page_motion(kind.ordinal(), f(seconds), f(stagger)); }
    /** Moves, scales and fades what the function draws. Clicks still use the unmoved place. */
    public static void group(double x, double y, double scale, double opacity, Runnable build) { need(build); mg_group_begin(f(x), f(y), f(scale), f(opacity)); part(build, Native::mg_group_end); }
    public static void animations(boolean enabled) { mg_animations(i(enabled)); }
    /** Makes accent colors and effects glow. 0 is off and 1 is strong. */
    public static void bloom(double strength) { mg_bloom(f(strength), .6f); }
    public static void bloom(double strength, double radius) { mg_bloom(f(strength), f(radius)); }
    /** How much the next draw calls glow, from 0 to 1. A negative amount is automatic. */
    public static void emission(double amount) { mg_emission(f(amount)); }
    public static void effect(String name) { effect(name, 1); }
    /** On the previous item or card: glow, edge, shine, pulse, ripple, breathe, neon, rainbow, chase, rings, sparkle, orbit, dash, corners, scan, embers, bubbles, electric, spotlight (follows the mouse) or burst (when clicked). */
    public static void effect(String name, double strength) { mg_item_effect(c(name), f(strength)); }
    /** Plays once at the mouse: confetti, sparks or ring. */
    public static void burst(String kind) { Point at = mouse(); burst(kind, at.x, at.y); }
    public static void burst(String kind, double x, double y) { mg_burst(c(kind), f(x), f(y)); }
    /** shimmer, wave, rainbow, type or gradient. Size 0 is the normal size. */
    public static void textEffect(Object text, String effect, double size) { mg_text_effect(c(text), c(effect), f(size)); }
    /** Adds a background of your own: {@code vec3 effect(vec2 uv, float aspect, float time)}. See mg_effect_register in megui.h. */
    public static void registerEffect(String name, String shader) { if (mg_effect_register(c(name), c(shader)) == 0) throw new IllegalArgumentException(text(mg_error())); }

    // ---- look and utilities -----------------------------------------------------------------------------------------

    /** False if there is no theme with this name. */
    public static boolean theme(String name) { return mg_theme(c(name)) != 0; }
    public static List<String> themes() { return java.util.stream.IntStream.range(0, mg_theme_count()).mapToObj(i -> text(mg_theme_name(i))).toList(); }
    public static List<String> icons() { return java.util.stream.IntStream.range(0, mg_icon_count()).mapToObj(i -> text(mg_icon_name(i))).toList(); }
    public static void accent(int rgba) { mg_accent(rgba, rgba); }
    public static void accent(int rgba, int gradientEnd) { mg_accent(rgba, gradientEnd); }
    public static void zoom(double factor) { mg_zoom(f(factor)); }
    /** none, one of {@link #backgrounds}, or a registered name. */
    public static void background(String effect) { mg_background(c(effect)); }
    public static void windowEffect(String effect, double opacity) { mg_window_effect(c(effect), f(opacity)); }
    /** How much one sees of the next window and everything in it, from 0 to 1. */
    public static void windowOpacity(double opacity) { mg_window_opacity(f(opacity)); }
    /** The names of all backgrounds that are built in. */
    public static List<String> backgrounds() { return java.util.stream.IntStream.range(0, mg_background_count()).mapToObj(i -> text(mg_background_name(i))).toList(); }
    /** Classic, Space, Nature, Pattern, Tech, Soft, World, Energy or Abstract. Empty when it is not built in. */
    public static String backgroundGroup(String name) { return text(mg_background_group(c(name))); }
    /** A field that opens a gallery with moving pictures of all of them. */
    public static String backgroundPicker(String label, String name) { return edit(name, 128, n -> mg_background_picker(c(label), editor, n)); }
    public static void disabled(boolean disabled, Runnable build) { need(build); mg_disabled_begin(i(disabled)); part(build, Native::mg_disabled_end); }
    /** Keeps the state of equal labels apart, for example in a loop. */
    public static void id(Object id, Runnable build) { need(build); mg_push_id(c(id)); part(build, Native::mg_pop_id); }
    /** Hides controls whose label does not contain the text. Empty turns it off. */
    public static void filter(String text) { mg_filter(c(text)); }
    public static boolean itemHovered() { return mg_item_hovered() != 0; }
    /** True on the frame it is pressed. GLFW key codes, where letters are {@code 'A'} to {@code 'Z'}. */
    public static boolean shortcut(int key, boolean ctrl, boolean shift, boolean alt) { return mg_shortcut(key, i(shift) | i(ctrl) << 1 | i(alt) << 2) != 0; }
    public static String keyName(int key) { return text(mg_key_name(key)); }
    public static double time() { return mg_time(); }
    public static double fps() { return mg_fps(); }
    /** Of the last frame. */
    public static Stats stats() { return new Stats(mg_stat_draw_calls(), mg_stat_primitives()); }
    /** Saves the value of every control except passwords. */
    public static boolean saveState(Path path) { return mg_state_save(c(path)) != 0; }
    /** Each control takes its value the next time it is shown. */
    public static boolean loadState(Path path) { return mg_state_load(c(path)) != 0; }
    /** Writes this frame to a PNG file. */
    public static boolean screenshot(Path path) { return mg_screenshot(c(path)) != 0; }
    public static boolean font(Path regular, Path bold) { return mg_font(c(regular), c(bold)) != 0; }
    /** Used for characters the main font lacks. */
    public static boolean fontFallback(Path path) { return mg_font_fallback(c(path)) != 0; }
    /** 24x24 SVG path data, drawn as a stroke. */
    public static void registerIcon(String name, String svgPath) { mg_icon_register(c(name), c(svgPath)); }
    /** Needs 4 bytes for each pixel. */
    public static int createTexture(byte[] rgba, int width, int height) {
        if (width <= 0 || height <= 0 || rgba.length < width * (long) height * 4) throw new IllegalArgumentException("needs width * height * 4 bytes");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment data = arena.allocate(rgba.length);
            MemorySegment.copy(rgba, 0, data, JAVA_BYTE, 0, rgba.length);
            return mg_texture_create(data, width, height);
        }
    }
    public static int createTexture(java.awt.image.BufferedImage image) {
        int w = image.getWidth(), h = image.getHeight();
        int[] argb = image.getRGB(0, 0, w, h, null, 0, w);
        byte[] rgba = new byte[argb.length * 4];
        for (int i = 0; i < argb.length; i++) for (int k = 0; k < 4; k++) rgba[i * 4 + k] = (byte) (argb[i] >>> (k == 3 ? 24 : 16 - 8 * k));
        return createTexture(rgba, w, h);
    }
    public static void destroyTexture(int texture) { mg_texture_destroy(texture); }
    /** Width 0 fills the space. */
    public static void image(int texture, double width, double height) { mg_image(texture, f(width), f(height)); }
    /** Reserves space for a widget you draw yourself. Width 0 fills the space. */
    public static Item item(String id, double width, double height) {
        int s = mg_item(c(id), f(width), f(height), A);
        return new Item(A.get(JAVA_FLOAT, 0), A.get(JAVA_FLOAT, 4), A.get(JAVA_FLOAT, 8), A.get(JAVA_FLOAT, 12), (s & 1) != 0, (s & 2) != 0, (s & 4) != 0, (s & 8) != 0);
    }
    public static Point mouse() { mg_mouse(A, B); return new Point(A.get(JAVA_FLOAT, 0), B.get(JAVA_FLOAT, 0)); }
    public static void drawRect(double x, double y, double width, double height, double radius, int rgba) { mg_draw_rect(f(x), f(y), f(width), f(height), f(radius), rgba); }
    public static void drawLine(double x1, double y1, double x2, double y2, double thickness, int rgba) { mg_draw_line(f(x1), f(y1), f(x2), f(y2), f(thickness), rgba); }
    public static void drawCircle(double x, double y, double radius, int rgba) { mg_draw_circle(f(x), f(y), f(radius), rgba); }
    public static void drawText(double x, double y, double size, boolean bold, int rgba, Object text) { mg_draw_text(f(x), f(y), f(size), i(bold), rgba, c(text)); }
    public static void drawIcon(double x, double y, double size, int rgba, String icon) { mg_draw_icon(f(x), f(y), f(size), rgba, c(icon)); }
    public static double textWidth(Object text, double size, boolean bold) { return mg_text_width(c(text), f(size), i(bold)); }

    // ---- styles, glass and sound --------------------------------------------------------------

    /** For {@link #styled} and {@link #customize}. */
    public static Look look(ThemeColor color, int rgba) { return new Look(Objects.requireNonNull(color), null, rgba, 0); }
    public static Look look(Metric metric, double value) { return new Look(null, Objects.requireNonNull(metric), 0, value); }
    /** Changes the theme until the next change. */
    public static void customize(Look... changes) { for (Look l : changes) if (l.metric != null) mg_theme_metric(l.metric.ordinal(), f(l.value)); else mg_theme_color(l.color.ordinal(), l.rgba); }
    /** Changes the look of only what the function draws: {@code styled(List.of(look(Metric.BUTTON_RADIUS, 12)), () -> button("Round"))}. */
    public static void styled(List<Look> changes, Runnable build) {
        need(build);
        for (Look l : changes) if (l.metric != null) mg_style_metric(l.metric.ordinal(), f(l.value)); else mg_style_color(l.color.ordinal(), l.rgba);
        part(build, () -> mg_style_pop(changes.size()));
    }
    public static double metric(Metric metric) { return mg_theme_metric_get(metric.ordinal()); }
    public static int themeColor(ThemeColor color) { return mg_theme_color_get(color.ordinal()); }
    /** Keeps the current look as a theme with this name. */
    public static boolean addTheme(String name) { return mg_theme_add(c(name)) != 0; }
    private static int bits(LookPart[] parts) { int b = 0; for (LookPart p : parts) b |= 1 << p.ordinal(); return b; }
    /** Controls with which the people who use your program change its look. What they choose stays on top of your own theme. No parts = all. Returns true when something changed. */
    public static boolean look(LookPart... parts) { return did(mg_look(bits(parts))); }
    /** A small palette button that shows these controls in a popup. */
    public static boolean lookButton(LookPart... parts) { return did(mg_look_button(bits(parts))); }
    /** Call it once before the app starts: restores what the user chose, and saves each change. {@code lookFile(userFile("My app", "look.txt"))} */
    public static void lookFile(Path path) { mg_look_file(c(path)); }
    /** Offers only these themes. */
    public static void lookThemes(String... names) { mg_look_themes(c(List.of(names)), names.length); }
    /** What the user chose as text, to store it yourself. Empty when nothing was changed. */
    public static String lookText() { return text(mg_look_text()); }
    public static boolean lookApply(String text) { return mg_look_apply(c(text)) != 0; }
    /** Back to the look of the program. */
    public static void lookReset() { mg_look_reset(); }
    /** A path in the settings folder of the current user. The folder is made if needed. */
    public static Path userFile(String app, String name) { return Path.of(text(mg_user_file(c(app), c(name)))); }
    /** Writes the look to a small text file. */
    public static boolean saveTheme(Path path) { return mg_theme_save(c(path)) != 0; }
    public static boolean loadTheme(Path path) { return mg_theme_load(c(path)) != 0; }
    /** The radii of the next window, card, button or shape. */
    public static void corners(double topLeft, double topRight, double bottomRight, double bottomLeft) { mg_corners(f(topLeft), f(topRight), f(bottomRight), f(bottomLeft)); }

    /** A sheet of liquid glass with its contents below each other. */
    public static void glass(String id, Runnable build) { glass(id, 0, build); }
    /** With a height, the controls stand in one line, like a toolbar. */
    public static void glass(String id, double height, Runnable build) { need(build); mg_glass_begin(c(id), f(height)); part(build, Native::mg_glass_end); }
    public static void drawGlass(double x, double y, double width, double height, double radius, int tint) { mg_draw_glass(f(x), f(y), f(width), f(height), f(radius), tint); }
    /** Two shapes (x, y, width, height) that flow together like drops when they are closer than blend. */
    public static void drawGlassPair(double[] a, double[] b, double radius, double blend, int tint) {
        if (a.length != 4 || b.length != 4) throw new IllegalArgumentException("each shape needs x, y, width and height");
        mg_draw_glass_pair(c(a), c(b), f(radius), f(blend), tint);
    }
    /** Only the light on the edge of glass. */
    public static void drawRim(double x, double y, double width, double height, double radius, double strength) { mg_draw_rim(f(x), f(y), f(width), f(height), f(radius), f(strength)); }

    /** The controls play sounds. 0 is off, which is how it starts. */
    public static void uiSounds(double volume) { mg_ui_sounds(f(volume)); }
    /** Another sound for something people do. Empty is silence. */
    public static void uiSound(SoundEvent event, String sound) { mg_ui_sound(event.ordinal(), c(sound)); }
    /** What happened in the last frame, for your own audio engine. */
    public static Optional<SoundEvent> uiEvent() { int e = mg_ui_event(); return e < 0 ? Optional.empty() : Optional.of(SoundEvent.values()[e]); }
    /** Plays a built-in sound or one of your own. Returns its number, or 0 if there is no such sound. */
    public static int play(String sound) { return play(sound, 1, 1, 0); }
    /** Pan is -1 (left) to 1 (right). */
    public static int play(String sound, double volume, double pitch, double pan) { return mg_sound_play(c(sound), f(volume), f(pitch), f(pan)); }
    public static int playLoop(String sound, double volume, double pitch, double pan) { return mg_sound_loop(c(sound), f(volume), f(pitch), f(pan)); }
    public static void setSound(int number, double volume, double pitch, double pan) { mg_sound_set(number, f(volume), f(pitch), f(pan)); }
    /** Number 0 stops everything. */
    public static void stopSound(int number, double fadeSeconds) { mg_sound_stop(number, f(fadeSeconds)); }
    /** Number 0 asks about any sound. */
    public static boolean isPlaying(int number) { return mg_sound_playing(number) != 0; }
    public static void soundVolume(double volume) { mg_sound_volume(f(volume)); }
    /** A WAV file. */
    public static boolean loadSound(String name, Path path) { return mg_sound_load(c(name), c(path)) != 0; }
    public static boolean loadSound(String name, byte[] wav) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment data = arena.allocate(Math.max(1, wav.length));
            MemorySegment.copy(wav, 0, data, JAVA_BYTE, 0, wav.length);
            return mg_sound_load_memory(c(name), data, wav.length) != 0;
        }
    }
    /** Samples from -1 to 1. With 2 channels: left, right, left, right. */
    public static boolean createSound(String name, float[] samples, int channels, int rate) {
        if (channels < 1) return false;
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment data = arena.allocate(Math.max(4, samples.length * 4L), 4);
            MemorySegment.copy(samples, 0, data, JAVA_FLOAT, 0, samples.length);
            return mg_sound_create(c(name), data, samples.length / channels, channels, rate) != 0;
        }
    }
    /** A tone that slides from one pitch to another and fades away. */
    public static boolean createTone(String name, Wave wave, double fromHz, double toHz, double seconds, double volume) { return mg_sound_tone(c(name), wave.ordinal(), f(fromHz), f(toHz), f(seconds), f(volume)) != 0; }
    public static Loudness soundLevel() { mg_sound_level(A, B); return new Loudness(A.get(JAVA_FLOAT, 0), B.get(JAVA_FLOAT, 0)); }
    /** From low to high, each 0 to 1. */
    public static float[] soundSpectrum(int bands) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment data = arena.allocate(Math.max(1, bands) * 4L, 4);
            mg_sound_spectrum(data, bands);
            return data.asSlice(0, bands * 4L).toArray(JAVA_FLOAT);
        }
    }
    /** Bars that move with the sound. */
    public static void visualizer(String id, int bands, double height) { mg_visualizer(c(id), bands, f(height)); }
}
