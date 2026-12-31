$ErrorActionPreference = 'Stop'

$compiler = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe") | Where-Object {Test-Path -LiteralPath $_} | Select-Object -First 1
if (!$compiler) {throw 'Inno Setup 6 is required'}
$work = [IO.Directory]::CreateDirectory("$PSScriptRoot\..\..\build\windows-installer").FullName
$bundle = (Resolve-Path "$PSScriptRoot\..\..\Release\nErosion.vst3").Path
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo "/out:$work\artwork.exe" "$PSScriptRoot\Artwork.cs"
if ($LASTEXITCODE) {throw 'Artwork compiler failed'}
& "$work\artwork.exe" $work
if ($LASTEXITCODE) {throw 'Artwork rendering failed'}
& $compiler "$PSScriptRoot\nErosion.iss" *> "$work\compile.log"
if ($LASTEXITCODE) {Get-Content "$work\compile.log" -Tail 6; throw 'Compilation failed'}
Add-Type -AssemblyName System.IO.Compression,System.IO.Compression.FileSystem
$manual = "$work\nErosion-Windows-x64-Manual.zip"
$zip = [IO.Compression.ZipArchive]::new([IO.File]::Create($manual),[IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($rel in 'Contents/x86_64-win/nErosion.vst3','Contents/Resources/moduleinfo.json','Contents/Resources/OFL.txt','Contents/Resources/LICENSE','Contents/Resources/COPYING.txt','Contents/Resources/THIRD_PARTY_NOTICES.md','Contents/Resources/JUCE-LICENSE.txt','Contents/Resources/VST3-SDK-LICENSE.txt') {
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,"$bundle\$rel","nErosion.vst3/$rel",[IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
    foreach ($notice in 'JUCE-LICENSE.txt','VST3-SDK-LICENSE.txt') {
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,"$PSScriptRoot\..\..\Release\$notice",$notice,[IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
} finally { $zip.Dispose() }
Get-ChildItem "$work\nErosion-Windows-x64-*" | Select-Object Name,Length

