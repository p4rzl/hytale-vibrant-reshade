<#
.SYNOPSIS
    Build the Vibrant Visuals SDL3.dll proxy for Windows (x64).

.DESCRIPTION
    Generates a native PE export-forwarding .def file directly from your local
    SDL3.dll using pure Python (no dumpbin/nm required), then compiles SDL3.dll
    using MSVC (cl.exe), MinGW-w64 (gcc.exe), or Clang.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$TargetDll,

    [string]$OutDir = (Join-Path $PSScriptRoot "build"),
    [string]$BackupName = "SDL3_original"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$ResolvedTarget = (Resolve-Path -LiteralPath $TargetDll).Path
$GenDir = Join-Path $OutDir "gen"
New-Item -ItemType Directory -Force -Path $GenDir | Out-Null

$Python = Get-Command python -ErrorAction SilentlyContinue
if (-not $Python) { $Python = Get-Command python3 -ErrorAction SilentlyContinue }
if (-not $Python) {
    throw "Python 3 is required to parse SDL3.dll exports. Install it with: winget install Python.Python.3.12"
}

$GenScript = Join-Path $PSScriptRoot "tools\gen_proxy_stubs.py"
& $Python.Source $GenScript --platform windows --backup-name $BackupName --target $ResolvedTarget --out-dir $GenDir
if ($LASTEXITCODE -ne 0) {
    throw "gen_proxy_stubs.py failed with exit code $LASTEXITCODE"
}

$DefFile  = Join-Path $GenDir "SDL3_proxy.def"
$FwdFile  = Join-Path $GenDir "gen_win_forwarders.c"
$OutDll   = Join-Path $OutDir "SDL3.dll"
$SrcDir   = Join-Path $PSScriptRoot "src"
$Sources  = @(
    (Join-Path $SrcDir "vibrant_log.c"),
    (Join-Path $SrcDir "vibrant_config.c"),
    (Join-Path $SrcDir "vibrant_shader_patcher.c"),
    (Join-Path $SrcDir "vibrant_gl.c"),
    (Join-Path $SrcDir "sdl3_proxy.c")
)

$Gcc = Get-Command gcc -ErrorAction SilentlyContinue
$Cl  = Get-Command cl  -ErrorAction SilentlyContinue

if ($Cl) {
    Write-Host "[INFO] Building SDL3.dll with MSVC (cl.exe)..."
    $ObjDir = Join-Path $OutDir "obj"
    New-Item -ItemType Directory -Force -Path $ObjDir | Out-Null
    & $Cl.Source /nologo /std:c11 /O2 /W3 /LD /MD /D_CRT_SECURE_NO_WARNINGS `
        "/I$GenDir" "/I$SrcDir" "/Fo$ObjDir\\" `
        $Sources $FwdFile `
        /link "/OUT:$OutDll" "/IMPLIB:$ObjDir\SDL3.lib" kernel32.lib
    if ($LASTEXITCODE -ne 0) {
        throw "MSVC build failed with exit code $LASTEXITCODE"
    }
} elseif ($Gcc) {
    Write-Host "[INFO] Building SDL3.dll with MinGW-w64 (gcc.exe)..."
    & $Gcc.Source -std=c11 -O2 -Wall -Wextra -Werror -shared `
        "-I$GenDir" "-I$SrcDir" `
        $Sources $DefFile `
        -o $OutDll -lkernel32
    if ($LASTEXITCODE -ne 0) {
        throw "MinGW-w64 build failed with exit code $LASTEXITCODE"
    }
} else {
    throw @"
No C compiler found on PATH (cl.exe or gcc.exe).
Install MinGW-w64 easily via winget and open a new terminal:
  winget install BrechtSanders.WinLibs.POSIX.UCRT
Or run this script from 'x64 Native Tools Command Prompt for VS 2022'.
(Tip: you can still install the official Asset Pack right now without a compiler using: .\install.ps1 -AssetsOnly)
"@
}

Write-Host "[OK] Built Windows proxy: $OutDll"
