import static megui.UI.*;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Set;
import megui.Native;

/** Headless tests for the Java layer. The core has its own suite on the cpp branch. */
public class UiTest {
    enum Page { HOME, OTHER }

    static int checks, failed;
    static Headless screen;
    static boolean on, open = true;
    static int changes;
    static String text, name;
    static Page page = Page.HOME;
    static Item a, b, c;
    static double value;
    static List<String> shown = new ArrayList<>();
    static List<Integer> rows = new ArrayList<>();

    static void check(boolean ok, String what) {
        checks++;
        if (!ok) { failed++; System.out.println("FAILED: " + what); }
    }
    static void same(Object got, Object want, String what) { check(want.equals(got), what + ": got " + got + ", want " + want); }
    static void fails(Class<? extends Throwable> type, Runnable r, String what) {
        try { r.run(); } catch (Throwable t) { check(type.isInstance(t), what + ": " + t); return; }
        check(false, what + " did not fail");
    }
    static void draw(int frames, Runnable build) { for (int i = 0; i < frames; i++) screen.frame(() -> window("W", 500, 560, () -> content(build))); }
    static void click(double x, double y, Runnable build) {
        screen.mouse(x, y);
        draw(1, build);
        screen.mouseButton(0, true);
        draw(1, build);
        screen.mouseButton(0, false);
        draw(1, build);
    }
    static void with(Runnable test) { try (Headless s = headless(800, 600)) { screen = s; test.run(); } }

