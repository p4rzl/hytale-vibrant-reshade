#!/usr/bin/env bash
set -euo pipefail

CUSTOM_HYTALE_HOME=""
REMOVE_CONFIG=0

for arg in "$@"; do
  case "$arg" in
    --hytale-home=*) CUSTOM_HYTALE_HOME="${arg#*=}" ;;
    --remove-config) REMOVE_CONFIG=1 ;;
    -h|--help)
      echo "Usage: ./uninstall.sh [--remove-config] [--hytale-home=/path/to/Hytale]"
      exit 0
      ;;
    *) echo "Unknown option: $arg" >&2; exit 1 ;;
  esac
done

if [[ -n "$CUSTOM_HYTALE_HOME" ]]; then
  HYTALE_HOME="$CUSTOM_HYTALE_HOME"
elif [[ -d "$HOME/.var/app/com.hypixel.HytaleLauncher/data/Hytale/install/release/package/game/latest" ]]; then
  HYTALE_HOME="$HOME/.var/app/com.hypixel.HytaleLauncher/data/Hytale"
elif [[ -d "$HOME/.local/share/Hytale/install/release/package/game/latest" ]]; then
  HYTALE_HOME="$HOME/.local/share/Hytale"
elif [[ -n "${XDG_DATA_HOME:-}" && -d "$XDG_DATA_HOME/Hytale/install/release/package/game/latest" ]]; then
  HYTALE_HOME="$XDG_DATA_HOME/Hytale"
else
  echo "ERROR: Hytale installation not found. Pass --hytale-home=/path/to/Hytale" >&2
  exit 1
fi

if pgrep -x HytaleClient >/dev/null 2>&1; then
  echo "ERROR: Close Hytale before uninstalling." >&2
  exit 1
fi

MODS_DIR="$HYTALE_HOME/UserData/Mods"
CLIENT_DIR="$HYTALE_HOME/install/release/package/game/latest/Client"
BACKUP_SDL="$CLIENT_DIR/libSDL3.vibrant-original.so"

if [[ -f "$MODS_DIR/VibrantVisuals-Atmosphere-1.0.0.zip" ]]; then
  rm -f "$MODS_DIR/VibrantVisuals-Atmosphere-1.0.0.zip"
  echo "[OK] Removed Asset Pack from $MODS_DIR"
fi

if [[ -f "$BACKUP_SDL" ]]; then
  mv -f "$BACKUP_SDL" "$CLIENT_DIR/libSDL3.so"
  echo "[OK] Restored original libSDL3.so"
fi

if [[ "$REMOVE_CONFIG" -eq 1 && -d "$CLIENT_DIR/.vibrant" ]]; then
  rm -rf "$CLIENT_DIR/.vibrant"
  echo "[OK] Removed $CLIENT_DIR/.vibrant"
fi

echo "Uninstall complete."
