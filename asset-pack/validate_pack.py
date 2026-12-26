#!/usr/bin/env python3
"""Validate a generated Hytale Vibrant Visuals Asset Pack against docs.hytale.com rules."""

from __future__ import annotations

import argparse
import json
import re
import sys
import zipfile
from pathlib import Path

REQUIRED_MANIFEST_KEYS = {
    "Group",
    "Name",
    "Version",
    "Description",
    "ServerVersion",
    "Dependencies",
    "DisabledByDefault",
    "IncludesAssetPack",
}

ALLOWED_WEATHER_KEYS = {
    "$Comment",
    "Clouds",
    "ColorFilters",
    "FogColors",
    "FogDensities",
    "FogDistance",
    "FogHeightFalloffs",
    "FogOptions",
    "MoonColors",
    "MoonGlowColors",
    "MoonScales",
    "Moons",
    "Parent",
    "Particle",
    "ScreenEffect",
    "ScreenEffectColors",
    "SkyBottomColors",
    "SkySunsetColors",
    "SkyTopColors",
    "Stars",
    "SunColors",
    "SunGlowColors",
    "SunScales",
    "SunlightColors",
    "SunlightDampingMultipliers",
    "Tags",
    "WaterTints",
}

COLOR_RE = re.compile(
    r"^(#[0-9a-fA-F]{6}|#[0-9a-fA-F]{8}|rgba\(\s*#[0-9a-fA-F]{6}\s*,\s*[0-9]*\.?[0-9]+\s*\))$"
)

COLOR_ARRAY_KEYS = {
    "ColorFilters",
    "FogColors",
    "MoonColors",
    "MoonGlowColors",
    "ScreenEffectColors",
    "SkyBottomColors",
    "SkySunsetColors",
    "SkyTopColors",
    "SunColors",
    "SunGlowColors",
    "SunlightColors",
    "WaterTints",
}

VALUE_ARRAY_KEYS = {
    "FogDensities",
    "FogHeightFalloffs",
    "MoonScales",
    "SunScales",
    "SunlightDampingMultipliers",
}


def validate_manifest(data: dict, errors: list[str]) -> None:
    missing = REQUIRED_MANIFEST_KEYS - set(data.keys())
    if missing:
        errors.append(f"manifest.json missing keys: {sorted(missing)}")
    if not isinstance(data.get("IncludesAssetPack"), bool):
        errors.append("manifest.json IncludesAssetPack must be boolean")


