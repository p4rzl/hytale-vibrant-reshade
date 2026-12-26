#!/usr/bin/env python3
"""Generate a biome-faithful Vibrant Visuals Asset Pack for Hytale.

Reads weather definitions from the user's own local Assets.zip (never copying
proprietary textures/models) and writes schema-compliant JSON overrides under
Server/Weathers/ following https://docs.hytale.com/.
"""

from __future__ import annotations

import argparse
import colorsys
import json
import os
import re
import shutil
import zipfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any

def _default_assets_candidates() -> list[Path]:
    cands: list[Path] = []
    if os.environ.get("APPDATA"):
        cands.append(Path(os.environ["APPDATA"]) / "Hytale/install/release/package/game/latest/Assets.zip")
    if os.environ.get("LOCALAPPDATA"):
        cands.append(Path(os.environ["LOCALAPPDATA"]) / "Hytale/install/release/package/game/latest/Assets.zip")
    cands.extend([
        Path.home() / ".var/app/com.hypixel.HytaleLauncher/data/Hytale/install/release/package/game/latest/Assets.zip",
        Path.home() / ".local/share/Hytale/install/release/package/game/latest/Assets.zip",
    ])
    return cands


DEFAULT_ASSETS_CANDIDATES = _default_assets_candidates()

MANIFEST = {
    "Group": "VibrantVisuals",
    "Name": "VibrantAtmosphere",
    "Version": "1.0.0",
    "Description": (
        "Biome-faithful Vibrant Visuals atmosphere, sky, fog, sun/moon glow, "
        "lava physics, and directional sunlight curve overrides compliant with docs.hytale.com."
    ),
    "ServerVersion": "*",
    "Authors": [{"Name": "p4rzl", "Email": "", "Url": "https://github.com/p4rzl"}],
    "Website": "https://github.com/p4rzl/hytale-vibrant-reshade",
    "Dependencies": {},
    "OptionalDependencies": {},
    "LoadBefore": {},
    "DisabledByDefault": False,
    "IncludesAssetPack": False,
    "SubPlugins": [],
}


@dataclass(frozen=True)
class BiomeGrade:
    name: str
    sky_sat: float
    sky_val: float
    sunset_sat: float
    sunset_val: float
    fog_sat: float
    fog_val: float
    fog_far_mul: float
    fog_near_mul: float
    sun_glow_sat: float
    sun_glow_val: float
    cloud_sat: float
    cloud_val: float
    sunlight_curve: list[dict[str, Any]] | None
    sun_scale_mul: float = 1.0


