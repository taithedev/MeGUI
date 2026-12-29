# Writes src/MeGUI.FSharp/Ui.g.fs from the functions in MeGUI.dll:
#   pwsh tools/generate.ps1 <path of MeGUI.dll for net8.0>
param([Parameter(Mandatory)][string]$Library)
$ErrorActionPreference = 'Stop'
$ui = [Reflection.Assembly]::LoadFrom((Resolve-Path $Library)).GetType('MeGUI.Ui')
$docs = @{}
$xml = [IO.Path]::ChangeExtension((Resolve-Path $Library), 'xml')
if (Test-Path $xml) { foreach ($m in ([xml](Get-Content $xml -Raw)).doc.members.member) { if ($m.summary) { $docs[$m.name] = (($m.SelectSingleNode('summary').InnerXml -replace '<see cref="[^"]*?([^."(]+)(\([^"]*)?"\s*/>', '$1' -replace '<[^>]+>', '') -replace '\s+', ' ').Trim() } } }
$words = 'to open end type val base begin done function global in of rec then use with params process constraint component const include parallel pure sig trait virtual tailcall atomic break checked fixed select default'.Split(' ')
# Written by hand below, or only useful in C#: they fill arrays that you hand over.
$skip = 'MultiSelect', 'SoundMix', 'SoundSpectrum', 'MicrophoneRead', 'MicrophoneSpectrum', 'Run'
function Get-FsName($n) { if ($words -contains $n) { "````$n````" } else { $n } }
function Get-Small($n) { $n.Substring(0, 1).ToLowerInvariant() + $n.Substring(1) }
function Get-FsType($t) { # how F# writes a type
    if ($t.IsByRef) { $t = $t.GetElementType() }
    if ($t.IsArray) { return (Get-FsType $t.GetElementType()) + '[]' }
    if ($t.IsGenericType) {
        $of = @($t.GetGenericArguments() | ForEach-Object { Get-FsType $_ })
        switch -Regex ($t.Name) {
            '^ReadOnlySpan' { return $of[0] + '[]' }
            '^List' { return "ResizeArray<$($of[0])>" }
            '^IReadOnlyList' { return "System.Collections.Generic.IReadOnlyList<$($of[0])>" }
            '^IEnumerable' { return "seq<$($of[0])>" }
            '^ValueTuple' { return "struct ($($of -join ' * '))" }
            '^Action' { return "$($of[0]) -> unit" }
        }
        throw "What is $t?"
    }
    switch ($t.FullName) {
        'System.String' { 'string' } 'System.Boolean' { 'bool' } 'System.Int32' { 'int' } 'System.UInt32' { 'uint32' } 'System.Single' { 'float32' } 'System.Byte' { 'byte' } 'System.DateOnly' { 'Day' } 'System.Void' { 'unit' } 'System.Action' { 'unit -> unit' }
        default { $t.FullName -replace '^MeGUI\.', '' }
    }
}
function Get-FsValue($p) {
    $v = $p.DefaultValue; $t = $p.ParameterType
    if ($t.IsEnum) { return "$($t.Name).$([Enum]::GetName($t, $v))" }
    if ($null -eq $v) { return $(if ($t.IsArray) { 'null' } else { '[||]' }) }
    switch ($t.Name) {
        'String' { return '"' + $v.Replace('\', '\\').Replace('"', '\"') + '"' }
        'Boolean' { return "$v".ToLowerInvariant() }
        'UInt32' { return "${v}u" }
        'Single' { return ([single]$v).ToString('R', [Globalization.CultureInfo]::InvariantCulture).ToLowerInvariant() + 'f' }
        'Int32' { return "$v" }
    }
    return 'Unchecked.defaultof<_>'
}
$out = [Collections.Generic.List[string]]::new()
$out.Add(@'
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
'@)
$count = 4
foreach ($m in $ui.GetMethods([Reflection.BindingFlags]'Public,Static,DeclaredOnly') | Sort-Object { $_.Name.ToLowerInvariant() -replace '^[gs]et_', '' }, { $_.GetParameters().Count }, { "$_" }) {
    if ($m.IsGenericMethod -or $skip -contains $m.Name -or $m.Name.StartsWith('set_')) { continue }
    $ps = $m.GetParameters()
    if ($ps | Where-Object { $_.ParameterType.Name -like 'Span*' }) { continue }
    $id = "M:MeGUI.Ui.$($m.Name)"
    $doc = if ($m.Name.StartsWith('get_')) { $docs["P:MeGUI.Ui.$($m.Name.Substring(4))"] } else { ($docs.Keys | Where-Object { $_ -eq $id -or $_.StartsWith("$id(") } | Where-Object { ($_ -split '[({]').Count -lt 2 -or ($_ -replace '\{[^}]*\}', '' -replace '[^,]', '').Length + 1 -eq $ps.Count } | Select-Object -First 1 | ForEach-Object { $docs[$_] }) }
    if ($doc) { $out.Add("    /// $doc") }
    $count++
    if ($m.Name.StartsWith('get_')) {
        $n = $m.Name.Substring(4)
        $set = $ui.GetProperty($n).CanWrite
        $out.Add("    static member $(Get-FsName (Get-Small $n))" + $(if ($set) { " with get () = Ui.$n and set (v: $(Get-FsType $m.ReturnType)) = Ui.$n <- v" } else { " = Ui.$n" }))
        continue
    }
    $takes = @(); $gives = @(); $before = @(); $back = @(); $outs = @()
    $build = $null
    foreach ($p in $ps) {
        $n = Get-FsName $p.Name; $t = $p.ParameterType; $many = $p.GetCustomAttributesData().AttributeType.Name -contains 'ParamArrayAttribute'
        if ($p.IsOut) { $before += "let mutable $n = Unchecked.defaultof<$(Get-FsType $t)>"; $gives += "&$n"; $outs += $n; continue }
        if ($t.IsByRef) { $takes += "${n}: $(Get-FsType $t)"; $before += "let mutable $n = $n"; $gives += "&$n"; $back += $n; continue }
        if ($t.Name -eq 'Action') { $build = $true; $gives += 'Action body'; continue }
        if ($t.Name -like 'Action*') { $takes += "${n}: $(Get-FsType $t)"; $gives += "Action<_> $n"; continue }
        $pair = $t.IsArray -and $t.GetElementType().Name -like 'ValueTuple*'
        if ($pair) { $of = @($t.GetElementType().GetGenericArguments() | ForEach-Object { Get-FsType $_ }); $takes += "${n}: seq<$($of -join ' * ')>"; $gives += "[| for (a, b) in $n -> struct (a, b) |]"; continue }
        if ($many -or ($t.IsArray -and $t.GetElementType() -eq [string])) { $takes += "${n}: seq<$(Get-FsType $t.GetElementType())>"; $gives += "Seq.toArray $n"; continue }
        $span = $t.Name -like 'ReadOnlySpan*'
        if ($p.HasDefaultValue) { $takes += "?${n}: $(Get-FsType $t)"; $x = "defaultArg $n $(Get-FsValue $p)"; $gives += $(if ($span) { "ReadOnlySpan($x)" } else { "($x)" }); continue }
        $takes += "${n}: $(Get-FsType $t)"; $gives += $(if ($span) { "ReadOnlySpan($n)" } else { $n })
    }
    $call = "Ui.$($m.Name)($($gives -join ', '))"
    $all = @($back) + @($outs)
    $result = if ($back.Count -and -not $outs.Count) { if ($back.Count -eq 1) { $back[0] } else { "($($back -join ', '))" } } else { '' }
    $head = "    static member $(Get-FsName (Get-Small $m.Name))($($takes -join ', '))"
    $scope = $m.ReturnType.Name -eq 'Scope'
    if ($scope -or $build) {
        $out.Add("$head =")
        $gt = if ($outs.Count) { '_' } elseif ($back.Count) { '_' } else { 'unit' }
        $out.Add("        Part<$gt>(fun body ->")
        foreach ($b in $before) { $out.Add("            $b") }
        if ($scope) {
            $out.Add("            let part = $call")
            $out.Add('            try (if part.Open then body ()) finally part.Dispose()')
            if ($result) { $out.Add("            $result)") } else { $out[$out.Count - 1] += ')' }
        } elseif ($outs.Count) {
            $out.Add("            let done' = $call")
            $out.Add("            struct (done', $($outs -join ', ')))")
        } else {
            $out.Add("            $call" + $(if ($m.ReturnType.Name -ne 'Void') { ' |> ignore' }))
            if ($result) { $out.Add("            $result)") } else { $out[$out.Count - 1] += ')' }
        }
    } elseif ($before.Count) {
        $out.Add("$head =")
        foreach ($b in $before) { $out.Add("        $b") }
        if ($outs.Count) { $out.Add("        let found = $call"); $out.Add("        struct (found, $($outs -join ', '))") }
        else { $out.Add("        $call" + $(if ($m.ReturnType.Name -ne 'Void') { ' |> ignore' })); $out.Add("        $result") }
    } else {
        $out.Add("$head : $(Get-FsType $m.ReturnType) = $call")
    }
}
[IO.File]::WriteAllText("$PSScriptRoot/../src/MeGUI.FSharp/Ui.g.fs", ($out -join "`n").Replace("`r", '') + "`n")
"$count functions"
