# MeGUI for Unity

A modern immediate-mode GUI for Unity: menus, debug tools and settings screens that look finished without styling work. You write plain code each frame, or draw the window in MeGUI Hub: drag buttons onto a form, set their look, and animate them.

![MeGUI over a Unity scene](docs~/glass.png)

```csharp
using MeGUI;
using UnityEngine;

public class Hello : MeGUIBehaviour
{
    bool _shadows = true;
    float _volume = 0.6f;

    protected override void OnUI()
    {
        using var window = Ui.Window("Hello");
        using (Ui.Content())
        using (Ui.Card("Options", "settings"))
        {
            Ui.Toggle("Shadows", ref _shadows);
            Ui.Slider("Volume", ref _volume, 0, 1);
            if (Ui.Button("Save", ButtonStyle.Accent, "check")) Debug.Log(_volume);
        }
    }
}
```

Put the script on any object and press Play. There is no canvas, prefab or camera to set up.

**New here?** Open **Window > MeGUI Guide** in Unity, or read the [tutorial](Documentation~/tutorial.md) and the [guide](Documentation~/guide.md).

## Add it to your project

You need Unity 2022.3 or newer.

**For Windows, Linux and macOS:** download `com.taithedev.megui-1.14.0.tgz` from the [releases](https://github.com/taithedev/MeGUI/releases). In Unity open **Window > Package Manager**, press **+**, choose **Install package from tarball** and pick it.

**For 64-bit Windows only:** press **+**, choose **Install package from git URL** and enter

```
https://github.com/taithedev/MeGUI.git#unity
```

**As files in your Assets folder:** `node tools~/unitypackage.mjs <folder>` in a copy of this branch makes `MeGUI-1.14.0.unitypackage`. Drag it into the Project window. Use either this or the package, not both.

Then import a sample from the package's page. **Showcase** has every part of MeGUI: put `MeGUIShowcase` on an object. **Game menu** is a main menu, a pause menu with Escape and settings that are saved: put `GameMenu` on an object and drag its form onto **File**. **Small game** is a scene you can play, made of the prefabs below. **World** is a room with interfaces in 3D: a bent desk, a door with a code, a shop in the air and names over heads.

![The game menu sample](docs~/menu.png)

## Prefabs and assets

**GameObject > MeGUI** puts finished parts into your scene. Each has its settings in the Inspector, and none needs code.

| | |
|---|---|
| **Look** | Theme, background, sounds and music for the whole scene |
| **Main menu** | Main menu, pause menu with Escape, and settings that are saved. The form is a file you can change in MeGUI Hub |
| **HUD** | Health and energy, a goal, points, quick slots on 1 to 9 and a crosshair |
| **Inventory** | A bag on I. The items are assets: **Create > MeGUI > Item** |
| **Dialogue** | Conversations with answers. They are assets too: **Create > MeGUI > Conversation** |
| **Console** | Opens with F1, shows the log and runs your commands: `MeGUIConsole.Command("heal", "Full health", w => ...)` |
| **Loading screen** | `loading.Load("Level 2")` shows how far it is |
| **Terminal** | A form on an object in the world |
| **3D panel**, **3D curved panel** | A form in the world, with a size in meters |
| **3D window in the air** | Only the window is seen, and it turns to the player |
| **3D name tag** | A name with an icon and a bar over a head |

![The sample "Small game"](docs~/game.png)

![The window MeGUI Assets](docs~/assets.png)

**Window > MeGUI Assets** shows everything that is built in, with pictures and a search: 200 forms and blocks, 316 themes, 182 backgrounds, 913 icons, 61 sounds and 25 pieces of music. **Add to project** makes a normal asset of Unity out of it: a form, a theme, a sprite or an audio clip. You can use the sprites and clips with Unity's own UI as well.

A theme is an asset: **Create > MeGUI > Theme**, or take one from `Themes` in the package. Change its colors in the Inspector, also while the game runs, and drag it onto **Look**.

**MeGUI > Form Events** connects the controls of a form to your objects in the Inspector, like `On Click` of a Unity button.

## Elements without a form

A button on the screen needs no form and no window. **GameObject > MeGUI > Element without a form** has a button, switch, slider, text box and text. Choose the place and what happens in the Inspector.

In code, `Ui.Free` is a place for any elements. Nothing is drawn behind them, and the game gets the clicks beside them:

```csharp
protected override void OnUI()
{
    using (Ui.Free("shop", TextAnchor.UpperRight, new Vector2(20, 20), 160))
        if (Ui.Button("Shop", ButtonStyle.Accent)) OpenShop();
}
```

Give each place a name of its own, and a height when more than one element is in it: `Ui.Free("tools", 20, 20, 200, 140)`.

## MeGUI Hub

MeGUI Hub is a program of its own that comes with the package. It opens beside Unity and stays open while scripts compile and while the game runs.

1. In the Project window choose **Create > MeGUI > Form with scripts** and give it a name. You get the form, its scripts and an object in the open scene, and MeGUI Hub opens.
2. Drag controls onto the form, move and resize them, and set text, icons, values, colors and effects on the right.
3. Save. Unity takes it over at once, also in a running game.
4. Select a button and press **Its function**. Your code editor opens at the function for it. If there is none yet, it is written first.

A double click on a `.megui` file opens it there again. **Create > MeGUI > Form** makes one without scripts, and **Window > MeGUI Hub** opens the program.

![MeGUI Hub](docs~/creator.png)

Each control, and the form itself, has an opacity, its own colors, corners, border, shadow and text size, 20 effects such as neon, rainbow, sparkle or electric, and 13 entrances. The background comes from a gallery of 182, and `Ui.Background("galaxy")` draws one in your own code.

Press **New** for a gallery of 119 finished forms, from a main menu and an inventory to a shop, and **Blocks** for 81 parts of them. The tab **Animate** has a timeline. With an account, the round button at the top right, your forms are online and you open them on any computer. **Market** has forms other people shared.

Press **Share**, and up to 2 others can work on the form with you, or 4 if you have MeGUI Pro, also over the internet. You see each other's mouse and what everybody is doing. What is sent is encrypted with the code in the invitation.

In the Write tab you type or paste code instead, and the form appears beside it. It reads MeGUI code in any language and Dear ImGui calls.

## The scripts of a form

One script shows the form, and any number of others say what its controls do:

```csharp
[UIForm("Sign in")]
public class SignIn : MeGUIView { }          // shows "Sign in.megui"

[UIForm("Sign in")]
public class SignInFunctions : MeGUIFunctions
{
    [UIEvent("ok")]
    void OkClicked() => Debug.Log(Form.Text("user"));

    [UIEvent("volume")]
    void VolumeChanged(float value) => AudioListener.volume = value;
}

[UIForm("Sign in")]
public class SignInSounds : MeGUIFunctions
{
    public AudioSource click;

    [UIEvent("ok"), UIEvent("cancel")]       // one function for two controls
    void Click() => click.Play();
}
```

- Several scripts can have a function for the same control. All of them run, and a mistake in one does not stop the others.
- Click a `.megui` file to see in the Inspector which script handles which control. Tick some controls there to write another script for them, and press **Put it into the scene** to add what is missing.
- A function takes what it needs: `bool on`, `float value`, `float low, float high`, `int index, string choice`, `string text`, `Color color`, `int year, int month, int day`, or nothing.
- A `MeGUIFunctions` can sit on any object. It finds the form on its own object, above it, or in the scene, or you drag one onto **View**.
- `Form.Set("name", "Avery")` changes a control. Override `OnFrame()` in the view for what changes all the time.
- If a control was renamed, the Console tells you which function waits for the old name.
- MeGUI never changes code you wrote. It only adds functions that are missing.

Without all this, `file.Open()` gives you the form, `form.Window()` shows it and `form.Event("ok")` tells about a click. The same file opens in the C++, Rust, C#, Python, JavaScript, Java, Lua and Roblox versions.

## Forms with several pages

**Create > MeGUI > Form with pages** makes a menu with settings. You add pages in MeGUI Hub, and a button opens one without any code. The window takes the size of the page it shows.

```csharp
[UIEvent("menu/play")]                       // a control of one page
void Play() { }

[UIPage("settings")]                         // when the page opens
void SettingsOpened() => Form.Set("settings/volume", AudioListener.volume * 100);
```

`Form.Go("settings")`, `Form.Back()` and `Form.Page` do the same from code.

## In the world, in 3D

![The sample "World"](docs~/world.png)

Any number of interfaces can be in the world at once, next to the one on the screen. Each has its own form, mouse, keyboard and theme.

- **GameObject > MeGUI > 3D panel** puts one into your scene. Drag your form onto **File**. In the Scene window you see it before you press Play.
- **Size** is in meters, and **Bend** makes it round like a cockpit, up to almost a full circle.
- **Facing** turns it to the camera. It can fade far away, or grow so that it stays readable.
- **Transparent** shows only the windows, so they float in the air.
- **MeGUI > Surface** does the same for an object you already have: a Quad, a monitor, any mesh. The picture is where its texture would be.

The mouse works on all of them. While the game holds the cursor in the middle, what you look at is where it points. For VR, put **MeGUI > Pointer** on a hand: a laser, or a fingertip that presses what it touches.

In code it is one component more. Everything of MeGUI works on it:

```csharp
public class Desk : MeGUIBehaviour            // on the same object as MeGUI > Panel in the world
{
    public Light lamp;
    float _power = 3;
    protected override void OnUI()
    {
        using var window = Ui.Window("Light", 0, 0, WindowFlags.Fill | WindowFlags.NoControls);
        Ui.Slider("Power", ref _power, 0, 8);
        lamp.intensity = _power;
    }
}
```

More about it is in the [guide](Documentation~/guide.md#show-the-interface-in-the-world).

## With Claude, ChatGPT, Gemini or Copilot

**Window > MeGUI with AI** shows what to paste. The AI can then read, change and look at the forms in your Assets folder, and nothing else there. You see each change in MeGUI Hub and in the running game.

## Working with the game

| | |
|---|---|
| `MeGUIBehaviour` | Base class with `OnUI()`. If you use `OnEnable` or `OnDisable`, override them and call the base |
| `MeGUIScreen.OnUI += ...` | The same without a component |
| `MeGUIScreen.WantsMouse`, `WantsKeyboard` | True while the pointer is on an interface or someone types, on the screen or in the world. Skip your game's input then |
| `MeGUIScreen.Scale`, `Visible` | Size of everything, and hiding it |
| `Ui.Image(texture, width, height)` | Shows any Unity texture, also a `RenderTexture` |
| `Ui.RegisterEffect(name, material)` | A background effect with your own shader. One that was written in MeGUI Hub becomes a Unity shader by itself |
| `Ui.Soundtrack("adventure", .4f)`, `Ui.Sound("coin")` | Music and sounds without any files |
| `Ui.Theme("liquid")` | Glass that bends and blurs the game behind it |

Everything else is the same as in the [C# version](https://github.com/taithedev/MeGUI/tree/csharp#readme), with `Vector2`, `Vector4`, `Color` and `DateTime` in place of the .NET types. The entrance animations are in the enum `Entrance`, because Unity already has a `Motion`.

Mouse, keyboard and text work with the old Input Manager and with the Input System package.

![A page with a form](docs~/form.png)

## What was tested

- The package tests pass in Unity 2022.3 and Unity 6.3 on Windows.
- The sample "World" was played by a script in the editor: with a laser in Unity 2022.3 and the built-in pipeline, and with a simulated mouse and keyboard in Unity 6.3 with the Universal pipeline, Linear color and the Input System package. It was also started as a built game on Windows, with Direct3D 11, Direct3D 12 and Vulkan. Nobody has tried it by hand or with a VR headset yet.
- The sample "Small game" was played by a script in the editor, from the menu to the last conversation: in Unity 6.3 from the package, and in Unity 2022.3 from the `.unitypackage` in an empty project. Nobody has played it by hand, and it was not tried in a built game yet.
- The window MeGUI Assets was looked at in Unity 6.3. Files made from it are checked by the tests, but nobody has listened to all sounds.
- The game menu, a background of its own and a Surface were looked at in a built game on Windows with Direct3D 11 and the built-in render pipeline.
- Version 1.11 was checked in built games on Windows with Direct3D 11, Direct3D 12, Vulkan and OpenGL, in Linear and Gamma color, with the built-in render pipeline.
- Mouse, typing and keys were checked in a built game with the Input System package 1.7.
- Not tried yet: the High Definition pipeline (use **Keep Material** there for what is in the world), the interface on the screen with the Universal pipeline, and Linux and macOS, also MeGUI Hub there. MeGUI draws after the camera is done, so it does not depend on the pipeline. Please open an issue if something looks wrong.
- Not supported: phones, consoles, the web and Windows on ARM. The library is native code for desktops.

## Good to know

- The prefabs come from `tools~/Maker.cs`. An audio clip from the window is a WAV file; Unity compresses it when you build.
- MeGUI copies the finished frame to draw glass, which costs a little GPU time at high resolutions.
- The package has MeGUI Hub for Windows, Linux and macOS, from the git URL only for Windows. Where it is missing, a designer without the timeline opens in a window of Unity and closes while the game plays.
- `Runtime/*.g.cs` and the shaders of the shapes and backgrounds are written by `node tools~/port.mjs <cpp checkout> <csharp checkout>`.

## License

MIT
