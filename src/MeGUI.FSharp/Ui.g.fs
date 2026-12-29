// Made by tools/generate.ps1. Do not change it by hand.
namespace MeGUI

open System

/// The functions of MeGUI for F#. A control takes the value it shows and returns the new one. The type Ui has the same as C# sees it.
[<AbstractClass; Sealed>]
type ui =
    /// Opens a window and draws what is in the braces until it is closed: ui.run("Hello", 460, 380) { ... }
    static member run(title: string, width: int, height: int, ?flags: AppFlags) =
        Part<unit>(fun body -> Ui.Run(title, width, height, Action body, defaultArg flags AppFlags.Borderless))
    /// Opens the window of a form and runs what is in the braces for each frame.
    static member run(form: Form, ?flags: AppFlags) =
        Part<unit>(fun body -> form.Run(Action body, defaultArg flags AppFlags.Borderless))
    /// A choice from the names of an enum.
    static member combo<'T when 'T: struct and 'T :> Enum and 'T: (new: unit -> 'T)>(label: string, current: 'T) : 'T =
        let mutable v = current
        Ui.Combo<'T>(label, &v) |> ignore
        v
    /// An entry of the sidebar. The value of an enum says which page is open.
    static member nav<'T when 'T: struct and 'T :> Enum and 'T: (new: unit -> 'T)>(label: string, icon: string, current: 'T, value: 'T) : 'T =
        let mutable v = current
        Ui.Nav<'T>(label, icon, &v, value) |> ignore
        v
    static member accent(rgba: uint32, ?gradientEnd: uint32) : unit = Ui.Accent(rgba, (defaultArg gradientEnd 0u))
    /// What happened, one below the other: "Title | detail | time". current is the one that is going on, -1 for none.
    static member activity(id: string, current: int, items: seq<string>) : unit = Ui.Activity(id, current, Seq.toArray items)
    /// Keeps the current look as a theme with this name.
    static member addTheme(name: string) : bool = Ui.AddTheme(name)
    /// A message on the page.
    static member alert(title: string, ?text: string, ?level: Level) : unit = Ui.Alert(title, (defaultArg text ""), (defaultArg level Level.Info))
    /// A message with a button that closes it. True when it was closed now.
    static member alert(title: string, text: string, level: Level, ``open``: bool) =
        let mutable ``open`` = ``open``
        Ui.Alert(title, text, level, &``open``) |> ignore
        ``open``
    /// Follows the target smoothly. Call it every frame with the same id.
    static member animate(id: string, target: float32, ?seconds: float32, ?ease: Ease) : float32 = Ui.Animate(id, target, (defaultArg seconds 0.25f), (defaultArg ease Ease.Out))
    static member animateColor(id: string, target: uint32, ?seconds: float32, ?ease: Ease) : uint32 = Ui.AnimateColor(id, target, (defaultArg seconds 0.25f), (defaultArg ease Ease.Out))
    static member animations(enabled: bool) : unit = Ui.Animations(enabled)
    /// A round picture with the first letters. Size 0 is the usual one. True when clicked.
    static member avatar(name: string, ?size: float32, ?presence: Presence) : bool = Ui.Avatar(name, (defaultArg size 0f), (defaultArg presence Presence.Nothing))
    /// Several that overlap, the rest as +3. 0 shows all. Returns the one that was clicked, or -1.
    static member avatars(id: string, names: seq<string>, ?size: float32, ?most: int) : int = Ui.Avatars(id, Seq.toArray names, (defaultArg size 0f), (defaultArg most 0))
    /// Equal min and max fit the data. An empty format is automatic.
    static member axisX(label: string, ?min: float32, ?max: float32, ?format: string) : unit = Ui.AxisX(label, (defaultArg min 0f), (defaultArg max 0f), (defaultArg format ""))
    static member axisY(label: string, ?min: float32, ?max: float32, ?format: string) : unit = Ui.AxisY(label, (defaultArg min 0f), (defaultArg max 0f), (defaultArg format ""))
    /// none, aurora, silk, eclipse, waves, grid, nebula, stars, particles, fireflies, snow, rain, confetti, lights, or a registered name.
    static member background(effect: string) : unit = Ui.Background(effect)
    /// Classic, Space, Nature, Pattern, Tech, Soft, World, Energy or Abstract. Empty when it is not built in.
    static member backgroundGroup(name: string) : string = Ui.BackgroundGroup(name)
    /// What backgrounds that react to music hear, 0 to 1. Below 0 they listen by themselves.
    static member backgroundMusic(level: float32) : unit = Ui.BackgroundMusic(level)
    /// A field that opens a gallery with moving pictures of all of them.
    static member backgroundPicker(label: string, name: string) =
        let mutable name = name
        Ui.BackgroundPicker(label, &name) |> ignore
        name
    /// The names of all backgrounds that are built in.
    static member backgrounds = Ui.Backgrounds
    static member badge(label: string, value: string, ?level: Level) : unit = Ui.Badge(label, value, (defaultArg level Level.Info))
    static member battery(label: string, percent: float32, ?charging: bool) : unit = Ui.Battery(label, percent, (defaultArg charging false))
    /// Makes accent colors and effects glow. Strength 0 is off and 1 is strong.
    static member bloom(strength: float32, ?radius: float32) : unit = Ui.Bloom(strength, (defaultArg radius 0.6f))
    /// How bright things bleed: "soft", "dreamy", "neon" ... see BloomPresets.
    static member bloomPreset(name: string) : bool = Ui.BloomPreset(name)
    static member bloomPresets = Ui.BloomPresets
    static member brand(title: string, ?subtitle: string, ?icon: string) : unit = Ui.Brand(title, (defaultArg subtitle ""), (defaultArg icon ""))
    /// The way to this page. Returns the one that was clicked, or -1.
    static member breadcrumbs(id: string, items: seq<string>) : int = Ui.Breadcrumbs(id, Seq.toArray items)
    /// A message in a chat.
    static member bubble(text: string, mine: bool, ?name: string, ?time: string) : unit = Ui.Bubble(text, mine, (defaultArg name ""), (defaultArg time ""))
    /// Plays confetti, sparks or ring once, at the mouse.
    static member burst(kind: string) : unit = Ui.Burst(kind)
    static member burst(kind: string, x: float32, y: float32) : unit = Ui.Burst(kind, x, y)
    static member button(label: string, ?style: ButtonStyle, ?icon: string) : bool = Ui.Button(label, (defaultArg style ButtonStyle.Default), (defaultArg icon ""))
    /// Like a date, but the month is always open.
    static member calendar(label: string, year: int, month: int, day: int) =
        let mutable year = year
        let mutable month = month
        let mutable day = day
        Ui.Calendar(label, &year, &month, &day) |> ignore
        (year, month, day)
    static member canRedo = Ui.CanRedo
    static member canUndo = Ui.CanUndo
    /// An endless area people pan and zoom. Any control works inside, see CanvasItem. Height 0 fills the space left.
    static member canvas(id: string, height: float32, view: CanvasView) =
        Part<_>(fun body ->
            let mutable view = view
            Ui.Canvas(id, height, &view, Action body)
            view)
    /// Places what follows on the canvas.
    static member canvasItem(x: float32, y: float32, width: float32) : unit = Ui.CanvasItem(x, y, width)
    static member canvasMouse() : System.Numerics.Vector2 = Ui.CanvasMouse()
    /// Turns a canvas position into one for the Native.mg_draw_ functions.
    static member canvasPoint(x: float32, y: float32) : System.Numerics.Vector2 = Ui.CanvasPoint(x, y)
    static member card(title: string, ?icon: string) =
        Part<unit>(fun body ->
            let part = Ui.Card(title, (defaultArg icon ""))
            try (if part.Open then body ()) finally part.Dispose())
    /// A card with a switch in its header. Its controls dim while it is off.
    static member card(title: string, icon: string, enabled: bool) =
        Part<_>(fun body ->
            let mutable enabled = enabled
            let part = Ui.Card(title, icon, &enabled)
            try (if part.Open then body ()) finally part.Dispose()
            enabled)
    /// Cards to swipe through, each "icon | title | text".
    static member carousel(label: string, cards: seq<string>, index: int, ?height: float32) =
        let mutable index = index
        Ui.Carousel(label, Seq.toArray cards, &index, (defaultArg height 0f)) |> ignore
        index
    static member cell(text: string) : unit = Ui.Cell(text)
    static member cell(text: string, level: Level) : unit = Ui.Cell(text, level)
    /// A table cell with a control in it. Check Open before adding the control.
    static member cellControl() =
        Part<unit>(fun body ->
            let part = Ui.CellControl()
            try (if part.Open then body ()) finally part.Dispose())
    /// Axes, a legend and a tooltip around the series that follow. Drag to pan, wheel to zoom (with Ctrl on pages that scroll), double-click to fit.
    static member chart(id: string, ?height: float32, ?flags: ChartFlags) =
        Part<unit>(fun body ->
            let part = Ui.Chart(id, (defaultArg height 220f), (defaultArg flags ChartFlags.None))
            try (if part.Open then body ()) finally part.Dispose())
    static member checkbox(label: string, value: bool) =
        let mutable value = value
        Ui.Checkbox(label, &value) |> ignore
        value
    /// Small switches that wrap, up to 32. One bit of the mask for each.
    static member chips(label: string, mask: uint32, items: seq<string>) =
        let mutable mask = mask
        Ui.Chips(label, &mask, Seq.toArray items) |> ignore
        mask
    static member clip(label: string, start: float32, ``end``: float32, ?rgba: uint32) =
        let mutable start = start
        let mutable ``end`` = ``end``
        Ui.Clip(label, &start, &``end``, (defaultArg rgba 0u)) |> ignore
        (start, ``end``)
    /// The text in the clipboard.
    static member clipboard with get () = Ui.Clipboard and set (v: string) = Ui.Clipboard <- v
    /// A time, with hours from 0 to 23.
    static member clock(label: string, hour: int, minute: int) =
        let mutable hour = hour
        let mutable minute = minute
        Ui.Clock(label, &hour, &minute) |> ignore
        (hour, minute)
    /// Closes the popup or modal this is called in.
    static member closePopup() : unit = Ui.ClosePopup()
    /// Colored code with a button that copies it. True when it was copied.
    static member codeBox(label: string, code: string) : bool = Ui.CodeBox(label, code)
    /// Red, green, blue and alpha from 0 to 1.
    static member color(label: string, rgba: System.Numerics.Vector4) =
        let mutable rgba = rgba
        Ui.Color(label, &rgba) |> ignore
        rgba
    static member columns(count: int) =
        Part<unit>(fun body ->
            let part = Ui.Columns(count)
            try (if part.Open then body ()) finally part.Dispose())
    static member combo(label: string, current: int, items: seq<string>) =
        let mutable current = current
        Ui.Combo(label, &current, Seq.toArray items) |> ignore
        current
    /// True when it was chosen: run it.
    static member command(label: string, ?icon: string, ?shortcut: string) : bool = Ui.Command(label, (defaultArg icon ""), (defaultArg shortcut ""))
    /// A direction: 0 is north, 90 is east. With Shift in steps of 15.
    static member compass(label: string, degrees: float32, ?size: float32) =
        let mutable degrees = degrees
        Ui.Compass(label, &degrees, (defaultArg size 0f)) |> ignore
        degrees
    /// The scrolling page area.
    static member content() =
        Part<unit>(fun body ->
            let part = Ui.Content()
            try (if part.Open then body ()) finally part.Dispose())
    /// A right-click menu for the previous item.
    static member contextMenu(id: string, ?width: float32) =
        Part<unit>(fun body ->
            let part = Ui.ContextMenu(id, (defaultArg width 190f))
            try (if part.Open then body ()) finally part.Dispose())
    /// The radii of the next window, card, button or shape.
    static member corners(topLeft: float32, topRight: float32, bottomRight: float32, bottomLeft: float32) : unit = Ui.Corners(topLeft, topRight, bottomRight, bottomLeft)
    /// Days, hours, minutes and seconds that are left.
    static member countdown(label: string, seconds: float32) : unit = Ui.Countdown(label, seconds)
    /// Samples from -1 to 1. With 2 channels: left, right, left, right.
    static member createSound(name: string, samples: float32[], ?channels: int, ?rate: int) : bool = Ui.CreateSound(name, ReadOnlySpan(samples), (defaultArg channels 1), (defaultArg rate 48000))
    static member createTexture(rgba: byte[], width: int, height: int) : uint32 = Ui.CreateTexture(ReadOnlySpan(rgba), width, height)
    /// A tone that slides from one pitch to another and fades away.
    static member createTone(name: string, wave: Wave, fromHz: float32, toHz: float32, seconds: float32, ?volume: float32) : bool = Ui.CreateTone(name, wave, fromHz, toHz, seconds, (defaultArg volume 1f))
    /// Points from 0 to 1, sorted by X. Double-click adds one, right-click removes one.
    static member curve(label: string, points: ResizeArray<System.Numerics.Vector2>, ?height: float32) : bool = Ui.Curve(label, points, (defaultArg height 150f))
    static member curveAt(points: ResizeArray<System.Numerics.Vector2>, x: float32) : float32 = Ui.CurveAt(points, x)
    static member date(label: string, value: Day) =
        let mutable value = value
        Ui.Date(label, &value) |> ignore
        value
    /// Small text under the next toggle, checkbox or slider.
    static member describe(text: string) : unit = Ui.Describe(text)
    static member destroyTexture(texture: uint32) : unit = Ui.DestroyTexture(texture)
    static member disabled(?disabled: bool) =
        Part<unit>(fun body ->
            let part = Ui.Disabled((defaultArg disabled true))
            try (if part.Open then body ()) finally part.Dispose())
    /// An area with panels that people drag to rearrange. Height 0 fills the space left.
    static member dock(id: string, ?height: float32) =
        Part<unit>(fun body ->
            let part = Ui.Dock(id, (defaultArg height 0f))
            try (if part.Open then body ()) finally part.Dispose())
    /// Check Open before drawing. Side and size only matter the first time.
    static member dockPanel(title: string, ?icon: string, ?side: DockSide, ?size: float32) =
        Part<unit>(fun body ->
            let part = Ui.DockPanel(title, (defaultArg icon ""), (defaultArg side DockSide.Center), (defaultArg size 0f))
            try (if part.Open then body ()) finally part.Dispose())
    /// A panel with a close button.
    static member dockPanel(title: string, icon: string, ``open``: bool, ?side: DockSide, ?size: float32) =
        Part<_>(fun body ->
            let mutable ``open`` = ``open``
            let part = Ui.DockPanel(title, icon, &``open``, (defaultArg side DockSide.Center), (defaultArg size 0f))
            try (if part.Open then body ()) finally part.Dispose()
            ``open``)
    /// Goes back to the starting layout.
    static member dockReset(dock: string) : unit = Ui.DockReset(dock)
    /// Brings a panel's tab to the front.
    static member dockShow(dock: string, panel: string) : unit = Ui.DockShow(dock, panel)
    static member donut(id: string, height: float32, parts: seq<string * float32>) : unit = Ui.Donut(id, height, [| for (a, b) in parts -> struct (a, b) |])
    /// Lets people drag the previous item. True while they do.
    static member dragSource(``type``: string, payload: int, label: string) : bool = Ui.DragSource(``type``, payload, label)
    static member drawCalls = Ui.DrawCalls
    static member drawGlass(x: float32, y: float32, width: float32, height: float32, radius: float32, tint: uint32) : unit = Ui.DrawGlass(x, y, width, height, radius, tint)
    /// Two shapes (x, y, width, height) that flow together like drops when they are closer than blend.
    static member drawGlassPair(a: System.Numerics.Vector4, b: System.Numerics.Vector4, radius: float32, blend: float32, tint: uint32) : unit = Ui.DrawGlassPair(a, b, radius, blend, tint)
    static member drawRim(x: float32, y: float32, width: float32, height: float32, radius: float32, strength: float32) : unit = Ui.DrawRim(x, y, width, height, radius, strength)
    /// Lets the previous item accept a drag of this type. True when something was dropped.
    static member dropTarget(``type``: string) =
        let mutable payload = Unchecked.defaultof<int>
        let found = Ui.DropTarget(``type``, &payload)
        struct (found, payload)
    static member eased(ease: Ease, t: float32) : float32 = Ui.Eased(ease, t)
    /// On the previous item or card: glow, edge, shine, pulse or ripple.
    static member effect(effect: string, ?strength: float32) : unit = Ui.Effect(effect, (defaultArg strength 1f))
    /// For a page or list with nothing in it. Height 0 is automatic.
    static member empty(icon: string, title: string, ?text: string, ?height: float32) : unit = Ui.Empty(icon, title, (defaultArg text ""), (defaultArg height 0f))
    /// What follows enters like this when it first appears, or appears again.
    static member enter(id: string, motion: Motion, ?seconds: float32, ?delay: float32) =
        Part<unit>(fun body ->
            let part = Ui.Enter(id, motion, (defaultArg seconds 0.35f), (defaultArg delay 0f))
            try (if part.Open then body ()) finally part.Dispose())
    /// Vertical sliders side by side. A double click goes to the middle.
    static member equalizer(label: string, values: float32[], names: seq<string>, ?min: float32, ?max: float32, ?height: float32) : bool = Ui.Equalizer(label, values, Seq.toArray names, (defaultArg min -12f), (defaultArg max 12f), (defaultArg height 0f))
    /// Hands the sound to your own engine instead of the system's output. Then call SoundMix from its audio thread.
    static member externalSound(enabled: bool) : unit = Ui.ExternalSound(enabled)
    /// Questions that open. open is which one, -1 for none.
    static member faq(label: string, questions: seq<string>, answers: seq<string>, ``open``: int) =
        let mutable ``open`` = ``open``
        Ui.Faq(label, Seq.toArray questions, Seq.toArray answers, &``open``) |> ignore
        ``open``
    /// Hides controls whose label does not contain the text. Empty turns it off.
    static member filter(text: string) : unit = Ui.Filter(text)
    /// A line that opens and closes what follows: using (var more = Ui.Fold("More", ref open)) if (more.Open) { ... }
    static member fold(label: string, ``open``: bool, ?icon: string) =
        Part<_>(fun body ->
            let mutable ``open`` = ``open``
            let part = Ui.Fold(label, &``open``, (defaultArg icon ""))
            try (if part.Open then body ()) finally part.Dispose()
            ``open``)
    static member font(regularPath: string, ?boldPath: string) : bool = Ui.Font(regularPath, (defaultArg boldPath ""))
    static member fontFallback(path: string) : bool = Ui.FontFallback(path)
    static member footer(left: string, ?right: string) : unit = Ui.Footer(left, (defaultArg right ""))
    static member fps = Ui.Fps
    static member gauge(label: string, value: string, fraction: float32) : unit = Ui.Gauge(label, value, fraction)
    /// A sheet of liquid glass. With a height, its controls stand in one line, like a toolbar.
    static member glass(id: string, ?height: float32) =
        Part<unit>(fun body ->
            let part = Ui.Glass(id, (defaultArg height 0f))
            try (if part.Open then body ()) finally part.Dispose())
    /// What glass looks like: "clear", "frosted", "crystal" ... see GlassPresets.
    static member glassPreset(name: string) : bool = Ui.GlassPreset(name)
    static member glassPresets = Ui.GlassPresets
    /// Moves, scales and fades what follows. Clicks still use the unmoved place.
    static member group(x: float32, y: float32, ?scale: float32, ?opacity: float32) =
        Part<unit>(fun body ->
            let part = Ui.Group(x, y, (defaultArg scale 1f), (defaultArg opacity 1f))
            try (if part.Open then body ()) finally part.Dispose())
    static member header() =
        Part<unit>(fun body ->
            let part = Ui.Header()
            try (if part.Open then body ()) finally part.Dispose())
    /// Aligns what follows in the header to the right.
    static member headerRight() : unit = Ui.HeaderRight()
    static member heading(text: string) : unit = Ui.Heading(text)
    /// A bar that shows what was lost, and beats when little is left.
    static member health(label: string, value: float32, ?most: float32, ?icon: string, ?style: HealthStyle) : unit = Ui.Health(label, value, (defaultArg most 100f), (defaultArg icon "heart"), (defaultArg style HealthStyle.Auto))
    static member heatmap(id: string, values: float32[], columns: int, ?height: float32, ?min: float32, ?max: float32) : unit = Ui.Heatmap(id, ReadOnlySpan(values), columns, (defaultArg height 0f), (defaultArg min 0f), (defaultArg max 0f))
    /// A button that has to be held, for what cannot be undone. True when it was held long enough.
    static member hold(label: string, ?icon: string, ?seconds: float32, ?accent: bool) : bool = Ui.Hold(label, (defaultArg icon ""), (defaultArg seconds 1f), (defaultArg accent false))
    static member iconButton(id: string, icon: string, ?tooltip: string) : bool = Ui.IconButton(id, icon, (defaultArg tooltip ""))
    /// A field that opens all icons, with a search.
    static member iconPicker(label: string, icon: string) =
        let mutable icon = icon
        Ui.IconPicker(label, &icon) |> ignore
        icon
    static member icons = Ui.Icons
    static member id(id: string) =
        Part<unit>(fun body ->
            let part = Ui.Id(id)
            try (if part.Open then body ()) finally part.Dispose())
    static member image(texture: uint32, width: float32, height: float32) : unit = Ui.Image(texture, width, height)
    static member input(label: string, text: string, ?hint: string, ?flags: TextFlags) =
        let mutable text = text
        Ui.Input(label, &text, (defaultArg hint ""), (defaultArg flags TextFlags.None)) |> ignore
        text
    /// A text field that offers matching items while people type.
    static member inputSuggest(label: string, text: string, hint: string, items: seq<string>) =
        let mutable text = text
        Ui.InputSuggest(label, &text, hint, Seq.toArray items) |> ignore
        text
    /// A window with speed, shapes and a picker for controls. Call it outside other windows.
    static member inspector(``open``: bool) =
        let mutable ``open`` = ``open``
        Ui.Inspector(&``open``)
        ``open``
    static member isPlaying(?number: int) : bool = Ui.IsPlaying((defaultArg number 0))
    /// Reserves space for a widget you draw yourself with the Native.mg_draw_ functions.
    static member item(id: string, width: float32, height: float32) =
        let mutable rect = Unchecked.defaultof<System.Numerics.Vector4>
        let found = Ui.Item(id, width, height, &rect)
        struct (found, rect)
    static member itemHovered = Ui.ItemHovered
    /// From -1 to 1, up is 1. It goes back to 0 when it is let go.
    static member joystick(label: string, at: System.Numerics.Vector2, ?size: float32) =
        let mutable at = at
        Ui.Joystick(label, &at, (defaultArg size 0f)) |> ignore
        at
    /// A key code, or -(button + 1) for a mouse button. 0 is none.
    static member keybind(label: string, key: int) =
        let mutable key = key
        Ui.Keybind(label, &key) |> ignore
        key
    /// "Ctrl+K" drawn as keys, with a label.
    static member keyCaps(keys: string, ?label: string) : unit = Ui.KeyCaps(keys, (defaultArg label ""))
    static member keyframes(keys: System.Numerics.Vector2[], time: float32, ?ease: Ease) : float32 = Ui.Keyframes(ReadOnlySpan(keys), time, (defaultArg ease Ease.InOut))
    static member keyName(key: int) : string = Ui.KeyName(key)
    static member knob(label: string, value: float32, min: float32, max: float32, ?format: string) =
        let mutable value = value
        Ui.Knob(label, &value, min, max, (defaultArg format "%.2f")) |> ignore
        value
    static member leaf(label: string, icon: string, selected: int, value: int) =
        let mutable selected = selected
        Ui.Leaf(label, icon, &selected, value) |> ignore
        selected
    /// Moving bars for what MeGUI plays right now.
    static member levels(label: string, ?height: float32, ?style: LevelsStyle) : unit = Ui.Levels(label, (defaultArg height 0f), (defaultArg style LevelsStyle.Bars))
    /// Moving bars for levels of your own, from 0 to 1.
    static member levels(label: string, levels: float32[], ?height: float32, ?style: LevelsStyle) : unit = Ui.Levels(label, ReadOnlySpan(levels), (defaultArg height 0f), (defaultArg style LevelsStyle.Bars))
    /// A heart that pops. A count below 0 shows no number.
    static member like(label: string, on: bool, ?count: int, ?icon: string) =
        let mutable on = on
        Ui.Like(label, &on, (defaultArg count -1), (defaultArg icon "heart")) |> ignore
        on
    /// Calls only for the rows on screen, so a million cost the same as twenty.
    static member list(id: string, height: float32, count: int, rowHeight: float32, row: int -> unit) : unit = Ui.List(id, height, count, rowHeight, Action<_> row)
    /// A full-window loading screen. A negative fraction means unknown.
    static member loading(title: string, ?status: string, ?fraction: float32) : unit = Ui.Loading(title, (defaultArg status ""), (defaultArg fraction -1f))
    /// A WAV file.
    static member loadSound(name: string, wav: byte[]) : bool = Ui.LoadSound(name, ReadOnlySpan(wav))
    /// A WAV file.
    static member loadSound(name: string, path: string) : bool = Ui.LoadSound(name, path)
    /// Controls take their value the next time they are shown.
    static member loadState(path: string) : bool = Ui.LoadState(path)
    static member loadTheme(path: string) : bool = Ui.LoadTheme(path)
    static member log(id: string, ?height: float32) =
        Part<unit>(fun body ->
            let part = Ui.Log(id, (defaultArg height 0f))
            try (if part.Open then body ()) finally part.Dispose())
    static member logLine(level: Level, time: string, text: string) : unit = Ui.LogLine(level, time, text)
    /// Controls with which the people who use your program change its look: a theme, colors, size, corners and more. What they choose stays on top of your own theme.
    static member look(?parts: LookParts) : bool = Ui.Look((defaultArg parts LookParts.All))
    static member lookApply(text: string) : bool = Ui.LookApply(text)
    /// A small palette button that shows these controls in a popup.
    static member lookButton(?parts: LookParts) : bool = Ui.LookButton((defaultArg parts LookParts.All))
    /// Call it once before the app starts: restores what the user chose, and saves each change. Ui.LookFile(Ui.UserFile("My app", "look.txt"))
    static member lookFile(path: string) : unit = Ui.LookFile(path)
    /// Back to the look of the program.
    static member lookReset() : unit = Ui.LookReset()
    /// What the user chose as text, to store it yourself. Empty when nothing was changed.
    static member lookText = Ui.LookText
    /// Offers only these themes.
    static member lookThemes(names: seq<string>) : unit = Ui.LookThemes(Seq.toArray names)
    /// 0 to 1, again and again.
    static member loop(seconds: float32) : float32 = Ui.Loop(seconds)
    /// Returns the address of a link that was clicked, or null.
    static member markdown(text: string) : string = Ui.Markdown(text)
    /// What is drawn inside is cut to a shape, fades out at some sides, or both. Round goes from 0 to 100.
    static member mask(shape: MaskShape, ?round: float32, ?fade: Sides, ?fadePercent: float32) =
        Part<unit>(fun body ->
            let part = Ui.Mask(shape, (defaultArg round 0f), (defaultArg fade Sides.None), (defaultArg fadePercent 20f))
            try (if part.Open then body ()) finally part.Dispose())
    /// A button that opens a menu. Fits in a header.
    static member menu(label: string) =
        Part<unit>(fun body ->
            let part = Ui.Menu(label)
            try (if part.Open then body ()) finally part.Dispose())
    static member menuCheck(label: string, value: bool, ?shortcut: string) =
        let mutable value = value
        Ui.MenuCheck(label, &value, (defaultArg shortcut "")) |> ignore
        value
    static member menuItem(label: string, ?icon: string, ?shortcut: string) : bool = Ui.MenuItem(label, (defaultArg icon ""), (defaultArg shortcut ""))
    /// Nothing listens before this or MicrophoneButton. Nothing is stored or sent.
    static member microphone(on: bool) : bool = Ui.Microphone(on)
    /// Switches the microphone, fills with the voice, and says why when it cannot listen.
    static member microphoneButton(label: string, on: bool, ?round: bool) =
        let mutable on = on
        Ui.MicrophoneButton(label, &on, (defaultArg round false)) |> ignore
        on
    /// 0 to 1, as loud as people hear it.
    static member microphoneLevel = Ui.MicrophoneLevel
    /// True while somebody speaks, also in the short pauses between words.
    static member microphoneSpeaking = Ui.MicrophoneSpeaking
    static member microphoneState = Ui.MicrophoneState
    /// From which level on it counts as speaking, and how much louder it is made.
    static member microphoneTune(?gate: float32, ?gain: float32) : unit = Ui.MicrophoneTune((defaultArg gate 0.16f), (defaultArg gain 1f))
    static member modal(id: string, title: string, ?width: float32) =
        Part<unit>(fun body ->
            let part = Ui.Modal(id, title, (defaultArg width 380f))
            try (if part.Open then body ()) finally part.Dispose())
    /// A solid body to turn with the mouse. True when somebody turned it.
    static member model(label: string, shape: ModelShape, turn: float32, ?style: ModelStyle, ?height: float32) =
        let mutable turn = turn
        Ui.Model(label, shape, &turn, (defaultArg style ModelStyle.Wire), (defaultArg height 0f)) |> ignore
        turn
    /// Any of up to 32 items, one bit each.
    static member multiCombo(label: string, mask: uint32, items: seq<string>) =
        let mutable mask = mask
        Ui.MultiCombo(label, &mask, Seq.toArray items) |> ignore
        mask
    static member muted(text: string) : unit = Ui.Muted(text)
    static member nav(label: string, icon: string, current: int, value: int) =
        let mutable current = current
        Ui.Nav(label, icon, &current, value) |> ignore
        current
    static member navGroup(label: string) : unit = Ui.NavGroup(label)
    static member nextColumn() : unit = Ui.NextColumn()
    /// Pins and any controls. True when the user deleted it: remove it from your list.
    static member node(node: int, title: string, icon: string, position: System.Numerics.Vector2, width: float32) =
        Part<_>(fun body ->
            let mutable position = position
            Ui.Node(node, title, icon, &position, width, Action body) |> ignore
            position)
    static member nodeInput(pin: int, label: string, ?rgba: uint32) : unit = Ui.NodeInput(pin, label, (defaultArg rgba 0u))
    /// True when the user removed it: remove it from your list.
    static member nodeLink(link: int, from: int, ``to``: int) : bool = Ui.NodeLink(link, from, ``to``)
    static member nodeOutput(pin: int, label: string, ?rgba: uint32) : unit = Ui.NodeOutput(pin, label, (defaultArg rgba 0u))
    /// A node editor: add each Node, then each NodeLink. True when the user connected two pins.
    static member nodes(id: string, height: float32) =
        Part<_>(fun body ->
            let mutable from = Unchecked.defaultof<int>
            let mutable ``to`` = Unchecked.defaultof<int>
            let done' = Ui.Nodes(id, height, Action body, &from, &``to``)
            struct (done', from, ``to``))
    static member nodeSelected(node: int) : bool = Ui.NodeSelected(node)
    /// Right after Nodes: shows every node.
    static member nodesFit() : unit = Ui.NodesFit()
    static member notify(level: Level, title: string, ?text: string, ?seconds: float32) : unit = Ui.Notify(level, title, (defaultArg text ""), (defaultArg seconds 4f))
    static member number(label: string, value: float32, ?step: float32, ?min: float32, ?max: float32, ?format: string) =
        let mutable value = value
        Ui.Number(label, &value, (defaultArg step 1f), (defaultArg min -1e+09f), (defaultArg max 1e+09f), (defaultArg format "%.0f")) |> ignore
        value
    /// A slider from 0 to 1 that shows how much one can see through.
    static member opacity(label: string, value: float32) =
        let mutable value = value
        Ui.Opacity(label, &value) |> ignore
        value
    /// In the browser. Only https:// and http://
    static member openLink(address: string) : bool = Ui.OpenLink(address)
    static member openModal(id: string) : unit = Ui.OpenModal(id)
    static member openPalette() : unit = Ui.OpenPalette()
    static member openPopup(id: string) : unit = Ui.OpenPopup(id)
    /// Cards enter one after another on every page change. Seconds 0 turns it off.
    static member pageMotion(motion: Motion, ?seconds: float32, ?stagger: float32) : unit = Ui.PageMotion(motion, (defaultArg seconds 0.4f), (defaultArg stagger 0.05f))
    /// Page numbers from 1 to .
    static member pages(id: string, page: int, count: int) =
        let mutable page = page
        Ui.Pages(id, &page, count) |> ignore
        page
    /// A searchable list of everything your app can do. Ctrl+K opens it. Use it every frame, outside windows, and add commands while it is open.
    static member palette(?hint: string) =
        Part<unit>(fun body ->
            let part = Ui.Palette((defaultArg hint ""))
            try (if part.Open then body ()) finally part.Dispose())
    /// A card with a fixed height that scrolls. Height 0 fills the space left.
    static member panel(title: string, ?icon: string, ?height: float32) =
        Part<unit>(fun body ->
            let part = Ui.Panel(title, (defaultArg icon ""), (defaultArg height 0f))
            try (if part.Open then body ()) finally part.Dispose())
    /// Adds the text of a theme file to the themes.
    static member parseTheme(name: string, text: string) : bool = Ui.ParseTheme(name, text)
    /// A password with a button that shows it, and how good it is.
    static member password(label: string, password: string, ?hint: string) =
        let mutable password = password
        Ui.Password(label, &password, (defaultArg hint "")) |> ignore
        password
    /// 0 is empty, 1 is easy to guess, 4 is very good.
    static member passwordStrength(password: string) : int = Ui.PasswordStrength(password)
    /// A picture with two lines.
    static member person(name: string, ?detail: string, ?presence: Presence) : unit = Ui.Person(name, (defaultArg detail ""), (defaultArg presence Presence.Nothing))
    /// A code of digits, one box for each.
    static member pin(label: string, code: string, ?digits: int, ?flags: TextFlags) =
        let mutable code = code
        Ui.Pin(label, &code, (defaultArg digits 6), (defaultArg flags TextFlags.None)) |> ignore
        code
    /// Plays a built-in sound or one of your own. Pan is -1 (left) to 1 (right). Returns its number, or 0 if there is no such sound.
    static member play(sound: string, ?volume: float32, ?pitch: float32, ?pan: float32) : int = Ui.Play(sound, (defaultArg volume 1f), (defaultArg pitch 1f), (defaultArg pan 0f))
    /// The buttons and the time of a song, in seconds. You play it.
    static member player(id: string, title: string, artist: string, position: float32, length: float32, playing: bool) =
        let mutable position = position
        let mutable playing = playing
        Ui.Player(id, title, artist, &position, length, &playing) |> ignore
        (position, playing)
    static member playLoop(sound: string, ?volume: float32, ?pitch: float32, ?pan: float32) : int = Ui.PlayLoop(sound, (defaultArg volume 1f), (defaultArg pitch 1f), (defaultArg pan 0f))
    /// The values are at x = 0, 1, 2 and so on.
    static member plot(kind: Series, name: string, y: float32[], ?rgba: uint32) : unit = Ui.Plot(kind, name, ReadOnlySpan(y), (defaultArg rgba 0u))
    static member plot(kind: Series, name: string, x: float32[], y: float32[], ?rgba: uint32) : unit = Ui.Plot(kind, name, ReadOnlySpan(x), ReadOnlySpan(y), (defaultArg rgba 0u))
    static member plotBars(id: string, values: float32[], ?min: float32, ?max: float32, ?height: float32) : unit = Ui.PlotBars(id, ReadOnlySpan(values), (defaultArg min 0f), (defaultArg max 0f), (defaultArg height 130f))
    /// Equal min and max fit the data.
    static member plotLine(id: string, values: float32[], ?min: float32, ?max: float32, ?height: float32) : unit = Ui.PlotLine(id, ReadOnlySpan(values), (defaultArg min 0f), (defaultArg max 0f), (defaultArg height 130f))
    static member popup(id: string, ?width: float32) =
        Part<unit>(fun body ->
            let part = Ui.Popup(id, (defaultArg width 200f))
            try (if part.Open then body ()) finally part.Dispose())
    /// The forms and blocks that are built in.
    static member presets = Ui.Presets
    /// A plan to choose. With a badge it stands out, and an item that begins with - is not in it. True when its button was clicked.
    static member price(label: string, price: string, per: string, button: string, badge: string, items: seq<string>) : bool = Ui.Price(label, price, per, button, badge, Seq.toArray items)
    static member primitives = Ui.Primitives
    static member profile(name: string, ?detail: string) : bool = Ui.Profile(name, (defaultArg detail ""))
    static member progress(label: string, fraction: float32) : unit = Ui.Progress(label, fraction)
    /// 0 to 1 and back.
    static member pulse(seconds: float32) : float32 = Ui.Pulse(seconds)
    /// A QR code for up to 666 bytes.
    static member qr(label: string, text: string, ?size: float32) : unit = Ui.Qr(label, text, (defaultArg size 0f))
    static member quit() : unit = Ui.Quit()
    static member quote(text: string, ?who: string) : unit = Ui.Quote(text, (defaultArg who ""))
    /// Several qualities of one thing. most 0 is the largest one.
    static member radar(label: string, names: seq<string>, values: float32[], ?most: float32, ?height: float32) : unit = Ui.Radar(label, Seq.toArray names, ReadOnlySpan(values), (defaultArg most 0f), (defaultArg height 0f))
    static member radio(label: string, current: int, value: int) =
        let mutable current = current
        Ui.Radio(label, &current, value) |> ignore
        current
    static member range(label: string, low: float32, high: float32, min: float32, max: float32, ?format: string) =
        let mutable low = low
        let mutable high = high
        Ui.Range(label, &low, &high, min, max, (defaultArg format "%.0f")) |> ignore
        (low, high)
    /// Stars.
    static member rating(label: string, value: int, ?most: int) =
        let mutable value = value
        Ui.Rating(label, &value, (defaultArg most 5)) |> ignore
        value
    static member redo() : bool = Ui.Redo()
    /// Adds a background of your own: vec3 effect(vec2 uv, float aspect, float time). See mg_effect_register in megui.h.
    static member registerEffect(name: string, shader: string) : unit = Ui.RegisterEffect(name, shader)
    static member registerIcon(name: string, svgPath: string) : unit = Ui.RegisterIcon(name, svgPath)
    static member replay(id: string) : unit = Ui.Replay(id)
    /// Rings like those of a fitness watch, up to 6. 1 is a full round, more than 1 goes around again.
    static member rings(id: string, height: float32, parts: seq<string * float32>) : unit = Ui.Rings(id, height, [| for (a, b) in parts -> struct (a, b) |])
    /// The next items share one line equally.
    static member row(count: int) =
        Part<unit>(fun body ->
            let part = Ui.Row(count)
            try (if part.Open then body ()) finally part.Dispose())
    /// Saves every control's value. Passwords are left out.
    static member saveState(path: string) : bool = Ui.SaveState(path)
    /// Writes the look to a small text file.
    static member saveTheme(path: string) : bool = Ui.SaveTheme(path)
    /// Writes the frame that ends next to a PNG file.
    static member screenshot(path: string) : bool = Ui.Screenshot(path)
    static member scroll(id: string, ?height: float32) =
        Part<unit>(fun body ->
            let part = Ui.Scroll(id, (defaultArg height 0f))
            try (if part.Open then body ()) finally part.Dispose())
    static member search(id: string, text: string, ?hint: string) =
        let mutable text = text
        Ui.Search(id, &text, (defaultArg hint "Search")) |> ignore
        text
    /// One of a few choices, side by side, up to 12.
    static member segmented(label: string, index: int, items: seq<string>) =
        let mutable index = index
        Ui.Segmented(label, &index, Seq.toArray items) |> ignore
        index
    static member selectable(label: string, selected: bool, ?icon: string) : bool = Ui.Selectable(label, selected, (defaultArg icon ""))
    static member separator() : unit = Ui.Separator()
    static member setSound(number: int, volume: float32, ?pitch: float32, ?pan: float32) : unit = Ui.SetSound(number, volume, (defaultArg pitch 1f), (defaultArg pan 0f))
    /// A gear on the previous toggle, checkbox or card that opens more options.
    static member settings() =
        Part<unit>(fun body ->
            let part = Ui.Settings()
            try (if part.Open then body ()) finally part.Dispose())
    static member shortcut(key: int, ?mods: Mods) : bool = Ui.Shortcut(key, (defaultArg mods Mods.None))
    static member sidebar(?style: SidebarStyle, ?width: float32) =
        Part<unit>(fun body ->
            let part = Ui.Sidebar((defaultArg style SidebarStyle.Full), (defaultArg width 0f))
            try (if part.Open then body ()) finally part.Dispose())
    static member sidebarBottom() : unit = Ui.SidebarBottom()
    /// Holds the place of something that is still loading. Width 0 fills, height 0 is the usual one.
    static member skeleton(?kind: SkeletonKind, ?width: float32, ?height: float32) : unit = Ui.Skeleton((defaultArg kind SkeletonKind.Text), (defaultArg width 0f), (defaultArg height 0f))
    static member slider(label: string, value: int, min: int, max: int, ?format: string) =
        let mutable value = value
        Ui.Slider(label, &value, min, max, (defaultArg format "%d")) |> ignore
        value
    static member slider(label: string, value: float32, min: float32, max: float32, ?format: string) =
        let mutable value = value
        Ui.Slider(label, &value, min, max, (defaultArg format "%.2f")) |> ignore
        value
    static member sliderVertical(label: string, value: float32, min: float32, max: float32, ?height: float32, ?format: string) =
        let mutable value = value
        Ui.SliderVertical(label, &value, min, max, (defaultArg height 160f), (defaultArg format "%.2f")) |> ignore
        value
    /// An inventory. An empty icon is an empty place, and counts may be null.
    static member slots(label: string, icons: seq<string>, selected: int, ?columns: int, ?counts: int[]) =
        let mutable selected = selected
        Ui.Slots(label, Seq.toArray icons, &selected, (defaultArg columns 0), (defaultArg counts null)) |> ignore
        selected
    /// A sound that is built in, such as success, pop or coin.
    static member sound(name: string, ?volume: float32, ?pitch: float32, ?pan: float32) : int = Ui.Sound(name, (defaultArg volume 1f), (defaultArg pitch 1f), (defaultArg pan 0f))
    static member soundLevel = Ui.SoundLevel
    /// Other sounds for all controls: usual, soft, wood, mechanical, glass, bubbles, arcade, messages only, none.
    static member soundPack(name: string) : bool = Ui.SoundPack(name)
    static member soundPacks = Ui.SoundPacks
    /// The sounds that are there without a file.
    static member sounds = Ui.Sounds
    /// Music or the sound of a place, over and over. "" is silence.
    static member soundtrack(name: string, ?volume: float32) : bool = Ui.Soundtrack(name, (defaultArg volume 0.5f))
    static member soundtracks = Ui.Soundtracks
    static member soundVolume(volume: float32) : unit = Ui.SoundVolume(volume)
    static member space(height: float32) : unit = Ui.Space(height)
    static member spinner(?size: float32) : unit = Ui.Spinner((defaultArg size 22f))
    /// Two panes with a draggable divider. Call SplitNext between them.
    static member split(id: string, ratio: float32, ?vertical: bool, ?height: float32) =
        Part<_>(fun body ->
            let mutable ratio = ratio
            let part = Ui.Split(id, &ratio, (defaultArg vertical false), (defaultArg height 0f))
            try (if part.Open then body ()) finally part.Dispose()
            ratio)
    static member splitNext() : unit = Ui.SplitNext()
    static member spring(id: string, target: float32, ?stiffness: float32, ?damping: float32) : float32 = Ui.Spring(id, target, (defaultArg stiffness 200f), (defaultArg damping 18f))
    static member stat(label: string, value: string, ?change: string, ?level: Level, ?history: float32[]) : unit = Ui.Stat(label, value, (defaultArg change ""), (defaultArg level Level.Success), ReadOnlySpan(defaultArg history [||]))
    /// A number between - and +.
    static member stepper(label: string, value: float32, ?min: float32, ?max: float32, ?step: float32, ?format: string) =
        let mutable value = value
        Ui.Stepper(label, &value, (defaultArg min 0f), (defaultArg max 100f), (defaultArg step 1f), (defaultArg format "%.0f")) |> ignore
        value
    /// Where somebody is in a process. = the number of items: all done.
    static member steps(id: string, current: int, items: seq<string>) =
        let mutable current = current
        Ui.Steps(id, &current, Seq.toArray items) |> ignore
        current
    /// Number 0 stops everything.
    static member stopSound(?number: int, ?fadeSeconds: float32) : unit = Ui.StopSound((defaultArg number 0), (defaultArg fadeSeconds 0f))
    /// Changes the look of only what follows, until it is disposed.
    static member style(slot: Metric, value: float32) =
        Part<unit>(fun body ->
            let part = Ui.Style(slot, value)
            try (if part.Open then body ()) finally part.Dispose())
    /// Changes the look of only what follows, until it is disposed.
    static member style(slot: ThemeColor, rgba: uint32) =
        Part<unit>(fun body ->
            let part = Ui.Style(slot, rgba)
            try (if part.Open then body ()) finally part.Dispose())
    /// A menu inside a menu or popup.
    static member submenu(label: string, ?icon: string) =
        Part<unit>(fun body ->
            let part = Ui.Submenu(label, (defaultArg icon ""))
            try (if part.Open then body ()) finally part.Dispose())
    /// One of several colors, each 0xRRGGBBAA.
    static member swatches(label: string, colors: uint32[], index: int) =
        let mutable index = index
        Ui.Swatches(label, colors, &index) |> ignore
        index
    /// Floats over the bottom of the window, on glass. Call it after the content.
    static member tabBar(id: string, current: int, items: seq<string * string>) =
        let mutable current = current
        Ui.TabBar(id, &current, [| for (a, b) in items -> struct (a, b) |]) |> ignore
        current
    static member table(id: string, height: float32, headers: seq<string>) =
        Part<unit>(fun body ->
            let part = Ui.Table(id, height, Seq.toArray headers)
            try (if part.Open then body ()) finally part.Dispose())
    static member tableRow(?selected: bool) : bool = Ui.TableRow((defaultArg selected false))
    /// For the rows that follow.
    static member tableRowHeight(height: float32) : unit = Ui.TableRowHeight(height)
    /// The column the user sorted by, or -1. Sort your data, then add rows.
    static member tableSort() : struct (int * bool) = Ui.TableSort()
    static member tabs(id: string, current: int, items: seq<string>) =
        let mutable current = current
        Ui.Tabs(id, &current, Seq.toArray items) |> ignore
        current
    static member text(text: string) : unit = Ui.Text(text)
    static member text(text: string, rgba: uint32) : unit = Ui.Text(text, rgba)
    static member textArea(id: string, text: string, ?height: float32, ?flags: TextFlags) =
        let mutable text = text
        Ui.TextArea(id, &text, (defaultArg height 0f), (defaultArg flags TextFlags.None)) |> ignore
        text
    /// shimmer, wave, rainbow, type or gradient. Size 0 is normal.
    static member textEffect(text: string, effect: string, ?size: float32) : unit = Ui.TextEffect(text, effect, (defaultArg size 0f))
    static member theme(name: string) : bool = Ui.Theme(name)
    static member themeColor(slot: ThemeColor) : uint32 = Ui.ThemeColor(slot)
    /// Changes the theme until the next change.
    static member themeColor(slot: ThemeColor, rgba: uint32) : unit = Ui.ThemeColor(slot, rgba)
    /// Controls for every color and size of the theme, and a button that copies them as code.
    static member themeEditor() : bool = Ui.ThemeEditor()
    /// "Nature", "Work" and so on. "Yours" for themes the program added.
    static member themeGroup(theme: string) : string = Ui.ThemeGroup(theme)
    static member themeMetric(slot: Metric) : float32 = Ui.ThemeMetric(slot)
    static member themeMetric(slot: Metric, value: float32) : unit = Ui.ThemeMetric(slot, value)
    static member themes = Ui.Themes
    /// The theme that is used now, as the text of a theme file.
    static member themeText = Ui.ThemeText
    /// A line that runs through, in pixels a second. It waits while the mouse is on it.
    static member ticker(id: string, text: string, ?speed: float32) : unit = Ui.Ticker(id, text, (defaultArg speed 50f))
    /// A large switch with an icon, for a row of them.
    static member tile(label: string, icon: string, value: bool, ?detail: string) =
        let mutable value = value
        Ui.Tile(label, icon, &value, (defaultArg detail "")) |> ignore
        value
    static member time = Ui.Time
    /// Length is in seconds. Add tracks with clips and keys. True when the user moved the time.
    static member timeline(id: string, time: float32, length: float32, height: float32) =
        Part<_>(fun body ->
            let mutable time = time
            Ui.Timeline(id, &time, length, height, Action body) |> ignore
            time)
    static member title(title: string, ?subtitle: string) : unit = Ui.Title(title, (defaultArg subtitle ""))
    static member toggle(label: string, value: bool) =
        let mutable value = value
        Ui.Toggle(label, &value) |> ignore
        value
    /// Tooltip for the previous item.
    static member tooltip(text: string) : unit = Ui.Tooltip(text)
    static member track(label: string, ?icon: string) : unit = Ui.Track(label, (defaultArg icon ""))
    static member trackKey(id: string, time: float32) =
        let mutable time = time
        Ui.TrackKey(id, &time) |> ignore
        time
    /// A tree branch. Check Open before adding children.
    static member tree(label: string, icon: string, selected: int, value: int) =
        Part<_>(fun body ->
            let mutable selected = selected
            let part = Ui.Tree(label, icon, &selected, value)
            try (if part.Open then body ()) finally part.Dispose()
            selected)
    /// A number with its history. A change that begins with - is red.
    static member trend(label: string, value: string, change: string, history: float32[]) : unit = Ui.Trend(label, value, change, ReadOnlySpan(history))
    /// What happened in the last frame, for your own audio engine.
    static member uiEvent = Ui.UiEvent
    /// Another sound for something people do. Empty is silence, null the usual one.
    static member uiSound(e: SoundEvent, sound: string) : unit = Ui.UiSound(e, sound)
    /// The controls play sounds. 0 is off, which is how it starts.
    static member uiSounds(volume: float32) : unit = Ui.UiSounds(volume)
    /// Takes back the last drag, click or stretch of typing. The control then reports a change. False if there was nothing to undo.
    static member undo() : bool = Ui.Undo()
    /// Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z for every control. Call it every frame.
    static member undoKeys() : unit = Ui.UndoKeys()
    /// A path in the settings folder of the current user. The folder is made if needed.
    static member userFile(app: string, name: string) : string = Ui.UserFile(app, name)
    /// 1 to 4 numbers, such as a position. Drag sideways, or click to type.
    static member vector(label: string, value: System.Numerics.Vector2, ?step: float32, ?format: string) =
        let mutable value = value
        Ui.Vector(label, &value, (defaultArg step 0.1f), (defaultArg format "%.2f")) |> ignore
        value
    /// 1 to 4 numbers, such as a position. Drag sideways, or click to type.
    static member vector(label: string, value: System.Numerics.Vector3, ?step: float32, ?format: string) =
        let mutable value = value
        Ui.Vector(label, &value, (defaultArg step 0.1f), (defaultArg format "%.2f")) |> ignore
        value
    /// 1 to 4 numbers, such as a position. Drag sideways, or click to type.
    static member vector(label: string, value: System.Numerics.Vector4, ?step: float32, ?format: string) =
        let mutable value = value
        Ui.Vector(label, &value, (defaultArg step 0.1f), (defaultArg format "%.2f")) |> ignore
        value
    static member version = Ui.Version
    /// Bars that move with the sound.
    static member visualizer(id: string, ?bands: int, ?height: float32) : unit = Ui.Visualizer(id, (defaultArg bands 32), (defaultArg height 64f))
    /// Shows who speaks. The level goes from 0 to 1, below 0 it is the microphone of this computer. True while they speak.
    static member voice(label: string, ?detail: string, ?level: float32, ?style: VoiceStyle, ?height: float32) : bool = Ui.Voice(label, (defaultArg detail ""), (defaultArg level -1f), (defaultArg style VoiceStyle.Ring), (defaultArg height 0f))
    /// A drum to turn, as on phones.
    static member wheel(label: string, items: seq<string>, index: int, ?height: float32) =
        let mutable index = index
        Ui.Wheel(label, Seq.toArray items, &index, (defaultArg height 0f)) |> ignore
        index
    /// A window that fills the app.
    static member window(title: string) =
        Part<unit>(fun body ->
            let part = Ui.Window(title)
            try (if part.Open then body ()) finally part.Dispose())
    /// A floating window.
    static member window(title: string, width: float32, height: float32, ?flags: WindowFlags) =
        Part<unit>(fun body ->
            let part = Ui.Window(title, width, height, (defaultArg flags WindowFlags.None))
            try (if part.Open then body ()) finally part.Dispose())
    /// Minimize and close buttons. True when close was clicked.
    static member windowControls() : bool = Ui.WindowControls()
    static member windowEffect(effect: string, ?opacity: float32) : unit = Ui.WindowEffect(effect, (defaultArg opacity 1f))
    /// How much one sees of the next window and everything in it, from 0 to 1.
    static member windowOpacity(opacity: float32) : unit = Ui.WindowOpacity(opacity)
    static member windowPosition(x: float32, y: float32) : unit = Ui.WindowPosition(x, y)
    static member zoom(factor: float32) : unit = Ui.Zoom(factor)
