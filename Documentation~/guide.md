# Guide

Short answers. New here? Start with the [tutorial](tutorial.md).

## Stop the game while a menu is open

```csharp
if (MeGUIScreen.WantsMouse || MeGUIScreen.WantsKeyboard) return; // no shooting, no walking
```

## Show the interface on an object in the world

Make a Quad (**3D Object > Quad**) and add **MeGUI > Surface** to it. Everything of MeGUI is drawn there, and a form covers all of it. The mouse works on it. While the cursor is locked, the middle of the screen is the pointer.

- There can be one Surface at a time.
- `width` and `height` should have the proportions of the quad.
- It brings an unlit material. With **Keep Material** your own material gets the picture as its main texture.
- For a laser or a hand in VR, give it your own ray: `MeGUIScreen.Pointer = () => surface.Hit(ray);`

## Fill a list or a table

One text for each line. In a table, `|` is between the cells and the first line is the header.

```csharp
Form.Items("scores", new[] { "Name|Points", "Ada|120", "Alan|90" });
int chosen = (int)Form.Number("scores");
```

## Make your own background

Click the form in MeGUI Creator. Under Background choose your own: move sliders, or write the code. It is one function in GLSL:

```glsl
vec3 effect(vec2 uv, float aspect, float time) {
    float wave = .5 + .5 * sin(uv.x * 12. + time);
    return mix(BACK, ACCENT, wave);
}
```

`BACK` and `ACCENT` are colors of the theme. When Unity imports the form it makes a real shader of the code, so it is also in the finished game. If the code has a mistake, the Console says what is wrong. For safety, `#` and quotes are not allowed in it.

A background you wrote as a normal Unity shader goes in with `Ui.RegisterEffect(name, material)`.

## Make your own theme

Click the form in MeGUI Creator and choose your colors and sizes under Theme. They belong to the file.

## Music and sounds

MeGUI makes them itself, so you need no files. A button gets its sound in MeGUI Creator.

```csharp
Ui.Soundtrack("adventure", .4f);   // "" is silence, Ui.Soundtracks has all names
Ui.Sound("coin");
Ui.SoundPack("glass");             // other sounds for all controls
```

## Let an AI make and change forms

**Window > MeGUI with AI** shows what to paste for Claude, ChatGPT (Codex), Gemini and GitHub Copilot. They get tools to read the forms in your Assets folder, change them and look at a picture of the result. They can only reach `.megui` files there.

## Nothing shows up

- Look into the Console first.
- MeGUI draws in Play mode, not in the Scene window.
- Is a form on **File** of the script? Is the object active?
- It needs Direct3D 11 or 12, Vulkan, Metal or OpenGL 4.5 on Windows, Linux or macOS. Phones, consoles and the web do not work.
