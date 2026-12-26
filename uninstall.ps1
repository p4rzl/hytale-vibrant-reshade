<#
.SYNOPSIS
    Uninstall Hytale Vibrant ReShade and restore original SDL3.dll on Windows.
#>
[CmdletBinding()]
param(
    [switch]$RemoveConfig,
    [string]$HytaleHome = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$DetectedHome = $null
if ($HytaleHome -and (Test-Path (Join-Path $HytaleHome "install\release\package\game\latest"))) {
    $DetectedHome = $HytaleHome
} else {
    foreach ($c in @($env:APPDATA, $env:LOCALAPPDATA)) {
        if ($c) {
            $cand = Join-Path $c "Hytale"
            if (Test-Path (Join-Path $cand "install\release\package\game\latest")) {
                $DetectedHome = $cand
                break
            }
        }
    }
}

if (-not $DetectedHome) {
    throw "Hytale installation not found. Pass -HytaleHome 'C:\path\to\Hytale'"
}

if (Get-Process -Name "HytaleClient" -ErrorAction SilentlyContinue) {
    throw "Close Hytale before uninstalling."
}

$ModsDir   = Join-Path $DetectedHome "UserData\Mods"
$ClientDir = Join-Path $DetectedHome "install\release\package\game\latest\Client"
$AssetZip  = Join-Path $ModsDir "VibrantVisuals-Atmosphere-1.0.0.zip"
$BackupDll = Join-Path $ClientDir "SDL3_original.dll"
$OrigDll   = Join-Path $ClientDir "SDL3.dll"
$DotDir    = Join-Path $ClientDir ".vibrant"

if (Test-Path $AssetZip) {
    Remove-Item -LiteralPath $AssetZip -Force
    Write-Host "[OK] Removed Asset Pack from $ModsDir"
}

if (Test-Path $BackupDll) {
    Move-Item -LiteralPath $BackupDll -Destination $OrigDll -Force
    Write-Host "[OK] Restored original SDL3.dll"
}

if ($RemoveConfig -and (Test-Path $DotDir)) {
    Remove-Item -LiteralPath $DotDir -Recurse -Force
    Write-Host "[OK] Removed $DotDir"
}

Write-Host "Uninstall complete."
