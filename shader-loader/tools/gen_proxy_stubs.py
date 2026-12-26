#!/usr/bin/env python3
"""Generate forwarding stubs for an SDL3 proxy library (Linux & Windows).

Linux (.so):
  Reads exported function names and version tag via `nm -D --defined-only` and
  emits x86-64 indirect jump trampolines + linker version script.

Windows (.dll):
  Parses the PE32/PE32+ export directory in pure Python (no external tools
  required) and emits a module-definition (.def) file using native Windows PE
  export forwarders pointing to `<backup_name>.<symbol>`.

Neither mode copies proprietary binary code; everything is generated locally
from the user's own SDL3 library.
"""

from __future__ import annotations

import argparse
import re
import struct
import subprocess
import sys
from pathlib import Path

HOOKED_SYMBOLS = {
    "SDL_GL_CreateContext",
    "SDL_GL_MakeCurrent",
    "SDL_GL_GetProcAddress",
    "SDL_GL_SwapWindow",
}

SYM_RE = re.compile(
    r"^[0-9a-fA-F]+\s+([TW])\s+([A-Za-z_][A-Za-z0-9_]*)(?:@@([A-Za-z0-9_.-]+))?$"
)


def extract_exports_elf(target_so: Path) -> tuple[list[str], str]:
    out = subprocess.check_output(
        ["nm", "-D", "--defined-only", str(target_so)],
        text=True,
    )
    syms: list[str] = []
    versions: set[str] = set()
    for line in out.splitlines():
        line = line.strip()
        if not line:
            continue
        m = SYM_RE.match(line)
        if not m:
            continue
        _kind, name, ver = m.groups()
        if ver:
            versions.add(ver)
        if name in HOOKED_SYMBOLS:
            continue
        syms.append(name)
    syms = sorted(set(syms))
    if not syms:
        raise RuntimeError(f"No exported SDL text symbols found in {target_so}")
    version_tag = sorted(versions)[0] if versions else ""
    return syms, version_tag


def _rva_to_offset(rva: int, sections: list[tuple[int, int, int, int]]) -> int:
    for vaddr, vsize, raw_ptr, raw_size in sections:
        span = max(vsize, raw_size)
        if vaddr <= rva < vaddr + span:
            return raw_ptr + (rva - vaddr)
    raise ValueError(f"RVA 0x{rva:x} not mapped by any PE section")


def _read_cstr(data: bytes, offset: int) -> str:
    end = data.find(b"\x00", offset)
    if end == -1:
        end = len(data)
    return data[offset:end].decode("ascii", errors="strict")


def extract_exports_pe(target_dll: Path) -> list[str]:
    data = target_dll.read_bytes()
    if len(data) < 0x40 or data[:2] != b"MZ":
        raise RuntimeError(f"Not a valid PE/DLL file: {target_dll}")

    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    if pe_off + 24 > len(data) or data[pe_off : pe_off + 4] != b"PE\x00\x00":
        raise RuntimeError(f"Invalid PE signature in {target_dll}")

    num_sections = struct.unpack_from("<H", data, pe_off + 6)[0]
    opt_size = struct.unpack_from("<H", data, pe_off + 20)[0]
    opt_off = pe_off + 24
    if opt_off + opt_size > len(data):
        raise RuntimeError(f"Truncated PE optional header in {target_dll}")

    magic = struct.unpack_from("<H", data, opt_off)[0]
    if magic == 0x10B:  # PE32
        export_dir_off = opt_off + 96
    elif magic == 0x20B:  # PE32+
        export_dir_off = opt_off + 112
    else:
        raise RuntimeError(f"Unsupported PE optional header magic: 0x{magic:x}")

    exp_rva, exp_size = struct.unpack_from("<II", data, export_dir_off)
    if exp_rva == 0 or exp_size == 0:
        raise RuntimeError(f"No export directory found in {target_dll}")

    sec_off = opt_off + opt_size
    sections: list[tuple[int, int, int, int]] = []
    for i in range(num_sections):
        base = sec_off + i * 40
        vsize, vaddr, raw_size, raw_ptr = struct.unpack_from("<IIII", data, base + 8)
        sections.append((vaddr, vsize, raw_ptr, raw_size))

    exp_off = _rva_to_offset(exp_rva, sections)
    num_names = struct.unpack_from("<I", data, exp_off + 24)[0]
    names_rva = struct.unpack_from("<I", data, exp_off + 32)[0]
    names_off = _rva_to_offset(names_rva, sections)

    syms: list[str] = []
    for i in range(num_names):
        name_rva = struct.unpack_from("<I", data, names_off + i * 4)[0]
        name = _read_cstr(data, _rva_to_offset(name_rva, sections))
        if not name or name in HOOKED_SYMBOLS:
            continue
        syms.append(name)

    syms = sorted(set(syms))
    if not syms:
        raise RuntimeError(f"No exported symbols found in {target_dll}")
    return syms