def validate_weather(path: str, data: dict, errors: list[str]) -> None:
    unknown = set(data.keys()) - ALLOWED_WEATHER_KEYS
    if unknown:
        errors.append(f"{path}: unknown keys {sorted(unknown)}")

    if "FogDistance" in data and data["FogDistance"] is not None:
        fd = data["FogDistance"]
        if not (isinstance(fd, list) and len(fd) == 2 and all(isinstance(x, (int, float)) for x in fd)):
            errors.append(f"{path}: FogDistance must be [near, far] numeric array")
        elif fd[1] <= fd[0]:
            errors.append(f"{path}: FogDistance[1] ({fd[1]}) must be > FogDistance[0] ({fd[0]})")

    for k in COLOR_ARRAY_KEYS:
        arr = data.get(k)
        if arr is None:
            continue
        if not isinstance(arr, list):
            errors.append(f"{path}: {k} must be array")
            continue
        for i, entry in enumerate(arr):
            if not isinstance(entry, dict) or "Hour" not in entry or "Color" not in entry:
                errors.append(f"{path}: {k}[{i}] missing Hour/Color")
                continue
            hr = entry["Hour"]
            col = entry["Color"]
            if not (isinstance(hr, (int, float)) and 0 <= hr <= 24):
                errors.append(f"{path}: {k}[{i}].Hour out of range: {hr}")
            if not (isinstance(col, str) and COLOR_RE.match(col.strip())):
                errors.append(f"{path}: {k}[{i}].Color invalid format: {col!r}")

    for k in VALUE_ARRAY_KEYS:
        arr = data.get(k)
        if arr is None:
            continue
        if not isinstance(arr, list):
            errors.append(f"{path}: {k} must be array")
            continue
        for i, entry in enumerate(arr):
            if not isinstance(entry, dict) or "Hour" not in entry or "Value" not in entry:
                errors.append(f"{path}: {k}[{i}] missing Hour/Value")
                continue
            if not (isinstance(entry["Hour"], (int, float)) and 0 <= entry["Hour"] <= 24):
                errors.append(f"{path}: {k}[{i}].Hour out of range: {entry['Hour']}")
            if not isinstance(entry["Value"], (int, float)):
                errors.append(f"{path}: {k}[{i}].Value not numeric: {entry['Value']!r}")

    clouds = data.get("Clouds")
    if isinstance(clouds, list):
        for ci, layer in enumerate(clouds):
            if not isinstance(layer, dict):
                errors.append(f"{path}: Clouds[{ci}] must be object")
                continue
            for i, entry in enumerate(layer.get("Colors") or []):
                col = entry.get("Color", "")
                if not (isinstance(col, str) and COLOR_RE.match(col.strip())):
                    errors.append(f"{path}: Clouds[{ci}].Colors[{i}].Color invalid: {col!r}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("target", help="Path to asset pack folder or .zip")
    args = parser.parse_args()

    target = Path(args.target)
    errors: list[str] = []
    weather_count = 0
    fluid_count = 0

    def validate_fluid_json(path: str, data: dict) -> None:
        if path.endswith("Lava_Source.json"):
            fr = (data.get("Ticker") or {}).get("FlowRate")
            if not (isinstance(fr, (int, float)) and fr > 0):
                errors.append(f"{path}: Ticker.FlowRate must be > 0")
        elif path.endswith("Fluids/Lava.json"):
            ml = data.get("MaxFluidLevel")
            if not (isinstance(ml, int) and 1 <= ml <= 16):
                errors.append(f"{path}: MaxFluidLevel out of range: {ml!r}")
        elif path.endswith("FluidFX/Lava.json"):
            fd = data.get("FogDistance")
            if not (isinstance(fd, list) and len(fd) == 2 and fd[1] > fd[0]):
                errors.append(f"{path}: FogDistance invalid: {fd!r}")

    if target.is_file() and target.suffix == ".zip":
        with zipfile.ZipFile(target, "r") as z:
            names = z.namelist()
            if "manifest.json" not in names:
                errors.append("zip missing root manifest.json")
            else:
                validate_manifest(json.loads(z.read("manifest.json").decode("utf-8")), errors)
            for n in names:
                if n.startswith("Server/Weathers/") and n.endswith(".json"):
                    validate_weather(n, json.loads(z.read(n).decode("utf-8")), errors)
                    weather_count += 1
                elif (n.startswith("Server/Item/Block/Fluids/") or n.startswith("Server/Item/Block/FluidFX/")) and n.endswith(".json"):
                    validate_fluid_json(n, json.loads(z.read(n).decode("utf-8")))
                    fluid_count += 1
    elif target.is_dir():
        mf = target / "manifest.json"
        if not mf.is_file():
            errors.append("folder missing manifest.json")
        else:
            validate_manifest(json.loads(mf.read_text(encoding="utf-8")), errors)
        for fp in sorted((target / "Server" / "Weathers").rglob("*.json")):
            rel = fp.relative_to(target).as_posix()
            validate_weather(rel, json.loads(fp.read_text(encoding="utf-8")), errors)
            weather_count += 1
        for sub in ("Server/Item/Block/Fluids", "Server/Item/Block/FluidFX"):
            d = target / sub
            if d.is_dir():
                for fp in sorted(d.rglob("*.json")):
                    rel = fp.relative_to(target).as_posix()
                    validate_fluid_json(rel, json.loads(fp.read_text(encoding="utf-8")))
                    fluid_count += 1
    else:
        print(f"Target not found: {target}", file=sys.stderr)
        return 2

    if errors:
        print(f"VALIDATION FAILED ({len(errors)} errors):", file=sys.stderr)
        for e in errors[:50]:
            print(f"  - {e}", file=sys.stderr)
        return 1

    print(f"VALIDATION OK: manifest.json + {weather_count} Server/Weathers/*.json + {fluid_count} fluid/FluidFX overrides verified.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
