# Pages, charts, the controls of 1.13 and a preset.
Import-Module "$PSScriptRoot/../MeGUI"

$page = 'home'; $started = $false
$music = $true; $volume = 0.6; $near = 20; $far = 80; $more = $false; $stars = 4
$name = 'Nova'; $season = 'Summer'; $view = 1; $code = ''; $secret = ''; $wifi = $true
$life = 80; $slot = 0; $question = -1; $background = 'aurora'
$visitors = 12, 18, 14, 25, 31, 28, 40
$account = [MeGUI.Form]::Parse('account', (ui.presets | Where-Object Name -EQ 'Create an account').Text)

ui.run 'MeGUI for PowerShell' 1000 680 {
    if (-not $started) { $started = $true; $null = ui.theme 'rose'; ui.pageMotion Up }
    ui.background $background
    ui.window 'Showcase' {
        ui.sidebar {
            ui.brand 'MeGUI' 'for PowerShell' 'planet'
            $page = ui.nav 'Home' 'home' $page 'home'
            $page = ui.nav 'Controls' 'sliders' $page 'controls'
            $page = ui.nav 'Games' 'gamepad' $page 'games'
            $page = ui.nav 'A form' 'layout' $page 'form'
            $page = ui.nav 'Look' 'palette' $page 'look'
        }
        ui.header {
            ui.title (Get-Culture).TextInfo.ToTitleCase($page)
            ui.headerRight
            ui.windowControls
        }
        ui.content {
            switch ($page) {
                'home' {
                    ui.row 3 {
                        ui.stat 'Visitors' '1,284' '+12%' Success $visitors
                        ui.stat 'Sales' '$3,120' '+4%'
                        ui.stat 'Errors' '3' '-2' Warning
                    }
                    ui.card 'This week' 'chart' {
                        ui.chart 'visitors' 200 { ui.plot Area 'Visitors' $visitors }
                    }
                }
                'controls' {
                    ui.columns 2 {
                        ui.card 'Sound' 'volume' {
                            $music = ui.toggle 'Music' $music
                            $volume = ui.slider 'Volume' $volume 0 1
                            $near, $far = ui.range 'Distance' $near $far 0 100
                            $more = ui.fold 'More options' $more { $stars = ui.rating 'Quality' $stars }
                        }
                        ui.nextColumn
                        ui.card 'You' 'user' {
                            $name = ui.input 'Name' $name
                            $season = ui.combo 'Season' $season 'Spring', 'Summer', 'Autumn', 'Winter'
                            $view = ui.segmented 'View' $view 'Day', 'Week', 'Month'
                            $code = ui.pin 'Code' $code 4
                            $secret = ui.password 'New password' $secret
                            $wifi = ui.tile 'Wi-Fi' 'wifi' $wifi 'Home'
                        }
                    }
                }
                'games' {
                    ui.columns 2 {
                        ui.card 'Player' 'gamepad' {
                            ui.health 'Health' $life
                            $slot = ui.slots 'Bag' ('sword', 'heart', '', 'key') $slot 4 (1, 5, 0, 2)
                            if (ui.hold 'Hold to take damage' 'zap') { $life = [Math]::Max(0, $life - 15) }
                        }
                        ui.nextColumn
                        ui.card 'Skills' 'star' {
                            ui.radar 'Skills' ('Speed', 'Power', 'Luck', 'Mind', 'Craft') (8, 5, 3, 9, 6)
                            $question = ui.faq 'Help' ('How do I save?', 'Can I trade?') ('It happens on its own.', 'At the harbor.') $question
                        }
                    }
                }
                'form' { $account.Show() }
                'look' {
                    ui.card 'Look' 'palette' {
                        ui.look
                        $background = ui.backgroundPicker 'Background' $background
                    }
                }
            }
        }
    }
    foreach ($control in $account.Events) {
        if ($account.Gives($control) -eq 'click') { ui.notify Success "$control was clicked" }
    }
}
