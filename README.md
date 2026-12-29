# MeGUI for Java

A modern immediate-mode GUI. You write plain code each frame, and it looks finished without styling work.

![Orders page](docs/previews/orders.png)

```java
import static megui.UI.*;

public class Hello {
    static boolean enabled = true;
    static double volume = 0.6;

    public static void main(String[] args) {
        run("Hello MeGUI", 460, 380, () -> window("Hello", () -> content(() -> {
            enabled = cardToggle("Sound", "volume", enabled, () -> {
                volume = slider("Volume", volume, 0, 1);
            });
        })));
    }
}
```

Lambdas close each part for you, also when your code throws. Controls return the new value, so you assign it to your field.

## Install

You need Java 22 or newer, Maven and OpenGL 3.3. There are no other dependencies and no JNI code to compile.

```sh
git clone -b java https://github.com/taithedev/MeGUI
cd MeGUI
mvn package
java --enable-native-access=ALL-UNNAMED -cp target/megui.jar examples/Hello.java
java --enable-native-access=ALL-UNNAMED -cp target/megui.jar examples/Showcase.java
```

**Windows x64** needs nothing else. On **Linux and macOS**, run `sh tools/build-native.sh` before `mvn package`. It needs CMake and a C++ compiler, and on Linux also `xorg-dev libwayland-dev libxkbcommon-dev`. On macOS, add `-XstartOnFirstThread` to the `java` command.

To use it in your own Maven project, run `mvn install` here, then add:

```xml
<dependency>
  <groupId>io.github.taithedev</groupId>
  <artifactId>megui</artifactId>
  <version>1.14.0</version>
</dependency>
```

## What it looks like

| | |
|---|---|
| ![Warehouse with docking](docs/previews/warehouse.png) | ![Product page](docs/previews/product.png) |

## Draw the window in MeGUI Hub

