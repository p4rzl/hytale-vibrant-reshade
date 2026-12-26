#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MODE="auto"
YES=0
INTENSITY="1.0"
CUSTOM_HYTALE_HOME=""
REMOVE_CONFIG=0
EXTRA_PACK_ARGS=()

usage() {
  cat <<'EOF'
Hytale Vibrant ReShade - Installer (Linux)

Usage:
  ./install.sh                    # Interactive menu (or full install with --yes)
  ./install.sh --yes              # Install everything (Asset Pack + native SDL3 loader)
  ./install.sh --assets-only      # Official Asset Pack only (100% docs.hytale.com)
  ./install.sh --with-proxy       # Asset Pack + native SDL3 loader (non-interactive)
  ./install.sh --uninstall        # Clean uninstall and restore original libSDL3.so

Options:
  --intensity=VAL                 # Asset Pack grading strength (default: 1.0, e.g. 0.8 - 1.3)
  --no-lava-physics               # Keep vanilla lava physics in the Asset Pack
  --short-lava-flow               # Set lava MaxFluidLevel to 5 (best for newly generated worlds)
  --hytale-home=/path/to/Hytale   # Custom Hytale installation directory
  --remove-config                 # With --uninstall: also remove Client/.vibrant/
  -y, --yes                       # Skip interactive prompts
  -h, --help                      # Show this help message
EOF
}

for arg in "$@"; do
  case "$arg" in
    --with-proxy|--all) MODE="all" ;;
    --assets-only) MODE="assets" ;;
    --uninstall) MODE="uninstall" ;;
    --remove-config) REMOVE_CONFIG=1 ;;
    --no-lava-physics) EXTRA_PACK_ARGS+=("--no-lava-physics") ;;
    --short-lava-flow) EXTRA_PACK_ARGS+=("--short-lava-flow") ;;
    --intensity=*) INTENSITY="${arg#*=}" ;;
    --hytale-home=*) CUSTOM_HYTALE_HOME="${arg#*=}" ;;
    -y|--yes) YES=1 ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown option: $arg" >&2; usage; exit 1 ;;
  esac
done

detect_hytale_home() {
  if [[ -n "$CUSTOM_HYTALE_HOME" ]]; then
    echo "$CUSTOM_HYTALE_HOME"
    return
  fi
  for cand in \
    "$HOME/.var/app/com.hypixel.HytaleLauncher/data/Hytale" \
    "$HOME/.local/share/Hytale" \
    "${XDG_DATA_HOME:-$HOME/.local/share}/Hytale"; do
    if [[ -d "$cand/install/release/package/game/latest" ]]; then
      echo "$cand"
      return
    fi
  done
  return 1
}

if [[ "$MODE" == "auto" ]]; then
  if [[ "$YES" -eq 1 || ! -t 0 ]]; then
    MODE="all"
  else
    echo "==============================================="
    echo "  Hytale Vibrant ReShade - Installer"
    echo "==============================================="
    echo "  1) Full install (recommended)"
    echo "     Official Asset Pack + native SDL3 shader loader"
    echo "     (Vogel-disk shadows, SSAO, sky/clouds, SSR water, 3D lava, PostFX)"
    echo "  2) Official Asset Pack only (docs.hytale.com)"
    echo "  3) Uninstall and restore original files"
    echo ""
    read -r -p "Choose [1-3] (default 1): " choice
    case "${choice:-1}" in
      1) MODE="all" ;;
      2) MODE="assets" ;;
      3) MODE="uninstall" ;;
      *) echo "Invalid choice." >&2; exit 1 ;;
    esac
  fi
fi

if [[ "$MODE" == "uninstall" ]]; then
  args=()
  [[ -n "$CUSTOM_HYTALE_HOME" ]] && args+=("--hytale-home=$CUSTOM_HYTALE_HOME")
  [[ "$REMOVE_CONFIG" -eq 1 ]] && args+=("--remove-config")
  exec bash "$ROOT/uninstall.sh" "${args[@]}"
fi

if ! command -v python3 >/dev/null 2>&1; then
  echo "ERROR: python3 is missing. Install it with:" >&2
  echo "  Arch/CachyOS:  sudo pacman -S python" >&2
  echo "  Debian/Ubuntu: sudo apt install python3" >&2
  echo "  Fedora:        sudo dnf install python3" >&2
  exit 1
