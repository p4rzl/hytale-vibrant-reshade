<#
.SYNOPSIS
    Hytale Vibrant ReShade - Installer for Windows.

.EXAMPLE
    .\install.ps1                  # Interactive menu
    .\install.ps1 -Yes             # Full install (Asset Pack + native SDL3.dll proxy)
    .\install.ps1 -AssetsOnly      # Official Asset Pack only (no compiler needed)
    .\install.ps1 -Intensity 1.2   # Adjust Asset Pack grading strength
    .\install.ps1 -Uninstall       # Uninstall and restore original SDL3.dll
#>
[CmdletBinding()]
param(
    [switch]$Yes,
    [switch]$AssetsOnly,
    [switch]$WithProxy,
    [switch]$Uninstall,
    [switch]$RemoveConfig,
    [switch]$NoLavaPhysics,
    [switch]$ShortLavaFlow,
    [double]$Intensity = 1.0,
    [string]$HytaleHome = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$Root = $PSScriptRoot

function Find-HytaleHome {
    if ($HytaleHome -and (Test-Path (Join-Path $HytaleHome "install\release\package\game\latest"))) {
        return $HytaleHome
    }
    $Candidates = @()
    if ($env:APPDATA)      { $Candidates += (Join-Path $env:APPDATA "Hytale") }
    if ($env:LOCALAPPDATA) { $Candidates += (Join-Path $env:LOCALAPPDATA "Hytale") }
    foreach ($c in $Candidates) {
        if (Test-Path (Join-Path $c "install\release\package\game\latest")) {
            return $c
        }
    }
    return $null
}

$Mode = "auto"
if ($Uninstall)  { $Mode = "uninstall" }
elseif ($AssetsOnly) { $Mode = "assets" }
elseif ($WithProxy)  { $Mode = "all" }

if ($Mode -eq "auto") {
    if ($Yes) {
        $Mode = "all"
    } else {
        Write-Host "==============================================="
        Write-Host "  Hytale Vibrant ReShade - Windows Installer"
        Write-Host "==============================================="
        Write-Host "  1) Full install (recommended)"
        Write-Host "     Official Asset Pack + native SDL3.dll shader loader"
        Write-Host "     (requires Python 3 + MinGW-w64 or MSVC Build Tools)"
        Write-Host "  2) Official Asset Pack only (docs.hytale.com, Python 3 only)"
        Write-Host "  3) Uninstall and restore original files"
        Write-Host ""
        $Choice = Read-Host "Choose [1-3] (default 1)"
        if ([string]::IsNullOrWhiteSpace($Choice)) { $Choice = "1" }
        switch ($Choice) {
            "1" { $Mode = "all" }
            "2" { $Mode = "assets" }
            "3" { $Mode = "uninstall" }
            default { throw "Invalid choice: $Choice" }
        }
    }
}

if ($Mode -eq "uninstall") {
    $ArgsList = @()
    if ($HytaleHome)   { $ArgsList += "-HytaleHome", $HytaleHome }
    if ($RemoveConfig) { $ArgsList += "-RemoveConfig" }
    & (Join-Path $Root "uninstall.ps1") @ArgsList
    exit $LASTEXITCODE
}

$Python = Get-Command python -ErrorAction SilentlyContinue
if (-not $Python) { $Python = Get-Command python3 -ErrorAction SilentlyContinue }
if (-not $Python) {
    throw "Python 3 is missing. Install it with: winget install Python.Python.3.12"
}

$DetectedHome = Find-HytaleHome
if (-not $DetectedHome) {
    throw "Could not auto-detect Hytale installation. Pass -HytaleHome 'C:\path\to\Hytale'"
}

$GameDir   = Join-Path $DetectedHome "install\release\package\game\latest"
$ModsDir   = Join-Path $DetectedHome "UserData\Mods"
$ClientDir = Join-Path $GameDir "Client"
$AssetsZip = Join-Path $GameDir "Assets.zip"

Write-Host "[INFO] Detected Hytale at: $DetectedHome"

if ($Mode -eq "all" -and (Get-Process -Name "HytaleClient" -ErrorAction SilentlyContinue)) {
    throw "Hytale is currently running. Close it and re-run install.ps1."
}

# 1. Generate & validate Asset Pack locally from the user's own Assets.zip
$OutZip = Join-Path $Root "dist\VibrantVisuals-Atmosphere-1.0.0.zip"
$PackArgs = @(
    (Join-Path $Root "asset-pack\generate_vibrant_pack.py"),
    "--assets", $AssetsZip,
    "--intensity", $Intensity.ToString([System.Globalization.CultureInfo]::InvariantCulture),
    "--out-zip", $OutZip
)
if ($NoLavaPhysics) { $PackArgs += "--no-lava-physics" }
if ($ShortLavaFlow) { $PackArgs += "--short-lava-flow" }

& $Python.Source @PackArgs
if ($LASTEXITCODE -ne 0) { throw "Asset pack generation failed." }

& $Python.Source (Join-Path $Root "asset-pack\validate_pack.py") $OutZip
if ($LASTEXITCODE -ne 0) { throw "Asset pack validation failed." }

New-Item -ItemType Directory -Force -Path $ModsDir | Out-Null
Copy-Item -LiteralPath $OutZip -Destination $ModsDir -Force
Write-Host "[OK] Installed Asset Pack to: $(Join-Path $ModsDir (Split-Path $OutZip -Leaf))"

# 2. Optional native Windows SDL3.dll shader loader
if ($Mode -eq "all") {
    $OrigDll   = Join-Path $ClientDir "SDL3.dll"
    $BackupDll = Join-Path $ClientDir "SDL3_original.dll"
    if (-not (Test-Path $OrigDll)) {
        throw "SDL3.dll not found at $OrigDll"
    }

    $TargetRef = if (Test-Path $BackupDll) { $BackupDll } else { $OrigDll }
    $PrebuiltDll = Join-Path $Root "prebuilt\SDL3.dll"
    $BuiltDll    = Join-Path $Root "shader-loader\build\SDL3.dll"

    if ((Test-Path $PrebuiltDll) -and (-not (Test-Path $BuiltDll))) {
        $ProxyDll = $PrebuiltDll
        Write-Host "[INFO] Using prebuilt Windows proxy: $ProxyDll"
    } else {
        & (Join-Path $Root "shader-loader\build_windows.ps1") -TargetDll $TargetRef -BackupName "SDL3_original"
        $ProxyDll = $BuiltDll
    }

    if (-not (Test-Path $BackupDll)) {
        Copy-Item -LiteralPath $OrigDll -Destination $BackupDll -Force
        Write-Host "[OK] Created backup of original library: $BackupDll"
    }

    Copy-Item -LiteralPath $ProxyDll -Destination $OrigDll -Force

    $PackDst = Join-Path $ClientDir ".vibrant\shaderpack"
    New-Item -ItemType Directory -Force -Path $PackDst | Out-Null
    Copy-Item -Path (Join-Path $Root "shaderpacks\vibrant_visuals\*") -Destination $PackDst -Recurse -Force

    Write-Host "[OK] Installed native SDL3.dll loader + vibrant_visuals to: $ClientDir"
    Write-Host ""
    Write-Host "In-game hotkeys:"
    Write-Host "  F6 = Reload config/shaders   |  F7 = Cycle preset"
    Write-Host "  F8 = Toggle (if swap_post=1) |  F9 = Log FPS / patch stats"
    Write-Host ""
    Write-Host "Tip: after a Hytale launcher update replaces SDL3.dll, re-run .\install.ps1 -Yes"
}

Write-Host ""
Write-Host "Installation complete! Launch Hytale to enjoy Vibrant Visuals."
