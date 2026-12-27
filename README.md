# MeGUI for Visual Studio

A C# project with [MeGUI](https://github.com/taithedev/MeGUI) already in it. Open it, press F5, and change it: the window with the mouse in the designer, the rest in C#.

![The ten apps](docs/apps.png)

## Start

1. Get this branch: `git clone -b visual-studio-template https://github.com/taithedev/MeGUI.git MyApp`
2. Open **MyApp.sln** in Visual Studio 2022 or newer, with the workload ".NET desktop development". It needs .NET 8 or newer, on 64-bit Windows.
3. Press **F5**.
4. Open `MyApp/MyApp.megui` with `Tools/megui_designer.exe`, move something and save. The window that is running changes at once. To have the designer as a tab in Visual Studio, install `MeGUI.Designer.vsix` from the [releases](https://github.com/taithedev/MeGUI/releases).

| | |
|---|---|
| `MyApp/MyApp.megui` | How it looks: the pages home, people and settings |
| `MyApp/Pages/*.cs` | What each page does |
| `MyApp/MyApp.cs` | The program and what it remembers |
| `MeGUI/` | MeGUI itself. You do not have to change anything in it |
| `Tools/` | The designer, and the server that lets an AI work on your forms |
| `Apps/`, `Apps.sln` | Ten finished programs to start from |
| `Tests/` | Uses all of them with mouse and keyboard, without a window |

## Ten apps

They all work, and save what you do. Open **Apps.sln**, or copy the folder of one of them.

| App | What it does |
|---|---|
| Notes | Writes, finds and saves notes by itself |
| Tasks | Things to do, with a filter and how much is done |
| Calculator | Whole sums such as `(12.5+3)*4`, with a history |
| Music | Plays the music and places that are built into MeGUI |
| Timer | A timer that rings, and a stopwatch with laps |
| Budget | What was earned and spent, and on what |
| Passwords | Strong passwords, copied with one click |
| Converter | Length, weight, temperature, speed, volume, area, data and time |
| Board | Cards in three columns |
| Markdown | Opens, edits and saves Markdown, with a preview |

## In the window "New project"

Run this once in the folder of this branch. After that, **MeGUI App** is in Visual Studio under File, New, Project, and asks which of the apps you want to start with.

```
dotnet new install .
```

Without Visual Studio: `dotnet new megui -n Shop --app Notes`. `dotnet new uninstall` with the same folder takes it away again.

## Nothing of MeGUI beside your program

The code of MeGUI becomes part of your program, and the native library and your forms are put inside of it. After a build there is no MeGUI file in the output folder. To give your program to somebody, publish it and you get **one file**:

```
dotnet publish MyApp -c Release
```

The computer it runs on needs the .NET runtime. Add `--self-contained` for a larger file that needs nothing.

Windows can only load a native library from a file. So when it starts for the first time, the program writes it to a folder in the user's `AppData\Local\Temp`, and checks before each start that nobody changed it.

## In a project you already have

Copy the folder `MeGUI` beside it and add one line to the `.csproj`:

```xml
<Import Project="..\MeGUI\MeGUI.targets" />
```

Every `.megui` file in the project is then part of the program.

## How the code works

```csharp
using MeGUI;

new Hello().Run();

class Hello() : FormApp("Hello.megui")
{
    int _clicks;
    protected override void Fill() => Form.Set("count", $"{_clicks} clicks"); // puts data into the form
    protected override void Frame()                                          // asks what the user did
    {
        if (Form.Event("click")) { _clicks++; Fill(); }
    }
}
```

- `Form.Text("name")`, `Form.Number("volume")` and `Form.On("sounds")` read a control, `Form.Set` changes it.
- `Form.Items("list", lines)` fills lists, drop-downs, tables and charts. In a table, `|` is between the cells and the first line is the header. `Form.Line(text)` makes any text safe for that.
- A control of a page is called `page/control`. `Form.Go("settings")` shows a page. Buttons with *When it is clicked* in the designer do that by themselves.
- *Enter presses* in the designer connects a text box with a button.
- **New** in the designer has 119 finished forms, and **Blocks** has 81 parts of them. To animate a form, open it in MeGUI Creator from the same releases, which uses the same files.
- You can also write controls in code: `Ui.Segmented`, `Ui.Pin`, `Ui.Password`, `Ui.Calendar`, `Ui.Hold`, `Ui.Price`, `Ui.Qr`, `Ui.Slots` and all others are in `MeGUI/Ui.cs`.
- `Store.Load<T>("MyApp")` and `Store.Save("MyApp", data)` keep your data in the user's own folder.

## Let an AI change your forms

`Tools/megui_mcp.exe` is an MCP server. It can only read and write `.megui` files in this folder.

- **Claude Code**: `.mcp.json` is already here.
- **Copilot in Visual Studio Code**: `.vscode/mcp.json` is already here.
- **Copilot in Visual Studio, ChatGPT (Codex), Gemini and Claude for the desktop**: run `Tools\megui_mcp.exe --setup`. It prints what each of them needs.

## License

MIT, see [LICENSE](LICENSE).
