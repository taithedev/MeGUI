# Tests without a window: pwsh tests/tests.ps1, and powershell -File tests/tests.ps1
$ErrorActionPreference = 'Stop'
Import-Module "$PSScriptRoot/../MeGUI/MeGUI.psd1" -Force
$script:checks = 0; $script:failed = 0
function Check([bool]$Ok, [string]$What) { $script:checks++; if (-not $Ok) { $script:failed++; Write-Host "  FAILED $What" } }
$old = $PSVersionTable.PSVersion.Major -lt 6
$native = [MeGUI.Ui].Assembly.GetType('MeGUI.Native')
if ($old) { Add-Type -Namespace T -Name N -MemberDefinition '[DllImport("megui_native")] public static extern int mg_embed_init(IntPtr o);' }
else { Add-Type -Namespace T -Name N -MemberDefinition '[System.Runtime.InteropServices.DllImport("megui_native")] public static extern int mg_embed_init(System.IntPtr o);' }
Check ([T.N]::mg_embed_init([IntPtr]::Zero) -eq 1) 'starts without a window'
# in a module of its own, as the functions of MeGUI are, so that the blocks keep the variables of this script
$null = New-Module {
    function Page([scriptblock]$Body, [int]$Times = 1) {
        for ($k = 0; $k -lt $Times; $k++) {
            [MeGUI.Native]::mg_frame_begin(800, 900, 1, 1 / 60)
            ui.window 'W' 600 880 { ui.content { $null = . $Body } }
            [MeGUI.Native]::mg_frame_end()
        }
    }
}
Check ((ui.version) -eq '1.14.0' -and (ui.themes).Count -eq 316 -and (ui.backgrounds).Count -eq 182 -and @(ui.icons).Count -eq 913) 'names'
$v = @{ on = $false; card = $true; volume = 5; whole = 3; text = ('h' + [char]0xE9 + 'llo ' + [char]0x20AC); pick = 1; color = 'Green'; mask = 3; low = 2; high = 8; day = [datetime]'2026-12-24'; rgba = '#22C55EFF'; vec = 1, 2, 3; page = 'home'; tab = 1 }
$controls = {
    $v.card = ui.card 'Card' 'home' $v.card {
        $script:rect = (ui.item 'mark' 0 10).Rect
        $v.on = ui.toggle 'Toggle' $v.on
        $v.volume = ui.slider 'Slider' $v.volume 0 10
        $v.whole = ui.slider.int 'Whole' $v.whole 0 10
        $v.text = ui.input 'Text' $v.text
        $v.pick = ui.combo 'Items' $v.pick 'a', 'b', 'c'
        $v.color = ui.combo 'Color' $v.color 'Red', 'Green'
        $v.mask = ui.multiCombo 'Many' $v.mask 'a', 'b', 'c'
        $v.low, $v.high = ui.range 'Range' $v.low $v.high 0 10
        $v.day = ui.date 'Day' $v.day
        $v.rgba = ui.color 'Tint' $v.rgba
        $v.vec = ui.vector 'Place' $v.vec
        $v.page = ui.nav 'Home' 'home' $v.page 'home'
        $v.page = ui.nav 'More' 'star' $v.page 'more'
    }
}
Page $controls 20
Check (-not $v.on -and $v.card -and $v.volume -eq 5 -and $v.whole -eq 3 -and $v.text -eq ('h' + [char]0xE9 + 'llo ' + [char]0x20AC) -and $v.pick -eq 1 -and $v.color -eq 'Green' -and $v.mask -eq 3 -and $v.low -eq 2 -and $v.high -eq 8 -and $v.day -eq [datetime]'2026-12-24' -and $v.rgba -eq '#22C55EFF' -and "$($v.vec)" -eq '1 2 3' -and $v.page -eq 'home') "drawing changes nothing"
Check ((ui.primitives) -gt 50) 'something was drawn'
[MeGUI.Native]::mg_input_mouse($rect.X + 20, $rect.Y + 29); Page $controls
[MeGUI.Native]::mg_input_button(0, 1); Page $controls
[MeGUI.Native]::mg_input_button(0, 0); Page $controls
Check $v.on 'a click on the switch comes back'

# blocks: variables, order, output, closed parts and mistakes
$order = @(); $plain = 0
Page { $order += 1; ui.card 'A' { $order += 2; ui.row 2 { $order += 3; $plain = 7; 'a text that nobody wants'; ui.button 'x' }; $order += 4 }; ui.popup 'never' { $order += 99 } }
Check ("$order" -eq '1 2 3 4' -and $plain -eq 7) "blocks run in order and keep variables: $order, $plain"
$got = $true
Page { $got = ui.card 'B' '' $got { ui.button 'x'; 5; 'text' } }
Check ($got -is [bool] -and $got) 'what a block writes does not get into the value'
$open = $false; $inside = 0
Page { $open = ui.fold 'More' $open { $inside++ } } 3
Check (-not $open -and $inside -eq 0) 'a closed fold skips its block'
$open = $true
Page { $open = ui.fold 'More' $open { $inside++ } } 20
Check ($open -and $inside -gt 0) 'an open one runs it'
$caught = $false
Page { try { ui.card 'Broken' { throw 'stop' } } catch { $caught = "$_" -eq 'stop' } }
Page $controls
Check ($caught -and (ui.primitives) -gt 50) 'a mistake inside closes the part'

