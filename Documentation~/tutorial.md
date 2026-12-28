# Tutorial: from nothing to a game menu

This takes about 20 minutes. The same steps are inside Unity in **Window > MeGUI Guide**, with buttons that do most of them for you.

## 1. Make a form

A form is a window with buttons, switches and so on. It is one file in your project, ending in `.megui`.

In the Project window, right-click a folder and choose **Create > MeGUI > Form with scripts**. Call it `Counter`. You get:

- `Counter.megui`, the form,
- two scripts: one shows the form, one says what its controls do,
- an object in the open scene with both on it.

MeGUI Creator opens as well.

## 2. Change how it looks

- Drag a control from the left onto the form. Add a label, a button and a switch.
- Click one to change its text, icon, colors and effects on the right. Give them the names `count`, `add` and `fast`: your scripts use these.
- Click the form itself, beside the controls, to choose a theme and a background.

Save with **Ctrl+S**. Unity takes it over at once, also while the game runs.

## 3. Make it do something

Select the button and press **Its function**. Your code editor opens at the function. Make it count:

```csharp
int _count;

[UIEvent("add")]
void AddClicked()
{
    _count += Form.On("fast") ? 10 : 1;
    Form.Set("count", _count.ToString());
}
```

Press Play and click the button.

## 4. More than one page

Choose **Create > MeGUI > Form with pages**. This form has a menu and settings. In MeGUI Creator you add pages under **Pages**, and choose for a button which page it opens under **When it is clicked**. That needs no code.

In a script, a control of a page is called `page/control`, and a function can run when a page opens:

```csharp
[UIEvent("menu/play")]
void Play() => Debug.Log("Go!");

[UIPage("settings")]
void SettingsOpened() => Form.Set("settings/volume", AudioListener.volume * 100);

[UIEvent("settings/volume")]
void Volume(float value) => AudioListener.volume = value / 100;
```

`Form.Go("settings")` opens a page, `Form.Back()` goes back, and `Form.Page` is the one that is open.

## 5. A whole game menu

The short way: **GameObject > MeGUI > Main menu**, and press Play. Title, music and the scene it loads are in the Inspector.

To change the code too, take the sample instead:

Import the sample **Game menu** in **Window > Package Manager > MeGUI > Samples**. Put `GameMenu` on an object, drag `Game menu.megui` onto **File**, and press Play.

It has a main menu, a pause menu with Escape, and settings for sound, music, mouse, quality, resolution, full screen and V-Sync. They work, and stay after the game was closed. Load your scene in the function `Play`, and use `GameMenu.Open` and `GameMenu.MouseSpeed` in your camera script:

```csharp
void Update()
{
    if (GameMenu.Open) return;
    transform.Rotate(0, Input.GetAxis("Mouse X") * GameMenu.MouseSpeed, 0);
}
```

Next: the [guide](guide.md) has short answers for single questions.
