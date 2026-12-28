# Writes MeGUI/MeGUI.psm1 and MeGUI.psd1 from the functions in MeGUI.dll and tools/by-hand.ps1:
#   pwsh tools/generate.ps1 [path of MeGUI.xml with the descriptions]
param([string]$Docs)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$ui = [Reflection.Assembly]::LoadFrom("$root/MeGUI/lib/net8.0/MeGUI.dll").GetType('MeGUI.Ui')
$about = @{}
if ($Docs) { foreach ($m in ([xml](Get-Content $Docs -Raw)).doc.members.member) { if ($m.summary) { $n = $m.name -replace '^[MP]:MeGUI\.Ui\.([^(]+).*', '$1'; if (-not $about[$n]) { $about[$n] = (($m.SelectSingleNode('summary').InnerXml -replace '<see cref="[^"]*?([^."(]+)(\([^"]*)?"\s*/>', '$1' -replace '<[^>]+>', '') -replace '\s+', ' ').Trim() } } } }
$hand = (Get-Content "$PSScriptRoot/by-hand.ps1" -Raw).Replace("`r", '').TrimEnd()
$names = [Collections.Generic.List[string]]::new()
foreach ($m in [regex]::Matches($hand, '(?m)^function (ui\.\S+)')) { $names.Add($m.Groups[1].Value) }
function Get-Upper($n) { $n.Substring(0, 1).ToUpperInvariant() + $n.Substring(1) }
function Get-Type($t) {
    if ($t.IsByRef) { $t = $t.GetElementType() }
    if ($t.Name -like 'ReadOnlySpan*') { return (Get-Type $t.GetGenericArguments()[0]) + '[]' }
    if ($t.IsArray) { return (Get-Type $t.GetElementType()) + '[]' }
    switch ($t.Name) { 'String' { 'string' } 'Boolean' { 'bool' } 'Int32' { 'int' } 'UInt32' { 'uint32' } 'Single' { 'single' } 'Byte' { 'byte' } default { $t.FullName } }
}
function Get-Default($p) {
    $v = $p.DefaultValue; $t = $p.ParameterType
    if ($t.IsEnum) { return "'$([Enum]::GetName($t, $v))'" }
    if ($null -eq $v -or $v -is [DBNull]) { return '@()' }
    switch ($t.Name) { 'String' { return "'" + $v.Replace("'", "''") + "'" } 'Boolean' { return '$' + "$v".ToLowerInvariant() } 'Single' { return ([single]$v).ToString('R', [Globalization.CultureInfo]::InvariantCulture) } 'Int32' { return "$v" } 'UInt32' { return "$v" } }
    '@()'
}
$out = [Collections.Generic.List[string]]::new()
foreach ($m in $ui.GetMethods([Reflection.BindingFlags]'Public,Static,DeclaredOnly') | Sort-Object { $_.Name.ToLowerInvariant() -replace '^[gs]et_', '' }) {
    if ($m.IsGenericMethod -or $m.Name.StartsWith('set_')) { continue }
    $n = $m.Name -replace '^get_', ''
    $name = 'ui.' + $n.Substring(0, 1).ToLowerInvariant() + $n.Substring(1)
    if ($names -contains $name) { continue }
    $ps = $m.GetParameters()
    if ($ps | Where-Object { $_.ParameterType.Name -like 'Span*' }) { continue }
    $names.Add($name)
    if ($about[$n]) { $out.Add("# $($about[$n])") }
    if ($m.Name.StartsWith('get_')) {
        if ($ui.GetProperty($n).CanWrite) { $out.Add("function $name { param([object]`$Value) if (`$PSBoundParameters.ContainsKey('Value')) { [MeGUI.Ui]::$n = `$Value } else { [MeGUI.Ui]::$n } }") }
        else { $out.Add("function $name { [MeGUI.Ui]::$n }") }
        continue
    }
    $part = $m.ReturnType.Name -eq 'Scope'
    $build = $part -or @($ps | Where-Object { $_.ParameterType.Name -eq 'Action' }).Count
    $takes = @(); $gives = @(); $before = @(); $back = @(); $outs = @(); $shift = @()
    foreach ($p in $ps) {
        $t = $p.ParameterType; $u = Get-Upper $p.Name; $v = "`$$u"
        if ($t.Name -eq 'Action') { $gives += '[Action]{ $null = . $Body }'; continue }
        if ($p.IsOut) { $before += "$v = [Activator]::CreateInstance([$(Get-Type $t)])"; $gives += "[ref]$v"; $outs += $u; continue }
        if ($t.IsByRef) { $takes += "[$(Get-Type $t)]$v"; $gives += "[ref]$v"; $back += $v; continue }
        if ($t.IsArray -and $t.GetElementType().Name -like 'ValueTuple*') {
            $of = "System.ValueTuple[$((@($t.GetElementType().GetGenericArguments() | ForEach-Object { Get-Type $_ }) -join ', '))]"
            $takes += "[System.Collections.IDictionary]$v"; $before += "`$all = [$of[]]@(foreach (`$i in $v.GetEnumerator()) { [$of]::new(`$i.Key, `$i.Value) })"; $gives += '$all'; continue
        }
        $color = $t.Name -eq 'UInt32' -and $p.Name -in 'rgba', 'gradientEnd', 'target', 'tint'
        $type = if ($color) { 'object' } else { Get-Type $t }
        if ($p.HasDefaultValue) {
            $d = Get-Default $p
            if ($build) { $takes += "[object]$v = $d"; $shift += "if ($v -is [scriptblock]) { `$Body = $v; $v = $d }"; $gives += $(if ($color) { "(ConvertTo-MeGUIColor $v)" } else { "[$type]$v" }); continue }
            $takes += "[$type]$v = $d"
        } else { $takes += "[$type]$v" }
        $gives += $(if ($color) { "(ConvertTo-MeGUIColor $v)" } else { $v })
    }
    if ($build) { $takes += '[scriptblock]$Body' }
    $call = "[MeGUI.Ui]::$n($($gives -join ', '))"
    if (-not $build -and -not $before -and -not $back -and -not $outs) { $out.Add("function $name { $(if ($takes) { "param($($takes -join ', ')) " })$call }"); continue }
    $out.Add("function $name { param($($takes -join ', '))")
    if ($shift) { $out.Add('    ' + ($shift -join ' elseif ' -replace ' elseif if', ' elseif')) }
    foreach ($b in $before) { $out.Add("    $b") }
    if ($part) { $out.Add("    `$part = $call"); $out.Add('    try { if ($part.Open) { $null = . $Body } } finally { $part.Dispose() }') }
    elseif ($outs) { $out.Add("    `$done = $call"); $out.Add("    [pscustomobject]@{ Result = `$done; $(($outs | ForEach-Object { "$_ = `$$_" }) -join '; ') }") }
    else { $out.Add('    ' + $(if ($m.ReturnType.Name -ne 'Void') { '$null = ' }) + $call) }
    if ($back) { $out.Add("    $($back -join ', ')") }
    $out.Add('}')
}
$head = @'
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

'@.Replace("`r", '')
$names.Sort()
$enc = [Text.UTF8Encoding]::new($false)
[IO.File]::WriteAllText("$root/MeGUI/MeGUI.psm1", "$head$hand`n$($out -join "`n")`n`nExport-ModuleMember -Function 'ui.*'`n", $enc)
[IO.File]::WriteAllText("$root/MeGUI/MeGUI.psd1", @"
@{
    RootModule = 'MeGUI.psm1'
    ModuleVersion = '1.13.0'
    GUID = '5b0f8a86-2f4c-4b8e-9d1e-6d9f2f7a1c13'
    Author = 'taithedev'
    Copyright = 'MIT'
    Description = 'A modern immediate-mode GUI for PowerShell.'
    PowerShellVersion = '5.1'
    CompatiblePSEditions = 'Core', 'Desktop'
    FunctionsToExport = @(
$(($names | ForEach-Object { "        '$_'" }) -join "`n")
    )
    CmdletsToExport = @()
    VariablesToExport = @()
    AliasesToExport = @()
    PrivateData = @{ PSData = @{ Tags = 'gui', 'ui', 'window', 'imgui', 'Windows'; LicenseUri = 'https://github.com/taithedev/MeGUI/blob/main/LICENSE'; ProjectUri = 'https://github.com/taithedev/MeGUI' } }
}
"@.Replace("`r", ''), $enc)
"$($names.Count) functions"
