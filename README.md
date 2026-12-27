# MeGUI for Unity

A modern immediate-mode GUI for Unity: menus, debug tools and settings screens that look finished without styling work. You write plain code each frame, or draw the window in a designer that works like the one of WinForms.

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

## Add it to your project

You need Unity 2022.3 or newer.

**For Windows, Linux and macOS:** download `com.taithedev.megui-1.11.0.tgz` from the [releases](https://github.com/taithedev/MeGUI/releases). In Unity open **Window > Package Manager**, press **+**, choose **Install package from tarball** and pick it.

**For 64-bit Windows only:** press **+**, choose **Install package from git URL** and enter

```
https://github.com/taithedev/MeGUI.git#unity
```

Then import the **Showcase** sample from the package's page and put `MeGUIShowcase` on an object.

## The designer

The designer is a program of its own that comes with the package. It opens beside Unity and stays open while scripts compile and while the game runs.

1. In the Project window choose **Create > MeGUI > Form with scripts** and give it a name. You get the form, its scripts and an object in the open scene, and the designer opens.
2. Drag controls onto the form, move and resize them, and set text, icons, values, colors and effects on the right.
3. Save. Unity takes it over at once, also in a running game.
4. Select a button and press **Its function**. Your code editor opens at the function for it. If there is none yet, it is written first.

A double click on a `.megui` file opens it in the designer again. **Create > MeGUI > Form** makes one without scripts, and **Window > MeGUI Designer** opens the program.

![The designer](docs~/designer.png)

Each control, and the form itself, has an opacity, its own colors, corners, border, shadow and text size, 20 effects such as neon, rainbow, sparkle or electric, and 13 entrances. The background comes from a gallery of 120, and `Ui.Background("galaxy")` draws one in your own code.

Press Share, and up to 3 others can work on the form with you. You see each other's mouse and what everybody is doing. It connects the computers directly, so they have to be in one network or VPN, or you forward the port. What is sent is not encrypted: use a network you trust.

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

## Working with the game

| | |
|---|---|
| `MeGUIBehaviour` | Base class with `OnUI()`. If you use `OnEnable` or `OnDisable`, override them and call the base |
| `MeGUIScreen.OnUI += ...` | The same without a component |
| `MeGUIScreen.WantsMouse`, `WantsKeyboard` | True while the pointer is on the interface or someone types. Skip your game's input then |
| `MeGUIScreen.Scale`, `Visible` | Size of everything, and hiding it |
| `Ui.Image(texture, width, height)` | Shows any Unity texture, also a `RenderTexture` |
| `Ui.RegisterEffect(name, material)` | A background effect with your own shader |
| `Ui.Theme("liquid")` | Glass that bends and blurs the game behind it |

Everything else is the same as in the [C# version](https://github.com/taithedev/MeGUI/tree/csharp#readme), with `Vector2`, `Vector4`, `Color` and `DateTime` in place of the .NET types. The entrance animations are in the enum `Entrance`, because Unity already has a `Motion`.

Mouse, keyboard and text work with the old Input Manager and with the Input System package.

![A page with a form](docs~/form.png)

## What was tested

- The package tests pass in Unity 2022.3 and Unity 6 on Windows.
- Built games were checked on Windows with Direct3D 11, Direct3D 12, Vulkan and OpenGL, in Linear and Gamma color, with the built-in render pipeline.
- Mouse, typing and keys were checked in a built game with the Input System package 1.7.
- Not tried yet: the Universal and High Definition pipelines, and Linux and macOS, also the designer there. MeGUI draws after the camera is done, so it does not depend on the pipeline. Please open an issue if something looks wrong.
- Not supported: phones, consoles, the web and Windows on ARM. The library is native code for desktops.

## Good to know

- MeGUI copies the finished frame to draw glass, which costs a little GPU time at high resolutions.
- The package has the designer for Windows, Linux and macOS, from the git URL only for Windows. Where it is missing, the designer opens in a window of Unity and closes while the game plays.
- `Runtime/*.g.cs` and the shaders of the shapes and backgrounds are written by `node tools~/port.mjs <cpp checkout> <csharp checkout>`.

## License

MIT