BIOME_PROFILES: dict[str, BiomeGrade] = {
    "zone1_clear": BiomeGrade(
        name="Zone 1 Clear / Sunny",
        sky_sat=1.22,
        sky_val=1.06,
        sunset_sat=1.24,
        sunset_val=1.10,
        fog_sat=1.12,
        fog_val=1.05,
        fog_far_mul=1.28,
        fog_near_mul=1.12,
        sun_glow_sat=1.22,
        sun_glow_val=1.14,
        cloud_sat=1.12,
        cloud_val=1.05,
        sun_scale_mul=1.12,
        sunlight_curve=[
            {"Hour": 0, "Color": "#8fa9df"},
            {"Hour": 3, "Color": "#85a2db"},
            {"Hour": 5, "Color": "#ffd5a8"},
            {"Hour": 7, "Color": "#fff7e8"},
            {"Hour": 12, "Color": "#fffcf4"},
            {"Hour": 17, "Color": "#fff0d6"},
            {"Hour": 19, "Color": "#ffc286"},
            {"Hour": 21, "Color": "#8ca8e0"},
        ],
    ),
    "zone1_wet": BiomeGrade(
        name="Zone 1 Cloudy / Rain / Storm",
        sky_sat=1.14,
        sky_val=1.04,
        sunset_sat=1.18,
        sunset_val=1.05,
        fog_sat=1.10,
        fog_val=1.02,
        fog_far_mul=1.12,
        fog_near_mul=1.05,
        sun_glow_sat=1.15,
        sun_glow_val=1.08,
        cloud_sat=1.08,
        cloud_val=1.03,
        sunlight_curve=[
            {"Hour": 0, "Color": "#7f99c9"},
            {"Hour": 5, "Color": "#d7c9c2"},
            {"Hour": 12, "Color": "#eef4ff"},
            {"Hour": 19, "Color": "#d4bcaf"},
            {"Hour": 21, "Color": "#7c94c2"},
        ],
    ),
    "zone1_swamp": BiomeGrade(
        name="Zone 1 Swamp",
        sky_sat=1.12,
        sky_val=1.02,
        sunset_sat=1.16,
        sunset_val=1.06,
        fog_sat=1.12,
        fog_val=1.00,
        fog_far_mul=1.10,
        fog_near_mul=1.00,
        sun_glow_sat=1.15,
        sun_glow_val=1.08,
        cloud_sat=1.08,
        cloud_val=1.02,
        sunlight_curve=None,
    ),
    "zone2_desert": BiomeGrade(
        name="Zone 2 Desert / Savanna",
        sky_sat=1.20,
        sky_val=1.06,
        sunset_sat=1.25,
        sunset_val=1.10,
        fog_sat=1.14,
        fog_val=1.05,
        fog_far_mul=1.22,
        fog_near_mul=1.10,
        sun_glow_sat=1.24,
        sun_glow_val=1.15,
        cloud_sat=1.14,
        cloud_val=1.05,
        sun_scale_mul=1.15,
        sunlight_curve=[
            {"Hour": 0, "Color": "#8fa2d6"},
            {"Hour": 5, "Color": "#ffc98f"},
            {"Hour": 7, "Color": "#fff1d1"},
            {"Hour": 12, "Color": "#fff8e8"},
            {"Hour": 17, "Color": "#ffe4b5"},
            {"Hour": 19, "Color": "#ffb370"},
            {"Hour": 21, "Color": "#8b9fd4"},
        ],
    ),
    "zone3_boreal": BiomeGrade(
        name="Zone 3 Snow / Boreal",
        sky_sat=1.20,
        sky_val=1.05,
        sunset_sat=1.22,
        sunset_val=1.08,
        fog_sat=1.10,
        fog_val=1.04,
        fog_far_mul=1.25,
        fog_near_mul=1.10,
        sun_glow_sat=1.18,
        sun_glow_val=1.10,
        cloud_sat=1.08,
        cloud_val=1.04,
        sun_scale_mul=1.08,
        sunlight_curve=[
            {"Hour": 0, "Color": "#86aee8"},
            {"Hour": 5, "Color": "#f4d7cb"},
            {"Hour": 12, "Color": "#f5f9ff"},
            {"Hour": 19, "Color": "#f2c6b6"},
            {"Hour": 21, "Color": "#84abdf"},
        ],
    ),
    "zone4_volcanic": BiomeGrade(
        name="Zone 4 Volcanic / Wastes",
        sky_sat=1.18,
        sky_val=1.02,
        sunset_sat=1.22,
        sunset_val=1.06,
        fog_sat=1.14,
        fog_val=1.00,
        fog_far_mul=1.16,
        fog_near_mul=1.05,
        sun_glow_sat=1.20,
        sun_glow_val=1.10,
        cloud_sat=1.12,
        cloud_val=1.02,
        sunlight_curve=None,
    ),
    "skylands": BiomeGrade(
        name="Skylands",
        sky_sat=1.24,
        sky_val=1.08,
        sunset_sat=1.24,
        sunset_val=1.10,
        fog_sat=1.12,
        fog_val=1.06,
        fog_far_mul=1.35,
        fog_near_mul=1.15,
        sun_glow_sat=1.24,
        sun_glow_val=1.16,
        cloud_sat=1.10,
        cloud_val=1.06,
        sun_scale_mul=1.12,
        sunlight_curve=[
            {"Hour": 0, "Color": "#98b5ea"},
            {"Hour": 5, "Color": "#ffdcad"},
            {"Hour": 12, "Color": "#fffdf7"},
            {"Hour": 19, "Color": "#ffc88d"},
            {"Hour": 21, "Color": "#96b3e8"},
        ],
    ),
}