fi

if ! HYTALE_HOME="$(detect_hytale_home)"; then
  echo "ERROR: Could not auto-detect Hytale installation." >&2
  echo "Pass the path explicitly with --hytale-home=/path/to/Hytale" >&2
  exit 1
fi

GAME_DIR="$HYTALE_HOME/install/release/package/game/latest"
MODS_DIR="$HYTALE_HOME/UserData/Mods"
CLIENT_DIR="$GAME_DIR/Client"

echo "[INFO] Detected Hytale at: $HYTALE_HOME"

if [[ "$MODE" == "all" ]] && pgrep -x HytaleClient >/dev/null 2>&1; then
  echo "ERROR: Hytale is currently running. Close it and re-run ./install.sh." >&2
  exit 1
fi

# 1. Generate & validate Asset Pack locally from the user's own Assets.zip (auto-detects ServerVersion)
ASSET_ZIP="$ROOT/dist/VibrantVisuals-Atmosphere-1.0.0.zip"
python3 "$ROOT/asset-pack/generate_vibrant_pack.py" \
  --assets "$GAME_DIR/Assets.zip" \
  --intensity "$INTENSITY" \
  --out-zip "$ASSET_ZIP" \
  "${EXTRA_PACK_ARGS[@]}"
python3 "$ROOT/asset-pack/validate_pack.py" "$ASSET_ZIP"

mkdir -p "$MODS_DIR"
cp -f "$ASSET_ZIP" "$MODS_DIR/"
echo "[OK] Installed Asset Pack to: $MODS_DIR/$(basename "$ASSET_ZIP")"

# 2. Optional native SDL3/OpenGL shader loader
if [[ "$MODE" == "all" ]]; then
  ORIG_SDL="$CLIENT_DIR/libSDL3.so"
  BACKUP_SDL="$CLIENT_DIR/libSDL3.vibrant-original.so"

  if [[ ! -f "$ORIG_SDL" ]]; then
    echo "ERROR: $ORIG_SDL not found." >&2
    exit 1
  fi

  TARGET_REF="$ORIG_SDL"
  [[ -f "$BACKUP_SDL" ]] && TARGET_REF="$BACKUP_SDL"

  PROXY_SO="$ROOT/shader-loader/build/libSDL3.so"
  if [[ -f "$ROOT/prebuilt/libSDL3.so" && ! -f "$PROXY_SO" ]]; then
    PROXY_SO="$ROOT/prebuilt/libSDL3.so"
    echo "[INFO] Using prebuilt proxy: $PROXY_SO"
  else
    for tool in gcc make nm; do
      if ! command -v "$tool" >/dev/null 2>&1; then
        echo "ERROR: '$tool' is required to build the SDL3 proxy." >&2
        echo "  Arch/CachyOS:  sudo pacman -S base-devel" >&2
        echo "  Debian/Ubuntu: sudo apt install build-essential binutils" >&2
        echo "  Fedora:        sudo dnf groupinstall 'Development Tools'" >&2
        exit 1
      fi
    done
    make -C "$ROOT/shader-loader" TARGET_SDL3="$TARGET_REF"
  fi

  # Backup original libSDL3.so only once (never overwrite the backup with our proxy).
  if [[ ! -f "$BACKUP_SDL" ]]; then
    cp -p "$ORIG_SDL" "$BACKUP_SDL"
    echo "[OK] Created backup of original library: $BACKUP_SDL"
  fi

  cp -f "$PROXY_SO" "$ORIG_SDL"
  mkdir -p "$CLIENT_DIR/.vibrant/shaderpack"
  cp -rf "$ROOT/shaderpacks/vibrant_visuals/." "$CLIENT_DIR/.vibrant/shaderpack/"
  echo "[OK] Installed native shader loader + vibrant_visuals to: $CLIENT_DIR"
  echo ""
  echo "In-game hotkeys:"
  echo "  F6 = Reload config/shaders   |  F7 = Cycle preset"
  echo "  F8 = Toggle (if swap_post=1) |  F9 = Log FPS / patch stats"
  echo ""
  echo "Tip: after a Hytale launcher update replaces libSDL3.so, re-run ./install.sh --yes"
fi

echo ""
echo "Installation complete! Launch Hytale to enjoy Vibrant Visuals."
