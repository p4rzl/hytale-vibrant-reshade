<div align="center">
  <img src="img/logo.png" width="180" alt="Hytale Vibrant ReShade logo" />
  <h1>Hytale Vibrant ReShade</h1>
  <p>
    <a href="https://github.com/p4rzl/hytale-vibrant-reshade/actions/workflows/ci.yml"><img src="https://github.com/p4rzl/hytale-vibrant-reshade/actions/workflows/ci.yml/badge.svg" alt="CI" /></a>
    <a href="https://github.com/p4rzl/hytale-vibrant-reshade/releases/latest"><img src="https://img.shields.io/github/v/release/p4rzl/hytale-vibrant-reshade" alt="Release" /></a>
    <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="License: MIT" /></a>
  </p>
</div>

A **Vibrant Visuals**-inspired graphical upgrade for **Hytale** (Linux x86_64 & Windows x64) that combines:

1. **Official Asset Pack** compliant with [docs.hytale.com](https://docs.hytale.com/) — generated locally from your own `Assets.zip`, with automatic `ServerVersion` detection from `HytaleServer.jar` (zero version mismatch warnings) and safe lava physics tweaks.
2. **Optional Native SDL3 / OpenGL 4.1 Shader Loader** (`libSDL3.so` on Linux, `SDL3.dll` PE forwarder on Windows) — pure C11 with zero C++ runtime dependencies, patching Hytale's **deferred rendering pipeline directly** so **HUD/UI stays untouched** and no redundant blit pass is needed.

> **Legal notice:** This repository does **not** contain or redistribute any proprietary Hytale textures, assets, binaries, or shader source code. The Asset Pack and SDL3 proxy forwarding stubs are generated locally from your own legitimate copy of Hytale.

---

## Quick Install

### Linux (Flatpak & Native)

```bash
git clone https://github.com/p4rzl/hytale-vibrant-reshade.git
cd hytale-vibrant-reshade
./install.sh
```

Non-interactive / advanced options:

```bash
./install.sh --yes                 # Full install (Asset Pack + native SDL3 loader)
./install.sh --assets-only         # Official Asset Pack only (safe for any multiplayer server)
./install.sh --intensity=1.2       # Adjust Asset Pack color vibrancy (default: 1.0)
./install.sh --no-lava-physics     # Keep vanilla lava physics
./install.sh --short-lava-flow     # Set lava MaxFluidLevel to 5 (new worlds only)
./uninstall.sh                     # Remove mod and restore original libSDL3.so
./uninstall.sh --remove-config     # Also delete Client/.vibrant/
```

**Linux prerequisites:** `python3` (for Asset Pack only), plus `gcc`, `make`, and `binutils` (`nm`) to compile the SDL3 proxy:
- **Arch / CachyOS:** `sudo pacman -S python base-devel`
- **Debian / Ubuntu:** `sudo apt install python3 build-essential binutils`
- **Fedora:** `sudo dnf install python3 && sudo dnf groupinstall 'Development Tools'`

---

### Windows (x64)

1. Download or clone the repository:
   ```powershell
   git clone https://github.com/p4rzl/hytale-vibrant-reshade.git
   cd hytale-vibrant-reshade
   ```
2. **Double-click `install.bat`** (or run `.\install.ps1` in PowerShell).

Non-interactive / advanced options:

```powershell
.\install.ps1 -Yes                 # Full install (Asset Pack + native SDL3.dll proxy)
.\install.ps1 -AssetsOnly          # Official Asset Pack only (requires Python 3 only)
.\install.ps1 -Intensity 1.2       # Adjust Asset Pack color vibrancy (default: 1.0)
.\install.ps1 -NoLavaPhysics       # Keep vanilla lava physics
.\install.ps1 -ShortLavaFlow       # Set lava MaxFluidLevel to 5 (new worlds only)
.\uninstall.ps1                    # Remove mod and restore original SDL3.dll
.\uninstall.ps1 -RemoveConfig      # Also delete Client\.vibrant\
```

**Windows prerequisites:**
- **Asset Pack only:** [Python 3](https://www.python.org/downloads/) (`winget install Python.Python.3.12`).
- **Full install (native `SDL3.dll` proxy):** Python 3 + either **MinGW-w64** (`winget install BrechtSanders.WinLibs.POSIX.UCRT`) or **Visual Studio Build Tools** (run from *x64 Native Tools Command Prompt*).
  No `nm` or `dumpbin` is required — `gen_proxy_stubs.py` parses PE exports in pure Python and emits a native Windows `.def` forwarder pointing to `SDL3_original.dll` with zero assembly stubs.

> **After a Hytale launcher update:** if the updater replaces `libSDL3.so` / `SDL3.dll`, simply re-run `./install.sh --yes` (Linux) or `.\install.ps1 -Yes` (Windows).

---

## Screenshots

### Daytime River — SSR Water, Sunlight & Soft Shadows

| Before (Vanilla) | After (Vibrant ReShade) |
| :---: | :---: |
| <img src="img/Hytale2026-12-26_15-52-39.png" alt="Daytime river before (Vanilla)" /> | <img src="img/Hytale2026-12-26_15-54-05.png" alt="Daytime river after (Vibrant ReShade)" /> |

### Lava Cave — Seamless 3D Volumetric Magma & Warm Glow

| Before (Vanilla) | After (Vibrant ReShade) |
| :---: | :---: |
| <img src="img/Hytale2026-12-26_16-24-27.png" alt="Lava cave before (Vanilla)" /> | <img src="img/Hytale2026-12-26_16-23-28.png" alt="Lava cave after (Vibrant ReShade)" /> |

### Nighttime River — Reflections, Contrast & Atmosphere

| Before (Vanilla) | After (Vibrant ReShade) |
| :---: | :---: |
| <img src="img/Hytale2026-12-26_16-30-27.png" alt="Nighttime river before (Vanilla)" /> | <img src="img/Hytale2026-12-26_16-29-29.png" alt="Nighttime river after (Vibrant ReShade)" /> |

---

## Features

### 1. Official Asset Pack (`asset-pack/`)
- Biome-calibrated `Server/Weathers/*.json` overrides across **Zones 1–4** and **Skylands**: cleaner azure skies, warm sunrise/sunset palettes, `SunlightColors` curves, and reduced near-field haze (`FogDistance`).
- Caves, dungeons, void events, and Blood Moon weather are left untouched to preserve original atmosphere.
- **Safe viscous lava physics** (`Lava_Source.json` & `FluidFX/Lava.json`): heavier flow period (`FlowRate: 2.8` vs vanilla `2.0`), warmer `#ff7c1a` light, `Rock_Basalt` / `Rock_Magma_Cooled` water collision cooling, stronger drag, and denser lava fog. Keeps vanilla `MaxFluidLevel: 8` by default so existing worlds never suffer cut-off lava walls.
- Automatically detects `ServerVersion` from `Server/HytaleServer.jar`.

### 2. Native Deferred Pipeline Shader Patches (`shaderpacks/vibrant_visuals/patches/`)
- **16-tap rotated Vogel-disk soft shadows** (`shadow_vogel_pcf.glsl`): replaces noisy single-tap PCF, fixes multi-sample division and penumbra compression, clamps UVs inside the 4-cascade `8192×2048` atlas, and smooths far-cascade fadeout.
- **Airy daylight lighting** (`deferred_lighting.glsl`): cool sky-blue bounce in sunlit shadows, warm sun highlights, and crisp normal micro-relief (caves, night, and emissives remain untouched).
- **Extended SSAO** (`90 → 145`) with richer contact occlusion in crevices.
- **Rayleigh/Mie sky & horizon-to-zenith cumulus clouds** (`sky_atmosphere.glsl`, `clouds_cumulus.glsl`).
- **Smooth chunk-safe fluid surfaces** (`fluid_smooth_waves.glsl`): replaces vanilla's `-2×FluidOffsetAmplitude` near-camera sink and chunk-local waves with continuous world-space swells on water (`0.016`) and locked rigid geometry on lava (`0.0`).
- **Mirror-clear SSR water**: rolling organic ripples, Beer-Lambert depth absorption, corrected Schlick Fresnel (`0.14 → 0.94`), wider SSR angles (`maxReflectiveness 0.95`), softened specular, and crisp caustics.
- **Seamless 3D volumetric lava** (`lava_realistic.glsl`): rotated 3D world-space noise (`sin`-free hash, 5 octaves) eliminates 90° corner seams, `fract()` cuts, and blurry streaks — delivering glowing fissures and textured basalt crust everywhere.
- **Native PostFX before UI** (`postfx_vibrant.glsl`): ACES-lite tone mapping, shadow lift, split-toning, vibrance, sharpening (`0.18`), and dithering **before HUD/text**, with `swap_post = 0` for zero extra blit overhead.
- **Automatic rollback**: if a Hytale update breaks a patched shader's compilation, the loader logs the error and immediately falls back to the original GLSL source.

### 3. Optional Server Companion Plugin (`server-plugin/`)
Gradle Java 25 skeleton (`VibrantVisualsPlugin extends JavaPlugin`) aligned with `docs.hytale.com` for future server-side companions.

---

## Configuration & Hotkeys

Config file: `Client/.vibrant/shaderpack/config.ini` (auto-reloaded on save).

| Key | Action |
|---|---|
| `F6` | Hot-reload `config.ini` and standalone shaders |
| `F7` | Cycle preset (`performance` / `vibrant` / `ultra`) |
| `F8` | Toggle standalone `swap_post` pass (when `swap_post = 1`) |
| `F9` | Write FPS, CPU ms, GPU ms, and patch stats to `Client/.vibrant/vibrant.log` |

*(GLSL patch rules in `patches/` apply at shader compile time — restart Hytale after editing them.)*

---

## Compatibility Note

- **Linux:** tested end-to-end against Hytale's OpenGL 4.1+ client (Flatpak, Mesa RADV / Navi 23).
- **Windows:** the `SDL3.dll` PE export-forwarder proxy, pure-Python PE parser, and PowerShell installer are built and smoke-tested on `windows-latest` in GitHub Actions CI. Please report any Windows-specific driver quirks via Issues.

---

## Development & Validation

```bash
# Validate a generated Asset Pack
python3 asset-pack/validate_pack.py dist/VibrantVisuals-Atmosphere-1.0.0.zip

# Linux: build proxy, run OpenGL 4.1 test harness, check Flatpak ABI
make -C shader-loader
make -C shader-loader test
make -C shader-loader check-abi
```

```powershell
# Windows: build SDL3.dll proxy against a target SDL3.dll
.\shader-loader\build_windows.ps1 -TargetDll "C:\path\to\SDL3.dll"
```

## License

Licensed under the [MIT License](LICENSE).