def generate_linux(target: Path, out_dir: Path) -> None:
    syms, version_tag = extract_exports_elf(target)

    (out_dir / "gen_sdl3_count.h").write_text(
        f"#ifndef VIBRANT_GEN_SDL3_COUNT_H\n"
        f"#define VIBRANT_GEN_SDL3_COUNT_H\n"
        f"#define VIBRANT_SDL_SYM_COUNT {len(syms)}\n"
        f"#endif\n",
        encoding="utf-8",
    )

    c_lines = [
        '#include "gen_sdl3_count.h"',
        "#include <stddef.h>",
        "",
        '__attribute__((visibility("hidden"))) void *g_vibrant_sdl_ptrs[VIBRANT_SDL_SYM_COUNT];',
        '__attribute__((visibility("hidden"))) const char *const g_vibrant_sdl_names[VIBRANT_SDL_SYM_COUNT] = {',
    ]
    for s in syms:
        c_lines.append(f'    "{s}",')
    c_lines.append("};")
    c_lines.append("")
    (out_dir / "gen_sdl3_syms.c").write_text("\n".join(c_lines), encoding="utf-8")

    # x86-64 indirect jump trampolines (preserves full SysV ABI, varargs, XMM args, structs)
    s_lines = [
        "    .text",
        "    .extern g_vibrant_sdl_ptrs",
        "",
    ]
    for i, s in enumerate(syms):
        off = i * 8
        s_lines.extend([
            "    .p2align 4",
            f"    .globl {s}",
            f"    .type {s}, @function",
            f"{s}:",
            f"    jmp *g_vibrant_sdl_ptrs+{off}(%rip)",
            f"    .size {s}, .-{s}",
            "",
        ])
    s_lines.append('.section .note.GNU-stack,"",@progbits')
    s_lines.append("")
    (out_dir / "gen_sdl3_stubs.S").write_text("\n".join(s_lines), encoding="utf-8")

    if version_tag:
        ver_lines = [
            f"{version_tag} {{",
            "  global:",
            "    SDL_*;",
            "  local:",
            "    *;",
            "};",
            "",
        ]
    else:
        ver_lines = [
            "{",
            "  global:",
            "    SDL_*;",
            "  local:",
            "    *;",
            "};",
            "",
        ]
    (out_dir / "gen_sdl3.ver").write_text("\n".join(ver_lines), encoding="utf-8")

    print(
        f"Generated {len(syms)} Linux forwarding stubs + 4 hooked entries "
        f"(version tag: {version_tag or 'none'}) from {target}"
    )


def generate_windows(target: Path, out_dir: Path, backup_name: str) -> None:
    if "." in backup_name:
        raise ValueError(
            f"--backup-name must not contain dots for PE export forwarding (got {backup_name!r})"
        )
    syms = extract_exports_pe(target)

    # Native Windows PE export forwarders (zero assembly, works with MSVC, Clang & MinGW).
    def_lines = [
        "LIBRARY SDL3",
        "EXPORTS",
    ]
    for h in sorted(HOOKED_SYMBOLS):
        def_lines.append(f"    {h}")
    for s in syms:
        def_lines.append(f"    {s}={backup_name}.{s}")
    def_lines.append("")
    (out_dir / "SDL3_proxy.def").write_text("\n".join(def_lines), encoding="utf-8")

    # MSVC-native export forwarders (avoids .def LNK2001 quirks and command-line length limits).
    fwd_lines = [
        "/* Auto-generated MSVC PE export forwarders for Windows SDL3.dll proxy. */",
        "#ifdef _MSC_VER",
    ]
    for s in syms:
        fwd_lines.append(f'#pragma comment(linker, "/export:{s}={backup_name}.{s}")')
    fwd_lines.extend([
        "#endif",
        "int g_vibrant_win_forwarders_marker = 0;",
        "",
    ])
    (out_dir / "gen_win_forwarders.c").write_text("\n".join(fwd_lines), encoding="utf-8")

    (out_dir / "gen_sdl3_count.h").write_text(
        f"#ifndef VIBRANT_GEN_SDL3_COUNT_H\n"
        f"#define VIBRANT_GEN_SDL3_COUNT_H\n"
        f"#define VIBRANT_SDL_SYM_COUNT 0\n"
        f"#define VIBRANT_WIN_BACKUP_DLL \"{backup_name}.dll\"\n"
        f"#endif\n",
        encoding="utf-8",
    )

    print(
        f"Generated Windows SDL3_proxy.def with {len(syms)} PE forwarders "
        f"(-> {backup_name}.dll) + 4 hooked entries from {target}"
    )


def main() -> int:
    ap = argparse.ArgumentParser(description="Generate SDL3 proxy stubs for Linux or Windows")
    ap.add_argument("--target", required=True, help="Path to real libSDL3.so or SDL3.dll")
    ap.add_argument("--out-dir", required=True, help="Output directory for generated sources")
    ap.add_argument(
        "--platform",
        choices=("auto", "linux", "windows"),
        default="auto",
        help="Target platform format (auto-detected from file extension)",
    )
    ap.add_argument(
        "--backup-name",
        default="SDL3_original",
        help="Windows backup DLL base name without extension or dots (default: SDL3_original)",
    )
    args = ap.parse_args()

    target = Path(args.target)
    if not target.is_file():
        print(f"Target SDL3 library not found: {target}", file=sys.stderr)
        return 1

    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    platform = args.platform
    if platform == "auto":
        platform = "windows" if target.suffix.lower() == ".dll" else "linux"

    if platform == "windows":
        generate_windows(target, out_dir, args.backup_name)
    else:
        generate_linux(target, out_dir)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
