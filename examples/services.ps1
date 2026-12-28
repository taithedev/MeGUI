# The services and programs of this computer in a window. It only reads.
Import-Module "$PSScriptRoot/../MeGUI"

$page = 'services'
$find = ''
$only = $true
$started = $false
$services = @(Get-Service -ErrorAction SilentlyContinue)
$programs = @(Get-Process | Sort-Object WorkingSet64 -Descending | Select-Object -First 100)
$top = $programs | Select-Object -First 5

ui.run 'This computer' 1000 680 {
    if (-not $started) { $started = $true; $null = ui.theme 'ocean'; ui.pageMotion Up }
    ui.window 'Computer' {
        ui.sidebar {
            ui.brand 'This computer' 'PowerShell' 'server'
            $page = ui.nav 'Services' 'settings' $page 'services'
            $page = ui.nav 'Programs' 'cpu' $page 'programs'
        }
        ui.header {
            ui.title $(if ($page -eq 'services') { 'Services' } else { 'Programs' })
            ui.headerRight
            $find = ui.search 'find' $find
            if (ui.button 'Refresh' Accent 'refresh') {
                $services = @(Get-Service -ErrorAction SilentlyContinue)
                $programs = @(Get-Process | Sort-Object WorkingSet64 -Descending | Select-Object -First 100)
                ui.notify Success 'Refreshed'
            }
            ui.windowControls
        }
        ui.content {
            if ($page -eq 'services') {
                $only = ui.toggle 'Only those that run' $only
                $rows = @($services.Where({ $_.DisplayName -like "*$find*" -and (-not $only -or $_.Status -eq 'Running') }))
                ui.list 'services' 0 $rows.Count 26 {
                    $s = $rows[$args[0]]
                    ui.badge $s.DisplayName "$($s.Status)" $(if ($s.Status -eq 'Running') { 'Success' } else { 'Info' })
                }
            } else {
                ui.card 'Memory' 'chart' {
                    $parts = [ordered]@{}
                    foreach ($p in $top) { $parts["$($p.Name) $($p.Id)"] = $p.WorkingSet64 / 1MB }
                    ui.donut 'memory' 160 $parts
                }
                $rows = @($programs.Where({ $_.Name -like "*$find*" }))
                ui.list 'programs' 0 $rows.Count 26 {
                    $p = $rows[$args[0]]
                    ui.badge $p.Name ('{0:N0} MB' -f ($p.WorkingSet64 / 1MB))
                }
            }
        }
    }
}
