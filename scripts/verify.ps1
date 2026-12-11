$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$exe = Join-Path $projectRoot 'build/debug/RasterLab.exe'
if (!(Test-Path $exe)) { throw 'Run scripts/build.ps1 first.' }
$captures = Join-Path $projectRoot 'captures/basic'
New-Item -ItemType Directory -Force $captures | Out-Null
$backpack = Join-Path $projectRoot '../LearnOpenGL/res/object/backpack/backpack.obj'

function Render-Case([string]$name, [string[]]$options) {
    & $exe --hidden --frames 3 --width 640 --height 480 --capture (Join-Path $captures "$name.png") @options
    if ($LASTEXITCODE -ne 0) { throw "Rendering failed: $name" }
}
Render-Case 'pbr' @()
Render-Case 'pbr-no-shadow' @('--no-shadows')
Render-Case 'npr' @('--toon')
Render-Case 'npr-no-shadow' @('--toon', '--no-shadows')
Render-Case 'unlit' @('--light-scale', '0')
Render-Case 'obj-pbr' @('--model', $backpack)
Render-Case 'obj-npr' @('--model', $backpack, '--toon')
Render-Case 'odd-size' @('--width', '641', '--height', '479')

# Compare actual image data, rather than just checking whether files were created.
Add-Type -AssemblyName System.Drawing
function Read-Pixels([string]$name) {
    $bitmap = [System.Drawing.Bitmap]::new((Join-Path $captures "$name.png"))
    try {
        $rect = [System.Drawing.Rectangle]::new(0, 0, $bitmap.Width, $bitmap.Height)
        $data = $bitmap.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        try {
            $bytes = [byte[]]::new([Math]::Abs($data.Stride) * $bitmap.Height)
            [System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $bytes, 0, $bytes.Length)
            return ,$bytes
        } finally { $bitmap.UnlockBits($data) }
    } finally { $bitmap.Dispose() }
}
function Assert-Different([string]$a, [string]$b) {
    $first = Read-Pixels $a
    $second = Read-Pixels $b
    $changed = 0
    for ($i = 0; $i -lt $first.Length; $i += 4) {
        if ([Math]::Abs([int]$first[$i] - [int]$second[$i]) -gt 2 -or
            [Math]::Abs([int]$first[$i+1] - [int]$second[$i+1]) -gt 2 -or
            [Math]::Abs([int]$first[$i+2] - [int]$second[$i+2]) -gt 2) { $changed++ }
    }
    if ($changed -lt 100) { throw "Expected a visible difference between $a and $b; only $changed pixels changed." }
    Write-Host "$a / ${b}: $changed visibly different pixels"
}
Assert-Different 'pbr' 'npr'
Assert-Different 'pbr' 'pbr-no-shadow'
Assert-Different 'npr' 'npr-no-shadow'
Assert-Different 'pbr' 'unlit'
Assert-Different 'obj-pbr' 'obj-npr'
& $exe --hidden --frames 1 --model (Join-Path $captures 'nonexistent-model.glb')
if ($LASTEXITCODE -eq 0) { throw 'Invalid model unexpectedly succeeded.' }
Write-Host 'Basic renderer checks passed.'