HEX6_RE = re.compile(r"^#([0-9a-fA-F]{6})$")
HEX8_RE = re.compile(r"^#([0-9a-fA-F]{6})([0-9a-fA-F]{2})$")
RGBA_HEX_RE = re.compile(r"^rgba\(\s*#([0-9a-fA-F]{6})\s*,\s*([0-9]*\.?[0-9]+)\s*\)$")

SKIP_SUBSTRINGS = (
    "/Caves/",
    "Cave_",
    "/Dungeons/",
    "Dungeon_",
    "Void_Event",
    "Portals_",
    "Blood_Moon",
    "Unique/",
    "Story_Dungeon",
    "Corrupted_Oasis",
)


def clamp01(x: float) -> float:
    return 0.0 if x < 0.0 else (1.0 if x > 1.0 else x)


def parse_color(color_str: str) -> tuple[float, float, float, str, str] | None:
    """Return (r, g, b in 0..1, format_kind, alpha_token) or None."""
    s = color_str.strip()
    m = HEX6_RE.match(s)
    if m:
        h = m.group(1)
        return int(h[0:2], 16) / 255.0, int(h[2:4], 16) / 255.0, int(h[4:6], 16) / 255.0, "hex6", ""
    m = HEX8_RE.match(s)
    if m:
        h = m.group(1)
        return int(h[0:2], 16) / 255.0, int(h[2:4], 16) / 255.0, int(h[4:6], 16) / 255.0, "hex8", m.group(2).lower()
    m = RGBA_HEX_RE.match(s)
    if m:
        h = m.group(1)
        return int(h[0:2], 16) / 255.0, int(h[2:4], 16) / 255.0, int(h[4:6], 16) / 255.0, "rgba", m.group(2)
    return None


def format_color(r: float, g: float, b: float, fmt: str, alpha_token: str) -> str:
    ri = max(0, min(255, round(r * 255.0)))
    gi = max(0, min(255, round(g * 255.0)))
    bi = max(0, min(255, round(b * 255.0)))
    hex6 = f"#{ri:02x}{gi:02x}{bi:02x}"
    if fmt == "hex6":
        return hex6
    if fmt == "hex8":
        return f"{hex6}{alpha_token}"
    if fmt == "rgba":
        return f"rgba({hex6}, {alpha_token})"
    return hex6


def grade_color(color_str: str, sat_mul: float, val_mul: float, preserve_black: bool = True) -> str:
    parsed = parse_color(color_str)
    if parsed is None:
        return color_str
    r, g, b, fmt, alpha = parsed
    # Skip fully transparent colors and pure black sky night placeholders.
    if fmt == "hex8" and alpha == "00":
        return color_str
    if preserve_black and r < 0.02 and g < 0.02 and b < 0.02:
        return color_str
    h, s, v = colorsys.rgb_to_hsv(r, g, b)
    # Keep very desaturated whites/greys clean (avoid tinting pure clouds/snow).
    eff_sat_mul = 1.0 + (sat_mul - 1.0) * clamp01((s - 0.03) / 0.17)
    s_new = clamp01(s * eff_sat_mul)
    # Soft highlight protection so bright skies stay crisp instead of clipping white.
    v_scale = 1.0 + (val_mul - 1.0) * (1.0 - 0.35 * v)
    v_new = clamp01(v * v_scale)
    rn, gn, bn = colorsys.hsv_to_rgb(h, s_new, v_new)
    return format_color(rn, gn, bn, fmt, alpha)


def grade_keyframes(entries: Any, sat_mul: float, val_mul: float) -> Any:
    if not isinstance(entries, list):
        return entries
    out = []
    for entry in entries:
        if isinstance(entry, dict) and isinstance(entry.get("Color"), str):
            item = dict(entry)
            item["Color"] = grade_color(entry["Color"], sat_mul, val_mul)
            out.append(item)
        else:
            out.append(entry)
    return out


