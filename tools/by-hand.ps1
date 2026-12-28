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
