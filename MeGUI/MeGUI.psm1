# Made by tools/generate.ps1. Do not change it by hand.
# A control takes the value it shows and returns the new one. What belongs into a part of the page stands in its block.
if ($PSVersionTable.PSVersion.Major -ge 6) {
    if (-not $IsWindows) { throw 'This package of MeGUI has the library for Windows only. The README says how to build it for other systems.' }
    $null = [System.Runtime.InteropServices.NativeLibrary]::Load("$PSScriptRoot\lib\win-x64\megui_native.dll")
    Add-Type -Path "$PSScriptRoot\lib\net8.0\MeGUI.dll"
} else {
    if (-not [Environment]::Is64BitProcess) { throw 'MeGUI needs the 64-bit PowerShell.' }
    if (";$env:PATH;" -notlike "*;$PSScriptRoot\lib\win-x64;*") { $env:PATH = "$PSScriptRoot\lib\win-x64;$env:PATH" }
    Add-Type -AssemblyName System.Numerics
    Add-Type -Path "$PSScriptRoot\lib\net472\MeGUI.dll"
}
# A color is '#RRGGBB', '#RRGGBBAA' or a number like 0x22C55EFF. 0 is the usual one.
function ConvertTo-MeGUIColor([object]$Color) {
    if ($Color -is [string]) {
        $hex = $Color.TrimStart('#')
        if ($hex -notmatch '^([0-9a-fA-F]{6}|[0-9a-fA-F]{8})$') { throw "'$Color' is not a color. Write it like '#22C55E'." }
        if ($hex.Length -eq 6) { $hex += 'FF' }
        return [Convert]::ToUInt32($hex, 16)
    }
    if ($Color -is [int]) { return [BitConverter]::ToUInt32([BitConverter]::GetBytes($Color), 0) }
    [uint32]$Color
}
# Opens a window and runs the block for each frame until the window is closed: ui.run "Hello" 460 380 { ... }
function ui.run { param([string]$Title, [int]$Width, [int]$Height, [scriptblock]$Body, [MeGUI.AppFlags]$Flags = 'Borderless')
    [MeGUI.Ui]::Run($Title, $Width, $Height, [Action]{ $null = . $Body }, $Flags)
}
# Opens the window of a form and runs the block for each frame.
function ui.run.form { param([MeGUI.Form]$Form, [scriptblock]$Body = {}, [MeGUI.AppFlags]$Flags = 'Borderless')
    $Form.Run([Action]{ $null = . $Body }, $Flags)
}
# A window. Without a size it fills the one of the system.
function ui.window { param([string]$Title, [object]$Width, [object]$Height, [object]$Flags = 'None', [scriptblock]$Body)
    if ($Width -is [scriptblock]) { $Body = $Width; $Width = $null } elseif ($Flags -is [scriptblock]) { $Body = $Flags; $Flags = 'None' }
    $part = if ($null -eq $Width) { [MeGUI.Ui]::Window($Title) } else { [MeGUI.Ui]::Window($Title, [single]$Width, [single]$Height, [MeGUI.WindowFlags]$Flags) }
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# A card. With a value it has a switch, and returns if it is on: $on = ui.card "Sound" "volume" $on { ... }
function ui.card { param([string]$Title, [object]$Icon = '', [object]$Enabled, [scriptblock]$Body)
    if ($Icon -is [scriptblock]) { $Body = $Icon; $Icon = '' } elseif ($Enabled -is [scriptblock]) { $Body = $Enabled; $Enabled = $null }
    if ($null -eq $Enabled) { $part = [MeGUI.Ui]::Card($Title, [string]$Icon) } else { [bool]$on = $Enabled; $part = [MeGUI.Ui]::Card($Title, [string]$Icon, [ref]$on) }
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
    if ($null -ne $Enabled) { $on }
}
# A panel inside of ui.dock. With -Open it can be closed, and returns if it is open.
function ui.dockPanel { param([string]$Title, [object]$Icon = '', [object]$Side = 'Center', [object]$Size = 0, [scriptblock]$Body, [object]$Open)
    if ($Icon -is [scriptblock]) { $Body = $Icon; $Icon = '' } elseif ($Side -is [scriptblock]) { $Body = $Side; $Side = 'Center' } elseif ($Size -is [scriptblock]) { $Body = $Size; $Size = 0 }
    if ($null -eq $Open) { $part = [MeGUI.Ui]::DockPanel($Title, [string]$Icon, [MeGUI.DockSide]$Side, [single]$Size) }
    else { [bool]$on = $Open; $part = [MeGUI.Ui]::DockPanel($Title, [string]$Icon, [ref]$on, [MeGUI.DockSide]$Side, [single]$Size) }
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
    if ($null -ne $Open) { $on }
}
# Another color or measure of the theme, only for what is in the block: ui.style Accent '#FF7A3D' { ... }
function ui.style { param([string]$Slot, [object]$Value, [scriptblock]$Body)
    $color = [MeGUI.ThemeColor]::Text
    $part = if ([Enum]::TryParse($Slot, $true, [ref]$color)) { [MeGUI.Ui]::Style($color, (ConvertTo-MeGUIColor $Value)) } else { [MeGUI.Ui]::Style([MeGUI.Metric]$Slot, [single]$Value) }
    try { $null = . $Body } finally { $part.Dispose() }
}
# A message in the page. With -Open it can be closed, and returns if it is open.
function ui.alert { param([string]$Title, [string]$Text = '', [MeGUI.Level]$Level = 'Info', [object]$Open)
    if ($null -eq $Open) { [MeGUI.Ui]::Alert($Title, $Text, $Level); return }
    [bool]$on = $Open
    $null = [MeGUI.Ui]::Alert($Title, $Text, $Level, [ref]$on)
    $on
}
# Plays confetti, sparks or ring once, at the mouse or at a place.
function ui.burst { param([string]$Kind, [object]$X, [object]$Y)
    if ($null -eq $X) { [MeGUI.Ui]::Burst($Kind) } else { [MeGUI.Ui]::Burst($Kind, [single]$X, [single]$Y) }
}
# A text in the next cell of a table.
function ui.cell { param([string]$Text, [object]$Level)
    if ($null -eq $Level) { [MeGUI.Ui]::Cell($Text) } else { [MeGUI.Ui]::Cell($Text, [MeGUI.Level]$Level) }
}
# A text, in a color if you give one.
function ui.text { param([string]$Text, [object]$Rgba)
    if ($null -eq $Rgba) { [MeGUI.Ui]::Text($Text) } else { [MeGUI.Ui]::Text($Text, (ConvertTo-MeGUIColor $Rgba)) }
}
# A choice. A number is the place in the list, a text is the item itself: $color = ui.combo "Color" $color "Red", "Green"
function ui.combo { param([string]$Label, [object]$Current, [string[]]$Items)
    [int]$i = if ($Current -is [string]) { [Array]::IndexOf($Items, $Current) } else { $Current }
    $changed = [MeGUI.Ui]::Combo($Label, [ref]$i, $Items)
    if ($Current -isnot [string]) { $i } elseif ($changed -and $i -ge 0) { $Items[$i] } else { $Current }
}
# An entry of the sidebar. The value says which page is open: $page = ui.nav "Home" "home" $page "home"
function ui.nav { param([string]$Label, [string]$Icon, [object]$Current, [object]$Value)
    [int]$i = $Current -eq $Value
    if ([MeGUI.Ui]::Nav($Label, $Icon, [ref]$i, 1)) { $Value } else { $Current }
}
# A slider with decimals. ui.slider.int has whole numbers.
function ui.slider { param([string]$Label, [single]$Value, [single]$Min, [single]$Max, [string]$Format = '%.2f')
    $null = [MeGUI.Ui]::Slider($Label, [ref]$Value, $Min, $Max, $Format)
    $Value
}
function ui.slider.int { param([string]$Label, [int]$Value, [int]$Min, [int]$Max, [string]$Format = '%d')
    $null = [MeGUI.Ui]::Slider($Label, [ref]$Value, $Min, $Max, $Format)
    $Value
}
# 2 to 4 numbers in a row. Returns them as an array.
function ui.vector { param([string]$Label, [single[]]$Values, [single]$Step = 0.1, [string]$Format = '%.2f')
    switch ($Values.Count) {
        2 { $v = [System.Numerics.Vector2]::new($Values[0], $Values[1]); $null = [MeGUI.Ui]::Vector($Label, [ref]$v, $Step, $Format); return $v.X, $v.Y }
        3 { $v = [System.Numerics.Vector3]::new($Values[0], $Values[1], $Values[2]); $null = [MeGUI.Ui]::Vector($Label, [ref]$v, $Step, $Format); return $v.X, $v.Y, $v.Z }
        4 { $v = [System.Numerics.Vector4]::new($Values[0], $Values[1], $Values[2], $Values[3]); $null = [MeGUI.Ui]::Vector($Label, [ref]$v, $Step, $Format); return $v.X, $v.Y, $v.Z, $v.W }
        default { throw 'ui.vector takes 2 to 4 numbers.' }
    }
}
# A color as #RRGGBBAA. Takes and returns a text.
function ui.color { param([string]$Label, [string]$Color)
    $c = ConvertTo-MeGUIColor $Color
    $v = [System.Numerics.Vector4]::new(($c -shr 24) / 255, (($c -shr 16) -band 255) / 255, (($c -shr 8) -band 255) / 255, ($c -band 255) / 255)
    if ([MeGUI.Ui]::Color($Label, [ref]$v)) { '#{0:X2}{1:X2}{2:X2}{3:X2}' -f [int]($v.X * 255), [int]($v.Y * 255), [int]($v.Z * 255), [int]($v.W * 255) } else { $Color }
}
# A date. Takes and returns a DateTime.
function ui.date { param([string]$Label, [datetime]$Value)
    if ($PSVersionTable.PSVersion.Major -lt 6) { $null = [MeGUI.Ui]::Date($Label, [ref]$Value); return $Value }
    $v = [DateOnly]::FromDateTime($Value)
    $null = [MeGUI.Ui]::Date($Label, [ref]$v)
    $v.ToDateTime([TimeOnly]::MinValue)
}
# Points from 0 to 1, as pairs: $points = ui.curve "Speed" $points, with $points = @(0,0), @(1,1)
function ui.curve { param([string]$Label, [object[]]$Points, [single]$Height = 150)
    $list = [System.Collections.Generic.List[System.Numerics.Vector2]]::new()
    foreach ($p in $Points) { $list.Add([System.Numerics.Vector2]::new($p[0], $p[1])) }
    $null = [MeGUI.Ui]::Curve($Label, $list, $Height)
    foreach ($p in $list) { , @($p.X, $p.Y) }
}
# Bars or dots of a sound that MeGUI plays, or of your own numbers.
function ui.levels { param([string]$Label, [single[]]$Levels, [single]$Height = 0, [MeGUI.LevelsStyle]$Style = 'Bars')
    if ($null -eq $Levels) { [MeGUI.Ui]::Levels($Label, $Height, $Style) } else { [MeGUI.Ui]::Levels($Label, $Levels, $Height, $Style) }
}
# Loads a sound from a WAV file.
function ui.loadSound { param([string]$Name, [string]$Path) [MeGUI.Ui]::LoadSound($Name, $Path) }
# A series of a chart. -X gives the places of the values, otherwise they are 0, 1, 2 ...
function ui.plot { param([MeGUI.Series]$Kind, [string]$Name, [single[]]$Values, [object]$Rgba = 0, [single[]]$X)
    if ($null -eq $X) { [MeGUI.Ui]::Plot($Kind, $Name, $Values, (ConvertTo-MeGUIColor $Rgba)) } else { [MeGUI.Ui]::Plot($Kind, $Name, $X, $Values, (ConvertTo-MeGUIColor $Rgba)) }
}
# Reads a color of the theme, or sets it.
function ui.themeColor { param([MeGUI.ThemeColor]$Slot, [object]$Rgba)
    if ($null -eq $Rgba) { [MeGUI.Ui]::ThemeColor($Slot) } else { [MeGUI.Ui]::ThemeColor($Slot, (ConvertTo-MeGUIColor $Rgba)) }
}
# Reads a measure of the theme, or sets it.
function ui.themeMetric { param([MeGUI.Metric]$Slot, [object]$Value)
    if ($null -eq $Value) { [MeGUI.Ui]::ThemeMetric($Slot) } else { [MeGUI.Ui]::ThemeMetric($Slot, [single]$Value) }
}
# A long list that draws only the rows you see. The block gets the number of the row in $args[0].
function ui.list { param([string]$Id, [single]$Height, [int]$Count, [single]$RowHeight, [scriptblock]$Body)
    [MeGUI.Ui]::List($Id, $Height, $Count, $RowHeight, [Action[int]]{ param($row) $null = . $Body $row })
}
# The bar at the bottom of a phone: ui.tabBar "bar" $tab ([ordered]@{ Home = 'home'; You = 'user' })
function ui.tabBar { param([string]$Id, [int]$Current, [System.Collections.IDictionary]$Items)
    $all = [System.ValueTuple[string, string][]]@(foreach ($i in $Items.GetEnumerator()) { [System.ValueTuple[string, string]]::new($i.Key, $i.Value) })
    $null = [MeGUI.Ui]::TabBar($Id, [ref]$Current, $all)
    $Current
}
function ui.accent { param([object]$Rgba, [object]$GradientEnd = 0) [MeGUI.Ui]::Accent((ConvertTo-MeGUIColor $Rgba), (ConvertTo-MeGUIColor $GradientEnd)) }
# What happened, one below the other: "Title | detail | time". current is the one that is going on, -1 for none.
function ui.activity { param([string]$Id, [int]$Current, [string[]]$Items) [MeGUI.Ui]::Activity($Id, $Current, $Items) }
# Keeps the current look as a theme with this name.
function ui.addTheme { param([string]$Name) [MeGUI.Ui]::AddTheme($Name) }
# Follows the target smoothly. Call it every frame with the same id.
function ui.animate { param([string]$Id, [single]$Target, [single]$Seconds = 0.25, [MeGUI.Ease]$Ease = 'Out') [MeGUI.Ui]::Animate($Id, $Target, $Seconds, $Ease) }
function ui.animateColor { param([string]$Id, [object]$Target, [single]$Seconds = 0.25, [MeGUI.Ease]$Ease = 'Out') [MeGUI.Ui]::AnimateColor($Id, (ConvertTo-MeGUIColor $Target), $Seconds, $Ease) }
function ui.animations { param([bool]$Enabled) [MeGUI.Ui]::Animations($Enabled) }
# A round picture with the first letters. Size 0 is the usual one. True when clicked.
function ui.avatar { param([string]$Name, [single]$Size = 0, [MeGUI.Presence]$Presence = 'Nothing') [MeGUI.Ui]::Avatar($Name, $Size, $Presence) }
# Several that overlap, the rest as +3. 0 shows all. Returns the one that was clicked, or -1.
function ui.avatars { param([string]$Id, [string[]]$Names, [single]$Size = 0, [int]$Most = 0) [MeGUI.Ui]::Avatars($Id, $Names, $Size, $Most) }
# Equal min and max fit the data. An empty format is automatic.
function ui.axisX { param([string]$Label, [single]$Min = 0, [single]$Max = 0, [string]$Format = '') [MeGUI.Ui]::AxisX($Label, $Min, $Max, $Format) }
function ui.axisY { param([string]$Label, [single]$Min = 0, [single]$Max = 0, [string]$Format = '') [MeGUI.Ui]::AxisY($Label, $Min, $Max, $Format) }
# none, aurora, silk, eclipse, waves, grid, nebula, stars, particles, fireflies, snow, rain, confetti, lights, or a registered name.
function ui.background { param([string]$Effect) [MeGUI.Ui]::Background($Effect) }
# Classic, Space, Nature, Pattern, Tech, Soft, World, Energy or Abstract. Empty when it is not built in.
function ui.backgroundGroup { param([string]$Name) [MeGUI.Ui]::BackgroundGroup($Name) }
# What backgrounds that react to music hear, 0 to 1. Below 0 they listen by themselves.
function ui.backgroundMusic { param([single]$Level) [MeGUI.Ui]::BackgroundMusic($Level) }
# A field that opens a gallery with moving pictures of all of them.
function ui.backgroundPicker { param([string]$Label, [string]$Name)
    $null = [MeGUI.Ui]::BackgroundPicker($Label, [ref]$Name)
    $Name
}
# The names of all backgrounds that are built in.
function ui.backgrounds { [MeGUI.Ui]::Backgrounds }
function ui.badge { param([string]$Label, [string]$Value, [MeGUI.Level]$Level = 'Info') [MeGUI.Ui]::Badge($Label, $Value, $Level) }
function ui.battery { param([string]$Label, [single]$Percent, [bool]$Charging = $false) [MeGUI.Ui]::Battery($Label, $Percent, $Charging) }
# Makes accent colors and effects glow. Strength 0 is off and 1 is strong.
function ui.bloom { param([single]$Strength, [single]$Radius = 0.6) [MeGUI.Ui]::Bloom($Strength, $Radius) }
# How bright things bleed: "soft", "dreamy", "neon" ... see BloomPresets.
function ui.bloomPreset { param([string]$Name) [MeGUI.Ui]::BloomPreset($Name) }
function ui.bloomPresets { [MeGUI.Ui]::BloomPresets }
function ui.brand { param([string]$Title, [string]$Subtitle = '', [string]$Icon = '') [MeGUI.Ui]::Brand($Title, $Subtitle, $Icon) }
# The way to this page. Returns the one that was clicked, or -1.
function ui.breadcrumbs { param([string]$Id, [string[]]$Items) [MeGUI.Ui]::Breadcrumbs($Id, $Items) }
# A message in a chat.
function ui.bubble { param([string]$Text, [bool]$Mine, [string]$Name = '', [string]$Time = '') [MeGUI.Ui]::Bubble($Text, $Mine, $Name, $Time) }
function ui.button { param([string]$Label, [MeGUI.ButtonStyle]$Style = 'Default', [string]$Icon = '') [MeGUI.Ui]::Button($Label, $Style, $Icon) }
# Like a date, but the month is always open.
function ui.calendar { param([string]$Label, [int]$Year, [int]$Month, [int]$Day)
    $null = [MeGUI.Ui]::Calendar($Label, [ref]$Year, [ref]$Month, [ref]$Day)
    $Year, $Month, $Day
}
function ui.canRedo { [MeGUI.Ui]::CanRedo }
function ui.canUndo { [MeGUI.Ui]::CanUndo }
# An endless area people pan and zoom. Any control works inside, see CanvasItem. Height 0 fills the space left.
function ui.canvas { param([string]$Id, [single]$Height, [MeGUI.CanvasView]$View, [scriptblock]$Body)
    [MeGUI.Ui]::Canvas($Id, $Height, [ref]$View, [Action]{ $null = . $Body })
    $View
}
# Places what follows on the canvas.
function ui.canvasItem { param([single]$X, [single]$Y, [single]$Width) [MeGUI.Ui]::CanvasItem($X, $Y, $Width) }
function ui.canvasMouse { [MeGUI.Ui]::CanvasMouse() }
# Turns a canvas position into one for the Native.mg_draw_ functions.
function ui.canvasPoint { param([single]$X, [single]$Y) [MeGUI.Ui]::CanvasPoint($X, $Y) }
# Cards to swipe through, each "icon | title | text".
function ui.carousel { param([string]$Label, [string[]]$Cards, [int]$Index, [single]$Height = 0)
    $null = [MeGUI.Ui]::Carousel($Label, $Cards, [ref]$Index, $Height)
    $Index
}
# A table cell with a control in it. Check Open before adding the control.
function ui.cellControl { param([scriptblock]$Body)
    $part = [MeGUI.Ui]::CellControl()
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# Axes, a legend and a tooltip around the series that follow. Drag to pan, wheel to zoom (with Ctrl on pages that scroll), double-click to fit.
function ui.chart { param([string]$Id, [object]$Height = 220, [object]$Flags = 'None', [scriptblock]$Body)
    if ($Height -is [scriptblock]) { $Body = $Height; $Height = 220 } elseif ($Flags -is [scriptblock]) { $Body = $Flags; $Flags = 'None' }
    $part = [MeGUI.Ui]::Chart($Id, [single]$Height, [MeGUI.ChartFlags]$Flags)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
function ui.checkbox { param([string]$Label, [bool]$Value)
    $null = [MeGUI.Ui]::Checkbox($Label, [ref]$Value)
    $Value
}
# Small switches that wrap, up to 32. One bit of the mask for each.
function ui.chips { param([string]$Label, [uint32]$Mask, [string[]]$Items)
    $null = [MeGUI.Ui]::Chips($Label, [ref]$Mask, $Items)
    $Mask
}
function ui.clip { param([string]$Label, [single]$Start, [single]$End, [object]$Rgba = 0)
    $null = [MeGUI.Ui]::Clip($Label, [ref]$Start, [ref]$End, (ConvertTo-MeGUIColor $Rgba))
    $Start, $End
}
# The text in the clipboard.
function ui.clipboard { param([object]$Value) if ($PSBoundParameters.ContainsKey('Value')) { [MeGUI.Ui]::Clipboard = $Value } else { [MeGUI.Ui]::Clipboard } }
# A time, with hours from 0 to 23.
function ui.clock { param([string]$Label, [int]$Hour, [int]$Minute)
    $null = [MeGUI.Ui]::Clock($Label, [ref]$Hour, [ref]$Minute)
    $Hour, $Minute
}
# Closes the popup or modal this is called in.
function ui.closePopup { [MeGUI.Ui]::ClosePopup() }
# Colored code with a button that copies it. True when it was copied.
function ui.codeBox { param([string]$Label, [string]$Code) [MeGUI.Ui]::CodeBox($Label, $Code) }
function ui.columns { param([int]$Count, [scriptblock]$Body)
    $part = [MeGUI.Ui]::Columns($Count)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# True when it was chosen: run it.
function ui.command { param([string]$Label, [string]$Icon = '', [string]$Shortcut = '') [MeGUI.Ui]::Command($Label, $Icon, $Shortcut) }
# A direction: 0 is north, 90 is east. With Shift in steps of 15.
function ui.compass { param([string]$Label, [single]$Degrees, [single]$Size = 0)
    $null = [MeGUI.Ui]::Compass($Label, [ref]$Degrees, $Size)
    $Degrees
}
# The scrolling page area.
function ui.content { param([scriptblock]$Body)
    $part = [MeGUI.Ui]::Content()
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# A right-click menu for the previous item.
function ui.contextMenu { param([string]$Id, [object]$Width = 190, [scriptblock]$Body)
    if ($Width -is [scriptblock]) { $Body = $Width; $Width = 190 }
    $part = [MeGUI.Ui]::ContextMenu($Id, [single]$Width)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# The radii of the next window, card, button or shape.
function ui.corners { param([single]$TopLeft, [single]$TopRight, [single]$BottomRight, [single]$BottomLeft) [MeGUI.Ui]::Corners($TopLeft, $TopRight, $BottomRight, $BottomLeft) }
# Days, hours, minutes and seconds that are left.
function ui.countdown { param([string]$Label, [single]$Seconds) [MeGUI.Ui]::Countdown($Label, $Seconds) }
# Samples from -1 to 1. With 2 channels: left, right, left, right.
function ui.createSound { param([string]$Name, [single[]]$Samples, [int]$Channels = 1, [int]$Rate = 48000) [MeGUI.Ui]::CreateSound($Name, $Samples, $Channels, $Rate) }
function ui.createTexture { param([byte[]]$Rgba, [int]$Width, [int]$Height) [MeGUI.Ui]::CreateTexture($Rgba, $Width, $Height) }
# A tone that slides from one pitch to another and fades away.
function ui.createTone { param([string]$Name, [MeGUI.Wave]$Wave, [single]$FromHz, [single]$ToHz, [single]$Seconds, [single]$Volume = 1) [MeGUI.Ui]::CreateTone($Name, $Wave, $FromHz, $ToHz, $Seconds, $Volume) }
function ui.curveAt { param([System.Collections.Generic.List`1[[System.Numerics.Vector2, System.Private.CoreLib, Version=10.0.0.0, Culture=neutral, PublicKeyToken=7cec85d7bea7798e]]]$Points, [single]$X) [MeGUI.Ui]::CurveAt($Points, $X) }
# Small text under the next toggle, checkbox or slider.
function ui.describe { param([string]$Text) [MeGUI.Ui]::Describe($Text) }
function ui.destroyTexture { param([uint32]$Texture) [MeGUI.Ui]::DestroyTexture($Texture) }
function ui.disabled { param([object]$Disabled = $true, [scriptblock]$Body)
    if ($Disabled -is [scriptblock]) { $Body = $Disabled; $Disabled = $true }
    $part = [MeGUI.Ui]::Disabled([bool]$Disabled)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# An area with panels that people drag to rearrange. Height 0 fills the space left.
function ui.dock { param([string]$Id, [object]$Height = 0, [scriptblock]$Body)
    if ($Height -is [scriptblock]) { $Body = $Height; $Height = 0 }
    $part = [MeGUI.Ui]::Dock($Id, [single]$Height)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# Goes back to the starting layout.
function ui.dockReset { param([string]$Dock) [MeGUI.Ui]::DockReset($Dock) }
# Brings a panel's tab to the front.
function ui.dockShow { param([string]$Dock, [string]$Panel) [MeGUI.Ui]::DockShow($Dock, $Panel) }
function ui.donut { param([string]$Id, [single]$Height, [System.Collections.IDictionary]$Parts)
    $all = [System.ValueTuple[string, single][]]@(foreach ($i in $Parts.GetEnumerator()) { [System.ValueTuple[string, single]]::new($i.Key, $i.Value) })
    [MeGUI.Ui]::Donut($Id, $Height, $all)
}
# Lets people drag the previous item. True while they do.
function ui.dragSource { param([string]$Type, [int]$Payload, [string]$Label) [MeGUI.Ui]::DragSource($Type, $Payload, $Label) }
function ui.drawCalls { [MeGUI.Ui]::DrawCalls }
function ui.drawGlass { param([single]$X, [single]$Y, [single]$Width, [single]$Height, [single]$Radius, [object]$Tint) [MeGUI.Ui]::DrawGlass($X, $Y, $Width, $Height, $Radius, (ConvertTo-MeGUIColor $Tint)) }
# Two shapes (x, y, width, height) that flow together like drops when they are closer than blend.
function ui.drawGlassPair { param([System.Numerics.Vector4]$A, [System.Numerics.Vector4]$B, [single]$Radius, [single]$Blend, [object]$Tint) [MeGUI.Ui]::DrawGlassPair($A, $B, $Radius, $Blend, (ConvertTo-MeGUIColor $Tint)) }
function ui.drawRim { param([single]$X, [single]$Y, [single]$Width, [single]$Height, [single]$Radius, [single]$Strength) [MeGUI.Ui]::DrawRim($X, $Y, $Width, $Height, $Radius, $Strength) }
# Lets the previous item accept a drag of this type. True when something was dropped.
function ui.dropTarget { param([string]$Type)
    $Payload = [Activator]::CreateInstance([int])
    $done = [MeGUI.Ui]::DropTarget($Type, [ref]$Payload)
    [pscustomobject]@{ Result = $done; Payload = $Payload }
}
function ui.eased { param([MeGUI.Ease]$Ease, [single]$T) [MeGUI.Ui]::Eased($Ease, $T) }
# On the previous item or card: glow, edge, shine, pulse or ripple.
function ui.effect { param([string]$Effect, [single]$Strength = 1) [MeGUI.Ui]::Effect($Effect, $Strength) }
# For a page or list with nothing in it. Height 0 is automatic.
function ui.empty { param([string]$Icon, [string]$Title, [string]$Text = '', [single]$Height = 0) [MeGUI.Ui]::Empty($Icon, $Title, $Text, $Height) }
# What follows enters like this when it first appears, or appears again.
function ui.enter { param([string]$Id, [MeGUI.Motion]$Motion, [object]$Seconds = 0.35, [object]$Delay = 0, [scriptblock]$Body)
    if ($Seconds -is [scriptblock]) { $Body = $Seconds; $Seconds = 0.35 } elseif ($Delay -is [scriptblock]) { $Body = $Delay; $Delay = 0 }
    $part = [MeGUI.Ui]::Enter($Id, $Motion, [single]$Seconds, [single]$Delay)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# Vertical sliders side by side. A double click goes to the middle.
function ui.equalizer { param([string]$Label, [single[]]$Values, [string[]]$Names, [single]$Min = -12, [single]$Max = 12, [single]$Height = 0) [MeGUI.Ui]::Equalizer($Label, $Values, $Names, $Min, $Max, $Height) }
# Hands the sound to your own engine instead of the system's output. Then call SoundMix from its audio thread.
function ui.externalSound { param([bool]$Enabled) [MeGUI.Ui]::ExternalSound($Enabled) }
# Questions that open. open is which one, -1 for none.
function ui.faq { param([string]$Label, [string[]]$Questions, [string[]]$Answers, [int]$Open)
    $null = [MeGUI.Ui]::Faq($Label, $Questions, $Answers, [ref]$Open)
    $Open
}
# Hides controls whose label does not contain the text. Empty turns it off.
function ui.filter { param([string]$Text) [MeGUI.Ui]::Filter($Text) }
# A line that opens and closes what follows: using (var more = Ui.Fold("More", ref open)) if (more.Open) { ... }
function ui.fold { param([string]$Label, [bool]$Open, [object]$Icon = '', [scriptblock]$Body)
    if ($Icon -is [scriptblock]) { $Body = $Icon; $Icon = '' }
    $part = [MeGUI.Ui]::Fold($Label, [ref]$Open, [string]$Icon)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
    $Open
}
function ui.font { param([string]$RegularPath, [string]$BoldPath = '') [MeGUI.Ui]::Font($RegularPath, $BoldPath) }
function ui.fontFallback { param([string]$Path) [MeGUI.Ui]::FontFallback($Path) }
function ui.footer { param([string]$Left, [string]$Right = '') [MeGUI.Ui]::Footer($Left, $Right) }
function ui.fps { [MeGUI.Ui]::Fps }
function ui.gauge { param([string]$Label, [string]$Value, [single]$Fraction) [MeGUI.Ui]::Gauge($Label, $Value, $Fraction) }
# A sheet of liquid glass. With a height, its controls stand in one line, like a toolbar.
function ui.glass { param([string]$Id, [object]$Height = 0, [scriptblock]$Body)
    if ($Height -is [scriptblock]) { $Body = $Height; $Height = 0 }
    $part = [MeGUI.Ui]::Glass($Id, [single]$Height)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# What glass looks like: "clear", "frosted", "crystal" ... see GlassPresets.
function ui.glassPreset { param([string]$Name) [MeGUI.Ui]::GlassPreset($Name) }
function ui.glassPresets { [MeGUI.Ui]::GlassPresets }
# Moves, scales and fades what follows. Clicks still use the unmoved place.
function ui.group { param([single]$X, [single]$Y, [object]$Scale = 1, [object]$Opacity = 1, [scriptblock]$Body)
    if ($Scale -is [scriptblock]) { $Body = $Scale; $Scale = 1 } elseif ($Opacity -is [scriptblock]) { $Body = $Opacity; $Opacity = 1 }
    $part = [MeGUI.Ui]::Group($X, $Y, [single]$Scale, [single]$Opacity)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
function ui.header { param([scriptblock]$Body)
    $part = [MeGUI.Ui]::Header()
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# Aligns what follows in the header to the right.
function ui.headerRight { [MeGUI.Ui]::HeaderRight() }
function ui.heading { param([string]$Text) [MeGUI.Ui]::Heading($Text) }
# A bar that shows what was lost, and beats when little is left.
function ui.health { param([string]$Label, [single]$Value, [single]$Most = 100, [string]$Icon = 'heart', [MeGUI.HealthStyle]$Style = 'Auto') [MeGUI.Ui]::Health($Label, $Value, $Most, $Icon, $Style) }
function ui.heatmap { param([string]$Id, [single[]]$Values, [int]$Columns, [single]$Height = 0, [single]$Min = 0, [single]$Max = 0) [MeGUI.Ui]::Heatmap($Id, $Values, $Columns, $Height, $Min, $Max) }
# A button that has to be held, for what cannot be undone. True when it was held long enough.
function ui.hold { param([string]$Label, [string]$Icon = '', [single]$Seconds = 1, [bool]$Accent = $false) [MeGUI.Ui]::Hold($Label, $Icon, $Seconds, $Accent) }
function ui.iconButton { param([string]$Id, [string]$Icon, [string]$Tooltip = '') [MeGUI.Ui]::IconButton($Id, $Icon, $Tooltip) }
# A field that opens all icons, with a search.
function ui.iconPicker { param([string]$Label, [string]$Icon)
    $null = [MeGUI.Ui]::IconPicker($Label, [ref]$Icon)
    $Icon
}
function ui.icons { [MeGUI.Ui]::Icons }
function ui.id { param([string]$Id, [scriptblock]$Body)
    $part = [MeGUI.Ui]::Id($Id)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
function ui.image { param([uint32]$Texture, [single]$Width, [single]$Height) [MeGUI.Ui]::Image($Texture, $Width, $Height) }
function ui.input { param([string]$Label, [string]$Text, [string]$Hint = '', [MeGUI.TextFlags]$Flags = 'None')
    $null = [MeGUI.Ui]::Input($Label, [ref]$Text, $Hint, $Flags)
    $Text
}
# A text field that offers matching items while people type.
function ui.inputSuggest { param([string]$Label, [string]$Text, [string]$Hint, [string[]]$Items)
    $null = [MeGUI.Ui]::InputSuggest($Label, [ref]$Text, $Hint, $Items)
    $Text
}
# A window with speed, shapes and a picker for controls. Call it outside other windows.
function ui.inspector { param([bool]$Open)
    [MeGUI.Ui]::Inspector([ref]$Open)
    $Open
}
function ui.isPlaying { param([int]$Number = 0) [MeGUI.Ui]::IsPlaying($Number) }
# Reserves space for a widget you draw yourself with the Native.mg_draw_ functions.
function ui.item { param([string]$Id, [single]$Width, [single]$Height)
    $Rect = [Activator]::CreateInstance([System.Numerics.Vector4])
    $done = [MeGUI.Ui]::Item($Id, $Width, $Height, [ref]$Rect)
    [pscustomobject]@{ Result = $done; Rect = $Rect }
}
function ui.itemHovered { [MeGUI.Ui]::ItemHovered }
# From -1 to 1, up is 1. It goes back to 0 when it is let go.
function ui.joystick { param([string]$Label, [System.Numerics.Vector2]$At, [single]$Size = 0)
    $null = [MeGUI.Ui]::Joystick($Label, [ref]$At, $Size)
    $At
}
# A key code, or -(button + 1) for a mouse button. 0 is none.
function ui.keybind { param([string]$Label, [int]$Key)
    $null = [MeGUI.Ui]::Keybind($Label, [ref]$Key)
    $Key
}
# "Ctrl+K" drawn as keys, with a label.
function ui.keyCaps { param([string]$Keys, [string]$Label = '') [MeGUI.Ui]::KeyCaps($Keys, $Label) }
function ui.keyframes { param([System.Numerics.Vector2[]]$Keys, [single]$Time, [MeGUI.Ease]$Ease = 'InOut') [MeGUI.Ui]::Keyframes($Keys, $Time, $Ease) }
function ui.keyName { param([int]$Key) [MeGUI.Ui]::KeyName($Key) }
function ui.knob { param([string]$Label, [single]$Value, [single]$Min, [single]$Max, [string]$Format = '%.2f')
    $null = [MeGUI.Ui]::Knob($Label, [ref]$Value, $Min, $Max, $Format)
    $Value
}
function ui.leaf { param([string]$Label, [string]$Icon, [int]$Selected, [int]$Value)
    $null = [MeGUI.Ui]::Leaf($Label, $Icon, [ref]$Selected, $Value)
    $Selected
}
# A heart that pops. A count below 0 shows no number.
function ui.like { param([string]$Label, [bool]$On, [int]$Count = -1, [string]$Icon = 'heart')
    $null = [MeGUI.Ui]::Like($Label, [ref]$On, $Count, $Icon)
    $On
}
# A full-window loading screen. A negative fraction means unknown.
function ui.loading { param([string]$Title, [string]$Status = '', [single]$Fraction = -1) [MeGUI.Ui]::Loading($Title, $Status, $Fraction) }
# Controls take their value the next time they are shown.
function ui.loadState { param([string]$Path) [MeGUI.Ui]::LoadState($Path) }
function ui.loadTheme { param([string]$Path) [MeGUI.Ui]::LoadTheme($Path) }
function ui.log { param([string]$Id, [object]$Height = 0, [scriptblock]$Body)
    if ($Height -is [scriptblock]) { $Body = $Height; $Height = 0 }
    $part = [MeGUI.Ui]::Log($Id, [single]$Height)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
function ui.logLine { param([MeGUI.Level]$Level, [string]$Time, [string]$Text) [MeGUI.Ui]::LogLine($Level, $Time, $Text) }
# Controls with which the people who use your program change its look: a theme, colors, size, corners and more. What they choose stays on top of your own theme.
function ui.look { param([MeGUI.LookParts]$Parts = 'All') [MeGUI.Ui]::Look($Parts) }
function ui.lookApply { param([string]$Text) [MeGUI.Ui]::LookApply($Text) }
# A small palette button that shows these controls in a popup.
function ui.lookButton { param([MeGUI.LookParts]$Parts = 'All') [MeGUI.Ui]::LookButton($Parts) }
# Call it once before the app starts: restores what the user chose, and saves each change. Ui.LookFile(Ui.UserFile("My app", "look.txt"))
function ui.lookFile { param([string]$Path) [MeGUI.Ui]::LookFile($Path) }
# Back to the look of the program.
function ui.lookReset { [MeGUI.Ui]::LookReset() }
# What the user chose as text, to store it yourself. Empty when nothing was changed.
function ui.lookText { [MeGUI.Ui]::LookText }
# Offers only these themes.
function ui.lookThemes { param([string[]]$Names) [MeGUI.Ui]::LookThemes($Names) }
# 0 to 1, again and again.
function ui.loop { param([single]$Seconds) [MeGUI.Ui]::Loop($Seconds) }
# Returns the address of a link that was clicked, or null.
function ui.markdown { param([string]$Text) [MeGUI.Ui]::Markdown($Text) }
# What is drawn inside is cut to a shape, fades out at some sides, or both. Round goes from 0 to 100.
function ui.mask { param([MeGUI.MaskShape]$Shape, [object]$Round = 0, [object]$Fade = 'None', [object]$FadePercent = 20, [scriptblock]$Body)
    if ($Round -is [scriptblock]) { $Body = $Round; $Round = 0 } elseif ($Fade -is [scriptblock]) { $Body = $Fade; $Fade = 'None' } elseif ($FadePercent -is [scriptblock]) { $Body = $FadePercent; $FadePercent = 20 }
    $part = [MeGUI.Ui]::Mask($Shape, [single]$Round, [MeGUI.Sides]$Fade, [single]$FadePercent)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# A button that opens a menu. Fits in a header.
function ui.menu { param([string]$Label, [scriptblock]$Body)
    $part = [MeGUI.Ui]::Menu($Label)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
function ui.menuCheck { param([string]$Label, [bool]$Value, [string]$Shortcut = '')
    $null = [MeGUI.Ui]::MenuCheck($Label, [ref]$Value, $Shortcut)
    $Value
}
function ui.menuItem { param([string]$Label, [string]$Icon = '', [string]$Shortcut = '') [MeGUI.Ui]::MenuItem($Label, $Icon, $Shortcut) }
# Nothing listens before this or MicrophoneButton. Nothing is stored or sent.
function ui.microphone { param([bool]$On) [MeGUI.Ui]::Microphone($On) }
# Switches the microphone, fills with the voice, and says why when it cannot listen.
function ui.microphoneButton { param([string]$Label, [bool]$On, [bool]$Round = $false)
    $null = [MeGUI.Ui]::MicrophoneButton($Label, [ref]$On, $Round)
    $On
}
# 0 to 1, as loud as people hear it.
function ui.microphoneLevel { [MeGUI.Ui]::MicrophoneLevel }
# True while somebody speaks, also in the short pauses between words.
function ui.microphoneSpeaking { [MeGUI.Ui]::MicrophoneSpeaking }
function ui.microphoneState { [MeGUI.Ui]::MicrophoneState }
# From which level on it counts as speaking, and how much louder it is made.
function ui.microphoneTune { param([single]$Gate = 0.16, [single]$Gain = 1) [MeGUI.Ui]::MicrophoneTune($Gate, $Gain) }
function ui.modal { param([string]$Id, [string]$Title, [object]$Width = 380, [scriptblock]$Body)
    if ($Width -is [scriptblock]) { $Body = $Width; $Width = 380 }
    $part = [MeGUI.Ui]::Modal($Id, $Title, [single]$Width)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# A solid body to turn with the mouse. True when somebody turned it.
function ui.model { param([string]$Label, [MeGUI.ModelShape]$Shape, [single]$Turn, [MeGUI.ModelStyle]$Style = 'Wire', [single]$Height = 0)
    $null = [MeGUI.Ui]::Model($Label, $Shape, [ref]$Turn, $Style, $Height)
    $Turn
}
# Any of up to 32 items, one bit each.
function ui.multiCombo { param([string]$Label, [uint32]$Mask, [string[]]$Items)
    $null = [MeGUI.Ui]::MultiCombo($Label, [ref]$Mask, $Items)
    $Mask
}
function ui.muted { param([string]$Text) [MeGUI.Ui]::Muted($Text) }
function ui.navGroup { param([string]$Label) [MeGUI.Ui]::NavGroup($Label) }
function ui.nextColumn { [MeGUI.Ui]::NextColumn() }
# Pins and any controls. True when the user deleted it: remove it from your list.
function ui.node { param([int]$Node, [string]$Title, [string]$Icon, [System.Numerics.Vector2]$Position, [single]$Width, [scriptblock]$Body)
    $null = [MeGUI.Ui]::Node($Node, $Title, $Icon, [ref]$Position, $Width, [Action]{ $null = . $Body })
    $Position
}
function ui.nodeInput { param([int]$Pin, [string]$Label, [object]$Rgba = 0) [MeGUI.Ui]::NodeInput($Pin, $Label, (ConvertTo-MeGUIColor $Rgba)) }
# True when the user removed it: remove it from your list.
function ui.nodeLink { param([int]$Link, [int]$From, [int]$To) [MeGUI.Ui]::NodeLink($Link, $From, $To) }
function ui.nodeOutput { param([int]$Pin, [string]$Label, [object]$Rgba = 0) [MeGUI.Ui]::NodeOutput($Pin, $Label, (ConvertTo-MeGUIColor $Rgba)) }
# A node editor: add each Node, then each NodeLink. True when the user connected two pins.
function ui.nodes { param([string]$Id, [single]$Height, [scriptblock]$Body)
    $From = [Activator]::CreateInstance([int])
    $To = [Activator]::CreateInstance([int])
    $done = [MeGUI.Ui]::Nodes($Id, $Height, [Action]{ $null = . $Body }, [ref]$From, [ref]$To)
    [pscustomobject]@{ Result = $done; From = $From; To = $To }
}
function ui.nodeSelected { param([int]$Node) [MeGUI.Ui]::NodeSelected($Node) }
# Right after Nodes: shows every node.
function ui.nodesFit { [MeGUI.Ui]::NodesFit() }
function ui.notify { param([MeGUI.Level]$Level, [string]$Title, [string]$Text = '', [single]$Seconds = 4) [MeGUI.Ui]::Notify($Level, $Title, $Text, $Seconds) }
function ui.number { param([string]$Label, [single]$Value, [single]$Step = 1, [single]$Min = -1E+09, [single]$Max = 1E+09, [string]$Format = '%.0f')
    $null = [MeGUI.Ui]::Number($Label, [ref]$Value, $Step, $Min, $Max, $Format)
    $Value
}
# A slider from 0 to 1 that shows how much one can see through.
function ui.opacity { param([string]$Label, [single]$Value)
    $null = [MeGUI.Ui]::Opacity($Label, [ref]$Value)
    $Value
}
# In the browser. Only https:// and http://
function ui.openLink { param([string]$Address) [MeGUI.Ui]::OpenLink($Address) }
function ui.openModal { param([string]$Id) [MeGUI.Ui]::OpenModal($Id) }
function ui.openPalette { [MeGUI.Ui]::OpenPalette() }
function ui.openPopup { param([string]$Id) [MeGUI.Ui]::OpenPopup($Id) }
# Cards enter one after another on every page change. Seconds 0 turns it off.
function ui.pageMotion { param([MeGUI.Motion]$Motion, [single]$Seconds = 0.4, [single]$Stagger = 0.05) [MeGUI.Ui]::PageMotion($Motion, $Seconds, $Stagger) }
# Page numbers from 1 to .
function ui.pages { param([string]$Id, [int]$Page, [int]$Count)
    $null = [MeGUI.Ui]::Pages($Id, [ref]$Page, $Count)
    $Page
}
# A searchable list of everything your app can do. Ctrl+K opens it. Use it every frame, outside windows, and add commands while it is open.
function ui.palette { param([object]$Hint = '', [scriptblock]$Body)
    if ($Hint -is [scriptblock]) { $Body = $Hint; $Hint = '' }
    $part = [MeGUI.Ui]::Palette([string]$Hint)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# A card with a fixed height that scrolls. Height 0 fills the space left.
function ui.panel { param([string]$Title, [object]$Icon = '', [object]$Height = 0, [scriptblock]$Body)
    if ($Icon -is [scriptblock]) { $Body = $Icon; $Icon = '' } elseif ($Height -is [scriptblock]) { $Body = $Height; $Height = 0 }
    $part = [MeGUI.Ui]::Panel($Title, [string]$Icon, [single]$Height)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# Adds the text of a theme file to the themes.
function ui.parseTheme { param([string]$Name, [string]$Text) [MeGUI.Ui]::ParseTheme($Name, $Text) }
# A password with a button that shows it, and how good it is.
function ui.password { param([string]$Label, [string]$Password, [string]$Hint = '')
    $null = [MeGUI.Ui]::Password($Label, [ref]$Password, $Hint)
    $Password
}
# 0 is empty, 1 is easy to guess, 4 is very good.
function ui.passwordStrength { param([string]$Password) [MeGUI.Ui]::PasswordStrength($Password) }
# A picture with two lines.
function ui.person { param([string]$Name, [string]$Detail = '', [MeGUI.Presence]$Presence = 'Nothing') [MeGUI.Ui]::Person($Name, $Detail, $Presence) }
# A code of digits, one box for each.
function ui.pin { param([string]$Label, [string]$Code, [int]$Digits = 6, [MeGUI.TextFlags]$Flags = 'None')
    $null = [MeGUI.Ui]::Pin($Label, [ref]$Code, $Digits, $Flags)
    $Code
}
# Plays a built-in sound or one of your own. Pan is -1 (left) to 1 (right). Returns its number, or 0 if there is no such sound.
function ui.play { param([string]$Sound, [single]$Volume = 1, [single]$Pitch = 1, [single]$Pan = 0) [MeGUI.Ui]::Play($Sound, $Volume, $Pitch, $Pan) }
# The buttons and the time of a song, in seconds. You play it.
function ui.player { param([string]$Id, [string]$Title, [string]$Artist, [single]$Position, [single]$Length, [bool]$Playing)
    $null = [MeGUI.Ui]::Player($Id, $Title, $Artist, [ref]$Position, $Length, [ref]$Playing)
    $Position, $Playing
}
function ui.playLoop { param([string]$Sound, [single]$Volume = 1, [single]$Pitch = 1, [single]$Pan = 0) [MeGUI.Ui]::PlayLoop($Sound, $Volume, $Pitch, $Pan) }
function ui.plotBars { param([string]$Id, [single[]]$Values, [single]$Min = 0, [single]$Max = 0, [single]$Height = 130) [MeGUI.Ui]::PlotBars($Id, $Values, $Min, $Max, $Height) }
# Equal min and max fit the data.
function ui.plotLine { param([string]$Id, [single[]]$Values, [single]$Min = 0, [single]$Max = 0, [single]$Height = 130) [MeGUI.Ui]::PlotLine($Id, $Values, $Min, $Max, $Height) }
function ui.popup { param([string]$Id, [object]$Width = 200, [scriptblock]$Body)
    if ($Width -is [scriptblock]) { $Body = $Width; $Width = 200 }
    $part = [MeGUI.Ui]::Popup($Id, [single]$Width)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# The forms and blocks that are built in.
function ui.presets { [MeGUI.Ui]::Presets }
# A plan to choose. With a badge it stands out, and an item that begins with - is not in it. True when its button was clicked.
function ui.price { param([string]$Label, [string]$Price, [string]$Per, [string]$Button, [string]$Badge, [string[]]$Items) [MeGUI.Ui]::Price($Label, $Price, $Per, $Button, $Badge, $Items) }
function ui.primitives { [MeGUI.Ui]::Primitives }
function ui.profile { param([string]$Name, [string]$Detail = '') [MeGUI.Ui]::Profile($Name, $Detail) }
function ui.progress { param([string]$Label, [single]$Fraction) [MeGUI.Ui]::Progress($Label, $Fraction) }
# 0 to 1 and back.
function ui.pulse { param([single]$Seconds) [MeGUI.Ui]::Pulse($Seconds) }
# A QR code for up to 666 bytes.
function ui.qr { param([string]$Label, [string]$Text, [single]$Size = 0) [MeGUI.Ui]::Qr($Label, $Text, $Size) }
function ui.quit { [MeGUI.Ui]::Quit() }
function ui.quote { param([string]$Text, [string]$Who = '') [MeGUI.Ui]::Quote($Text, $Who) }
# Several qualities of one thing. most 0 is the largest one.
function ui.radar { param([string]$Label, [string[]]$Names, [single[]]$Values, [single]$Most = 0, [single]$Height = 0) [MeGUI.Ui]::Radar($Label, $Names, $Values, $Most, $Height) }
function ui.radio { param([string]$Label, [int]$Current, [int]$Value)
    $null = [MeGUI.Ui]::Radio($Label, [ref]$Current, $Value)
    $Current
}
function ui.range { param([string]$Label, [single]$Low, [single]$High, [single]$Min, [single]$Max, [string]$Format = '%.0f')
    $null = [MeGUI.Ui]::Range($Label, [ref]$Low, [ref]$High, $Min, $Max, $Format)
    $Low, $High
}
# Stars.
function ui.rating { param([string]$Label, [int]$Value, [int]$Most = 5)
    $null = [MeGUI.Ui]::Rating($Label, [ref]$Value, $Most)
    $Value
}
function ui.redo { [MeGUI.Ui]::Redo() }
# Adds a background of your own: vec3 effect(vec2 uv, float aspect, float time). See mg_effect_register in megui.h.
function ui.registerEffect { param([string]$Name, [string]$Shader) [MeGUI.Ui]::RegisterEffect($Name, $Shader) }
function ui.registerIcon { param([string]$Name, [string]$SvgPath) [MeGUI.Ui]::RegisterIcon($Name, $SvgPath) }
function ui.replay { param([string]$Id) [MeGUI.Ui]::Replay($Id) }
# Rings like those of a fitness watch, up to 6. 1 is a full round, more than 1 goes around again.
function ui.rings { param([string]$Id, [single]$Height, [System.Collections.IDictionary]$Parts)
    $all = [System.ValueTuple[string, single][]]@(foreach ($i in $Parts.GetEnumerator()) { [System.ValueTuple[string, single]]::new($i.Key, $i.Value) })
    [MeGUI.Ui]::Rings($Id, $Height, $all)
}
# The next items share one line equally.
function ui.row { param([int]$Count, [scriptblock]$Body)
    $part = [MeGUI.Ui]::Row($Count)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# Saves every control's value. Passwords are left out.
function ui.saveState { param([string]$Path) [MeGUI.Ui]::SaveState($Path) }
# Writes the look to a small text file.
function ui.saveTheme { param([string]$Path) [MeGUI.Ui]::SaveTheme($Path) }
# Writes the frame that ends next to a PNG file.
function ui.screenshot { param([string]$Path) [MeGUI.Ui]::Screenshot($Path) }
function ui.scroll { param([string]$Id, [object]$Height = 0, [scriptblock]$Body)
    if ($Height -is [scriptblock]) { $Body = $Height; $Height = 0 }
    $part = [MeGUI.Ui]::Scroll($Id, [single]$Height)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
function ui.search { param([string]$Id, [string]$Text, [string]$Hint = 'Search')
    $null = [MeGUI.Ui]::Search($Id, [ref]$Text, $Hint)
    $Text
}
# One of a few choices, side by side, up to 12.
function ui.segmented { param([string]$Label, [int]$Index, [string[]]$Items)
    $null = [MeGUI.Ui]::Segmented($Label, [ref]$Index, $Items)
    $Index
}
function ui.selectable { param([string]$Label, [bool]$Selected, [string]$Icon = '') [MeGUI.Ui]::Selectable($Label, $Selected, $Icon) }
function ui.separator { [MeGUI.Ui]::Separator() }
function ui.setSound { param([int]$Number, [single]$Volume, [single]$Pitch = 1, [single]$Pan = 0) [MeGUI.Ui]::SetSound($Number, $Volume, $Pitch, $Pan) }
# A gear on the previous toggle, checkbox or card that opens more options.
function ui.settings { param([scriptblock]$Body)
    $part = [MeGUI.Ui]::Settings()
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
function ui.shortcut { param([int]$Key, [MeGUI.Mods]$Mods = 'None') [MeGUI.Ui]::Shortcut($Key, $Mods) }
function ui.sidebar { param([object]$Style = 'Full', [object]$Width = 0, [scriptblock]$Body)
    if ($Style -is [scriptblock]) { $Body = $Style; $Style = 'Full' } elseif ($Width -is [scriptblock]) { $Body = $Width; $Width = 0 }
    $part = [MeGUI.Ui]::Sidebar([MeGUI.SidebarStyle]$Style, [single]$Width)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
function ui.sidebarBottom { [MeGUI.Ui]::SidebarBottom() }
# Holds the place of something that is still loading. Width 0 fills, height 0 is the usual one.
function ui.skeleton { param([MeGUI.SkeletonKind]$Kind = 'Text', [single]$Width = 0, [single]$Height = 0) [MeGUI.Ui]::Skeleton($Kind, $Width, $Height) }
function ui.sliderVertical { param([string]$Label, [single]$Value, [single]$Min, [single]$Max, [single]$Height = 160, [string]$Format = '%.2f')
    $null = [MeGUI.Ui]::SliderVertical($Label, [ref]$Value, $Min, $Max, $Height, $Format)
    $Value
}
# An inventory. An empty icon is an empty place, and counts may be null.
function ui.slots { param([string]$Label, [string[]]$Icons, [int]$Selected, [int]$Columns = 0, [int[]]$Counts = @())
    $null = [MeGUI.Ui]::Slots($Label, $Icons, [ref]$Selected, $Columns, $Counts)
    $Selected
}
# A sound that is built in, such as success, pop or coin.
function ui.sound { param([string]$Name, [single]$Volume = 1, [single]$Pitch = 1, [single]$Pan = 0) [MeGUI.Ui]::Sound($Name, $Volume, $Pitch, $Pan) }
function ui.soundLevel { [MeGUI.Ui]::SoundLevel }
# Other sounds for all controls: usual, soft, wood, mechanical, glass, bubbles, arcade, messages only, none.
function ui.soundPack { param([string]$Name) [MeGUI.Ui]::SoundPack($Name) }
function ui.soundPacks { [MeGUI.Ui]::SoundPacks }
# The sounds that are there without a file.
function ui.sounds { [MeGUI.Ui]::Sounds }
# Music or the sound of a place, over and over. "" is silence.
function ui.soundtrack { param([string]$Name, [single]$Volume = 0.5) [MeGUI.Ui]::Soundtrack($Name, $Volume) }
function ui.soundtracks { [MeGUI.Ui]::Soundtracks }
function ui.soundVolume { param([single]$Volume) [MeGUI.Ui]::SoundVolume($Volume) }
function ui.space { param([single]$Height) [MeGUI.Ui]::Space($Height) }
function ui.spinner { param([single]$Size = 22) [MeGUI.Ui]::Spinner($Size) }
# Two panes with a draggable divider. Call SplitNext between them.
function ui.split { param([string]$Id, [single]$Ratio, [object]$Vertical = $false, [object]$Height = 0, [scriptblock]$Body)
    if ($Vertical -is [scriptblock]) { $Body = $Vertical; $Vertical = $false } elseif ($Height -is [scriptblock]) { $Body = $Height; $Height = 0 }
    $part = [MeGUI.Ui]::Split($Id, [ref]$Ratio, [bool]$Vertical, [single]$Height)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
    $Ratio
}
function ui.splitNext { [MeGUI.Ui]::SplitNext() }
function ui.spring { param([string]$Id, [single]$Target, [single]$Stiffness = 200, [single]$Damping = 18) [MeGUI.Ui]::Spring($Id, $Target, $Stiffness, $Damping) }
function ui.stat { param([string]$Label, [string]$Value, [string]$Change = '', [MeGUI.Level]$Level = 'Success', [single[]]$History = @()) [MeGUI.Ui]::Stat($Label, $Value, $Change, $Level, $History) }
# A number between - and +.
function ui.stepper { param([string]$Label, [single]$Value, [single]$Min = 0, [single]$Max = 100, [single]$Step = 1, [string]$Format = '%.0f')
    $null = [MeGUI.Ui]::Stepper($Label, [ref]$Value, $Min, $Max, $Step, $Format)
    $Value
}
# Where somebody is in a process. = the number of items: all done.
function ui.steps { param([string]$Id, [int]$Current, [string[]]$Items)
    $null = [MeGUI.Ui]::Steps($Id, [ref]$Current, $Items)
    $Current
}
# Number 0 stops everything.
function ui.stopSound { param([int]$Number = 0, [single]$FadeSeconds = 0) [MeGUI.Ui]::StopSound($Number, $FadeSeconds) }
# A menu inside a menu or popup.
function ui.submenu { param([string]$Label, [object]$Icon = '', [scriptblock]$Body)
    if ($Icon -is [scriptblock]) { $Body = $Icon; $Icon = '' }
    $part = [MeGUI.Ui]::Submenu($Label, [string]$Icon)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
# One of several colors, each 0xRRGGBBAA.
function ui.swatches { param([string]$Label, [uint32[]]$Colors, [int]$Index)
    $null = [MeGUI.Ui]::Swatches($Label, $Colors, [ref]$Index)
    $Index
}
function ui.table { param([string]$Id, [single]$Height, [string[]]$Headers, [scriptblock]$Body)
    $part = [MeGUI.Ui]::Table($Id, $Height, $Headers)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
}
function ui.tableRow { param([bool]$Selected = $false) [MeGUI.Ui]::TableRow($Selected) }
# For the rows that follow.
function ui.tableRowHeight { param([single]$Height) [MeGUI.Ui]::TableRowHeight($Height) }
# The column the user sorted by, or -1. Sort your data, then add rows.
function ui.tableSort { [MeGUI.Ui]::TableSort() }
function ui.tabs { param([string]$Id, [int]$Current, [string[]]$Items)
    $null = [MeGUI.Ui]::Tabs($Id, [ref]$Current, $Items)
    $Current
}
function ui.textArea { param([string]$Id, [string]$Text, [single]$Height = 0, [MeGUI.TextFlags]$Flags = 'None')
    $null = [MeGUI.Ui]::TextArea($Id, [ref]$Text, $Height, $Flags)
    $Text
}
# shimmer, wave, rainbow, type or gradient. Size 0 is normal.
function ui.textEffect { param([string]$Text, [string]$Effect, [single]$Size = 0) [MeGUI.Ui]::TextEffect($Text, $Effect, $Size) }
function ui.theme { param([string]$Name) [MeGUI.Ui]::Theme($Name) }
# Controls for every color and size of the theme, and a button that copies them as code.
function ui.themeEditor { [MeGUI.Ui]::ThemeEditor() }
# "Nature", "Work" and so on. "Yours" for themes the program added.
function ui.themeGroup { param([string]$Theme) [MeGUI.Ui]::ThemeGroup($Theme) }
function ui.themes { [MeGUI.Ui]::Themes }
# The theme that is used now, as the text of a theme file.
function ui.themeText { [MeGUI.Ui]::ThemeText }
# A line that runs through, in pixels a second. It waits while the mouse is on it.
function ui.ticker { param([string]$Id, [string]$Text, [single]$Speed = 50) [MeGUI.Ui]::Ticker($Id, $Text, $Speed) }
# A large switch with an icon, for a row of them.
function ui.tile { param([string]$Label, [string]$Icon, [bool]$Value, [string]$Detail = '')
    $null = [MeGUI.Ui]::Tile($Label, $Icon, [ref]$Value, $Detail)
    $Value
}
function ui.time { [MeGUI.Ui]::Time }
# Length is in seconds. Add tracks with clips and keys. True when the user moved the time.
function ui.timeline { param([string]$Id, [single]$Time, [single]$Length, [single]$Height, [scriptblock]$Body)
    $null = [MeGUI.Ui]::Timeline($Id, [ref]$Time, $Length, $Height, [Action]{ $null = . $Body })
    $Time
}
function ui.title { param([string]$Title, [string]$Subtitle = '') [MeGUI.Ui]::Title($Title, $Subtitle) }
function ui.toggle { param([string]$Label, [bool]$Value)
    $null = [MeGUI.Ui]::Toggle($Label, [ref]$Value)
    $Value
}
# Tooltip for the previous item.
function ui.tooltip { param([string]$Text) [MeGUI.Ui]::Tooltip($Text) }
function ui.track { param([string]$Label, [string]$Icon = '') [MeGUI.Ui]::Track($Label, $Icon) }
function ui.trackKey { param([string]$Id, [single]$Time)
    $null = [MeGUI.Ui]::TrackKey($Id, [ref]$Time)
    $Time
}
# A tree branch. Check Open before adding children.
function ui.tree { param([string]$Label, [string]$Icon, [int]$Selected, [int]$Value, [scriptblock]$Body)
    $part = [MeGUI.Ui]::Tree($Label, $Icon, [ref]$Selected, $Value)
    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }
    $Selected
}
# A number with its history. A change that begins with - is red.
function ui.trend { param([string]$Label, [string]$Value, [string]$Change, [single[]]$History) [MeGUI.Ui]::Trend($Label, $Value, $Change, $History) }
# What happened in the last frame, for your own audio engine.
function ui.uiEvent { [MeGUI.Ui]::UiEvent }
# Another sound for something people do. Empty is silence, null the usual one.
function ui.uiSound { param([MeGUI.SoundEvent]$E, [string]$Sound) [MeGUI.Ui]::UiSound($E, $Sound) }
# The controls play sounds. 0 is off, which is how it starts.
function ui.uiSounds { param([single]$Volume) [MeGUI.Ui]::UiSounds($Volume) }
# Takes back the last drag, click or stretch of typing. The control then reports a change. False if there was nothing to undo.
function ui.undo { [MeGUI.Ui]::Undo() }
# Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z for every control. Call it every frame.
function ui.undoKeys { [MeGUI.Ui]::UndoKeys() }
# A path in the settings folder of the current user. The folder is made if needed.
function ui.userFile { param([string]$App, [string]$Name) [MeGUI.Ui]::UserFile($App, $Name) }
function ui.version { [MeGUI.Ui]::Version }
# Bars that move with the sound.
function ui.visualizer { param([string]$Id, [int]$Bands = 32, [single]$Height = 64) [MeGUI.Ui]::Visualizer($Id, $Bands, $Height) }
# Shows who speaks. The level goes from 0 to 1, below 0 it is the microphone of this computer. True while they speak.
function ui.voice { param([string]$Label, [string]$Detail = '', [single]$Level = -1, [MeGUI.VoiceStyle]$Style = 'Ring', [single]$Height = 0) [MeGUI.Ui]::Voice($Label, $Detail, $Level, $Style, $Height) }
# A drum to turn, as on phones.
function ui.wheel { param([string]$Label, [string[]]$Items, [int]$Index, [single]$Height = 0)
    $null = [MeGUI.Ui]::Wheel($Label, $Items, [ref]$Index, $Height)
    $Index
}
# Minimize and close buttons. True when close was clicked.
function ui.windowControls { [MeGUI.Ui]::WindowControls() }
function ui.windowEffect { param([string]$Effect, [single]$Opacity = 1) [MeGUI.Ui]::WindowEffect($Effect, $Opacity) }
# How much one sees of the next window and everything in it, from 0 to 1.
function ui.windowOpacity { param([single]$Opacity) [MeGUI.Ui]::WindowOpacity($Opacity) }
function ui.windowPosition { param([single]$X, [single]$Y) [MeGUI.Ui]::WindowPosition($X, $Y) }
function ui.zoom { param([single]$Factor) [MeGUI.Ui]::Zoom($Factor) }

Export-ModuleMember -Function 'ui.*'
