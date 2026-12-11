param([switch]$Build)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$vswhere = "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe"
$vsRoot = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vsRoot) { throw 'Install Visual Studio with Desktop development with C++.' }
Import-Module "$vsRoot/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vsRoot -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
cmake -S $projectRoot -B "$projectRoot/build/vs" -G 'Visual Studio 18 2026' -A x64
if ($LASTEXITCODE -ne 0) { throw 'Solution generation failed.' }
if ($Build) {
    cmake --build "$projectRoot/build/vs" --config Debug --target RasterLab
    if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }
}
$solution = Get-ChildItem "$projectRoot/build/vs/RasterLab.sln*" | Select-Object -First 1
Write-Host "Open: $($solution.FullName)"
