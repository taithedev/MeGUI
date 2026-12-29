import static megui.UI.*;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Files;
import java.nio.file.Path;
import java.time.LocalDate;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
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
    static int ran;
    static View view = new View();
    static Set<Integer> chosen = Set.of(1);
    static NodeState box = new NodeState(5, 6, false);
    static void tools() {
        on = false;
        List<Point> points = List.of(new Point(0, 0), new Point(1, 1));
        LocalDate day = LocalDate.of(2026, 12, 31);
        double[] v3 = {1, 2, 3};
        Runnable build = () -> {
            undoKeys();
            on = toggle("On", on);
            a = item("under", 0, 1);
            chart("c", 120, () -> { axisX("Day"); series(Series.AREA, "A", 1, 4, 2); seriesColor(0xFF0000FF); seriesXY(Series.SCATTER, "B", new double[] {0, 2}, new double[] {3, 1}); });
            donut("d", Map.of("X", 1, "Y", 2), 100);
            rings("r", Map.of("A", 1.2, "B", .5), 100);
            same(chips("Chips", Set.of("A", "C"), List.of("A", "B", "C")), Set.of("A", "C"), "chips");
            same(List.of(tile("Wi-Fi", "Home", "wifi", true), rating("Stars", 3, 5), iconPicker("Icon", "home"), tabBar("bar", 1, List.of("Home", "You"), List.of("home", "user"))), List.of(true, 3, "home", 1), "tile, rating, icon and tab bar");
            heatmap("h", new double[][] {{0, 1}, {2, 3}}, 40);
            table("t", List.of("A", "B"), 0, sort -> { for (int i = 0; i < 3; i++) { chosen = multiSelect("t", tableRow(chosen.contains(i)), i, chosen, 3); cell("x"); cellControl(() -> same(knob("##k", 0.5, 0, 1, "%.2f"), 0.5, "knob")); } });
            check(nodes("n", 200, () -> {
                box = node(1, "One", "cube", box.x(), box.y(), 150, () -> nodeOutput(10, "Out"));
                check(!nodeLink(1, 10, 20) && !nodeSelected(1), "node link");
            }).isEmpty(), "nothing connected");
            view = canvas("v", 100, view, () -> { canvasItem(10, 10, 80); text("x"); canvasPoint(1, 1); canvasMouse(); });
            same(curve("Curve", points, 80), points, "curve");
            same(timeline("tl", 1, 10, 100, () -> { track("T", ""); same(clip("C", new Range(1, 3), 0), new Range(1, 3), "clip"); same(trackKey("k", 2), 2.0, "key"); }), 1.0, "timeline");
            check(vector("V", v3, 0.1, "%.1f") == v3, "vector");
            sliderVertical("S", 0.5, 0, 1, 100, "%.1f");
            same(date("D", day), day, "date");
            same(inputSuggest("City", "Rome", "", List.of("Rome", "Oslo")), "Rome", "inputSuggest");
            check(markdown("# Hi\n[a](b)").isEmpty(), "no link clicked");
            themeEditor(); look(); lookButton(LookPart.THEME, LookPart.COLORS);
            check(lookApply("megui-look 1\ntheme nord") && lookText().contains("theme nord"), "a look as text"); lookReset(); check(lookText().isEmpty(), "the look is back");
        };
        draw(5, build);
        click(a.x() + a.width() - 15, a.y() - 24, build);
        check(on && canUndo() && undo(), "undo has a step");
        draw(1, build);
        check(!on && canRedo(), "undo reaches the control");
        same(box, new NodeState(5, 6, false), "node");
        same(view, new View(), "view");
        same(chosen, Set.of(1), "multiSelect");
        check(Math.abs(curveAt(points, 0.5) - 0.5) < 0.01, "curveAt");
        Runnable commands = () -> screen.frame(() -> { palette("", () -> { if (command("Alpha")) ran++; if (command("Beta")) ran += 10; }); open = inspector(true); });
        openPalette();
        for (int i = 0; i < 3; i++) commands.run();
        screen.type("bet");
        commands.run();
        screen.key(257, true, 0);
        for (int i = 0; i < 3; i++) commands.run();
        same(ran, 10, "command palette");
        check(open, "inspector");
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
    static void stylesAndGlass() {
        try {
            Path file = Files.createTempFile("megui", ".txt");
            draw(1, () -> {
                customize(look(ThemeColor.ACCENT, 0x112233FF), look(Metric.GLASS_LIGHT, 45));
                double before = metric(Metric.BUTTON_RADIUS);
                styled(List.of(look(ThemeColor.ACCENT, 0xFF8800FF), look(Metric.BUTTON_RADIUS, 3)), () -> {
                    check(themeColor(ThemeColor.ACCENT) == 0xFF8800FF && metric(Metric.BUTTON_RADIUS) == 3, "own style");
                    button("Styled", Style.GLASS);
                });
                fails(ArithmeticException.class, () -> styled(List.of(look(Metric.BUTTON_RADIUS, 9)), () -> { throw new ArithmeticException(); }), "error inside a style");
                check(themeColor(ThemeColor.ACCENT) == 0x112233FF && metric(Metric.BUTTON_RADIUS) == before, "style is taken back");
                check(addTheme("mine") && saveTheme(file) && theme("liquid") && metric(Metric.LIQUID) == 1 && loadTheme(file) && themeColor(ThemeColor.ACCENT) == 0x112233FF, "theme file");
                corners(12, 0, 12, 0);
                glass("bar", 48, () -> button("In glass"));
                glass("sheet", () -> text("Text"));
                drawGlass(10, 10, 80, 40, 20, 0xFFFFFF20);
                drawGlassPair(new double[] {10, 10, 40, 40}, new double[] {55, 10, 40, 40}, 20, 16, 0);
                drawRim(10, 10, 80, 40, 20, 1);
            });
            Files.delete(file);
        } catch (java.io.IOException e) { throw new java.io.UncheckedIOException(e); }
    }
    static void sounds() {
        draw(1, () -> {
            uiSounds(1);
            float[] samples = new float[4800];
            java.util.Arrays.fill(samples, .5f);
            same(play("no such sound"), 0, "unknown sound");
            check(createSound("mine", samples, 1, 48000) && createTone("beep", Wave.TRIANGLE, 440, 880, .1, 1), "making sounds");
            check(!loadSound("bad", new byte[20]) && !loadSound("bad", Path.of("no such file")), "bad sounds");
            int voice = playLoop("mine", 1, 1, -1);
            check(isPlaying(voice), "playing");
            setSound(voice, .5, 1, 0);
            stopSound(0, 0);
            uiSound(SoundEvent.CLICK, "beep");
            check(soundSpectrum(16).length == 16 && soundLevel().left() >= 0, "spectrum and level");
            visualizer("v", 32, 64);
        });
        on = false;
        List<SoundEvent> heard = new ArrayList<>();
        Runnable build = () -> { uiEvent().ifPresent(heard::add); a = item("a", 0, 10); on = toggle("Toggle", on); };
        draw(30, build);
        click(a.x() + 20, a.y() + 30, build);
        draw(1, build);
        check(on && heard.contains(SoundEvent.ON), "events: " + heard);
    }
    static void forms() {
        megui.Form form = megui.Form.parse("t", "megui form 1\nform title=T size=300,200\ntoggle on at=0,0 size=300,0 text=On\ninput name at=0,40 size=300,0 value=Ada\ncombo pick at=0,110 size=300,0 items=\"x\\ny\" value=1\nrange span at=0,150 size=300,0 value=20,80\n");
        List<String> events = new ArrayList<>();
        check(form.controls().get(0).equals("on") && form.gives("on").equals("switch") && form.gives("nobody").isEmpty(), "controls of a form");
        Runnable build = () -> { form.show(); events.addAll(form.events()); };
        draw(30, build);
        megui.Form.Rect r = form.rect("on").orElseThrow();
        click(r.x() + r.width() - 12, r.y() + r.height() / 2, build);
        same(events, List.of("on"), "form events");
        check(form.on("on") && form.event("on"), "form event");
        check(form.text("name").equals("Ada") && form.text("pick").equals("y") && form.number("pick") == 1 && form.number("span", 1) == 80, "form values");
        check(form.set("pick", "x") && form.set("on", false) && form.set("name", "Eve") && !form.set("no", 1), "setting form values");
        check(!form.on("on") && form.number("pick") == 0 && form.text("name").equals("Eve") && form.rect("no").isEmpty(), "form values that were set");
        check(form.enable("on", false) && form.setProperty("on", "text", "Off") && !form.setProperty("on", "nothing", 1), "form properties");
        check(form.property("on", "enabled").equals("false") && form.title().equals("T") && form.width() >= 300 && form.source().contains("text=Off"), "form file");
        screen.frame(form::designer);
        fails(IllegalArgumentException.class, () -> megui.Form.parse("bad", "nothing"), "a wrong form");
    }
    static boolean noticed = true, unfolded; static int stage = 1, leafed = 3, inside; static double see = .5; static String back = "galaxy"; static Item place;
    static void parts() {
        Runnable build = () -> {
            noticed = alert("Careful", "Text", Level.WARNING, noticed); alert("Saved", "", Level.SUCCESS); place = item("at", 0, 1);
            unfolded = fold("More", "layers", unfolded, () -> { inside++; text("inside"); });
            check(!avatar("Ada Lovelace", 0, Presence.ONLINE) && avatars("team", List.of("Ada", "Grace", "Alan"), 30, 2).isEmpty(), "avatars");
            person("Ada", "Host", Presence.AWAY); stage = steps("s", stage, List.of("One", "Two", "Three")); check(breadcrumbs("b", List.of("Home", "Here")).isEmpty(), "breadcrumbs");
            leafed = pages("p", leafed, 20); keyCaps("Ctrl+K", "Find"); skeleton(Skeleton.PERSON, 0, 0); empty("inbox", "Nothing", "Later", 0); see = opacity("Opacity", see); back = backgroundPicker("Background", back);
        };
        draw(30, build);
        click(place.x() + 60, place.y() + 26, build);
        draw(30, build);
        check(unfolded && inside > 0, "fold opens");
        check(noticed && stage == 1 && leafed == 3 && see == .5 && back.equals("galaxy"), "parts change nothing by themselves");
        check(backgrounds().size() == 182 && backgrounds().contains("plasma") && backgroundGroup("ocean").equals("Nature") && backgroundGroup("nope").isEmpty(), "backgrounds");
    }
    static boolean until(java.util.function.BooleanSupplier ok) {
        for (int k = 0; k < 4000; k++) { draw(1, () -> {}); if (ok.getAsBoolean()) return true; try { Thread.sleep(1); } catch (InterruptedException e) { return false; } }
        return false;
    }
    static void together() {
        megui.Form a = megui.Form.parse("a", "megui form 1\nform title=T size=300,200\nbutton a at=0,0 size=100,30 text=A\n"), b = megui.Form.parse("b", "megui form 1\nform title=Mine\n");
        check(a.opacity(.6) && a.property("", "opacity").equals("60") && a.setProperty("a", "opacity", 40) && a.property("a", "opacity").equals("40"), "opacity");
        check(!b.join("nonsense", "Grace") && a.sharing() == megui.Form.Sharing.OFF && a.members().isEmpty(), "no invitation");
        check(b.join(a.host("Ada", 0, true), "Grace") && until(() -> b.sharing() == megui.Form.Sharing.JOINED && a.members().size() == 2 && b.title().equals("T")), "joining: " + b.sharingMessage());
        check(a.sharing() == megui.Form.Sharing.HOSTING && b.members().get(0).name().equals("Ada") && a.members().get(1).name().equals("Grace"), "members");
        check(b.setProperty("a", "text", "Changed") && until(() -> a.property("a", "text").equals("Changed")), "a change arrives");
        a.leave(); check(until(() -> b.sharing() == megui.Form.Sharing.OFF) && b.title().equals("T"), "leaving");
    }
    static int segment = 1, asked = -1, slot = 1;
    static String pin = "12", secret = "abc";
    static java.time.LocalTime clock = java.time.LocalTime.of(9, 30);
    static LocalDate day = LocalDate.of(2026, 12, 24);
    static Point stick = new Point(0, 0);
    static void newControls() {
        double[] bands = {3, 0};
        draw(30, () -> {
            segment = segmented("Size", segment, List.of("S", "M", "L"));
            pin = pin("Code", pin, 4);
            secret = newPassword("Password", secret, "");
            clock = clock("Time", clock);
            day = calendar("Day", day);
            stick = joystick("Move", stick);
            asked = faq("Help", Map.of("How?", "Like this", "Why?", "Because"), asked);
            slot = slots("Bag", List.of(new Slot("sword", 1), new Slot("", 0), new Slot("heart", 5)), 0, slot);
            check(!equalizer("Sound", List.of("60", "1k"), bands, -12, 12, 0) && !hold("Delete", "trash", 1) && !price("Plus", "$4", "a month", "Popular", List.of("All themes", "-Support"), "Choose"), "nothing was clicked");
            bubble("Hello", true, "Nova", "10:02"); countdown("Starts", 3700); ticker("news", "Hello", 50); activity("log", List.of("Built | all | now"), 0);
            check(stepper("Count", 3, 0, 9, 1) == 3 && like("Like", true, 4) && swatches("Color", new int[] {0xFF0000FF, 0x00FF00FF}, 1) == 1 && compass("Way", .1) == .1, "new controls");
            check(player("song", "Title", "Artist", 5.1, 60, true).equals(new Playing(5.1, true, PlayerAction.NONE)) && carousel("Cards", 1, List.of("star | A | B", "heart | C | D"), 0) == 1 && wheel("Wheel", 2, List.of("a", "b", "c"), 0) == 2, "songs and cards");
            check(model("Body", Model.GEM, ModelStyle.BOTH, 20.1, 0) == 20.1 && !codeBox("Code", "int x;") && !microphoneButton("Mic", false, false) && !voice("Ada", "", 0, Voice.ORB, 0), "more of them");
            battery("Power", 40, true); quote("Well said", "Ada"); quote("Alone", null); trend("Sales", "12", "-3%", 1, 3, 2);
            mask(Mask.STAR, 20, java.util.Set.of(Fade.LEFT, Fade.BOTTOM), 20, () -> button("Cut"));
            qr("Link", "https://example.com"); health("Life", 20, 100); health("Parts", "star", 3, 5, Health.PARTS); radar("Skills", Map.of("Speed", 3, "Power", 5, "Luck", 2), 0, 0);
            levels("Level", new double[] {.2, .9}, 0, Levels.DOTS); levels("Now", 0, Levels.BARS);
        });
        check(segment == 1 && pin.equals("12") && secret.equals("abc") && clock.getMinute() == 30 && day.getDayOfMonth() == 24 && stick.x() == 0 && asked == -1 && slot == 1 && bands[0] == 3, "the new controls change nothing by themselves");
        check(passwordStrength("") == 0 && passwordStrength("abc") < passwordStrength("Correct-horse-7-battery"), "password strength");
    }
    static void presetsAndPages() {
        check(soundPacks().contains("arcade") && soundPack("arcade") && soundPack("usual") && !soundPack("nope"), "sound packs");
        check(microphoneState() == Microphone.OFF && microphoneLevel() == 0 && !microphoneSpeaking() && microphoneRead(64).length == 0, "nothing listens");
        check(bloomPresets().contains("neon") && bloomPreset("none") && !bloomPreset("nope") && glassPresets().contains("ice") && !themeGroup("violet").isEmpty(), "presets of light and glass");
        check(megui.Form.fromCode("code", "var form = Form.parse(\"form\", \"\"\"\nmegui form 1\nform title=A size=300,200\nbutton go at=0,0 size=90,34 text=Go\n\"\"\");\n").controls().contains("go"), "a form out of its program");
        check(soundtracks().size() == 43 && megui.UI.sounds().contains("success") && soundtrack(soundtracks().get(0).name(), .2) && soundtrack("", 0), "soundtracks");
        check(!openLink("file:///nope") && parseTheme("mine", themeText()) && themes().contains("mine"), "links and themes");
        List<Preset> all = presets();
        check(all.size() == 200 && all.stream().filter(Preset::whole).count() == 119, "presets");
        megui.Form form = megui.Form.parse("preset", all.stream().filter(Preset::whole).findFirst().get().text());
        int before = form.controls().size(), added = form.insert(all.stream().filter(p -> !p.whole()).findFirst().get().text(), "", 10, 10);
        check(added > 0 && form.controls().size() == before + added && form.animations().isEmpty() && !form.playing("") && !form.play("nope"), "insert");
        megui.Form shop = megui.Form.parse("shop", "megui project 1\nproject title=Shop start=home\n==== home\nmegui form 1\nform title=Home size=300,200\nlist l at=0,0 size=100,90 items=a\n==== cart\nmegui form 1\nform title=Cart size=300,200\n");
        check(shop.pages().equals(List.of("home", "cart")) && shop.items("home/l", List.of("one", megui.Form.line("a|b\nc##d"))) && shop.property("home/l", "items").equals("one\na/b c# #d"), "pages and items");
        check(shop.go("cart") && shop.page().equals("cart") && shop.back() && shop.page().equals("home") && !shop.go("nope"), "going from page to page");
    }
    static void names() {
        same(themes().size(), 316, "themes");
        check(icons().size() >= 200 && icons().contains("home"), "icons");
        check(theme("violet") && !theme("nope"), "theme");
        same(keyName(70), "F", "keyName");
        same(version(), "1.14.0", "version");
    }

    public static void main(String[] args) {
        for (Runnable test : List.<Runnable>of(UiTest::writeBack, UiTest::nothingChanges, UiTest::docking, UiTest::separateWindows, UiTest::state, UiTest::tools, UiTest::mistakes, UiTest::stylesAndGlass, UiTest::sounds, UiTest::forms, UiTest::parts, UiTest::together, UiTest::newControls, UiTest::presetsAndPages, UiTest::names)) with(test);
        System.out.println(checks + " checks, " + failed + " failed");
        if (failed > 0) System.exit(1);
    }
}