    static void writeBack() {
        text = "h\u00e9llo \u20ac";
        Runnable build = () -> {
            a = item("a", 0, 10);
            on = toggle("Toggle", on);
            if (changed()) changes++;
            b = item("b", 0, 10);
            text = input("Text", text);
            c = item("c", 0, 10);
            page = radio("Other", page, Page.OTHER);
        };
        draw(30, build);
        click(a.x() + 20, a.y() + 30, build);
        click(b.x() + b.width() - 20, b.y() + 52, build);
        screen.type("\u00fc!");
        draw(1, build);
        click(c.x() + 20, c.y() + 30, build);
        check(on, "toggle");
        same(changes, 1, "changes");
        same(text, "h\u00e9llo \u20ac\u00fc!", "text");
        same(page, Page.OTHER, "page");
    }
    static void nothingChanges() {
        List<String> many = java.util.stream.IntStream.range(0, 5000).mapToObj(i -> "Item number " + i).toList();
        draw(10, () -> {
            same(slider("S", 0.1, 0, 1), 0.1, "slider");
            same(sliderInt("I", 7, 0, 10, "%s%n"), 7, "sliderInt");
            same(number("N", 0.7, 1, 0, 9, "%.1f"), 0.7, "number");
            same(range("R", new Range(0.1, 5), 0, 9, "%.0f"), new Range(0.1, 5), "range");
            same(combo("C", 1, List.of("a", "b")), 1, "combo");
            same(combo("Many", 4999, many), 4999, "long combo");
            same(combo("Empty", 9, List.of()), 9, "empty combo");
            same(combo("Enum", Page.OTHER), Page.OTHER, "enum combo");
            same(multiCombo("M", Set.of("a", "c"), List.of("a", "b", "c")), Set.of("a", "c"), "multiCombo");
            same(color("Color", new Rgba(0.1, 0.2, 0.3, 0.4)), new Rgba(0.1, 0.2, 0.3, 0.4), "color");
            same(keybind("K", 70), 70, "keybind");
            same(codeEditor("area", "a\nb", 60), "a\nb", "codeEditor");
            plotLine("p", new double[0], 60);
            plotBars("b", new double[] {1, 2, 3}, 60);
            stat("Stat", 12, "", Level.INFO, 1, 2, 3);
            same(split("sp", 0.3, false, 80, () -> text("left"), () -> text("right")), 0.3, "split");
            same(tree("Tree", "", "none", "root", x -> x), "none", "tree");
            table("t", List.of("A", "B"), 0, sort -> { same(sort, new Sort(-1, false), "sort"); tableRow(); cell(1); cell("ok", Level.SUCCESS); });
            Runnable never = () -> check(false, "a closed part must not build");
            popup("never", 100, never);
            modal("m", "M", never);
            menu("File", never);
            settings(never);
            contextMenu("c", never);
        });
        check(stats().primitives() > 50, "draws something: " + stats());
    }
    static void docking() {
        for (int target = 1; target <= 2; target++) {
            int goal = target;
            draw(60, () -> {
                shown.clear();
                rows.clear();
                bloom(1);
                dock("d", 200, () -> {
                    for (String n : List.of("A", "Behind")) dockPanel(n, "", () -> shown.add(n));
                    open = dockPanelClosable("B", "", open, Side.LEFT, 0.3, () -> shown.add("B"));
                });
                list("l", 100, 1_000_000, 20, i -> { rows.add(i); item("" + i, 0, 20); });
                value = animate("v", goal, 0.2, Ease.IN_OUT);
                motion("m", Motion.ZOOM, () -> group(4, 0, 0.9, 0.5, () -> text("x")));
                button("Go");
                effect("shine");
                dragSource("t", 1, "x");
                check(dropTarget("t").isEmpty(), "nothing dropped");
                textEffect("Hello", "wave", 0);
            });
            same(value, (double) target, "animate");
        }
        same(shown, List.of("A", "B"), "visible panels");
        check(open && rows.get(0) == 0 && rows.size() >= 5 && rows.size() < 12, "rows: " + rows);
        same(keyframes(0.5, Ease.LINEAR, 0, 1, 1, 3), 2.0, "keyframes");
    }
    static void separateWindows() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment desk = arena.allocate(16, 4), out = arena.allocate(64, 8);
            desk.setAtIndex(ValueLayout.JAVA_FLOAT, 2, 1920);
            desk.setAtIndex(ValueLayout.JAVA_FLOAT, 3, 1080);
            for (int i = 0; i < 5; i++) {
                Native.mg_outside_frame(100, 50, desk, 1);
                draw(1, () -> dock("d", 200, () -> {
                    dockPanel("Side", "", Side.OUTSIDE, 0, () -> text("x"));
                    dockPanel("More", "", Side.BELOW, 0.4f, () -> text("y"));
                }));
            }
            same(Native.mg_outside_count(), 1, "a separate window");
            same(Native.mg_outside_get(0, out), 1, "its place");
            check(out.get(ValueLayout.JAVA_FLOAT, 8) >= 900, "beside the app");
        }
    }
    static void state() {
        on = true;
        name = "line \ud83d\ude42";
        Runnable build = () -> { on = toggle("On", on); name = input("Name", name); };
        draw(1, build);
        Path file = Path.of(System.getProperty("java.io.tmpdir"), "megui-\u00fc-" + ProcessHandle.current().pid() + ".state");
        check(saveState(file) && Files.exists(file), "saveState");
        on = false;
        name = "";
        check(loadState(file), "loadState");
        file.toFile().delete();
        draw(1, build);
        check(on && name.equals("line \ud83d\ude42"), "restored: " + name);
    }
    static void mistakes() {
        fails(IllegalStateException.class, () -> headless(1, 1), "second screen");
        fails(NullPointerException.class, () -> draw(1, () -> card("C", null)), "no function");
        fails(IllegalArgumentException.class, () -> createTexture(new byte[3], 2, 2), "small texture");
        fails(ArithmeticException.class, () -> draw(1, () -> card("C", () -> list("l", 50, 5, 10, i -> { throw new ArithmeticException(); }))), "error inside");
        draw(3, () -> text("x".repeat(100_000)));
        check(stats().primitives() > 5, "still draws");
        check(createTexture(new java.awt.image.BufferedImage(4, 4, java.awt.image.BufferedImage.TYPE_INT_ARGB)) >= 0, "texture");
    }
    static void names() {
        same(themes().size(), 10, "themes");
        check(icons().contains("home"), "icons");
        check(theme("violet") && !theme("nope"), "theme");
        same(keyName(70), "F", "keyName");
        same(version(), "1.3.0", "version");
    }

    public static void main(String[] args) {
        for (Runnable test : List.<Runnable>of(UiTest::writeBack, UiTest::nothingChanges, UiTest::docking, UiTest::separateWindows, UiTest::state, UiTest::mistakes, UiTest::names)) with(test);
        System.out.println(checks + " checks, " + failed + " failed");
        if (failed > 0) System.exit(1);
    }
}
