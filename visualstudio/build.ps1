# Builds MeGUI.Designer.vsix with the tools of an installed Visual Studio, without downloading anything:
#   pwsh visualstudio/build.ps1 <megui_designer.exe> <output folder>
param([Parameter(Mandatory)][string]$Designer, [Parameter(Mandatory)][string]$Out)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -version '[17.0,18.0)' -products * -property installationPath | Select-Object -First 1
if (-not $vs) { throw 'Visual Studio 2022 is needed' }
$ide = "$vs\Common7\IDE\PublicAssemblies"
$net = "${env:ProgramFiles(x86)}\Reference Assemblies\Microsoft\Framework\.NETFramework\v4.7.2"
if (-not (Test-Path "$net\mscorlib.dll")) { $net = $net -replace '4.7.2$', '4.8' }
$work = Join-Path ([IO.Path]::GetFullPath($Out)) 'vsix'
if (Test-Path $work) { Remove-Item $work -Recurse -Force }
New-Item -ItemType Directory -Force $work | Out-Null

$refs = @("$ide\Microsoft.VisualStudio.Shell.15.0.dll", "$ide\Microsoft.VisualStudio.Shell.Framework.dll", "$ide\Microsoft.VisualStudio.Interop.dll", "$ide\Microsoft.VisualStudio.Threading.17.x\Microsoft.VisualStudio.Threading.dll")
$refs += 'mscorlib', 'System', 'System.Core', 'System.Drawing', 'System.Windows.Forms', 'WindowsBase', 'PresentationCore', 'PresentationFramework', 'System.Xaml', 'Facades\netstandard', 'Facades\System.Runtime', 'Facades\System.Threading.Tasks' | ForEach-Object { "$net\$_.dll" }
$dll = "$work\MeGUI.VisualStudio.dll"
& "$vs\MSBuild\Current\Bin\Roslyn\csc.exe" /nologo /noconfig /nostdlib+ /target:library /optimize+ /deterministic+ /langversion:latest /nowarn:1701,1702 "/out:$dll" ($refs | ForEach-Object { "/r:$_" }) "$here\Package.cs" "$here\DesignerHost.cs"
if ($LASTEXITCODE) { throw 'The extension did not compile' }

Copy-Item $Designer "$work\megui_designer.exe"
Copy-Item "$here\extension.vsixmanifest", "$here\MeGUI.VisualStudio.pkgdef" $work
Copy-Item "$here\..\LICENSE" "$work\LICENSE.txt"
'<?xml version="1.0" encoding="utf-8"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="vsixmanifest" ContentType="text/xml" /><Default Extension="dll" ContentType="application/octet-stream" /><Default Extension="exe" ContentType="application/octet-stream" /><Default Extension="pkgdef" ContentType="text/plain" /><Default Extension="txt" ContentType="text/plain" /><Default Extension="json" ContentType="application/json" /></Types>' | Set-Content -LiteralPath "$work\[Content_Types].xml" -NoNewline

# What newer installers read: the files with their sizes, and what is needed.
$version = ([xml](Get-Content "$here\extension.vsixmanifest" -Raw)).PackageManifest.Metadata.Identity.Version
$id = 'MeGUI.Designer.taithedev'
$dir = "[installdir]\Common7\IDE\Extensions\megui.designer"
$needs = [ordered]@{ 'Microsoft.VisualStudio.Component.CoreEditor' = '[17.0,19.0)' }
$files = Get-ChildItem -LiteralPath $work -File | Where-Object Name -ne '[Content_Types].xml' | Sort-Object Name
$size = ($files | Measure-Object Length -Sum).Sum
[ordered]@{ id = $id; version = $version; type = 'Vsix'; vsixId = $id; extensionDir = $dir; files = @($files | ForEach-Object { [ordered]@{ fileName = "/$($_.Name)"; sha256 = $null } }); installSizes = @{ targetDrive = $size }; dependencies = $needs } | ConvertTo-Json -Depth 6 | Set-Content "$work\manifest.json"
[ordered]@{ manifestVersion = '1.1'; info = [ordered]@{ id = "$id,version=$version"; manifestType = 'Extension' }; packages = @(
    [ordered]@{ id = "Component.$id"; version = $version; type = 'Component'; extension = $true; dependencies = [ordered]@{ $id = $version } + $needs; localizedResources = @([ordered]@{ language = 'en-US'; title = 'MeGUI Designer'; description = 'Opens .megui files in a visual designer.' }) },
    [ordered]@{ id = $id; version = $version; type = 'Vsix'; payloads = @([ordered]@{ fileName = 'MeGUI.Designer.vsix'; size = $size }); vsixId = $id; extensionDir = $dir; installSizes = @{ targetDrive = $size } }) } | ConvertTo-Json -Depth 8 | Set-Content "$work\catalog.json"

$vsix = Join-Path ([IO.Path]::GetFullPath($Out)) 'MeGUI.Designer.vsix'
if (Test-Path $vsix) { Remove-Item $vsix }
Add-Type -A System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($work, $vsix)
Remove-Item $work -Recurse -Force
"$vsix  $([Math]::Round((Get-Item $vsix).Length / 1MB, 1)) MB"
