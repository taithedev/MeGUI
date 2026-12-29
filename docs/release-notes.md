**New in 1.14.0: MeGUI Creator is MeGUI Hub now, and forms get functions.**

**Visual Studio**

- **Add > New Item > MeGUI Form** for C#, Visual Basic and C++: a form and a script beside it.
- **Functions in their own script:** F7 opens the script at the function of the selected control, and writes it if it is new.
- **A form that has code in it** no longer ends in an error. The designer offers to make it a form again.
- **Updates come by themselves** from now on. To get this version, close Visual Studio, download `MeGUI.Designer.vsix` below and double-click it once.

**Everywhere**

- **All languages have it:** C++, C#, F#, Visual Basic, PowerShell, Python, Java, JavaScript, Lua, Rust and Unity use the same 1.14 core.
- **MeGUI Hub** is the new name of the app. Your files, your account and your settings stay as they are. In CMake the program is now `megui_hub`.
- **In your game:** choose what a control does, and the Code tab writes the function for Unity or Roblox. New guides for [Unity](unity.md) and [Roblox](roblox.md).
- **316 themes** (54 before), **182 backgrounds** (150 before) and **43 soundtracks** (25 before). 18 backgrounds follow the mouse, the keys, the music or the window.
- **Masks and faded edges** on any control, 16 presets for glass and 14 for bloom.
- **Microphone:** `mg_voice` and a mark that shows who is talking.
- **New controls:** stepper, like button, swatches, compass, battery, music player, quote, code box, carousel, wheel, trend and 3D model.
- **70 ready movements** (32 before) and **25 kinds of particles** (11 before).
- **Elements of your own:** keep what you made in the toolbox.
- **Together:** undo and redo for the team, a list of all steps, and you see what everybody is working on. Invite people by the name of their account.
- **Earlier versions** of the forms in your account, up to ten each.
- **AI in one click:** the Hub finds Claude, Codex and others and connects them. Or use a key of your own.

If you run a marketplace server of your own, put the new one from `marketplace/` online: invitations by name and earlier versions of forms need it.

**New in 1.13.1: the designer in Visual Studio has everything MeGUI Creator has, and Unity has interfaces in the 3D world.**

**Visual Studio**

- **Animate tab** with the timeline, ready movements and particles, right inside Visual Studio.
- **Draw** with the mouse, right on the form.
- **Templates** at the top starts from a finished form or the gallery of 119. Ctrl+Z brings your own form back.
- **The title says which version you have.**

**Update the designer:** close Visual Studio, download `MeGUI.Designer.vsix` below and double-click it. It replaces the old one, whichever version that is. Visual Studio does not do this by itself.

**Unity, in 3D**

- **Any number of interfaces in the world**, next to the one on the screen. Each has its own form, mouse, keyboard and theme.
- **Panels with a size in meters**, flat or bent like a cockpit, that can turn to the player.
- **Windows that float in the air**, and **names over heads** with an icon and a bar.
- **On any mesh**: a monitor, a cube, your own model.
- **For VR**: a laser or a fingertip on the hand.
- **GameObject > MeGUI** has four new prefabs, and the new sample "World" shows all of it.

**C++**

- `mg_surface` runs several interfaces at once in one program, each with its own size, input and windows.

The package for C# did not change: it is in [release 1.13.0](https://github.com/taithedev/MeGUI/releases/tag/v1.13.0).

**Since 1.13.0: projects with pages, 200 presets, 19 new controls, accounts, a marketplace, AI, music, and MeGUI Pro.**

**MeGUI Creator is the app to draw forms with now.** The designer stays for Visual Studio, and both open the same files.

- **Projects with several pages.** Buttons open pages without code, the window glides to the size of the page, and everything is one file.
- **Presets:** 119 forms and 81 blocks, in a gallery with pictures.
- **19 new controls:** segments, code boxes, a password field that says how good it is, a time picker, a calendar, a button that has to be held, chat bubbles, prices, questions and answers, what happened when, running text, a countdown, QR codes, a joystick, inventory slots, health bars, radar charts, an equalizer and moving sound bars.
- **Accounts**, if you want one: your forms online, your name in the Marketplace, and Pro on every computer. No email address needed.
- **Backgrounds and themes of your own**, with sliders or code. They are kept in the form.
- **30 new backgrounds** in the groups Calm and Games, 150 in all, and **22 new themes**, 54 in all.
- **40 new sounds**, 9 sets of sounds for the controls, and **25 soundtracks** that need no files.
- **`megui_mcp`** lets Claude, ChatGPT, Gemini and GitHub Copilot work on your forms.
- **The Marketplace** in the Creator: look through forms other people shared, use one, share your own. With verified badges, picked forms, and a tab for the owner: people, codes, reports, a message to everybody, and numbers. You can also run your own.
- **`megui_embed_forms`** puts forms into your program, so there is nothing of MeGUI beside it.
- **For Visual Studio:** a C# template with ten finished programs, in the branch visual-studio-template.
- **New languages:** [F#](https://github.com/taithedev/MeGUI/tree/fsharp), [Visual Basic](https://github.com/taithedev/MeGUI/tree/visual-basic) and [PowerShell](https://github.com/taithedev/MeGUI/tree/powershell). All other languages have everything of 1.13.0 too.
- **Unity:** prefabs for a menu, HUD, bag, conversations, console, loading screen and terminal, themes as assets, a window with all forms, icons, backgrounds, sounds and music, and a sample game.
- **Roblox:** a kit with finished game screens, 200 presets, a plugin for Studio, and projects for Rojo from the Creator.
- **MeGUI Pro**, $20 a month: 5 people in one form, 62 more icons and 32 more sounds and 500 forms online. Everything else stays free.
- **Also new:** Enter can press a button, `mg_clipboard_get` and `mg_clipboard_set`, `MG_WINDOW_NO_CONTROLS`, and `page/control` in all functions for forms.

Older versions do not open projects with several pages. While you share a project, the others follow you to the page you open.

| File | For |
|---|---|
| `megui_creator` | **MeGUI Creator**, to draw and animate forms. Start here |
| `MeGUI.Designer.vsix` | The designer for Visual Studio 2022 and 2026 |
| `megui_mcp` | The server for AIs. Start it once with `--setup` |
| `megui_designer` | The designer as a program of its own |
| `MeGUI.Cpp` | NuGet package for C++ |
