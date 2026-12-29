# Unity: from a drawing to a game that reacts

A form shows buttons and sliders. This page makes them do something. You need Unity 2021.3 or newer, and about ten minutes for parts 1 to 4.

| I want | Go to |
|---|---|
| A button that does something, without writing code | [Part 3](#3-say-what-a-control-does) |
| My own script for a button | [Part 4](#4-write-your-own-function) |
| Health, coins and names on the screen | [Part 5](#5-show-something-from-the-game) |
| A whole example | [Part 6](#6-examples-to-copy) |
| It does not work | [Part 8](#8-when-nothing-happens) |

## 1. Get MeGUI into Unity

**Window > Package Manager > + > Install package from git URL**, and enter:

```
https://github.com/taithedev/MeGUI.git#unity
```

## 2. Put a form into the scene

1. Draw it in MeGUI Hub and save it into the `Assets` folder of your project, for example `Assets/Menu.megui`.
2. Select it in Unity and press **Create its scripts and put it into the scene**. You get an object with two scripts: one shows the form, the other says what its controls do. The second one derives from `MeGUIFunctions`, and this is where your functions go.
3. Press Play. You see it, but nothing happens yet.

Every control has a **name**, such as `play` or `volume`. You see it in the Hub, in the list of controls. A script finds the control by this name, so give good ones: `play`, not `button3`.

## 3. Say what a control does

In the Hub, select a control in the **Design** tab and look for **In your game**. Choose what it is for, then open the **Code** tab and choose **Unity (C#)**. The function is written for you.

| In your game | For | What you type | What the function does |
|---|---|---|---|
| Call a function of yours | all | `Door.Open` | Runs `Open` in any script on the object `Door` |
| Load a scene | buttons | `Level 1` | `SceneManager.LoadScene`. The scene has to be in the Scene List of the build |
| Start the scene again | buttons | | Loads the scene that is open |
| Quit the game | buttons | | `Application.Quit`. It does nothing in the editor |
| Pause the game | buttons, switches | | Sets `Time.timeScale` to 0 and back |
| Show or hide something | buttons, switches | `Shop` | Turns the object with this name on or off |
| Play a sound | buttons | `Door sound` | Plays the Audio Source of this object |
| Set the volume | sliders | | `AudioListener.volume` |
| Sound on or off | buttons, switches | | `AudioListener.pause` |
| Full screen | buttons, switches | | `Screen.fullScreen` |
| Set the graphics quality | choices | | `QualitySettings.SetQualityLevel` |
| Remember it | all | | Writes the value into `PlayerPrefs`, under the name of the control |

Copy the functions you need, each with its line `[UIEvent("...")]`, into the second script from part 2. If a function for the same control is there already, replace it.

The code in the Hub is a whole script. You can also use it as it is, without part 2: save it under the name of its class, put it on an empty object, and drag the form onto **File**.

> You need version 1.14 of the Unity package. In older ones, forms with controls that are new in 1.14 do not open.

## 4. Write your own function

A script for a form looks like this:

```csharp
using MeGUI;
using UnityEngine;

public class Menu : MeGUIFunctions
{
    [UIEvent("play")]
    void PlayClicked()
    {
        Debug.Log("Go!");
    }

    [UIEvent("volume")]
    void VolumeChanged(float value)
    {
        AudioListener.volume = value / 100;
    }
}
```

- `MeGUIFunctions` finds the form by itself: on this object, on one above it, or the only one in the scene. With several forms, drag the right one onto **View** in the Inspector.
- `[UIEvent("play")]` says which control the function belongs to. The name of the function does not matter.
- What the function gets depends on the control:

| Control | The function gets |
|---|---|
| Button | nothing: `void Clicked()` |
| Switch, checkbox | `bool on` |
| Slider, number, knob | `float value` |
| Combo, segments, tabs | `int index`, counted from 0 |
| Text box | `string text` |
| Color | `Color color` |
| Date | `int year, int month, int day` |

A form can have many of these scripts, on any objects. A shop and a settings page do not need to know each other.

**Pages.** When a form has pages, a control is called `page/control`, and a function can run when a page opens:

```csharp
[UIEvent("menu/start")]
void Start_() => Form.Go("levels");

[UIPage("settings")]
void SettingsOpened() => Form.Set("settings/volume", AudioListener.volume * 100);
```

`Form.Back()` goes back, and `Form.Page` is the page that is open.

## 5. Show something from the game

`Form` reads and changes the controls, from any function of the script:

| You write | It does |
|---|---|
| `Form.Set("health", 40)` | Sets a bar, a slider or a number |
| `Form.Set("name", "Ada")` | Sets a text box |
| `Form.Set("music", true)` | Turns a switch on |
| `Form.Number("health")`, `Form.Text("name")`, `Form.On("music")` | Read them |
| `Form.SetProperty("coins", "text", "250")` | Changes the text of a label or a button |
| `Form.Enable("buy", false)` | Makes a control gray |
| `Form.Visible("warning", true)` | Shows or hides a control |
| `Form.Play("intro")` | Plays an animation from the Animate tab |

Only change something when it changed in the game, not in every `Update`. It is less work and easier to read.

## 6. Examples to copy

### A door

The object `Door` gets this script. It knows nothing about the interface:

```csharp
using UnityEngine;

public class Door : MonoBehaviour
{
    public Vector3 openBy = new Vector3(0, 3, 0);
    Vector3 closed;
    bool open;

    void Awake() => closed = transform.position;
    void Open() => open = !open;
    void Update() => transform.position = Vector3.MoveTowards(transform.position, open ? closed + openBy : closed, 4 * Time.deltaTime);
}
```

In the Hub, choose **Call a function of yours** for the button, and type `Door.Open`. That is all.

### A health bar

```csharp
using MeGUI;
using UnityEngine;

public class Health : MeGUIFunctions
{
    public float most = 100;
    float now;

    void Start()
    {
        now = most;
        Show();
    }

    public void Hurt(float amount)
    {
        now = Mathf.Max(0, now - amount);
        Show();
    }

    void Show()
    {
        Form.Set("health", now / most * 100);
        Form.Visible("game_over", now <= 0);
    }
}
```

An enemy calls it: `FindObjectOfType<Health>().Hurt(10);`

### A shop

```csharp
using MeGUI;
using UnityEngine;

public class Shop : MeGUIFunctions
{
    public int coins = 100;

    void Start() => Show();

    [UIEvent("buy_sword")]
    void BuySword() => Buy(60);

    [UIEvent("buy_potion")]
    void BuyPotion() => Buy(15);

    void Buy(int price)
    {
        if (coins < price) return;
        coins -= price;
        Show();
    }

    void Show()
    {
        Form.SetProperty("coins", "text", coins + " coins");
        Form.Enable("buy_sword", coins >= 60);
        Form.Enable("buy_potion", coins >= 15);
    }
}
```

In a game with several players, the server has to check the price again. Whatever runs on a player's computer can be changed there.

### Settings that stay

```csharp
using MeGUI;
using UnityEngine;

public class Settings : MeGUIFunctions
{
    void Start()
    {
        float volume = PlayerPrefs.GetFloat("volume", 80);
        Form.Set("volume", volume);
        AudioListener.volume = volume / 100;
        Form.Set("fullscreen", Screen.fullScreen);
    }

    [UIEvent("volume")]
    void VolumeChanged(float value)
    {
        AudioListener.volume = value / 100;
        PlayerPrefs.SetFloat("volume", value);
    }

    [UIEvent("fullscreen")]
    void FullscreenChanged(bool on) => Screen.fullScreen = on;
}
```

### Pause with Escape

```csharp
using MeGUI;
using UnityEngine;

public class Pause : MeGUIFunctions
{
    public GameObject menu; // the object that shows the pause menu

    void Update()
    {
        if (Input.GetKeyDown(KeyCode.Escape)) Set(!menu.activeSelf);
    }

    [UIEvent("resume")]
    void Resume() => Set(false);

    void Set(bool paused)
    {
        menu.SetActive(paused);
        Time.timeScale = paused ? 0 : 1;
    }
}
```

Put this script on an object that stays on, not on the menu: a script on an object that is off does not see the key. Drag the menu onto **Menu** and onto **View**. `Input.GetKeyDown` needs the old input or **Both** in the Player settings.

## 7. In the world instead of on the screen

**GameObject > MeGUI > 3D panel** puts a panel into the scene, and there is a curved one, a floating window and a name tag. Drag your form onto **File**. Scripts work in the same way as on the screen.

For VR, put **MeGUI > Pointer** on each hand.

## 8. When nothing happens

| What you see | What it is |
|---|---|
| "waits for ..., but the form has no such control" in the Console | The name in `[UIEvent("...")]` is not the one in the form. Upper and lower case count, and with pages it is `page/control` |
| "found no form" in the Console | Drag the object with the form onto **View** of your script |
| The function never runs | The script has to be on an object that is on, and the class has to derive from `MeGUIFunctions`, not from `MonoBehaviour` |
| "SendMessage ... has no receiver" | The object has no script with a function of that name |
| The scene does not load | Add it to the Scene List in the build settings |
| Quit does nothing | It only works in the finished game |
| Everything stands still after a new scene | `Time.timeScale` is still 0. Set it to 1 before you load |
