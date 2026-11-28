#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
PREFIX="${PREFIX:-$REPO_ROOT/work/stage}"

cd "$SCRIPT_DIR"

g++ -O2 -std=gnu++17 -shared -fPIC \
    -DCB_AUTOCONF -DWXUSINGDLL -D__WXMSW__ \
    -I"$PREFIX/include/codeblocks" \
    -I"$PREFIX/include/codeblocks/wxscintilla/include" \
    $(wx-config --cxxflags) \
    cp_runner_plugin.cpp \
    -L"$PREFIX/lib" -lcodeblocks \
    $(wx-config --libs) \
    -lpsapi \
    -Wl,--no-undefined \
    -o "$PREFIX/lib/codeblocks/plugins/libcp_runner_plugin.dll"

rm -f "$PREFIX/share/codeblocks/cp_runner_plugin.zip"
zip -j "$PREFIX/share/codeblocks/cp_runner_plugin.zip" manifest.xml
strip --strip-unneeded "$PREFIX/lib/codeblocks/plugins/libcp_runner_plugin.dll"
