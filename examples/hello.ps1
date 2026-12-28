Import-Module "$PSScriptRoot/../MeGUI"

$enabled = $true
$volume = 0.6
$name = ''

ui.run 'Hello MeGUI' 460 380 {
    ui.window 'Hello' {
        ui.header {
            ui.title 'Hello MeGUI' 'Your first window'
            ui.headerRight
            ui.windowControls
        }
        ui.content {
            $enabled = ui.card 'Sound' 'volume' $enabled {
                $volume = ui.slider 'Volume' $volume 0 1
            }
            ui.card 'Profile' 'user' {
                $name = ui.input 'Name' $name 'Type your name'
                if (ui.button 'Say hello' Accent) {
                    ui.notify Success 'Hello!' $(if ($name) { $name } else { 'Nice to meet you.' })
                }
            }
        }
    }
}
