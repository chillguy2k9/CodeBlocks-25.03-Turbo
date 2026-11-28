#!/usr/bin/env python3
"""Resolve and bundle MSYS2 UCRT64 runtime DLL dependencies into <prefix>/bin."""

import argparse
import os
import re
import shutil
import subprocess
import sys

SYSTEM_PREFIXES = (
    "kernel32", "user32", "gdi32", "advapi32", "shell32", "ole32", "oleaut32",
    "comctl32", "comdlg32", "ws2_32", "wsock32", "psapi", "shlwapi", "version",
    "winmm", "imm32", "uxtheme", "dwmapi", "msimg32", "rpcrt4", "oleacc",
    "winspool", "usp10", "secur32", "crypt32", "bcrypt", "ncrypt",
    "msvcrt", "ucrtbase", "api-ms-win-", "ext-ms-win-", "setupapi",
    "cfgmgr32", "netapi32", "userenv", "iphlpapi", "dbghelp", "imagehlp",
    "opengl32", "glu32", "d3d", "dxgi", "wldap32", "normaliz",
)


def get_deps(objdump: str, pe_path: str) -> list[str]:
    out = subprocess.check_output([objdump, "-p", pe_path], text=True, errors="replace")
    return re.findall(r"DLL Name:\s*([^\s]+)", out, re.IGNORECASE)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--prefix", required=True)
    parser.add_argument("--ucrt-bin", default=os.environ.get("UCRT_BIN", "C:/msys64/ucrt64/bin"))
    args = parser.parse_args()

    bin_dir = os.path.join(args.prefix, "bin")
    plug_dir = os.path.join(args.prefix, "lib", "codeblocks", "plugins")
    ucrt_bin = args.ucrt_bin
    objdump = shutil.which("objdump") or os.path.join(ucrt_bin, "objdump.exe")

    visited: set[str] = set()
    queue: list[str] = []
    for d in (bin_dir, plug_dir):
        if os.path.isdir(d):
            for f in sorted(os.listdir(d)):
                if f.lower().endswith((".exe", ".dll")):
                    queue.append(os.path.join(d, f))

    ucrt_entries = {f.lower(): os.path.join(ucrt_bin, f) for f in os.listdir(ucrt_bin)}
    copied: list[str] = []

    while queue:
        pe = queue.pop(0)
        norm = os.path.normcase(os.path.abspath(pe))
        if norm in visited:
            continue
        visited.add(norm)
        for dll in get_deps(objdump, pe):
            dll_lower = dll.lower()
            target = os.path.join(bin_dir, dll)
            if os.path.exists(target):
                tnorm = os.path.normcase(os.path.abspath(target))
                if tnorm not in visited:
                    queue.append(target)
                continue
            src = ucrt_entries.get(dll_lower)
            if src:
                dst = os.path.join(bin_dir, os.path.basename(src))
                shutil.copy2(src, dst)
                copied.append(os.path.basename(src))
                queue.append(dst)

    print(f"Bundled {len(copied)} runtime DLLs.")
    bin_lowers = {f.lower() for f in os.listdir(bin_dir)}
    missing = set()
    for pe in visited:
        for dll in get_deps(objdump, pe):
            dl = dll.lower()
            if dl in bin_lowers or dl.endswith(".drv") or any(dl.startswith(p) for p in SYSTEM_PREFIXES):
                continue
            missing.add((os.path.basename(pe), dll))

    if missing:
        for pe_name, d in sorted(missing):
            print(f"UNRESOLVED DLL: {pe_name} -> {d}", file=sys.stderr)
        return 1

    print("All PE dependencies resolved cleanly.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