def classify_weather(path: str, include_interiors: bool) -> BiomeGrade | None:
    if not include_interiors and any(tok in path for tok in SKIP_SUBSTRINGS):
        return None
    if "/Zone1/" in path:
        if "Swamp" in path:
            return BIOME_PROFILES["zone1_swamp"]
        if any(k in path for k in ("Rain", "Storm", "Cloudy", "Foggy")):
            return BIOME_PROFILES["zone1_wet"]
        return BIOME_PROFILES["zone1_clear"]
    if "/Zone2/" in path:
        return BIOME_PROFILES["zone2_desert"]
    if "/Zone3/" in path:
        return BIOME_PROFILES["zone3_boreal"]
    if "/Zone4/" in path:
        return BIOME_PROFILES["zone4_volcanic"]
    if "Skylands" in path:
        return BIOME_PROFILES["skylands"]
    return None


def apply_grade(data: dict[str, Any], grade: BiomeGrade, intensity: float) -> dict[str, Any]:
    out = json.loads(json.dumps(data))

    def lerp(m: float) -> float:
        return 1.0 + (m - 1.0) * intensity

    for key in ("SkyTopColors", "SkyBottomColors"):
        if out.get(key):
            out[key] = grade_keyframes(out[key], lerp(grade.sky_sat), lerp(grade.sky_val))

    if out.get("SkySunsetColors"):
        out["SkySunsetColors"] = grade_keyframes(
            out["SkySunsetColors"], lerp(grade.sunset_sat), lerp(grade.sunset_val)
        )

    if out.get("FogColors"):
        out["FogColors"] = grade_keyframes(
            out["FogColors"], lerp(grade.fog_sat), lerp(grade.fog_val)
        )

    if out.get("SunGlowColors"):
        out["SunGlowColors"] = grade_keyframes(
            out["SunGlowColors"], lerp(grade.sun_glow_sat), lerp(grade.sun_glow_val)
        )

    if out.get("SunColors"):
        out["SunColors"] = grade_keyframes(
            out["SunColors"], lerp(grade.sun_glow_sat), lerp(grade.sun_glow_val)
        )

    if isinstance(out.get("Clouds"), list):
        new_clouds = []
        for layer in out["Clouds"]:
            if isinstance(layer, dict) and layer.get("Colors"):
                lc = dict(layer)
                lc["Colors"] = grade_keyframes(
                    layer["Colors"], lerp(grade.cloud_sat), lerp(grade.cloud_val)
                )
                new_clouds.append(lc)
            else:
                new_clouds.append(layer)
        out["Clouds"] = new_clouds

    fog_dist = out.get("FogDistance")
    if isinstance(fog_dist, list) and len(fog_dist) == 2:
        near, far = float(fog_dist[0]), float(fog_dist[1])
        # Keep FogNear <= 0 (docs.hytale.com contract) while reducing milky near-field haze.
        new_near = round(near * lerp(grade.fog_near_mul), 1)
        if near <= 0.0 and new_near > 0.0:
            new_near = near
        new_far = round(far * lerp(grade.fog_far_mul), 1)
        out["FogDistance"] = [new_near, new_far]

    # Only add a directional sunlight warmth curve if the weather did not define one.
    if out.get("SunlightColors") is None and grade.sunlight_curve is not None:
        out["SunlightColors"] = grade.sunlight_curve

    if grade.sun_scale_mul != 1.0 and isinstance(out.get("SunScales"), list):
        mul = lerp(grade.sun_scale_mul)
        new_scales = []
        for s in out["SunScales"]:
            if isinstance(s, dict) and isinstance(s.get("Value"), (int, float)):
                item = dict(s)
                item["Value"] = round(float(s["Value"]) * mul, 3)
                new_scales.append(item)
            else:
                new_scales.append(s)
        out["SunScales"] = new_scales

    return out