# the controls of 1.13 and what takes lists, colors and blocks at the end
$n = @{ part = 1; code = '12'; secret = 'abc'; hour = 9; minute = 30; asked = -1; slot = 1; stick = [System.Numerics.Vector2]::Zero; tab = 0; clicked = $false; rows = 0 }
Page {
    $n.part = ui.segmented 'Size' $n.part 'S', 'M', 'L'
    $n.code = ui.pin 'Code' $n.code 4
    $n.secret = ui.password 'Password' $n.secret
    $n.hour, $n.minute = ui.clock 'Time' $n.hour $n.minute
    $y, $m, $d = ui.calendar 'Day' 2026 12 24
    $n.stick = ui.joystick 'Move' $n.stick
    $n.asked = ui.faq 'Help' ('How?', 'Why?') ('Like this', 'Because') $n.asked
    $n.slot = ui.slots 'Bag' ('sword', '', 'heart') $n.slot 0 (1, 0, 5)
    if (ui.hold 'Delete' 'trash') { $n.clicked = $true }
    if (ui.price 'Plus' '$4' 'a month' 'Choose' 'Popular' ('All themes', '-Support')) { $n.clicked = $true }
    ui.bubble 'Hello' $true 'Nova' '10:02'
    ui.countdown 'Starts' 3700
    ui.ticker 'news' 'Hello'
    ui.activity 'log' 0 ('Built | all | now')
    ui.qr 'Link' 'https://example.com'
    ui.health 'Life' 20
    $n.new = (ui.stepper 'Count' 3 0 9) -eq 3 -and (ui.like 'Like' $true 4) -and (ui.wheel 'Wheel' ('a', 'b', 'c') 2) -eq 2 -and (ui.model 'Body' Gem 20) -eq 20 -and -not (ui.microphoneButton 'Mic' $false) -and -not (ui.voice 'Ada' '' 0 Orb)
    ui.mask Star 20 Left { ui.muted 'Cut' }
    ui.radar 'Skills' ('Speed', 'Power', 'Luck') (3, 5, 2)
    ui.levels 'Level' (0.2, 0.9) 0 Dots
    ui.levels 'Now'
    ui.donut 'Parts' 120 ([ordered]@{ A = 2; B = 1 })
    ui.plotLine 'line' (1, 2, 3)
    ui.stat 'Players' '128' '+12%' Success (1, 2, 3)
    ui.chart 'c' 120 { ui.plot Area 'Visitors' (1, 3, 2) '#FF7A3D' }
    ui.style Accent '#FF7A3D' { ui.button 'Orange' Accent }
    ui.style Gap 4 { ui.text 'Tight' '#22C55E' }
    ui.panel 'Panel' { ui.text 'x' }
    ui.scroll 'long' 80 { foreach ($i in 1..5) { ui.text "$i" } }
    ui.list 'rows' 60 1000 20 { ui.text "Row $($args[0])"; $n.rows++ }
    ui.table 't' 80 ('A', 'B') { ui.cell '1'; ui.cell '2' Warning }
    ui.dock 'd' 120 { ui.dockPanel 'One' { ui.text '1' }; ui.dockPanel 'Two' 'star' Right { ui.text '2' } }
    $n.tab = ui.tabBar 'bar' $n.tab ([ordered]@{ Home = 'home'; You = 'user' })
} 10
Check ($n.part -eq 1 -and $n.code -eq '12' -and $n.secret -eq 'abc' -and $n.hour -eq 9 -and $n.minute -eq 30 -and "$y $m $d" -eq '2026 12 24' -and $n.asked -eq -1 -and $n.slot -eq 1 -and -not $n.clicked -and $n.new -and $n.tab -eq 0) 'the new controls change nothing on their own'
Check ($n.rows -gt 0 -and $n.rows -lt 200) "a list draws only what you see: $($n.rows)"

# forms, presets, sounds, themes and colors
Check ((ui.presets).Count -eq 200 -and @(ui.presets | Where-Object Whole).Count -eq 119) 'presets'
$form = [MeGUI.Form]::Parse('f', "megui form 1`nform title=T size=300,200`nbutton go at=0,0 size=100,30 text=Go`ninput who at=0,40 size=200,0 text=Name value=Nova`n")
Page { $null = $form.Show() }
Check ($form.Text('who') -eq 'Nova' -and -not $form.Event('go') -and $form.Set('who', 'Ada') -and $form.Text('who') -eq 'Ada') 'a form'
Check ((ui.soundtracks).Count -eq 43 -and (ui.soundPack 'arcade') -and (ui.soundPack 'usual') -and -not (ui.soundPack 'nope')) 'sounds'
Check ((ui.parseTheme 'mine' (ui.themeText)) -and (ui.themes) -contains 'mine' -and (ui.theme 'mine')) 'themes'
ui.themeColor Accent '#22C55E'
Check ((ui.themeColor Accent) -eq 583360255) 'colors'
ui.themeColor Accent 0xFF7A3DFF
Check ((ui.themeColor Accent) -eq 4286201343) 'a color as a number'
$bad = $false; try { ui.themeColor Accent 'red-ish' } catch { $bad = $true }
Check $bad 'a wrong color says so'
$exported = (Get-Module MeGUI).ExportedFunctions.Count
Check ($exported -eq 284 -and -not (Get-Command ConvertTo-MeGUIColor -ErrorAction Ignore)) "exports $exported functions"
"$checks checks, $failed failed on PowerShell $($PSVersionTable.PSVersion)"
exit [int]($failed -gt 0)
