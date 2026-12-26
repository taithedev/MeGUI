package megui;

import static java.lang.foreign.ValueLayout.*;
import static megui.Native.*;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Objects;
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
    public enum Style { DEFAULT, ACCENT, GHOST, DANGER }
    public enum Sidebar { FULL, STACKED, ICONS }
    public enum Side { CENTER, LEFT, RIGHT, TOP, BOTTOM, BELOW, FLOAT, OUTSIDE }
    public enum Ease { LINEAR, IN, OUT, IN_OUT, BACK, ELASTIC, BOUNCE }
    public enum Motion { FADE, UP, DOWN, LEFT, RIGHT, ZOOM, POP }
    public record Range(double low, double high) {}
    /** Each from 0 to 1. */
    public record Rgba(double red, double green, double blue, double alpha) {}
    /** Column is -1 when unsorted. */
    public record Sort(int column, boolean descending) {}
    public record Item(double x, double y, double width, double height, boolean hovered, boolean held, boolean clicked, boolean rightClicked) {}
    public record Point(double x, double y) {}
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
    private static byte[] bytes(Object text) {
        String s = String.valueOf(text);
        int end = s.indexOf('\0');
        return s.isEmpty() ? EMPTY : (end < 0 ? s : s.substring(0, end)).getBytes(StandardCharsets.UTF_8);
    }
    private static void put(MemorySegment to, long offset, byte[] data) {
        MemorySegment.copy(data, 0, to, JAVA_BYTE, offset, data.length);
        to.set(JAVA_BYTE, offset + data.length, (byte) 0);
    }
    private static MemorySegment c(Object text) {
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
    private static String text(MemorySegment s) {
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
        if (items.size() > 32) throw new IllegalArgumentException("at most 32 items");
        int before = 0;
        for (int i = 0; i < items.size(); i++) if (chosen.contains(items.get(i))) before |= 1 << i;
        int now = whole(before, v -> mg_multi_combo(c(label), v, c(items), items.size()));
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
    /** On the previous item or card: glow, edge, shine, pulse or ripple. */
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
    /** none, aurora, silk, eclipse, waves, grid, nebula, stars, particles, fireflies, snow, rain, confetti, lights, or a registered name. */
    public static void background(String effect) { mg_background(c(effect)); }
    public static void windowEffect(String effect, double opacity) { mg_window_effect(c(effect), f(opacity)); }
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
}