def find_assets_zip(explicit: str | None) -> Path:
    if explicit:
        p = Path(explicit).expanduser()
        if not p.is_file():
            raise FileNotFoundError(f"Assets.zip not found: {p}")
        return p
    for cand in DEFAULT_ASSETS_CANDIDATES:
        if cand.is_file():
            return cand
    raise FileNotFoundError(
        "Could not auto-detect Hytale Assets.zip. Pass --assets /path/to/Assets.zip"
    )


def detect_server_version_range(assets_zip: Path) -> str:
    """Read Implementation-Version from sibling Server/HytaleServer.jar if available."""
    server_jar = assets_zip.parent / "Server" / "HytaleServer.jar"
    if not server_jar.is_file():
        return "*"
    try:
        with zipfile.ZipFile(server_jar, "r") as j:
            if "META-INF/MANIFEST.MF" not in j.namelist():
                return "*"
            text = j.read("META-INF/MANIFEST.MF").decode("utf-8", errors="replace")
        m = re.search(r"^Implementation-Version:\s*(\d+)\.(\d+)(?:\.(\d+))?", text, re.M)
        if not m:
            return "*"
        major, minor = int(m.group(1)), int(m.group(2))
        return f">={major}.{minor}.0 <{major}.{minor + 1}.0"
    except Exception:
        return "*"


