param([switch]$Clean, [switch]$Portable)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$vswhere = "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe"
if (!(Test-Path $vswhere)) { throw 'Visual Studio Installer / vswhere not found.' }
$vsRoot = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vsRoot) { throw 'Install the Visual Studio Desktop development with C++ workload.' }
Import-Module "$vsRoot/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vsRoot -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
$env:VSLANG = '1033'
Push-Location $projectRoot
try {
    if ($Portable) {
        cmake -S . -B build/portable -G Ninja -DCMAKE_BUILD_TYPE=Release -DRASTER_PORTABLE=ON
        if ($LASTEXITCODE -ne 0) { throw 'Portable configuration failed.' }
        $options = @()
        if ($Clean) { $options += '--clean-first' }
        cmake --build build/portable --target RasterLab --parallel 8 @options
        if ($LASTEXITCODE -ne 0) { throw 'Portable build failed.' }
        $package = Join-Path $projectRoot 'portable'
        $assets = Join-Path $package 'Assets'
        New-Item -ItemType Directory -Force $assets | Out-Null
        Copy-Item -LiteralPath 'build/portable/RasterLab.exe' -Destination $package

        # Preserve texture paths and leave any existing user assets untouched.
        function Copy-ModelAssets([string]$source, [string]$destination) {
            $root = (Resolve-Path -LiteralPath $source).Path
            foreach ($file in Get-ChildItem -LiteralPath $root -File -Recurse) {
                if ($file.Extension -notin '.obj','.mtl','.fbx','.glb','.gltf','.bin','.vrm',
                    '.jpg','.jpeg','.png','.tga','.bmp','.webp') { continue }
                $relative = $file.FullName.Substring($root.Length + 1)
                # Both scene.gltf samples require Draco, which is not bundled.
                if ($relative -like 'flimentmodel\*' -or $relative -eq 'gltfmodel\scene.gltf') { continue }
                $target = Join-Path $destination $relative
                if (Test-Path -LiteralPath $target) { continue }
                New-Item -ItemType Directory -Force (Split-Path -Parent $target) | Out-Null
                Copy-Item -LiteralPath $file.FullName -Destination $target
            }
        }
        Copy-ModelAssets '../lightdigitalhuman/app/src/main/assets/testmodel' $assets
        Copy-ModelAssets '../LearnOpenGL/res/object' (Join-Path $assets 'Objects')
        $geometry = '../NormalRT/PART4-ImSample&sobolLD/src/models'
        if (Test-Path -LiteralPath $geometry) {
            Copy-ModelAssets $geometry (Join-Path $assets 'Geometry')
        }
        Write-Host "Portable build: $package"
        return
    }
    cmake --preset windows-debug
    if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
    if ($Clean) { cmake --build --preset windows-debug --clean-first }
    else { cmake --build --preset windows-debug }
    if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }
} finally { Pop-Location }