In MeGUI Hub you drag controls onto a form, set their text, icon, values and anchors, and save. For Windows it is `megui_hub.exe` in the [releases](https://github.com/taithedev/MeGUI/releases); elsewhere you build it from the [desktop version](https://github.com/taithedev/MeGUI/tree/cpp).

![MeGUI Hub](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/creator.png)

**Start from something finished.** 119 whole forms and 81 blocks are built in, and in the Marketplace you find forms of other people. One file can hold many **pages**, and shapes, drawings and controls can be **animated** on a timeline.

**Or write it.** In the Write tab you type or paste code and the form appears beside it, laid out for you. It reads MeGUI code in all its languages, Dear ImGui calls, and short lines such as `button("Save", "check", accent)`. Calls it does not know are skipped and named.

![The Write tab](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-write.png)

**Make it look the way you want.** Each control, and the form itself, has an opacity, its own colors, corners, border, shadow and text size. Controls can glow, shine and enter with a motion. The background comes from a gallery of 182.

**Work on it together.** Press Share, and up to 2 others can join, or 4 with MeGUI Pro, with the invitation you send them. You see each other's mouse and selection and what everybody is doing. MeGUI Hub can also do it from anywhere, over your router or a relay. Everything is encrypted with the code in the invitation, so send it only to people you trust. Your own program can share a form too:

```java
Form form = Form.load("window.megui");
String invitation = form.host("Ada");                // send this text to up to 2 others
// on the other computers: form.join(invitation, "Grace");
for (var m : form.members()) person(m.name(), m.doing(), Presence.ONLINE);
```

![Four people in one form](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-together.png)

**Inside Visual Studio 2022 and 2026.** Close Visual Studio, download `MeGUI.Designer.vsix` from the [releases](https://github.com/taithedev/MeGUI/releases) and double-click it. After that, `.megui` files open in the designer as a tab, and Visual Studio's own Save, Save All and close question work with them. To start a form, add a new text file and name it with the ending `.megui`. The app and the extension are the same designer.

The Code tab writes the Java program around your form:

```java
import megui.Form;

public class SignIn {
    public static void main(String[] args) {
        Form form = Form.load("sign_in.megui");
        form.run(() -> {
            if (form.event("user")) {
                // Text box "Name" was changed
                String text = form.text("user");
            }
            if (form.event("remember")) {
                // Switch "Remember me" was changed
                boolean on = form.on("remember");
            }
            if (form.event("ok")) {
                // Button "Sign in" was clicked
            }
        });
    }
}
```

- The form is a small text file, `sign_in.megui`. While your program runs, it shows changes as soon as you save them in the designer. The Code tab can also put the form inside the program, so there is no file to ship.
- Anchors keep edges in place when the window is resized. Cards and tabs hold other controls.
- Change a form while it runs with `form.set(name, value)`, `form.enable(name, on)`, `form.setProperty(name, "text", "…")`.
- `form.show()` draws the form inside a window you wrote yourself, next to other controls.
- The same file opens in every language of MeGUI, in Unity and in Roblox.

## Common tasks

**Navigation and lists of choices** work with enums:

```java
sidebar(() -> {
    brand("NOVA", "v1.0", "planet");
    page = nav("Home", "home", page, Page.HOME);
    page = nav("Settings", "settings", page, Page.SETTINGS);
});
quality = combo("Quality", quality);          // every value of the enum
if (changed()) apply(quality);                // about the control before it
```

**Popups, dialogs and extra options.** The lambda only runs while they are open:

```java
on = toggle("Custom view", on);
settings(() -> offset = slider("Offset", offset, 0, 4));

if (button("Delete")) openModal("delete");
modal("delete", "Delete this file?", () -> { if (button("Cancel")) closePopup(); });
```

**Docking.** People drag the tabs to move, split or float the panels, also out of the app window:

```java
dock("workspace", () -> {
    dockPanel("Viewport", "camera", this::viewport);
    log = dockPanelClosable("Console", "terminal", log, Side.BOTTOM, 0.25, this::showLog);
});
```

**A million rows.** Only the visible ones are drawn:

```java
list("records", 300, records.size(), 30, i -> selectable(records.get(i).name(), i == picked));
```

**Bloom, effects and animation**

```java
bloom(0.7);                                // accent colors glow, text stays sharp
pageMotion(Motion.UP);                     // cards enter one by one
if (button("Buy")) burst("confetti");      // confetti sparks ring
effect("shine");                           // on the previous item: glow edge shine pulse ripple breathe neon rainbow chase rings
                                           // sparkle orbit dash corners scan embers bubbles electric spotlight burst
textEffect("New season", "shimmer", 22);   // shimmer wave rainbow type gradient

double width = animate("width", isOpen ? 240 : 60, 0.3, Ease.IN_OUT);
double scale = spring("scale", hovered ? 1.1 : 1);
```

**Look**

```java
theme("violet");        // ocean violet rose frost crimson eclipse lunar emerald graphite light liquid "liquid light"
                        // nord dracula gruvbox solarized "solarized light" catppuccin tokyo midnight sunset forest coffee
                        // sakura mint paper lavender cyber terminal contrast "contrast light" "liquid rose"
accent(0x22C55EFF);     // 0xRRGGBBAA
background("aurora");   // every frame. 150 to choose from: galaxy ocean matrix plasma ... see backgrounds()
```

**Let people change the look themselves**

One call gives the people who use your program controls for its theme, colors, text size, corners, glass, motion and sounds. What they pick lies on top of your own theme and is saved for the next start. Text and fields follow the chosen colors, so everything stays readable.

![The look controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/look.png)

```java
lookFile(userFile("My app", "look.txt"));  // once before the start: restores and saves the choice
lookThemes("ocean", "nord", "paper");      // offer only these themes

look();                                    // the controls, for example on a settings page
lookButton(LookPart.THEME, LookPart.ACCENT);// or a small button for the header that shows them
```

Name only some parts to offer less. The parts are theme, accent, colors, size, shape, glass, motion, sound and share. "Share" copies and pastes the look as text.

**Glass, sound and styles of your own**

![Liquid glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid.png)

```java
theme("liquid");                                  // windows, menus, switches and tabs are glass
button("Glass", Style.GLASS, "sparkles");         // or a single button, with any theme
glass("player", 56, () -> {                       // a bar of glass
    if (iconButton("play", "play", "Play")) play("click");
});

customize(look(Metric.WINDOW_RADIUS, 28));        // the whole app
styled(List.of(look(ThemeColor.ACCENT, 0xFF7A3DFF), look(Metric.BUTTON_RADIUS, 4)), () -> button("Only this one"));
corners(22, 4, 22, 4);                            // of the next window, card or button
button("Leaf");
saveTheme(Path.of("mine.txt"));                   // and loadTheme reads it back

uiSounds(0.5);                                    // the controls make sounds
play("success");                                  // 61 are built in
createTone("beep", Wave.TRIANGLE, 440, 880, 0.1, 1);
int hum = playLoop("beep", 0.8, 1, -1);           // volume, pitch, left
stopSound(hum, 0.3);
visualizer("spectrum", 32, 64);
```

The glass bends whatever is behind it, so give the app a background. `themeEditor` shows every color and size as controls. The sound output has been tested on Windows. On macOS and Linux it is new.

**Parts of pages**

```java
alert("Update ready", "Restart to use it.", Level.INFO);
person("Ada Lovelace", "Engineer", Presence.ONLINE);
step = steps("order", step, List.of("Cart", "Address", "Done"));
page = pages("results", page, 20);                           // 1 2 3 ... 20
keyCaps("Ctrl+K", "Search");
more = fold("More options", "sliders", more, () -> beta = toggle("Beta", beta));
if (loading) skeleton(Skeleton.PERSON, 0, 0);                // holds the place until it is there
if (items.isEmpty()) empty("inbox", "Nothing here yet", "What you add shows up here.", 0);
```

Also `avatar`, `avatars` and `breadcrumbs`.

**Phone-style controls, and 913 icons**

```java
row(2, () -> {
    wifi = tile("Wi-Fi", "Home", "wifi", wifi);              // large switches
    focus = tile("Focus", "", "moon", focus);
});
genres = chips("Genres", genres, List.of("Calm", "Party", "Sleep"));
stars = rating("Your rating", stars, 5);
rings("activity", Map.of("Move", 0.8, "Stand", 0.5), 130);   // 1 is a full round
cover = iconPicker("Cover", cover);                          // all icons, with a search
button("Saved", Style.DEFAULT, "folder+check");              // any icon with a sign on it
page = tabBar("bar", page, List.of("Home", "Music"), List.of("home", "music")); // after the content
```

The signs are `plus`, `minus`, `x`, `check`, `alert`, `up`, `down`, `clock` and `off`, which crosses the icon out.

**Codes, prices, chats and games**

```java
view = segmented("View", view, List.of("Day", "Week", "Month"));
code = pin("Code", code, 6);
if (hold("Hold to delete", "trash", 1)) erase();
if (price("Pro", "$20", "a month", "", List.of("5 people", "More icons"), "Take it")) buy();
bubble("Are you coming?", false, "Ada", "10:24");            // true: a bubble of yours
qr("Scan me", "https://example.com");
health("Health", 72, 100);
item = slots("Bag", List.of(new Slot("sword", 1), new Slot("", 0), new Slot("heart", 5)), 0, item);
radar("Skills", Map.of("Speed", 3, "Power", 5, "Luck", 2), 0, 0);
```

![New controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/more.png)

Also `password`, `clock`, `calendar`, `joystick`, `countdown`, `ticker`, `activity`, `faq`, `equalizer` and `levels`.

**Music and sounds without files**

```java
soundtrack("lofi", 0.4);         // 43 of them, see soundtracks(). "" is silence
soundPack("glass");              // other sounds for all controls
play("coin");                    // 61 are built in, see sounds()
```

**Presets, animations and pages**

```java
Preset preset = presets().stream().filter(p -> p.name().equals("Create an account")).findFirst().get();
Form form = Form.parse("account", preset.text());

form.play("bye");                          // an animation you made in MeGUI Hub
if (form.event("home/start")) begin();     // a project: the control "start" on the page "home"
```

**New in 1.14**

```java
tickets = stepper("Tickets", tickets, 1, 9, 1);          // also like, swatches, compass, battery, wheel, carousel, trend, quote, codeBox
turn = model("Shape", Model.KNOT, turn);                 // 3D, turned with the mouse
mask(Mask.HEART, 0, () -> image(photo, 200, 200));       // cut to a shape, or faded out at its sides
listens = microphoneButton("Microphone", listens, false); // nothing listens before that. Nothing is stored or sent
boolean speaks = voice("You", "", -1, Voice.RING, 0);    // shows who speaks. Give it a level for other people
bloomPreset("neon"); glassPreset("frosted");
```

There are 316 themes, 182 backgrounds and 200 presets: 119 whole forms and 81 blocks to insert into your own.

**Charts, nodes, commands and undo**

![Node editor](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/nodes.png)

```java
undoKeys();                                              // Ctrl+Z and Ctrl+Y for every control
palette("Type a command", () -> {                        // opens with Ctrl+K
    if (command("Save", "save", "Ctrl+S")) save();
});

chart("sales", 220, () -> {                              // drag to pan, wheel to zoom
    axisX("Day");
    series(Series.AREA, "Visits", visits);               // LINE, AREA, BARS, SCATTER
});

nodes("graph", 0, () -> {
    for (Box n : boxes) {
        n.at = node(n.id, n.name, "layers", n.at.x(), n.at.y(), 190, () -> {   // x, y, deleted
            nodeInput(n.id * 10, "In");
            n.amount = slider("Amount", n.amount, 0, 1);  // any control
            nodeOutput(n.id * 10 + 1, "Out");
        });
    }
    for (int i = 0; i < links.size(); i++) nodeLink(i, links.get(i).from(), links.get(i).to());
}).ifPresent(links::add);
```

Also new: `canvas`, `curve`, `timeline`, `donut`, `heatmap`, `cellControl`, `multiSelect`, `date`, `knob`, `vector`, `inputSuggest`, `submenu`, `markdown`, `inspector` and `themeEditor`.

**Save and restore every control**

```java
saveState(Path.of("settings.state"));
loadState(Path.of("settings.state"));
```

A control takes its saved value the next time it is shown. Passwords are never saved.

## Good to know

- Keyboard and gamepad: Tab, the arrow keys or the D-pad move, Space, Enter or A activate, Esc or B goes back. `app(...).noGamepad()` turns the gamepad off.
- For the lowest latency or a small program without a Java runtime, use [Rust](https://github.com/taithedev/MeGUI/tree/rust) or [C++](https://github.com/taithedev/MeGUI/tree/cpp), the recommended languages.
- Call MeGUI from one thread.
- If your class has a method with the same name, such as `run`, write `megui.UI.run(...)`.
- `headless(width, height)` runs the UI without a window, for tests. See `src/test/java/UiTest.java`.
- Drag a panel or floating window over the edge of the app and it becomes a desktop window of its own. It can hold tabs and splits, just like the app. Drop it inside the app to bring it back. A panel with `Side.OUTSIDE` starts as one, `Side.BELOW` after it puts the next panel under it in the same window, and `app(...).singleWindow()` turns this off. On Wayland everything stays inside.

## License

MIT. The Inter font is under the SIL Open Font License, and stb_truetype is public domain.
