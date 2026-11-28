#!/usr/bin/env bash
set -euo pipefail

export MSYSTEM=UCRT64
export PATH="/ucrt64/bin:/usr/bin:/bin:$PATH"
export ACLOCAL_PATH="/ucrt64/share/aclocal:/usr/share/aclocal"
export ACLOCAL_FLAGS="-I /ucrt64/share/aclocal -I m4"
export lt_cv_deplibs_check_method='pass_all'

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
WORK_DIR="${WORK_DIR:-$REPO_ROOT/work}"
PREFIX="${PREFIX:-$WORK_DIR/stage}"
JOBS="${JOBS:-$(nproc)}"
TARBALL="${UPSTREAM_TARBALL:-$WORK_DIR/codeblocks_25.03.tar.xz}"

mkdir -p "$WORK_DIR" "$PREFIX"

if [ ! -f "$TARBALL" ]; then
    echo "=== Downloading official Code::Blocks 25.03 source tarball ==="
    curl -fL --retry 3 --retry-delay 5 "https://downloads.sourceforge.net/project/codeblocks/Sources/25.03/codeblocks_25.03.tar.xz" -o "$TARBALL"
fi

echo "=== Verifying upstream tarball SHA256 ==="
EXPECTED_SHA=$(awk '{print $1}' "$REPO_ROOT/patches/upstream.sha256")
ACTUAL_SHA=$(sha256sum "$TARBALL" | awk '{print $1}')
if [ "${EXPECTED_SHA,,}" != "${ACTUAL_SHA,,}" ]; then
    echo "SHA256 mismatch! Expected $EXPECTED_SHA got $ACTUAL_SHA" >&2
    exit 1
fi

SRC="$WORK_DIR/codeblocks_25.03"
BLD="$WORK_DIR/build-ucrt64"

echo "=== Extracting and patching Code::Blocks 25.03 ==="
rm -rf "$SRC" "$BLD" "$PREFIX"
mkdir -p "$PREFIX"
tar -xf "$TARBALL" -C "$WORK_DIR"
cd "$SRC"
for p in "$REPO_ROOT"/patches/msys2/*.patch; do
    patch -p1 < "$p"
done
patch -p1 < "$REPO_ROOT/patches/codeblocks-25.03-turbo.patch"

echo "=== Bootstrapping and configuring ==="
if [ ! -f "$SRC/configure" ]; then
    if command -v aclocal-1.16 >/dev/null 2>&1 && command -v automake-1.16 >/dev/null 2>&1; then
        ACLOCAL="aclocal-1.16" AUTOMAKE="automake-1.16" ./bootstrap
    else
        ./bootstrap
    fi
fi

mkdir -p "$BLD" && cd "$BLD"
CXXFLAGS="-O2 -pipe -Wno-ignored-attributes" \
CFLAGS="-O2 -pipe" \
"$SRC/configure" \
    --build=x86_64-w64-mingw32 \
    --host=x86_64-w64-mingw32 \
    --target=x86_64-w64-mingw32 \
    --with-platform=win32 \
    --prefix="$PREFIX" \
    --disable-pch \
    --with-contrib-plugins=BrowseTracker,keybinder,smartindent,incsearch

echo "=== Building Code::Blocks (make -j$JOBS) ==="
make -j"$JOBS"
make install

echo "=== Normalizing binary names ==="
for f in "$PREFIX/bin"/x86_64-w64-mingw32-*.exe; do
    [ -e "$f" ] || continue
    base=$(basename "$f")
    mv -f "$f" "$PREFIX/bin/${base#x86_64-w64-mingw32-}"
done

echo "=== Building cb_console_runner.exe & CodeBlocks-Turbo.exe ==="
g++ -O2 -std=gnu++17 -municode -static "$REPO_ROOT/runner/cb_runner.cpp" -lpsapi -o "$PREFIX/bin/cb_console_runner.exe"
(
    cd "$REPO_ROOT/launcher"
    windres launcher.rc -O coff -o "$WORK_DIR/launcher_res.o"
    g++ -O2 -std=gnu++17 -mwindows -municode -static launcher.cpp "$WORK_DIR/launcher_res.o" -lshell32 -o "$PREFIX/CodeBlocks-Turbo.exe"
    rm -f "$WORK_DIR/launcher_res.o"
)

echo "=== Building CP Test Runner plugin ==="
PREFIX="$PREFIX" bash "$REPO_ROOT/plugins/cp_runner/build_windows.sh"

echo "=== Applying lean 10-plugin C/C++ profile ==="
PLUG_DIR="$PREFIX/lib/codeblocks/plugins"
OPT_DIR="$PREFIX/lib/codeblocks/plugins_optional"
mkdir -p "$OPT_DIR"
KEEP_PLUGINS="libabbreviations.dll libAstyle.dll libcodecompletion.dll libcompiler.dll libcp_runner_plugin.dll libdebugger.dll libdefaultmimehandler.dll liboccurrenceshighlighting.dll libscriptedwizard.dll libSmartIndentCpp.dll"
for f in "$PLUG_DIR"/*.dll; do
    [ -e "$f" ] || continue
    bn=$(basename "$f")
    keep=0
    for k in $KEEP_PLUGINS; do
        if [ "$bn" = "$k" ]; then keep=1; break; fi
    done
    if [ "$keep" -eq 0 ]; then
        mv -f "$f" "$OPT_DIR/$bn"
    fi
done

echo "=== Bundling UCRT64 DLLs and cleaning metadata ==="
UCRT_WIN="$(cygpath -m /ucrt64/bin)"
PREFIX_WIN="$(cygpath -m "$PREFIX")"
python3 "$REPO_ROOT/scripts/windows/bundle_dlls.py" --prefix "$PREFIX_WIN" --ucrt-bin "$UCRT_WIN"
rm -f "$PLUG_DIR"/*.la "$PLUG_DIR"/*.dll.a "$PREFIX/lib"/*.la
strip --strip-unneeded "$PREFIX"/CodeBlocks-Turbo.exe "$PREFIX"/bin/*.exe "$PREFIX"/bin/*.dll "$PLUG_DIR"/*.dll || true

cp -f "$REPO_ROOT/LICENSE" "$PREFIX/LICENSE.txt"
cp -f "$REPO_ROOT/AUTHORS.upstream" "$PREFIX/AUTHORS.upstream.txt"
cp -f "$REPO_ROOT/THIRD_PARTY_LICENSES.txt" "$PREFIX/THIRD_PARTY_LICENSES.txt"

echo "=== Windows stage ready at $PREFIX ==="