def build_lava_physics_overrides(
    z: zipfile.ZipFile, short_flow: bool = False
) -> dict[str, dict[str, Any]]:
    """Create realistic viscous lava physics overrides from the user's Assets.zip."""
    overrides: dict[str, dict[str, Any]] = {}

    lava_src_path = "Server/Item/Block/Fluids/Lava_Source.json"
    if lava_src_path in z.namelist():
        d = json.loads(z.read(lava_src_path).decode("utf-8"))
        d["Light"] = {"Color": "#ff7c1a"}
        ticker = d.get("Ticker")
        if isinstance(ticker, dict):
            # FluidTicker.FlowRate is the tick period in seconds (vanilla 2.0).
            # 2.8 feels noticeably heavier/thicker than water without stalling lavafalls mid-air.
            ticker["FlowRate"] = 2.8
            cols = ticker.get("Collisions")
            if isinstance(cols, dict):
                for wk in ("Water", "Water_NoRegen"):
                    if isinstance(cols.get(wk), dict):
                        cols[wk]["BlockToPlace"] = "Rock_Basalt"
                for wk in ("Water_Source", "Water_Source_NoRegen"):
                    if isinstance(cols.get(wk), dict):
                        cols[wk]["BlockToPlace"] = "Rock_Magma_Cooled"
        # Stronger molten drag on contact in Adventure mode.
        try:
            eff = d["Interactions"]["Collision"]["Interactions"][0]["Next"]["EffectId"]
            eff["ApplicationEffects"]["HorizontalSpeedMultiplier"] = 0.32
        except (KeyError, IndexError, TypeError):
            pass
        overrides[lava_src_path] = d

    # Keep vanilla MaxFluidLevel (8) by default so existing worlds never suffer cut-off
    # or hanging mid-air flowing lava walls (levels 6..8).
    if short_flow:
        lava_flow_path = "Server/Item/Block/Fluids/Lava.json"
        if lava_flow_path in z.namelist():
            d = json.loads(z.read(lava_flow_path).decode("utf-8"))
            d["MaxFluidLevel"] = 5
            overrides[lava_flow_path] = d

    lava_fx_path = "Server/Item/Block/FluidFX/Lava.json"
    if lava_fx_path in z.namelist():
        d = json.loads(z.read(lava_fx_path).decode("utf-8"))
        d["FogDistance"] = [-18, 3.5]
        d["DistortionAmplitude"] = 14
        d["DistortionFrequency"] = 6
        mv = d.get("MovementSettings")
        if isinstance(mv, dict):
            mv["HorizontalSpeedMultiplier"] = 0.32
            mv["SwimUpSpeed"] = 1.45
            mv["SwimDownSpeed"] = -1.15
            mv["SinkSpeed"] = -0.55
            mv["EntryVelocityMultiplier"] = 0.35
        overrides[lava_fx_path] = d

    return overrides


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate Vibrant Visuals Hytale Asset Pack")
    parser.add_argument("--assets", help="Path to local Hytale Assets.zip")
    parser.add_argument(
        "--server-version",
        help="Override manifest ServerVersion (auto-detected from HytaleServer.jar by default)",
    )
    parser.add_argument(
        "--no-lava-physics",
        action="store_true",
        help="Skip viscous lava physics overrides (Fluids/Lava*.json & FluidFX/Lava.json)",
    )
    parser.add_argument(
        "--short-lava-flow",
        action="store_true",
        help="Override MaxFluidLevel from 8 to 5 (only recommended for new worlds)",
    )
    parser.add_argument(
        "--out-dir",
        default=str(Path(__file__).resolve().parent / "dist" / "VibrantVisuals-Atmosphere"),
        help="Output folder for unpacked asset pack",
    )
    parser.add_argument(
        "--out-zip",
        default=str(Path(__file__).resolve().parent.parent / "dist" / "VibrantVisuals-Atmosphere-1.0.0.zip"),
        help="Output .zip archive ready for UserData/Mods/",
    )
    parser.add_argument(
        "--intensity",
        type=float,
        default=1.0,
        help="Grading strength multiplier (0.0 = vanilla, 1.0 = vibrant, 1.5 = vivid)",
    )
    parser.add_argument(
        "--include-interiors",
        action="store_true",
        help="Also touch cave/dungeon/unique/void weathers (off by default)",
    )
    args = parser.parse_args()

    assets_zip = find_assets_zip(args.assets)
    out_dir = Path(args.out_dir).resolve()
    out_zip = Path(args.out_zip).resolve()

    if out_dir.exists():
        shutil.rmtree(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    out_zip.parent.mkdir(parents=True, exist_ok=True)

    manifest = dict(MANIFEST)
    manifest["ServerVersion"] = (
        args.server_version.strip() if args.server_version else detect_server_version_range(assets_zip)
    )
    (out_dir / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    # Include mod icon at archive root (matches Hytale / BetterModlist convention).
    icon_src = Path(__file__).resolve().parent / "icon-256.png"
    if icon_src.is_file():
        shutil.copy2(icon_src, out_dir / "icon-256.png")

    overrides = 0
    by_profile: dict[str, int] = {}

    with zipfile.ZipFile(assets_zip, "r") as z:
        for name in sorted(z.namelist()):
            if not (name.startswith("Server/Weathers/") and name.endswith(".json")):
                continue
            grade = classify_weather(name, args.include_interiors)
            if grade is None:
                continue
            raw = json.loads(z.read(name).decode("utf-8"))
            upgraded = apply_grade(raw, grade, args.intensity)
            dest = out_dir / name
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_text(json.dumps(upgraded, indent=2) + "\n", encoding="utf-8")
            overrides += 1
            by_profile[grade.name] = by_profile.get(grade.name, 0) + 1

        lava_count = 0
        if not args.no_lava_physics:
            for rel_path, payload in build_lava_physics_overrides(z, short_flow=args.short_lava_flow).items():
                dest = out_dir / rel_path
                dest.parent.mkdir(parents=True, exist_ok=True)
                dest.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
                lava_count += 1

    # Package zip with manifest.json and Server/ at archive root (docs.hytale.com).
    with zipfile.ZipFile(out_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zout:
        for fp in sorted(out_dir.rglob("*")):
            if fp.is_file():
                arcname = fp.relative_to(out_dir).as_posix()
                zout.write(fp, arcname)

    print(f"Assets source : {assets_zip}")
    print(f"ServerVersion : {manifest['ServerVersion']}")
    print(f"Generated {overrides} weather overrides (intensity={args.intensity:.2f}) + {lava_count} lava physics overrides:")
    for profile_name, count in sorted(by_profile.items()):
        print(f"  - {profile_name}: {count}")
    print(f"Unpacked pack: {out_dir}")
    print(f"Pack archive : {out_zip} ({out_zip.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
